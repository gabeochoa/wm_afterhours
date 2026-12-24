#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/drawing_helpers_3d.h>
#include <fmt/format.h>
#include <array>
#include <cmath>
#include <string>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// A brick wall stands closer than the hand's whole depth, and the hand
// stays whole anyway. ScopedViewModel flushes the world's pending
// vertices, clears depth while keeping the colour, then begins the
// hand's own narrower camera, so fingers still cover the stone where
// they should and nothing in the world can take a pixel of either.
// Turn the pass off and the same draws share the world's depth, which
// is the wall taking the glove completely.
struct ViewModelLab : ScreenSystem<UIContext<InputAction>> {
  static constexpr afterhours::Color SKY = {152, 192, 222, 255};
  static constexpr afterhours::Color GROUND = {96, 122, 88, 255};
  static constexpr afterhours::Color MORTAR = {96, 86, 80, 255};
  static constexpr afterhours::Color LEATHER = {178, 104, 62, 255};
  static constexpr afterhours::Color LEATHER_EDGE = {104, 62, 38, 255};
  static constexpr afterhours::Color CLOTH = {52, 92, 150, 255};
  static constexpr afterhours::Color STONE = {152, 157, 162, 255};
  static constexpr afterhours::Color STONE_EDGE = {104, 110, 116, 255};
  static constexpr afterhours::Color TRUNK = {112, 80, 56, 255};
  static constexpr afterhours::Color LEAVES = {50, 108, 72, 255};
  static constexpr afterhours::Color CLOUD = {244, 248, 250, 255};

  // Where things stand, in metres from their own camera. The readouts
  // use these because the draw does.
  static constexpr float WALL_FRONT = 2.48f;
  static constexpr float HAND_NEAR = 4.5f;
  static constexpr float HAND_FAR = 5.4f;

  bool view_model = true;
  // What the last draw actually got back from the pass. This is the one
  // readout the update can't know on its own, so the closure leaves it
  // here and the next frame shows it.
  bool drew_pass = false;
  bool drew_independent_depth = false;

  static afterhours::Camera3D world_camera() {
    afterhours::Camera3D cam{};
    cam.position = {0.f, 0.35f, 0.f};
    cam.target = {0.f, 0.25f, -1.f};
    cam.up = {0.f, 1.f, 0.f};
    cam.fovy = 56.f;
    cam.projection = afterhours::camera::PERSPECTIVE;
    return cam;
  }
  static afterhours::Camera3D hand_camera() {
    // Narrower than the world's, so the hand doesn't stretch at the
    // edges of the frame.
    afterhours::Camera3D cam{};
    cam.position = {0.f, 0.f, 0.f};
    cam.target = {0.f, 0.f, -1.f};
    cam.up = {0.f, 1.f, 0.f};
    cam.fovy = 36.f;
    cam.projection = afterhours::camera::PERSPECTIVE;
    return cam;
  }

  static void draw_world() {
    afterhours::draw_plane({0.f, -0.8f, -4.f}, {30.f, 16.f}, GROUND);
    const std::array<Vector3Type, 2> clouds{{
        {-4.5f, 3.2f, -13.f},
        {4.f, 3.7f, -14.f},
    }};
    for (const Vector3Type cloud : clouds) {
      afterhours::draw_sphere(cloud, 0.9f, CLOUD);
      afterhours::draw_sphere({cloud.x + 0.9f, cloud.y - 0.15f, cloud.z},
                              0.65f, CLOUD);
      afterhours::draw_sphere({cloud.x - 0.9f, cloud.y - 0.2f, cloud.z},
                              0.6f, CLOUD);
    }
    const std::array<Vector3Type, 3> trees{{
        {-3.6f, -0.8f, -7.f},
        {0.8f, -0.8f, -8.5f},
        {4.2f, -0.8f, -7.2f},
    }};
    for (const Vector3Type tree : trees) {
      afterhours::draw_cylinder_ex(tree, {tree.x, 0.8f, tree.z}, 0.14f,
                                   0.1f, 8, TRUNK);
      afterhours::draw_sphere({tree.x, 1.5f, tree.z}, 0.95f, LEAVES);
    }
    // Mortar behind the courses, then the wall in immediate cubes on
    // purpose: those vertices sit in the render batch until something
    // flushes them, which is exactly the boundary the pass has to get
    // right.
    afterhours::draw_cube({0.f, -0.025f, -2.72f}, 9.f, 1.55f, 0.18f, MORTAR);
    for (int row = 0; row < 9; ++row)
      for (int col = -7; col < 7; ++col) {
        const int shade = ((row * 7 + col * 13) & 31) - 16;
        const float x = col * 0.62f + (row % 2 ? 0.31f : 0.f);
        const afterhours::Color brick{
            static_cast<unsigned char>(156 + shade),
            static_cast<unsigned char>(104 + shade / 2),
            static_cast<unsigned char>(82 + shade / 3), 255};
        afterhours::draw_cube({x, -0.71f + row * 0.172f, -2.6f}, 0.57f,
                              0.145f, 0.24f, brick);
      }
  }

