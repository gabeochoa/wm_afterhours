#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/drawing_helpers_3d.h>
#include <fmt/format.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <string>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// The same water and the same stone twice. On the left,
// draw_ellipse_outline_3d spreads hollow rings and the water shows
// through between them; on the right the filled draw_ellipse_3d covers
// the whole splash, which was the only thing the library offered. Both
// stones sit at the same radii, so the comparison is the shape rather
// than the staging.
struct EllipseRingsLab : ScreenSystem<UIContext<InputAction>> {
  static constexpr afterhours::Color SKY = {170, 202, 226, 255};
  static constexpr afterhours::Color WATER = {28, 98, 150, 255};
  static constexpr afterhours::Color FOAM = {240, 250, 255, 255};
  static constexpr afterhours::Color STONE = {96, 92, 86, 255};
  static constexpr afterhours::Color SHORE = {74, 124, 82, 255};
  static constexpr afterhours::Color TRUNK = {112, 80, 56, 255};
  static constexpr afterhours::Color LEAVES = {48, 106, 70, 255};
  static constexpr afterhours::Color REED = {62, 132, 92, 255};

  struct Ring {
    float radius_x;
    float radius_z;
    float thickness_share; // inner rings stay finer than the outer one
  };
  // This list is the draw calls: the closure draws one outline per entry
  // and the readout counts the same list, so they can't drift apart.
  static constexpr std::array<Ring, 4> RINGS{{
      {0.70f, 0.50f, 0.55f},
      {1.30f, 0.92f, 0.72f},
      {1.95f, 1.37f, 0.86f},
      {2.60f, 1.83f, 1.f},
  }};
  static constexpr std::array<float, 4> THICKNESSES{{0.12f, 0.22f, 0.34f, 0.55f}};
  static constexpr std::array<int, 4> SEGMENTS{{8, 16, 24, 48}};

