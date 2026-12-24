#pragma once

#include "../../plugins/screen_kit/toss_rock_lab.h"
#include <afterhours/src/drawing_helpers_3d.h>
#include <afterhours/src/plugins/camera3d.h>
#include <fmt/format.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <string>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

struct Camera3DLab : ScreenSystem<UIContext<InputAction>> {
  static constexpr afterhours::Color SKY = {152, 192, 222, 255};
  static constexpr afterhours::Color GROUND = {66, 124, 84, 255};
  static constexpr afterhours::Color BALL = {220, 62, 54, 255};
  static constexpr afterhours::Color EDGE = {26, 34, 46, 255};
  static constexpr afterhours::Color FENCE = {232, 226, 210, 255};
  static constexpr afterhours::Color TRUNK = {112, 80, 56, 255};
  static constexpr afterhours::Color LEAVES = {46, 102, 68, 255};
  static constexpr afterhours::Color RING = {245, 248, 250, 255};
  static constexpr std::array<afterhours::Color, 4> CRATES{{
      {58, 104, 190, 255},
      {232, 184, 74, 255},
      {128, 90, 196, 255},
      {70, 150, 150, 255},
  }};
  static constexpr Vector3Type BALL_AT = {3.4f, 0.85f, 0.f};
  static constexpr float STEP = 1.f / 60.f;

  struct Stop {
    const char *name;
    int follow_frames;
    int thud_frames; // frames after the thud, still following
  };
  static constexpr std::array<Stop, 8> STOPS{{
      {"Rest", 0, 0},
      {"Following the ball · 0.20s", 12, 0},
      {"Following the ball · 0.50s", 30, 0},
      {"Following the ball · 1.00s", 60, 0},
      {"Boot roll", 60, 0},
      {"Thud · the hit", 60, 0},
      {"Thud · 0.15s later", 60, 9},
      {"Thud · rung out", 60, 90},
  }};

  float stop_t = 4.f / 7.f;

  static afterhours::Camera3D fixed_camera() {
    return toss_rock_lab::camera({0.f, 3.2f, 13.f}, {0.f, 0.8f, 0.f}, 45.f);
  }

  static afterhours::Camera3DRig rig_at(size_t stop) {
    afterhours::Camera3DRig rig(fixed_camera());
    rig.on_frame([](afterhours::Camera3D &c,
                    const afterhours::Camera3DFrame &f) {
      c.fovy += std::max(0.f, 5.f - f.elapsed * 5.f);
    });
    if (stop == 0) {
      rig.update(0.f);
      return rig;
    }
    const auto follow = [&rig](int frames) {
      for (int i = 0; i < frames; ++i) {
        rig.follow(BALL_AT, {-1.f, 1.8f, 6.5f}, 3.f);
        rig.update(STEP);
      }
    };
    follow(STOPS[stop].follow_frames);
    if (stop >= 4) {
      rig.roll_degrees = 6.f;
      rig.update(0.f);
    }
    if (stop >= 5) {
      rig.thud(0.5f);
      if (STOPS[stop].thud_frames == 0)
        rig.update(0.f); // the first frame is the whole dip
      else
        follow(STOPS[stop].thud_frames);
    }
    return rig;
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{.bg_name = "camera_3d_bg",
                      .root_name = "camera_3d_root",
                      .centered_stage = true,
                      .stage_width = 1144,
                      .lab_defaults = true});
    const float s = frame.s;
    const size_t stop = toss_rock_lab::snap(stop_t, 8);

    const afterhours::Camera3DRig rig = rig_at(stop);
    // A copy: begin_3d takes a reference, the closure outlives update.
    afterhours::Camera3D drawn = rig.camera();

    lab::header(frame, "Camera 3D",
                "A rig the game keeps: it trails the ball, carries a boot "
                "roll, and takes the thud when the ball lands.",
                {.title_name = "camera_3d_title"});

