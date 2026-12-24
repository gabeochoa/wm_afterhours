#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include "../../plugins/screen_kit/village3d.h"
#include <afterhours/src/plugins/shadow_map.h>
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// A morning village under one directional shadow map. The depth pass runs
// in the update phase, before the host binds the frame, because ending a
// texture mode doesn't put the previous target back.
struct ShadowVillageLab : ScreenSystem<UIContext<InputAction>> {
  static constexpr int TARGET_W = 1144;
  static constexpr int TARGET_H = 464;

  village3d::Meshes meshes;
  village3d::Village village;
  afterhours::ShadowMap shadows;
  afterhours::RenderTarget target;
  afterhours::MaterialType material{};
  afterhours::graphics::ShaderType shader{};
  bool evening = false;
  bool built = false;
  bool dirty = true;
  int casters = 0;

  void render_scene(const Theme &theme) {
    meshes.ensure();
    const afterhours::Color paper = theme.surface, sage = theme.background,
                            forest = theme.primary, brown = theme.secondary,
                            clay = theme.accent, ink = theme.font;
    if (!built) {
      built = true;
      material = afterhours::load_material_default();
      shader = afterhours::load_shadow_lit_shader();
      village = village3d::build({
          .ground = afterhours::colors::lerp(sage, forest, .42f),
          .hill = afterhours::colors::lerp(sage, forest, .62f),
          .road = afterhours::colors::lerp(paper, brown, .38f),
          .walk = afterhours::colors::lerp(paper, brown, .2f),
          .walls = {paper, afterhours::colors::lerp(paper, clay, .3f),
                    afterhours::colors::lerp(paper, sage, .55f)},
          .roofs = {clay, brown},
          .trim = brown,
          .door = afterhours::colors::darken(brown, .75f),
          .leaves = forest,
          .leaves_dark = afterhours::colors::darken(forest, .75f),
          .trunk = brown,
          .post = ink,
          .window = afterhours::colors::lighten(
              theme_presets::ocean_navy().primary, .55f),
      });
    }
    if (!dirty)
      return;
    dirty = false;
    target.ensure(TARGET_W, TARGET_H);
    const afterhours::Vector3Type light =
        evening ? afterhours::Vector3Type{-.95f, -.62f, .3f}
                : afterhours::Vector3Type{.62f, -1.f, .38f};
    casters = 0;
    shadows.render(light, {{-19.f, 0.f, -30.f}, {19.f, 13.f, 17.f}}, [&] {
      for (const village3d::Piece &piece : village.lit) {
        if (!piece.casts)
          continue;
        ++casters;
        material.maps[raylib::MATERIAL_MAP_DIFFUSE].color = piece.color;
        shadows.draw_caster(meshes.get(piece.mesh), material, piece.transform);
      }
    });

    afterhours::Camera3D cam{};
    cam.position = {16.f, 14.5f, 23.f};
    cam.target = {-1.f, 1.6f, -7.f};
    cam.up = {0.f, 1.f, 0.f};
    cam.fovy = 44.f;
    cam.projection = afterhours::camera::PERSPECTIVE;
    afterhours::Lighting lighting;
    lighting.direction = light;
    lighting.light = afterhours::colors::lighten(theme.warning, .72f);
    lighting.ambient = afterhours::colors::darken(sage, .42f);
    lighting.fog = sage;
    lighting.fog_near = 48.f;
    lighting.fog_far = 105.f;

    afterhours::RenderTarget::Scope scope(target);
    afterhours::draw_rectangle_gradient_v(
        {0.f, 0.f, static_cast<float>(TARGET_W), static_cast<float>(TARGET_H)},
        afterhours::colors::lerp(theme_presets::ocean_navy().primary, paper,
                                 evening ? .35f : .55f),
        evening ? afterhours::colors::lerp(paper, clay, .55f)
                : afterhours::colors::lerp(paper, sage, .3f));
    {
      afterhours::ScopedMode3D mode(cam);
      afterhours::apply_lighting(shader, lighting, cam.position);
      for (const auto *pieces : {&village.lit, &village.windows})
        for (const village3d::Piece &piece : *pieces) {
          material.maps[raylib::MATERIAL_MAP_DIFFUSE].color = piece.color;
          shadows.draw_receiver(meshes.get(piece.mesh), material, shader,
                                piece.transform);
        }
    }
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(context, entity, theme_presets::sage_natural(),
                              ScreenOptions{.bg_name = "shadow_bg",
                                            .centered_stage = true,
                                            .stage_width = 1144,
                                            .lab_defaults = true});
    lab::header(frame, "Shadow village",
                "One shadow map covers the houses, trees and clock tower.",
                {.title_name = "shadow_title"});
    div(context, mk(frame.root.ent()),
        frame.layout(0, 136, 1144, 464)
            .with_custom_background(frame.theme.surface)
            .with_ignore_pointer_events()
            .with_debug_name("shadow_viewport")
            .with_on_draw_fg(
                [this](RectangleType r) { village3d::blit(target, r); }));
    if (frame.button("Morning", 0, 620, 198,
                     {.name = "shadow_morning", .height = 44})) {
      evening = false;
      dirty = true;
    }
    if (frame.button("Evening", 214, 620, 198,
                     {.name = "shadow_evening", .height = 44})) {
      evening = true;
      dirty = true;
    }
    render_scene(frame.theme);
    frame.text(std::format("{} · {} casters · 1024 map, 3x3 PCF",
                           evening ? "Evening light" : "Morning light",
                           casters),
               452, 624, 560, 34, 19, {.name = "shadow_status", .muted = true});
    frame.text("The ground casts on itself too, so a bad bias would stripe "
               "the grass.",
               0, 676, 900, 26, 17, {.muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(shadow_village_lab, "System Demos",
                        "directional shadow map over a village",
                        ShadowVillageLab)
