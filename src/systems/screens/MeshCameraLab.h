#pragma once

#include "../../plugins/screen_kit/camera_panel.h"
#include <afterhours/src/drawing_helpers_3d.h>
#include <afterhours/src/plugins/models.h>
#include <afterhours/tools/mesh_decimate/mesh_decimate.h>
#include <format>
#include <string>
#include <vector>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// Low levels by vertex clustering, rays against a whole model, and the
// camera plugin's state. WM is raylib, so the camera panels prove the
// plugin API and the bracket, not sokol; the plugin also needs its own
// translation unit here, for the reason in camera_panel.h.
struct MeshCameraLab : ScreenSystem<UIContext<InputAction>> {
  bool loaded = false;
  bool ready = false;
  bool camera_dirty = true;
  int camera_state = 0; // zoomed, panned, pulled back
  model_panel::Panel levels[3], arch_panel, camera_one, camera_live;
  int triangles[3] = {0, 0, 0};
  afterhours::ModelRayHit pillar{}, opening{}, other_pillar{}, low_pillar{};
  long hud_one = 0, hud_live = 0;

  void render_model(model_panel::Panel &panel, const raylib::Model &model,
                    afterhours::Color sky, afterhours::Color grass) {
    panel.create(784, 472);
    afterhours::Camera3D camera{};
    camera.position = {5.f, 3.8f, 8.5f};
    camera.target = {0, 2.2f, 0};
    camera.up = {0, 1, 0};
    camera.fovy = 44.f;
    camera.projection = raylib::CAMERA_PERSPECTIVE;
    raylib::BeginTextureMode(panel.target);
    raylib::ClearBackground(sky);
    raylib::BeginMode3D(camera);
    raylib::DrawPlane({0, 0, 0}, {40.f, 40.f}, grass);
    afterhours::draw_model(model, {0, 0, 0}, 20.f, {1, 1, 1});
    raylib::EndMode3D();
    raylib::EndTextureMode();
  }

