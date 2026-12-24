#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include "../../plugins/screen_kit/village3d.h"
#include <cmath>
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// Fourteen festival lanterns down one street, where the old SceneLights
// chunk stopped at four. The scene renders into its own target during the
// update phase, before the host binds the frame, and the screen blits it.
struct LanternStreetLab : ScreenSystem<UIContext<InputAction>> {
  static constexpr int TARGET_W = 1144;
  static constexpr int TARGET_H = 464;

  village3d::Meshes meshes;
  village3d::SceneShader shader;
  village3d::Village village;
  afterhours::RenderTarget target;
  afterhours::MaterialType material{};
  int light_count = 14;
  int selected = 0;
  bool built = false;
  bool dirty = true;

  void render_scene(const Theme &theme) {
    meshes.ensure();
    shader.ensure("lantern_street");
    const afterhours::Color ink = theme.font, muted = theme.font_muted,
                            surface = theme.surface, night = theme.background,
                            teal = theme.primary, plum = theme.secondary,
                            rose = theme.accent, green = theme.success,
                            amber = theme.warning;
    if (!built) {
      built = true;
      material = afterhours::load_material_default();
      village = village3d::build({
          .ground = afterhours::colors::lerp(green, surface, .38f),
          .hill = afterhours::colors::lerp(green, night, .55f),
          .road = afterhours::colors::darken(muted, .52f),
          .walk = afterhours::colors::darken(muted, .82f),
          .walls = {afterhours::colors::lighten(muted, .18f),
                    afterhours::colors::lerp(ink, rose, .28f),
                    afterhours::colors::lerp(ink, amber, .3f)},
          .roofs = {afterhours::colors::lighten(plum, .12f),
                    afterhours::colors::darken(theme.error, .8f)},
          .trim = muted,
          .door = teal,
          .leaves = green,
          .leaves_dark = afterhours::colors::lerp(green, night, .42f),
          .trunk = afterhours::colors::lerp(amber, night, .45f),
          .post = surface,
          .window = afterhours::colors::lighten(amber, .5f),
      });
    }
    if (!dirty || !shader.effect.ok())
      return;
    dirty = false;
    target.ensure(TARGET_W, TARGET_H);

    afterhours::Camera3D cam{};
    cam.position = {0.f, 6.8f, 23.5f};
    cam.target = {0.f, 2.8f, -10.f};
    cam.up = {0.f, 1.f, 0.f};
    cam.fovy = 46.f;
    cam.projection = afterhours::camera::PERSPECTIVE;

    const std::vector<afterhours::Color> glow = {
        afterhours::colors::lighten(amber, .42f),
        afterhours::colors::lighten(teal, .68f),
        afterhours::colors::lighten(rose, .45f),
        afterhours::colors::lighten(amber, .42f)};
    std::vector<afterhours::effects::SceneLights::Point> points;
    for (size_t i = 0; i < village.lanterns.size(); ++i)
      points.push_back({village.lanterns[i], glow[i % glow.size()], 7.f});
    afterhours::effects::SceneLights lights;
    lights.sun = afterhours::colors::darken(teal, .55f);
    lights.ambient = afterhours::colors::darken(surface, .7f);
    lights.sun_direction = {-.4f, -1.f, -.3f};
    lights.fog = night;
    lights.fog_near = 30.f;
    lights.fog_far = 78.f;
    lights.camera_pos = cam.position;
    selected = lights.select_nearest(points, cam.position);
    lights.point_count = std::min(light_count, selected);
    lights.apply_to(shader.effect);

    afterhours::RenderTarget::Scope scope(target);
    afterhours::draw_rectangle_gradient_v(
        {0.f, 0.f, static_cast<float>(TARGET_W), static_cast<float>(TARGET_H)},
        night, afterhours::colors::lerp(surface, plum, .45f));
    for (int i = 0; i < 130; ++i) {
      const float x =
          std::fmod(static_cast<float>(i) * 137.5f, TARGET_W - 8.f) + 4.f;
      const float y = std::fmod(static_cast<float>(i) * 61.7f, 210.f) + 6.f;
      afterhours::draw_circle_v(
          {x, y}, i % 7 == 0 ? 1.8f : 1.1f,
          afterhours::colors::set_opacity(ink, i % 5 == 0 ? 230 : 140));
    }
    afterhours::draw_circle_v({1015.f, 62.f}, 30.f,
                              afterhours::colors::lighten(muted, .55f));
    afterhours::draw_circle_v({1002.f, 54.f}, 27.f,
                              afterhours::colors::lerp(night, surface, .25f));
    {
      afterhours::ScopedMode3D mode(cam);
      village3d::draw_lit(meshes, village.lit, material, shader.effect.shader);
      village3d::draw_glow(meshes, village.windows);
      // Unlit orbs, and only for the lanterns the shader was given.
      std::vector<afterhours::Vector3Type> lit_positions;
      std::vector<afterhours::Color> lit_colors;
      for (int i = 0; i < lights.point_count; ++i) {
        lit_positions.push_back(lights.points[static_cast<size_t>(i)].position);
        lit_colors.push_back(lights.points[static_cast<size_t>(i)].color);
      }
      village3d::draw_orbs(meshes, lit_positions, lit_colors,
                           lit_positions.size());
    }
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(context, entity, theme_presets::neon_dark(),
                              ScreenOptions{.bg_name = "lantern_bg",
                                            .centered_stage = true,
                                            .stage_width = 1144,
                                            .lab_defaults = true});
    lab::header(
        frame, "Lantern street",
        "Fourteen lanterns light the village at once, where the old chunk "
        "stopped at four.",
        {.title_name = "lantern_title"});
    div(context, mk(frame.root.ent()),
        frame.layout(0, 136, 1144, 464)
            .with_custom_background(frame.theme.surface)
            .with_ignore_pointer_events()
            .with_debug_name("lantern_viewport")
            .with_on_draw_fg(
                [this](RectangleType r) { village3d::blit(target, r); }));

    const struct {
      const char *label;
      const char *name;
      int count;
    } choices[] = {{"Four lanterns", "lantern_four", 4},
                   {"Fourteen lanterns", "lantern_fourteen", 14},
                   {"Moonlight only", "lantern_none", 0}};
    for (int i = 0; i < 3; ++i)
      if (frame.button(choices[i].label, static_cast<float>(i) * 214.f, 620,
                       198, {.name = choices[i].name, .height = 44})) {
        light_count = choices[i].count;
        dirty = true;
      }
    render_scene(frame.theme);
    frame.text(
        shader.error.empty() ? std::format("{} point lights in the shader · {} "
                                           "selected · {} shader files",
                                           std::min(light_count, selected),
                                           selected, shader.files)
                             : shader.error,
        640, 624, 504, 34, 18, {.name = "lantern_status", .muted = true});
    frame.text("The finish arrives through a nested #include, so the "
               "village shaders share one copy.",
               0, 676, 900, 26, 17, {.muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(lantern_street_lab, "System Demos",
                        "fourteen SceneLights lanterns and shader #include",
                        LanternStreetLab)
