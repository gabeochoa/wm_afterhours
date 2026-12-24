#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include "../../plugins/screen_kit/village3d.h"
#include <afterhours/src/plugins/time_of_day.h>
#include <cmath>
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// The host's TimeOfDay clock driving SceneLights. It opens at 19:30, the
// lanterns come on as the sun drops, and the moon takes the directional
// slot after dark.
struct VillageClockLab : ScreenSystem<UIContext<InputAction>> {
  static constexpr int TARGET_W = 1144;
  static constexpr int TARGET_H = 464;

  village3d::Meshes meshes;
  village3d::SceneShader shader;
  village3d::Village village;
  afterhours::RenderTarget target;
  afterhours::MaterialType material{};
  float rendered_hour = -1.f;
  bool built = false;
  bool opened = false;

  static const char *phase(float hour) {
    if (hour < 5.5f || hour >= 21.f)
      return "night";
    if (hour < 8.5f)
      return "morning";
    if (hour < 16.5f)
      return "midday";
    if (hour < 19.f)
      return "evening";
    return "sunset";
  }

  static std::string clock_text(float hour) {
    const int minutes = static_cast<int>(std::round(hour * 60.f)) % (24 * 60);
    return std::format("{:02d}:{:02d}", minutes / 60, minutes % 60);
  }

  void render_scene(const Theme &theme, const afterhours::TimeOfDay &clock) {
    meshes.ensure();
    shader.ensure("village_clock");
    const afterhours::Color cream = theme.surface, tan = theme.background,
                            brown = theme.primary, sage = theme.secondary,
                            rose = theme.accent;
    if (!built) {
      built = true;
      material = afterhours::load_material_default();
      village = village3d::build({
          .ground = afterhours::colors::darken(sage, .82f),
          .hill = afterhours::colors::darken(sage, .62f),
          .road = afterhours::colors::lerp(tan, brown, .35f),
          .walk = tan,
          .walls = {cream, afterhours::colors::lerp(cream, rose, .35f),
                    afterhours::colors::lerp(cream, tan, .6f)},
          .roofs = {afterhours::colors::darken(rose, .72f),
                    afterhours::colors::darken(brown, .85f)},
          .trim = brown,
          .door = afterhours::colors::darken(brown, .7f),
          .leaves = afterhours::colors::darken(sage, .55f),
          .leaves_dark = afterhours::colors::darken(sage, .42f),
          .trunk = brown,
          .post = theme.font,
          .window = afterhours::colors::lighten(theme.warning, .45f),
      });
    }
    if (rendered_hour == clock.hour || !shader.effect.ok())
      return;
    rendered_hour = clock.hour;
    target.ensure(TARGET_W, TARGET_H);

    afterhours::Camera3D cam{};
    cam.position = {16.5f, 10.f, 26.f};
    cam.target = {-7.f, 2.4f, -8.f};
    cam.up = {0.f, 1.f, 0.f};
    cam.fovy = 44.f;
    cam.projection = afterhours::camera::PERSPECTIVE;

    const bool lanterns_on = clock.sun_elevation() < .3f;
    const afterhours::Color glow =
        afterhours::colors::lighten(theme.warning, .38f);
    afterhours::effects::SceneLights lights;
    lights.fog_near = 38.f;
    lights.fog_far = 95.f;
    lights.camera_pos = cam.position;
    if (lanterns_on) {
      std::vector<afterhours::effects::SceneLights::Point> points;
      for (const afterhours::Vector3Type &p : village.lanterns)
        points.push_back({p, glow, 8.f});
      lights.select_nearest(points, cam.position);
    }
    // After the points, because the clock shouldn't move what the game set.
    clock.apply_to(lights);
    lights.apply_to(shader.effect);
    const afterhours::DayColors colors = clock.colors();

    afterhours::RenderTarget::Scope scope(target);
    afterhours::draw_rectangle_gradient_v(
        {0.f, 0.f, static_cast<float>(TARGET_W), static_cast<float>(TARGET_H)},
        colors.sky_top, colors.sky_bottom);
    {
      afterhours::ScopedMode3D mode(cam);
      const bool sun_up = clock.sun_elevation() >= 0.f;
      const afterhours::Vector3Type toward = afterhours::vector3_negate(
          sun_up ? clock.sun_direction() : clock.moon_direction());
      afterhours::draw_mesh(
          meshes.sphere,
          afterhours::model_transform(
              afterhours::vector3_scale(toward, 58.f), 0.f,
              sun_up ? afterhours::Vector3Type{6.f, 6.f, 6.f}
                     : afterhours::Vector3Type{4.f, 4.f, 4.f}),
          sun_up ? afterhours::colors::lighten(colors.sun, .25f)
                 : afterhours::colors::lighten(colors.moon, .6f));
      village3d::draw_lit(meshes, village.lit, material, shader.effect.shader);
      if (lanterns_on) {
        village3d::draw_glow(meshes, village.windows);
        village3d::draw_orbs(meshes, village.lanterns, {glow},
                             village.lanterns.size());
      }
    }
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(context, entity, theme_presets::cozy_kraft(),
                              ScreenOptions{.bg_name = "clock_bg",
                                            .centered_stage = true,
                                            .stage_width = 1144,
                                            .lab_defaults = true});
    auto *clock =
        afterhours::EntityHelper::get_singleton_cmp<afterhours::TimeOfDay>();
    if (clock && !opened) {
      opened = true;
      clock->paused = true;
      clock->set_hour(19.5f);
    }
    lab::header(frame, "Village clock",
                "One clock colours the sky, the sun and the fog.",
                {.title_name = "clock_title"});
    div(context, mk(frame.root.ent()),
        frame.layout(0, 136, 1144, 464)
            .with_custom_background(frame.theme.surface)
            .with_ignore_pointer_events()
            .with_debug_name("clock_viewport")
            .with_on_draw_fg(
                [this](RectangleType r) { village3d::blit(target, r); }));
    if (!clock) {
      frame.text("The host didn't install a clock.", 0, 624, 600, 34, 19,
                 {.name = "clock_status"});
      return;
    }
    const struct {
      const char *label;
      const char *name;
      float hour;
    } choices[] = {{"Morning", "clock_morning", 7.f},
                   {"Noon", "clock_noon", 12.f},
                   {"Sunset", "clock_sunset", 19.5f},
                   {"Night", "clock_night", 22.5f}};
    for (int i = 0; i < 4; ++i)
      if (frame.button(choices[i].label, static_cast<float>(i) * 176.f, 620,
                       162, {.name = choices[i].name, .height = 44}))
        clock->set_hour(choices[i].hour);
    render_scene(frame.theme, *clock);
    const bool lanterns_on = clock->sun_elevation() < .3f;
    frame.text(std::format("Village clock {} · {} · lanterns {}",
                           clock_text(clock->hour), phase(clock->hour),
                           lanterns_on ? "on" : "off"),
               720, 624, 424, 34, 19, {.name = "clock_status", .muted = true});
    frame.text("Scripts can drive it too, with set_time and expect_time.", 0,
               676, 900, 26, 17, {.muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(village_clock_lab, "System Demos",
                        "time of day feeding SceneLights", VillageClockLab)