  void ensure_loaded(afterhours::Color sky, const Theme &theme) {
    if (!loaded) {
      loaded = true;
      const std::string tree_path =
          model_panel::vendored_model("kaykit/Tree_3_C_Color1.gltf");
      const std::string arch_path =
          model_panel::vendored_model("kaykit/arch_gate.gltf");
      if (tree_path.empty() || arch_path.empty())
        return;
      auto tree = raylib::LoadModel(tree_path.c_str());
      auto arch = raylib::LoadModel(arch_path.c_str());
      if (tree.meshCount == 0 || arch.meshCount == 0)
        return;
      auto middle = afterhours::mesh_decimate::decimate_model(tree, 0.12f);
      auto heavy = afterhours::mesh_decimate::decimate_model(tree, 0.35f);
      const raylib::Model *models[] = {&tree, &middle, &heavy};
      for (int i = 0; i < 3; ++i) {
        triangles[i] = afterhours::model_triangle_count(*models[i]);
        render_model(levels[i], *models[i], sky,
                     afterhours::colors::mix(theme.success, theme.warning, 0.35f));
      }

      const auto identity =
          afterhours::model_transform({0, 0, 0}, 0.f, {1, 1, 1});
      const afterhours::RayType rays[] = {{{-1.75f, 1.5f, 7.f}, {0, 0, -1}},
                                          {{0.f, 1.5f, 7.f}, {0, 0, -1}},
                                          {{1.75f, 1.5f, 7.f}, {0, 0, -1}}};
      pillar = afterhours::raycast_model(rays[0], arch, identity);
      opening = afterhours::raycast_model(rays[1], arch, identity);
      other_pillar = afterhours::raycast_model(rays[2], arch, identity);
      auto arch_low = afterhours::mesh_decimate::decimate_model(arch, 0.12f);
      low_pillar = afterhours::raycast_model(rays[0], arch_low, identity);

      arch_panel.create(1280, 480);
      afterhours::Camera3D camera{};
      camera.position = {5.5f, 3.6f, 7.5f};
      camera.target = {0, 1.6f, 0.8f};
      camera.up = {0, 1, 0};
      camera.fovy = 42.f;
      camera.projection = raylib::CAMERA_PERSPECTIVE;
      raylib::BeginTextureMode(arch_panel.target);
      raylib::ClearBackground(sky);
      raylib::BeginMode3D(camera);
      raylib::DrawPlane({0, 0, 0}, {40.f, 40.f},
                        afterhours::colors::mix(theme.success, theme.warning, 0.35f));
      afterhours::draw_model(arch, {0, 0, 0}, 0.f, {1, 1, 1});
      const afterhours::ModelRayHit hits[] = {pillar, opening, other_pillar};
      const afterhours::Color colors[] = {theme.error, theme.accent,
                                          theme.warning};
      for (int i = 0; i < 3; ++i) {
        // Stop the line where the library said the ray landed; the one
        // through the gate keeps going, because nothing stopped it.
        const Vector3Type end =
            hits[i].hit()
                ? hits[i].collision.point
                : Vector3Type{rays[i].position.x, rays[i].position.y, -4.f};
        raylib::DrawCylinderEx(rays[i].position, end, 0.035f, 0.035f, 8,
                               colors[i]);
        if (hits[i].hit())
          raylib::DrawSphere(end, 0.15f, colors[i]);
      }
      raylib::EndMode3D();
      raylib::EndTextureMode();

      // The low levels share the source's textures, and the lab keeps the
      // panels rather than the models, so everything goes back here.
      afterhours::mesh_decimate::unload_decimated_model(middle);
      afterhours::mesh_decimate::unload_decimated_model(heavy);
      afterhours::mesh_decimate::unload_decimated_model(arch_low);
      raylib::UnloadModel(tree);
      raylib::UnloadModel(arch);
      hud_one = camera_panel::render(camera_one, 1.f, {0.f, 0.f}, theme);
      ready = true;
    }
    if (ready && camera_dirty) {
      camera_dirty = false;
      const struct {
        float zoom;
        Vector2Type target;
      } states[] = {{2.f, {0.f, 0.f}}, {2.f, {120.f, 70.f}}, {0.6f, {0.f, 0.f}}};
      hud_live = camera_panel::render(camera_live, states[camera_state].zoom,
                                      states[camera_state].target, theme);
    }
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto theme = Theme{};
    apply_wm_defaults(theme);
    const auto sky = afterhours::colors::mix(theme.accent, theme.font, 0.35f);
    ensure_loaded(sky, theme);
    auto frame = begin_screen(
        context, entity, theme,
        ScreenOptions{.bg_name = "mesh_camera_bg", .lab_defaults = true});

    frame.text("Low levels, rays, and a camera", 40, 16, 800, 38, 30,
               {.name = "mc_title", .bold = true});
    frame.text("Vertex clustering is honest about what it spends. The far "
               "level looks like one.",
               40, 56, 820, 26, 17, {.muted = true});
    if (frame.button("Next camera state", 1000, 20, 240,
                     {.name = "mc_camera_button"})) {
      camera_state = (camera_state + 1) % 3;
      camera_dirty = true;
    }
    if (!ready) {
      frame.text("The vendored example models aren't in this bundle, so "
                 "there's nothing honest to draw.",
                 40, 140, 1000, 30, 18, {.name = "mc_missing"});
      return;
    }

    auto panel = [&](float x, float y, float w, float h,
                     const model_panel::Panel &value, const std::string &name) {
      const auto copy = value;
      return div(context, mk(frame.root.ent(), ScreenFrame::identity(name, {})),
                 frame.layout(x, y, w, h)
                     .with_custom_background(theme.background)
                     .with_ignore_pointer_events()
                     .with_debug_name(name)
                     .with_on_draw_fg(
                         [copy](RectangleType r) { copy.blit(r); }));
    };

    const char *level_labels[] = {"the KayKit tree as shipped",
                                  "cell 0.12", "cell 0.35"};
    for (int i = 0; i < 3; ++i) {
      const float x = 40.f + static_cast<float>(i) * 408.f;
      panel(x, 96, 392, 236, levels[i], std::format("mc_level_{}", i));
      frame.text(std::format("{}  |  {} triangles", level_labels[i],
                             triangles[i]),
                 x, 338, 392, 22, 15,
                 {.name = std::format("mc_level_label_{}", i),
                  .muted = true,
                  .key = 10 + i});
    }

    frame.text("raycast_model against the arch", 40, 376, 600, 24, 17,
               {.bold = true});
    panel(40, 406, 640, 240, arch_panel, "mc_arch");
    frame.text(
        std::format("Pillars stop at {:.2f}m (mesh {}) and {:.2f}m. The "
                    "gate ray {}.  The low arch {} the first ray too.",
                    pillar.collision.distance, pillar.mesh,
                    other_pillar.collision.distance,
                    opening.hit() ? "hit something" : "passes through",
                    low_pillar.hit() ? "stops" : "misses"),
        40, 652, 640, 52, 16, {.name = "mc_ray_readout", .muted = true});

    const char *states[] = {"zoom 2 about the marker", "zoom 2, panned",
                            "zoom 0.6"};
    frame.text("Camera plugin (raylib here, not sokol)", 696, 376, 544, 24, 17,
               {.bold = true});
    panel(696, 406, 264, 240, camera_one, "mc_camera_one");
    panel(976, 406, 264, 240, camera_live, "mc_camera_live");
    frame.text("zoom 1", 696, 652, 264, 22, 15,
               {.muted = true, .key = 20});
    frame.text(states[camera_state], 976, 652, 264, 22, 15,
               {.name = "mc_camera_readout", .muted = true, .key = 21});
    frame.text(
        hud_one > 0 && hud_one == hud_live
            ? std::format("The world moved. The overlay bar is {} pixels in "
                          "both panels.",
                          hud_one)
            : std::format("Overlay pixels differ: {} against {}.", hud_one,
                          hud_live),
        696, 678, 544, 24, 15, {.name = "mc_hud_readout", .muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(mesh_camera_lab, "System Demos",
                        "mesh decimation, rays against a model, and the "
                        "camera plugin",
                        MeshCameraLab)
