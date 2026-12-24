#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/drawing_helpers_3d.h>
#include <afterhours/src/plugins/collision_shapes.h>
#include <fmt/format.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// Four spheres over two crates and a floor, stepped by the real solver.
// The slider is time, and each stop starts again from the same bodies
// and runs step() at a fixed 1/60, so scrubbing backwards gives the
// bodies back rather than an undo. The white ring is a catcher's reach,
// and the balls it highlights are the ones closest_within_radius
// returns, nearest first.
struct CollisionShapesLab : ScreenSystem<UIContext<InputAction>> {
  static constexpr afterhours::Color SKY = {164, 198, 224, 255};
  static constexpr afterhours::Color FLOOR = {54, 108, 92, 255};
  static constexpr afterhours::Color EDGE = {28, 38, 50, 255};
  static constexpr afterhours::Color HIGHLIGHT = {255, 250, 235, 255};
  static constexpr afterhours::Color MARKER = {38, 48, 66, 255};
  static constexpr afterhours::Color GRASS = {86, 138, 94, 255};
  static constexpr afterhours::Color FENCE = {232, 226, 210, 255};
  static constexpr afterhours::Color TRUNK = {112, 80, 56, 255};
  static constexpr afterhours::Color LEAVES = {52, 110, 72, 255};
  static constexpr std::array<afterhours::Color, 7> COLORS{{
      {54, 108, 92, 255},   // floor
      {190, 132, 72, 255},  // tall crate
      {162, 106, 60, 255},  // low crate
      {220, 62, 54, 255},   // red
      {52, 110, 216, 255},  // blue
      {238, 192, 62, 255},  // yellow
      {64, 178, 104, 255},  // green
  }};
  static constexpr std::array<const char *, 4> BALL_NAMES{{
      "red",
      "blue",
      "yellow",
      "green",
  }};
  static constexpr Vector3Type CATCHER = {0.f, 0.6f, 1.6f};
  static constexpr float REACH = 2.f;
  static constexpr std::array<float, 7> TIMES{{
      0.f, 0.30f, 0.55f, 0.80f, 1.10f, 1.50f, 2.20f,
  }};

  float time_t = 1.f;

  static std::vector<afterhours::collision_shapes::Body3D>
  bodies_at(float seconds) {
    namespace cs = afterhours::collision_shapes;
    std::vector<cs::Body3D> bodies;
    bodies.push_back(cs::static_body(cs::Box3D{{0, -0.5f, 0}, {6, 0.5f, 3}}));
    bodies.push_back(
        cs::static_body(cs::Box3D{{-2.4f, 0.8f, 0}, {0.8f, 0.8f, 0.8f}}));
    bodies.push_back(
        cs::static_body(cs::Box3D{{2.6f, 0.5f, -0.4f}, {0.7f, 0.5f, 0.7f}}));
    const std::array<Vector3Type, 4> starts{{
        {-2.2f, 3.4f, 0.f},
        {-0.4f, 4.2f, 0.4f},
        {0.7f, 3.2f, -0.2f},
        {2.5f, 3.8f, -0.4f},
    }};
    const std::array<float, 4> radii{{0.55f, 0.65f, 0.5f, 0.6f}};
    for (size_t i = 0; i < starts.size(); ++i) {
      cs::Body3D ball;
      ball.shape = cs::Sphere{starts[i], radii[i]};
      ball.restitution = 0.35f;
      ball.friction = 0.4f;
      bodies.push_back(ball);
    }
    // Slow impacts don't bounce here, and that's said out loud in the
    // options rather than hidden in the solver, which is the point.
    const cs::SolveOptions options{.resting_speed = 0.7f};
    const int frames = static_cast<int>(std::lround(seconds * 60.f));
    for (int i = 0; i < frames; ++i)
      cs::step(bodies, 1.f / 60.f, {0.f, -9.8f, 0.f}, options);
    return bodies;
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    namespace cs = afterhours::collision_shapes;
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{.bg_name = "collision_shapes_bg",
                      .root_name = "collision_shapes_root",
                      .centered_stage = true,
                      .stage_width = 1144,
                      .lab_defaults = true});
    const float s = frame.s;
    const int time_index = std::clamp(
        static_cast<int>(std::lround(time_t * 6.f)), 0, 6);
    time_t = static_cast<float>(time_index) / 6.f;
    const float seconds = TIMES[static_cast<size_t>(time_index)];
    const std::vector<cs::Body3D> bodies = bodies_at(seconds);