  static void draw_hand() {
    // Stone first, then the palm, then fingers closer to the camera and
    // the cuff. Depth inside the pass sorts these out, so the order here
    // isn't doing the work.
    afterhours::draw_sphere({0.88f, 0.36f, -5.f}, 0.40f, STONE);
    afterhours::draw_sphere_wires({0.88f, 0.36f, -5.f}, 0.405f, 5, 10,
                                  STONE_EDGE);
    afterhours::draw_cube({1.f, -0.16f, -4.85f}, 0.75f, 0.55f, 0.28f,
                          LEATHER);
    afterhours::draw_cube_wires({1.f, -0.16f, -4.85f}, 0.76f, 0.56f, 0.29f,
                                LEATHER_EDGE);
    for (int i = 0; i < 4; ++i) {
      const float x = 0.72f + i * 0.185f;
      const float top = 0.54f - std::abs(i - 1.5f) * 0.06f;
      afterhours::draw_cylinder_ex({x, 0.02f, -4.60f}, {x + 0.03f, top, -4.64f},
                                   0.085f, 0.078f, 12, LEATHER);
      afterhours::draw_sphere({x + 0.03f, top, -4.64f}, 0.08f, LEATHER);
    }
    // Thumb, reaching in from the left of the palm.
    afterhours::draw_cylinder_ex({0.66f, -0.28f, -4.72f},
                                 {0.48f, 0.08f, -4.66f}, 0.09f, 0.08f, 12,
                                 LEATHER);
    afterhours::draw_sphere({0.48f, 0.08f, -4.66f}, 0.082f, LEATHER);
    afterhours::draw_cube({1.12f, -0.62f, -4.75f}, 0.82f, 0.36f, 0.34f,
                          CLOTH);
    afterhours::draw_cube_wires({1.12f, -0.62f, -4.75f}, 0.83f, 0.37f, 0.35f,
                                LEATHER_EDGE);
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{.bg_name = "view_model_bg",
                      .root_name = "view_model_root",
                      .centered_stage = true,
                      .stage_width = 1144,
                      .lab_defaults = true});

    lab::header(frame, "View model",
                "The wall is closer than the hand's whole depth. Depth of "
                "its own keeps the hand and stone whole in front of it.",
                {.title_name = "view_model_title"});

    div(context, mk(frame.root.ent(), 10),
        frame.layout(0, 138, 1144, 420)
            .with_custom_background(SKY)
            .with_ignore_pointer_events()
            .with_debug_name("view_model_viewport")
            .with_on_draw_fg([this, pass_on = view_model](RectangleType r) {
              afterhours::ScopedScissor clip(
                  static_cast<int>(r.x), static_cast<int>(r.y),
                  static_cast<int>(r.width), static_cast<int>(r.height));
              afterhours::Camera3D world = world_camera();
              {
                afterhours::ScopedMode3D scope(world);
                draw_world();
              }
              afterhours::Camera3D hand = hand_camera();
              drew_pass = pass_on;
              drew_independent_depth = false;
              if (pass_on) {
                afterhours::ScopedViewModel pass(hand);
                drew_independent_depth = pass.independent_depth;
                draw_hand();
              } else {
                afterhours::ScopedMode3D scope(hand);
                draw_hand();
              }
            }));

    frame.text(view_model ? "ScopedViewModel pass · on"
                          : "ScopedViewModel pass · off",
               0, 574, 300, 26, 18,
               {.name = "view_model_state", .bold = true});
    toggle_switch(context, mk(frame.root.ent(), 21), view_model,
                  frame.layout(0, 608, 72, 36)
                      .with_debug_name("view_model_toggle"));
    frame.text(view_model ? "turn it off and the wall wins"
                          : "shared depth, so the wall wins",
               0, 658, 340, 24, 16, {.muted = true, .key = 31});

    const afterhours::Camera3D world = world_camera();
    const afterhours::Camera3D hand = hand_camera();
    frame.text("Where things stand", 380, 574, 390, 26, 20, {.bold = true});
    const std::array<std::pair<std::string, std::string>, 3> depth_rows{{
        {"", fmt::format("wall front {:.2f} m · hand {:.1f} to {:.1f} m",
                         WALL_FRONT, HAND_NEAR, HAND_FAR)},
        {"", fmt::format("world fovy {:.0f} · hand fovy {:.0f}", world.fovy,
                         hand.fovy)},
        {"", "the wall draws in immediate cubes"},
    }};
    lab::readouts(frame, 380, 608, 400, depth_rows,
                  {.row_h = 26, .name_prefix = "view_model_depth"});

    frame.text("The pass", 800, 574, 344, 26, 20, {.bold = true});
    const std::array<std::pair<std::string, std::string>, 3> pass_rows{{
        {"", fmt::format("independent_depth · {}",
                         drew_pass ? (drew_independent_depth ? "true"
                                                             : "false")
                                   : "no pass")},
        {"", "flush, clear depth, keep the colour"},
        {"", "fingers still cover the stone"},
    }};
    lab::readouts(frame, 800, 608, 344, pass_rows,
                  {.row_h = 26, .name_prefix = "view_model_pass"});
  }
};

REGISTER_EXAMPLE_SCREEN(view_model_lab, "System Demos",
                        "a first-person hand with depth of its own, in front "
                        "of a closer wall",
                        ViewModelLab)
