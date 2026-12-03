#pragma once

#include "../../external.h"
#include "../../input_mapping.h"
#include "../../theme_presets.h"
#include "../ExampleScreenRegistry.h"
#include <afterhours/ah.h>
#include <afterhours/src/drawing_helpers_3d.h>
#include <afterhours/src/image.h>
#include <cmath>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// 3D raw-draw lab: CpuMesh builders + upload_mesh/draw_mesh, billboards,
// grid/bounding-box/circle_3d, and mouse ray picking against a sphere and
// the cube mesh. All geometry goes through afterhours::draw_* / mesh APIs.
struct Mesh3DLab : ScreenSystem<UIContext<InputAction>> {
  afterhours::MeshType cube{};
  afterhours::MeshType sphere{};
  afterhours::OwnedTexture checker{};
  bool loaded = false;
  float angle = 0.f;

  void ensure_loaded() {
    if (loaded)
      return;
    loaded = true;
    cube = afterhours::upload_mesh(afterhours::mesh_cube(1.6f, 1.6f, 1.6f));
    sphere = afterhours::upload_mesh(afterhours::mesh_sphere(0.9f, 12, 18));
    if (auto tile = afterhours::gen_image_checked(
            64, 64, 4, 4, afterhours::Color{240, 200, 90, 255},
            afterhours::Color{60, 90, 200, 255}))
      checker = afterhours::texture_from_image(*tile, 0);
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float dt) override {
    auto theme = afterhours::ui::theme_presets::neon_dark();
    context.theme = theme;
    context.scaling_mode = ScalingMode::Proportional;
    UIStylingDefaults::get().set_grid_snapping(false);
    const float s = std::min(context.screen_width / 1280.f,
                             context.screen_height / 720.f);
    UIStylingDefaults::get().set_default_font("AtkinsonMock", pixels(20 * s));
    ensure_loaded();
    angle += dt * 24.f;

    auto root = div(context, mk(entity), ComponentConfig{}
        .with_size({screen_pct(1), screen_pct(1)})
        .with_background(Theme::Usage::Background)
        .with_corner_radius(0).with_padding(Padding::all(w1280(16)))
        .with_debug_name("m3l_root"));

    auto text = [&](int id, const std::string &label, float x, float y,
                    float w, float size) {
      return div(context, mk(root.ent(), id), ComponentConfig{}
          .with_size({pixels(w * s), pixels((size + 10) * s)})
          .with_absolute_position(x * s, y * s).with_label(label)
          .with_font("AtkinsonMock", pixels(size * s))
          .with_custom_text_color(theme.font)
          .with_text_overflow(TextOverflow::Wrap)
          .with_ignore_pointer_events());
    };
    text(0, "Mesh 3D lab", 16, 0, 630, 30);
    text(1, "CpuMesh builders, draw_mesh, billboards, ray picking. "
            "Move the mouse: the sphere highlights when the pick ray hits.",
         16, 44, 1150, 18);

    div(context, mk(root.ent(), 10), ComponentConfig{}
        .with_size({pixels(900 * s), pixels(520 * s)})
        .with_absolute_position(40 * s, 96 * s)
        .with_background(Theme::Usage::Surface)
        .with_corner_radius(6 * s)
        .with_ignore_pointer_events()
        .with_debug_name("m3l_viewport")
        .with_on_draw_fg([this, s](RectangleType r) {
          afterhours::Camera3D cam{};
          cam.position = {0.f, 2.2f, 7.f};
          cam.target = {0.f, 0.f, 0.f};
          cam.up = {0.f, 1.f, 0.f};
          cam.fovy = 55.f;
          cam.projection = afterhours::camera::PERSPECTIVE;

          // Pick ray from the mouse, in panel space.
          const Vector2Type mouse = afterhours::graphics::get_mouse_position();
          const Vector2Type local{mouse.x - r.x, mouse.y - r.y};
          const afterhours::RayType ray =
              afterhours::get_screen_to_world_ray_ex(
                  local, cam, static_cast<int>(r.width),
                  static_cast<int>(r.height));
          const auto sphere_hit = afterhours::get_ray_collision_sphere(
              ray, Vector3Type{1.9f, 0.4f, 0.f}, 0.9f);
          afterhours::MatrixType spin{};
          const float rad = angle * DEG2RAD;
          spin.m0 = std::cos(rad);
          spin.m2 = std::sin(rad);
          spin.m5 = 1.f;
          spin.m8 = -std::sin(rad);
          spin.m10 = std::cos(rad);
          spin.m15 = 1.f;
          spin.m12 = -1.9f;
          spin.m13 = 0.4f;
          const auto cube_hit = afterhours::get_ray_collision_mesh(
              ray, afterhours::mesh_cube(1.6f, 1.6f, 1.6f), spin);

          afterhours::ScopedScissor clip(
              static_cast<int>(r.x), static_cast<int>(r.y),
              static_cast<int>(r.width), static_cast<int>(r.height));
          afterhours::ScopedMode3D scope(cam);
          afterhours::draw_grid(12, 1.f);
          afterhours::draw_mesh(cube, spin,
                                cube_hit.hit
                                    ? afterhours::Color{255, 120, 90, 255}
                                    : afterhours::Color{140, 180, 230, 255});
          afterhours::MatrixType sphere_at{};
          sphere_at.m0 = sphere_at.m5 = sphere_at.m10 = sphere_at.m15 = 1.f;
          sphere_at.m12 = 1.9f;
          sphere_at.m13 = 0.4f;
          afterhours::draw_mesh(sphere, sphere_at,
                                sphere_hit.hit
                                    ? afterhours::Color{255, 210, 90, 255}
                                    : afterhours::Color{120, 220, 170, 255});
          afterhours::draw_bounding_box(
              afterhours::BoundingBoxType{{-2.8f, -0.5f, -0.9f},
                                          {-1.0f, 1.3f, 0.9f}},
              afterhours::Color{200, 200, 210, 255});
          afterhours::draw_circle_3d(
              Vector3Type{0, -0.8f, 0}, 2.6f, Vector3Type{0, 1, 0}, angle,
              afterhours::Color{150, 160, 190, 255});
          if (checker.valid()) {
            afterhours::draw_billboard(cam, checker.handle,
                                       Vector3Type{0, 1.8f, 0}, 1.2f,
                                       afterhours::Color{255, 255, 255, 255});
            afterhours::draw_billboard_pro(
                cam, checker.handle, RectangleType{0, 0, 64, 64},
                Vector3Type{0, -1.4f, 0}, Vector3Type{0, 1, 0},
                Vector2Type{1.6f, 0.8f}, Vector2Type{0.8f, 0.4f}, angle,
                afterhours::Color{255, 255, 255, 255});
          }
          afterhours::draw_line_3d(ray.position,
                                   afterhours::detail_3d::v3_add(
                                       ray.position, afterhours::detail_3d::v3_scale(ray.direction, 12.f)),
                                   afterhours::Color{240, 180, 90, 255});
        }));

    text(20, "mesh_cube / mesh_sphere via upload_mesh + draw_mesh; "
             "unit_cube_mesh shares one upload. Picking: get_ray_collision_*.",
         40, 630, 1150, 18);
  }
};

REGISTER_EXAMPLE_SCREEN(mesh_3d_lab, "System Demos",
                        "3d meshes, billboards, ray picking", Mesh3DLab)