    // contact() reports penetration, so bodies the solver left exactly
    // touching have no contact to report. Support therefore asks the
    // same question of each sphere grown by a millimetre, and the worst
    // penetration beside it is the unexpanded answer.
    float worst = 0.f;
    int touching_pairs = 0;
    for (size_t i = 0; i < bodies.size(); ++i)
      for (size_t j = i + 1; j < bodies.size(); ++j) {
        if (const auto hit = cs::contact(bodies[i].shape, bodies[j].shape))
          worst = std::max(worst, hit->penetration);
        cs::Shape3D first = bodies[i].shape;
        cs::Shape3D second = bodies[j].shape;
        if (auto *sphere = std::get_if<cs::Sphere>(&first))
          sphere->radius += 0.001f;
        else if (auto *sphere = std::get_if<cs::Sphere>(&second))
          sphere->radius += 0.001f;
        else
          continue; // two static boxes aren't a ball's business
        if (cs::contact(first, second))
          ++touching_pairs;
      }
    std::array<int, 4> touching{};
    int resting = 0;
    for (size_t ball = 0; ball < 4; ++ball) {
      cs::Sphere grown = std::get<cs::Sphere>(bodies[ball + 3].shape);
      grown.radius += 0.001f;
      for (size_t other = 0; other < bodies.size(); ++other)
        if (other != ball + 3 &&
            cs::contact(cs::Shape3D{grown}, bodies[other].shape))
          ++touching[ball];
      const Vector3Type v = bodies[ball + 3].velocity;
      if (touching[ball] > 0 && std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z) <
                                    0.01f)
        ++resting;
    }

    // The catching query, over the balls rather than the whole scene,
    // because a hand doesn't want to catch the floor.
    std::vector<Vector3Type> centres;
    for (size_t i = 3; i < bodies.size(); ++i)
      centres.push_back(bodies[i].center());
    const std::vector<size_t> caught = cs::closest_within_radius(
        std::span<const Vector3Type>(centres), CATCHER, REACH, 2);
    std::string caught_names = "nothing in reach";
    if (!caught.empty()) {
      caught_names = "";
      for (size_t i = 0; i < caught.size(); ++i) {
        const Vector3Type c = centres[caught[i]];
        const float distance =
            std::sqrt((c.x - CATCHER.x) * (c.x - CATCHER.x) +
                      (c.y - CATCHER.y) * (c.y - CATCHER.y) +
                      (c.z - CATCHER.z) * (c.z - CATCHER.z));
        caught_names += fmt::format("{}{} {:.2f} m", i ? " · " : "",
                                    BALL_NAMES[caught[i]], distance);
      }
    }

    lab::header(frame, "Collision shapes",
                "Spheres beside boxes, with an impulse that doesn't know "
                "what a frame is. Scrub time and the solver runs again.",
                {.title_name = "collision_shapes_title"});

    div(context, mk(frame.root.ent(), 10),
        frame.layout(0, 138, 1144, 420)
            .with_custom_background(SKY)
            .with_ignore_pointer_events()
            .with_debug_name("collision_shapes_viewport")
            .with_on_draw_fg([bodies, caught](RectangleType r) {
              afterhours::Camera3D cam{};
              cam.position = {6.5f, 5.8f, 11.f};
              cam.target = {0.f, 1.7f, 0.f};
              cam.up = {0.f, 1.f, 0.f};
              cam.fovy = 46.f;
              cam.projection = afterhours::camera::PERSPECTIVE;
              afterhours::ScopedScissor clip(
                  static_cast<int>(r.x), static_cast<int>(r.y),
                  static_cast<int>(r.width), static_cast<int>(r.height));
              afterhours::ScopedMode3D scope(cam);
              // A yard behind the slab. None of it is a body, and the
              // balls would fall straight through it.
              afterhours::draw_plane({0.f, -1.01f, 0.f}, {34.f, 20.f},
                                     GRASS);
              for (int i = -7; i <= 7; ++i)
                afterhours::draw_cube({i * 1.7f, -0.25f, -5.6f}, 0.16f, 1.5f,
                                      0.1f, FENCE);
              afterhours::draw_cube({0.f, 0.15f, -5.6f}, 24.f, 0.12f, 0.07f,
                                    FENCE);
              afterhours::draw_cube({0.f, -0.55f, -5.6f}, 24.f, 0.12f, 0.07f,
                                    FENCE);
              const std::array<Vector3Type, 4> trees{{
                  {-9.f, -1.f, -7.f},
                  {-3.5f, -1.f, -8.f},
                  {3.f, -1.f, -7.5f},
                  {9.5f, -1.f, -8.f},
              }};
              for (const Vector3Type tree : trees) {
                afterhours::draw_cylinder_ex(
                    tree, {tree.x, 0.9f, tree.z}, 0.15f, 0.11f, 8, TRUNK);
                afterhours::draw_sphere({tree.x, 1.8f, tree.z}, 1.05f,
                                        LEAVES);
              }
              for (size_t i = 0; i < bodies.size(); ++i) {
                if (const auto *sphere =
                        std::get_if<cs::Sphere>(&bodies[i].shape)) {
                  afterhours::draw_sphere(sphere->center, sphere->radius,
                                          COLORS[i]);
                  const bool highlighted =
                      std::find(caught.begin(), caught.end(), i - 3) !=
                      caught.end();
                  if (highlighted) {
                    afterhours::draw_sphere_wires(
                        sphere->center, sphere->radius + 0.09f, 5, 10,
                        HIGHLIGHT);
                    afterhours::draw_line_3d(CATCHER, sphere->center,
                                             HIGHLIGHT);
                  }
                } else {
                  const auto &box = std::get<cs::Box3D>(bodies[i].shape);
                  const Vector3Type size{box.half_extents.x * 2,
                                         box.half_extents.y * 2,
                                         box.half_extents.z * 2};
                  afterhours::draw_cube(box.center, size.x, size.y, size.z,
                                        COLORS[i]);
                  afterhours::draw_cube_wires(box.center, size.x + 0.02f,
                                              size.y + 0.02f, size.z + 0.02f,
                                              EDGE);
                }
              }
              // The catcher's reach in the plane it sits in, plus the
              // catcher itself.
              afterhours::draw_circle_3d(CATCHER, REACH, {0.f, 1.f, 0.f}, 0.f,
                                         HIGHLIGHT);
              afterhours::draw_sphere(CATCHER, 0.11f, MARKER);
              afterhours::draw_sphere_wires(CATCHER, 0.18f, 6, 10,
                                            HIGHLIGHT);
            }));

    frame.text(fmt::format("Time · {:.2f}s", seconds), 0, 574, 340, 26, 18,
               {.name = "collision_shapes_time_value", .bold = true});
    slider(context, mk(frame.root.ent(), 21), time_t,
           frame.layout(0, 606, 340, 28)
               .with_corner_radius(8 * s)
               .with_debug_name("collision_shapes_time"));
    frame.text("step() at 1/60 · gravity -9.8", 0, 644, 340, 24, 16,
               {.muted = true, .key = 31});
    frame.text("resting_speed 0.7 · restitution 0.35", 0, 670, 340, 24, 16,
               {.muted = true, .key = 32});

    frame.text("The bodies", 380, 574, 390, 26, 20, {.bold = true});
    const std::array<std::pair<std::string, std::string>, 3> body_rows{{
        {"", fmt::format("ball heights {:.2f} · {:.2f} · {:.2f} · {:.2f} m",
                         bodies[3].center().y, bodies[4].center().y,
                         bodies[5].center().y, bodies[6].center().y)},
        {"", fmt::format("resting {} of 4 · {} touching pairs", resting,
                         touching_pairs)},
        {"", fmt::format("worst penetration {:.5f} m", worst)},
    }};
    lab::readouts(frame, 380, 608, 400, body_rows,
                  {.row_h = 26, .name_prefix = "collision_shapes_bodies"});

    frame.text("Closest in reach", 800, 574, 344, 26, 20, {.bold = true});
    const std::array<std::pair<std::string, std::string>, 3> catch_rows{{
        {"", caught_names},
        {"", fmt::format("closest_within_radius · {:.0f} m, cap 2", REACH)},
        {"", "nearest first, and the floor can't win"},
    }};
    lab::readouts(frame, 800, 608, 344, catch_rows,
                  {.row_h = 26, .name_prefix = "collision_shapes_catch"});
  }
};

REGISTER_EXAMPLE_SCREEN(collision_shapes_lab, "System Demos",
                        "spheres falling on crates through the real solver, "
                        "scrubbed by time",
                        CollisionShapesLab)