    toss_rock_lab::viewport(frame, SKY, "camera_3d_viewport",
        [drawn]() mutable {
              afterhours::ScopedMode3D scope(drawn);
              afterhours::draw_plane({0.f, -0.01f, 0.f}, {26.f, 15.f},
                                     GROUND);
              afterhours::draw_circle_3d({BALL_AT.x, 0.02f, BALL_AT.z}, 1.35f,
                                         {0.f, 1.f, 0.f}, 0.f, RING);
              for (int i = -6; i <= 6; ++i)
                afterhours::draw_cube({i * 1.6f, 0.75f, -4.6f}, 0.18f, 1.5f,
                                      0.12f, FENCE);
              afterhours::draw_cube({0.f, 1.15f, -4.6f}, 19.5f, 0.14f, 0.08f,
                                    FENCE);
              afterhours::draw_cube({0.f, 0.45f, -4.6f}, 19.5f, 0.14f, 0.08f,
                                    FENCE);
              const std::array<Vector3Type, 3> trees{{
                  {-7.f, 0.f, -6.f},
                  {0.5f, 0.f, -7.f},
                  {8.f, 0.f, -6.4f},
              }};
              for (const Vector3Type tree : trees) {
                afterhours::draw_cylinder_ex(
                    tree, {tree.x, 1.6f, tree.z}, 0.14f, 0.1f, 10, TRUNK);
                afterhours::draw_sphere({tree.x, 2.3f, tree.z}, 1.f,
                                        LEAVES);
                afterhours::draw_sphere({tree.x + 0.7f, 1.85f, tree.z}, 0.7f,
                                        LEAVES);
              }
              const auto crate = [](Vector3Type at, float w, float h,
                                    float d, afterhours::Color c) {
                afterhours::draw_cube(at, w, h, d, c);
                afterhours::draw_cube_wires(at, w + 0.02f, h + 0.02f,
                                            d + 0.02f, EDGE);
              };
              crate({-3.6f, 1.2f, -1.f}, 2.f, 2.4f, 2.f, CRATES[0]);
              crate({0.1f, 0.9f, -2.5f}, 1.6f, 1.8f, 1.6f,
                    CRATES[1]);
              crate({-1.1f, 0.6f, 1.5f}, 1.2f, 1.2f, 1.2f,
                    CRATES[2]);
              crate({6.4f, 0.7f, -1.4f}, 1.5f, 1.4f, 1.5f,
                    CRATES[3]);
              afterhours::draw_sphere(BALL_AT, 0.85f, BALL);
        });

    frame.text(fmt::format("Camera stop · {}", STOPS[stop].name), 0, 574, 380,
               26, 18,
               {.name = "camera_3d_stop_value", .bold = true});
    slider(context, mk(frame.root.ent(), 21), stop_t,
           frame.layout(0, 606, 340, 28)
               .with_corner_radius(8 * s)
               .with_debug_name("camera_3d_stop"));
    frame.text(rig.tracking() ? "tracking the ball at rate 3/s"
                              : "not tracking anything yet",
               0, 644, 340, 24, 16,
               {.name = "camera_3d_tracking", .muted = true});
    frame.text("fixed 1/60 steps, rebuilt for each stop", 0, 670, 340, 24,
               16, {.muted = true, .key = 31});

    const afterhours::Camera3D &cam = rig.camera();
    const afterhours::Camera3D &rest = rig.rest();
    toss_rock_lab::readout_column(frame, "The rig", 380, 380, 390,
        "camera_3d_rig", {
        {"", fmt::format("elapsed {:.2f}s · lag {:.3f} m", rig.elapsed(),
                         rig.lag())},
        {"", fmt::format("camera {:.2f}, {:.2f}, {:.2f}", cam.position.x,
                         cam.position.y, cam.position.z)},
        {"", fmt::format("target {:.2f}, {:.2f}, {:.2f}", cam.target.x,
                         cam.target.y, cam.target.z)},
        });

    toss_rock_lab::readout_column(frame, "This frame", 800, 344, 344,
        "camera_3d_frame", {
        {"", fmt::format("roll {:.0f} degrees · up {:.2f}, {:.2f}, {:.2f}",
                         rig.roll_degrees, cam.up.x, cam.up.y, cam.up.z)},
        {"", fmt::format("fovy {:.1f} · rest {:.0f} · hook {:+.1f}", cam.fovy,
                         rest.fovy, cam.fovy - rest.fovy)},
        {"", fmt::format("thud {:.3f} · offset y {:+.3f} m", rig.thud_amount(),
                         cam.position.y - rest.position.y)},
        });
  }
};

REGISTER_EXAMPLE_SCREEN(camera_3d_lab, "System Demos",
                        "a 3D camera rig following a ball, with roll, a "
                        "thud and a fovy hook",
                        Camera3DLab)