  float thickness_t = 2.f / 3.f;
  float segments_t = 2.f / 3.f;

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{.bg_name = "ellipse_rings_bg",
                      .root_name = "ellipse_rings_root",
                      .centered_stage = true,
                      .stage_width = 1144,
                      .lab_defaults = true});
    const float s = frame.s;
    const auto snap = [](float &t) {
      const int i =
          std::clamp(static_cast<int>(std::lround(t * 3.f)), 0, 3);
      t = static_cast<float>(i) / 3.f;
      return static_cast<size_t>(i);
    };
    const float thickness = THICKNESSES[snap(thickness_t)];
    const int segments = SEGMENTS[snap(segments_t)];

    lab::header(frame, "Ellipse rings",
                "A splash needs hollow rings on the water. The filled "
                "ellipse next to it is what the library had before.",
                {.title_name = "ellipse_rings_title"});

    div(context, mk(frame.root.ent(), 10),
        frame.layout(0, 138, 1144, 420)
            .with_custom_background(SKY)
            .with_ignore_pointer_events()
            .with_debug_name("ellipse_rings_viewport")
            .with_on_draw_fg([thickness, segments](RectangleType r) {
              afterhours::Camera3D cam{};
              cam.position = {0.f, 6.f, 11.5f};
              cam.target = {0.f, 0.3f, -0.5f};
              cam.up = {0.f, 1.f, 0.f};
              cam.fovy = 47.f;
              cam.projection = afterhours::camera::PERSPECTIVE;
              afterhours::ScopedScissor clip(
                  static_cast<int>(r.x), static_cast<int>(r.y),
                  static_cast<int>(r.width), static_cast<int>(r.height));
              afterhours::ScopedMode3D scope(cam);
              afterhours::draw_plane({0.f, 0.f, 0.f}, {24.f, 14.f}, WATER);
              // A far shore, so the water reads as water at a distance
              // instead of a blue rectangle.
              afterhours::draw_cube({0.f, 0.35f, -6.4f}, 24.f, 0.7f, 2.2f,
                                    SHORE);
              const std::array<Vector3Type, 5> trees{{
                  {-8.5f, 0.7f, -6.6f},
                  {-4.5f, 0.7f, -6.9f},
                  {0.5f, 0.7f, -6.6f},
                  {5.f, 0.7f, -6.9f},
                  {9.f, 0.7f, -6.6f},
              }};
              for (const Vector3Type tree : trees) {
                afterhours::draw_cylinder_ex(
                    tree, {tree.x, 1.45f, tree.z}, 0.12f, 0.09f, 8, TRUNK);
                afterhours::draw_sphere({tree.x, 1.9f, tree.z}, 0.66f,
                                        LEAVES);
              }
              const std::array<Vector3Type, 6> reeds{{
                  {-6.8f, 0.f, -3.4f},
                  {-6.3f, 0.f, -3.1f},
                  {-0.4f, 0.f, -4.2f},
                  {0.2f, 0.f, -4.f},
                  {6.6f, 0.f, -3.3f},
                  {7.1f, 0.f, -3.f},
              }};
              for (const Vector3Type reed : reeds)
                afterhours::draw_cylinder_ex(
                    reed, {reed.x + 0.08f, 1.1f, reed.z}, 0.035f, 0.02f, 6,
                    REED);

              // Rings first, stone over them, and the filled patch at
              // the outer ring's own radii.
              for (const Ring ring : RINGS)
                afterhours::draw_ellipse_outline_3d(
                    {-3.f, 0.02f, 0.f}, ring.radius_x, ring.radius_z,
                    thickness * ring.thickness_share, FOAM, segments);
              afterhours::draw_ellipse_3d({3.f, 0.02f, 0.f},
                                          RINGS.back().radius_x,
                                          RINGS.back().radius_z, FOAM);
              afterhours::draw_sphere({-3.f, 0.22f, 0.f}, 0.32f, STONE);
              afterhours::draw_sphere({3.f, 0.22f, 0.f}, 0.32f, STONE);
            }));
    frame.text("draw_ellipse_outline_3d", 250, 500, 300, 24, 17,
               {.name = "ellipse_rings_label_outline",
                .bold = true,
                .color = FOAM});
    frame.text("draw_ellipse_3d", 790, 500, 260, 24, 17,
               {.name = "ellipse_rings_label_filled",
                .bold = true,
                .color = FOAM});

    frame.text(fmt::format("Band thickness · {:.2f} m", thickness), 0, 574,
               320, 24, 17,
               {.name = "ellipse_rings_thickness_value", .muted = true});
    slider(context, mk(frame.root.ent(), 21), thickness_t,
           frame.layout(0, 598, 320, 28)
               .with_corner_radius(8 * s)
               .with_debug_name("ellipse_rings_thickness"));
    frame.text(fmt::format("Segments · {}", segments), 0, 634, 320, 24, 17,
               {.name = "ellipse_rings_segments_value", .muted = true});
    slider(context, mk(frame.root.ent(), 23), segments_t,
           frame.layout(0, 658, 320, 28)
               .with_corner_radius(8 * s)
               .with_debug_name("ellipse_rings_segments"));

    const Ring outer = RINGS.back();
    frame.text("The rings", 360, 574, 390, 26, 20, {.bold = true});
    const std::array<std::pair<std::string, std::string>, 3> ring_rows{{
        {"", fmt::format("{} outline calls · {} segments each", RINGS.size(),
                         segments)},
        {"", fmt::format("outer band {:.2f} to {:.2f} m on x",
                         outer.radius_x - thickness / 2,
                         outer.radius_x + thickness / 2)},
        {"", "radii name the middle of the band"},
    }};
    lab::readouts(frame, 360, 608, 400, ring_rows,
                  {.row_h = 26, .name_prefix = "ellipse_rings_calls"});

    frame.text("The comparison", 800, 574, 344, 26, 20, {.bold = true});
    const std::array<std::pair<std::string, std::string>, 3> compare_rows{{
        {"", fmt::format("filled patch at {:.2f} by {:.2f} m", outer.radius_x,
                         outer.radius_z)},
        {"", "same stone, same outer radii"},
        {"", "quads, not lines, so rings hold up far away"},
    }};
    lab::readouts(frame, 800, 608, 344, compare_rows,
                  {.row_h = 26, .name_prefix = "ellipse_rings_compare"});
  }
};

REGISTER_EXAMPLE_SCREEN(ellipse_rings_lab, "System Demos",
                        "hollow 3D ellipse rings on water, beside the "
                        "filled ellipse",
                        EllipseRingsLab)
