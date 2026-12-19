#pragma once

#include "../../external.h"
#include "../../input_mapping.h"
#include "../../theme_presets.h"
#include "../ExampleScreenRegistry.h"
#include <afterhours/ah.h>
#include <afterhours/src/plugins/spatial_grid.h>
#include <algorithm>
#include <cmath>
#include <format>
#include <string>
#include <vector>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// SpatialGrid2D over 16 fixed AABBs. The lab runs the real query every
// frame and colours whatever the callback receives, so the highlights and
// the id list can't drift apart. Nothing here is random or time-based,
// which keeps the headless baseline fixed.
struct SpatialGridLab : ScreenSystem<UIContext<InputAction>> {
  struct Box {
    int id;
    float min_x, min_z, max_x, max_z;
  };
  // An 80 by 48 world with cell size 8. Several boxes span multiple
  // cells on purpose: box 13 covers 6 of them and still comes back once,
  // because the grid stamps entries it has already visited.
  static constexpr Box kBoxes[] = {
      {1, 4, 4, 14, 10},   {2, 18, 3, 26, 9},   {3, 34, 5, 46, 11},
      {4, 54, 4, 64, 12},  {5, 70, 6, 78, 14},  {6, 6, 16, 16, 24},
      {7, 22, 14, 32, 22}, {8, 38, 16, 44, 26}, {9, 50, 18, 62, 24},
      {10, 68, 20, 76, 28}, {11, 4, 32, 18, 38}, {12, 24, 30, 34, 38},
      {13, 44, 32, 58, 40}, {14, 66, 36, 78, 44}, {15, 14, 40, 24, 46},
      {16, 36, 42, 48, 47},
  };
  static constexpr float kWorldW = 80.f;
  static constexpr float kWorldH = 48.f;
  static constexpr float kCell = 8.f;
  // Canvas origin and scale in 1280 by 720 layout space, before the root
  // padding the other labs also use. Ten layout pixels per world unit.
  static constexpr float kCanvasX = 24.f;
  static constexpr float kCanvasY = 88.f;
  static constexpr float kUnit = 10.f;

  afterhours::SpatialGrid2D<int> grid{kCell};
  int rebuilds = 0;
  float center_x = 28.f;
  float center_z = 16.f;
  float query_w = 24.f;
  float query_h = 16.f;
  float radius = 16.f;
  bool radius_mode = false;

  SpatialGridLab() { rebuild(); }

  void rebuild() {
    grid.clear();
    for (const Box &box : kBoxes)
      grid.insert(box.id, box.min_x, box.min_z, box.max_x, box.max_z);
    ++rebuilds;
  }

  void reset_query() {
    center_x = 28.f;
    center_z = 16.f;
    query_w = 24.f;
    query_h = 16.f;
    radius = 16.f;
    radius_mode = false;
  }

  // The lab keeps the whole query inside the world. The grid itself has
  // no bounds, and a query hanging off the canvas would just look broken.
  void clamp_query() {
    const float half_w = radius_mode ? radius : query_w * 0.5f;
    const float half_h = radius_mode ? radius : query_h * 0.5f;
    center_x = std::clamp(center_x, half_w, kWorldW - half_w);
    center_z = std::clamp(center_z, half_h, kWorldH - half_h);
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto theme = afterhours::ui::theme_presets::neon_dark();
    context.theme = theme;
    context.scaling_mode = ScalingMode::Proportional;
    UIStylingDefaults::get().set_grid_snapping(false);
    const float s = std::min(context.screen_width / 1280.f,
                             context.screen_height / 720.f);
    UIStylingDefaults::get().set_default_font("AtkinsonMock", pixels(20 * s));

    // A click on the canvas moves the query centre there, snapped to 4
    // units so the readout stays in whole numbers. Only a press counts:
    // tracking the resting pointer would let the cursor a headless run
    // starts with decide what the baseline shows.
    if (context.mouse.just_pressed) {
      const float pad_x = context.screen_width * 16.f / 1280.f;
      const float pad_y = context.screen_height * 16.f / 1280.f;
      const float x = (context.mouse.pos.x - pad_x) / s;
      const float y = (context.mouse.pos.y - pad_y) / s;
      if (x >= kCanvasX && x <= kCanvasX + kWorldW * kUnit &&
          y >= kCanvasY && y <= kCanvasY + kWorldH * kUnit) {
        center_x = std::round((x - kCanvasX) / kUnit / 4.f) * 4.f;
        center_z = std::round((y - kCanvasY) / kUnit / 4.f) * 4.f;
        clamp_query();
      }
    }

    auto root = div(context, mk(entity), ComponentConfig{}
        .with_size({screen_pct(1), screen_pct(1)})
        .with_background(Theme::Usage::Background)
        .with_corner_radius(0).with_padding(Padding::all(w1280(16)))
        .with_debug_name("sgl_root"));
    auto box = [s](float x, float y, float w, float h) {
      return ComponentConfig{}.with_size({pixels(w * s), pixels(h * s)})
          .with_absolute_position(x * s, y * s).with_corner_radius(0)
          .with_background(Theme::Usage::None);
    };
    auto text = [&](int id, const std::string &label, float x, float y,
                    float w, float h, float size, afterhours::Color color,
                    const std::string &name = "") {
      return div(context, mk(root.ent(), id), box(x, y, w, h).with_label(label)
          .with_font("AtkinsonMock", pixels(size * s))
          .with_custom_text_color(color)
          .with_text_overflow(TextOverflow::Wrap)
          .with_ignore_pointer_events().with_debug_name(name));
    };
    auto btn = [&](int id, const std::string &label, float x, float y,
                   float w, const std::string &name) {
      return button(context, mk(root.ent(), id), box(x, y, w, 44)
          .with_label(label).with_font("AtkinsonMock", pixels(17 * s))
          .with_custom_background(theme.raised_surface())
          .with_custom_text_color(theme.font)
          .with_border(theme.control_border(), s)
          .with_corner_radius(6 * s).with_debug_name(name));
    };

    text(0, "Spatial grid lab", 24, 4, 700, 40, 30, theme.font, "sgl_title");
    text(1, "SpatialGrid2D<int> with cell size 8 over an 80 by 48 world. "
            "Click the canvas or use the buttons to move the query.",
         24, 48, 1180, 28, 18, theme.font_muted);

    // Controls first, so a press lands in the same frame's query. They
    // don't overlap the canvas, so creation order doesn't affect paint.
    div(context, mk(root.ent(), 300), box(848, 88, 376, 480)
        .with_background(Theme::Usage::Surface).with_corner_radius(6 * s)
        .with_ignore_pointer_events().with_debug_name("sgl_panel"));
    text(301, "Query", 872, 104, 328, 28, 21, theme.font);

    const float step = 8.f;
    if (btn(320, "Left", 872, 312, 79, "sgl_left")) {
      center_x -= step;
      clamp_query();
    }
    if (btn(321, "Right", 955, 312, 79, "sgl_right")) {
      center_x += step;
      clamp_query();
    }
    if (btn(322, "Up", 1038, 312, 79, "sgl_up")) {
      center_z -= step;
      clamp_query();
    }
    if (btn(323, "Down", 1121, 312, 79, "sgl_down")) {
      center_z += step;
      clamp_query();
    }
    if (btn(324, "Grow query", 872, 364, 160, "sgl_grow")) {
      if (radius_mode) {
        radius = std::clamp(radius + 4.f, 8.f, 20.f);
      } else {
        query_w = std::clamp(query_w + 8.f, 16.f, 40.f);
        query_h = std::clamp(query_h + 8.f, 8.f, 32.f);
      }
      clamp_query();
    }
    if (btn(325, "Shrink query", 1040, 364, 160, "sgl_shrink")) {
      if (radius_mode) {
        radius = std::clamp(radius - 4.f, 8.f, 20.f);
      } else {
        query_w = std::clamp(query_w - 8.f, 16.f, 40.f);
        query_h = std::clamp(query_h - 8.f, 8.f, 32.f);
      }
      clamp_query();
    }
    if (btn(326, radius_mode ? "Use rectangle" : "Use radius", 872, 416, 160,
            "sgl_mode")) {
      radius_mode = !radius_mode;
      clamp_query();
    }
    if (btn(327, "Reset query", 1040, 416, 160, "sgl_reset"))
      reset_query();
    if (btn(328, "Clear and reinsert", 872, 468, 328, "sgl_reinsert"))
      rebuild();

    const float half_w = radius_mode ? radius : query_w * 0.5f;
    const float half_h = radius_mode ? radius : query_h * 0.5f;
    const float min_x = center_x - half_w;
    const float min_z = center_z - half_h;
    const float max_x = center_x + half_w;
    const float max_z = center_z + half_h;

    std::vector<int> hits;
    if (radius_mode) {
      grid.query_radius(center_x, center_z, radius,
                        [&](int id) { hits.push_back(id); });
    } else {
      grid.query_aabb(min_x, min_z, max_x, max_z,
                      [&](int id) { hits.push_back(id); });
    }
    // The callback walks cells, so its order says nothing useful.
    std::sort(hits.begin(), hits.end());
    const auto is_hit = [&](int id) {
      return std::find(hits.begin(), hits.end(), id) != hits.end();
    };
    // Same floor division the grid uses internally. The grid doesn't
    // expose this count, so the panel calls it lab arithmetic.
    const int cells_x = static_cast<int>(std::floor(max_x / kCell)) -
                        static_cast<int>(std::floor(min_x / kCell)) + 1;
    const int cells_z = static_cast<int>(std::floor(max_z / kCell)) -
                        static_cast<int>(std::floor(min_z / kCell)) + 1;

    text(302, std::format("hits: {} of {}", hits.size(), grid.size()),
         872, 136, 328, 34, 26, theme.font, "sgl_hits");
    std::string ids = "hit ids:";
    if (hits.empty())
      ids += " none";
    for (size_t i = 0; i < hits.size(); ++i)
      ids += std::format("{}{}", i == 0 ? " " : ", ", hits[i]);
    text(303, ids, 872, 172, 328, 44, 17, theme.font, "sgl_hit_ids");
    text(304,
         radius_mode ? std::format("mode: query_radius r={:.0f}", radius)
                     : "mode: query_aabb",
         872, 220, 328, 26, 17, theme.font, "sgl_mode_readout");
    text(305, std::format("query: x {:.0f} to {:.0f}, z {:.0f} to {:.0f}",
                          min_x, max_x, min_z, max_z),
         872, 248, 328, 26, 17, theme.font, "sgl_bounds");
    text(306, std::format("inserted: {} | cells visited: {}", grid.size(),
                          cells_x * cells_z),
         872, 276, 328, 26, 17, theme.font, "sgl_cells");
    text(307, std::format("rebuilds: {} | box 13 spans 6 cells, appears "
                          "once. Cell count is lab arithmetic.", rebuilds),
         872, 524, 328, 40, 15, theme.font_muted, "sgl_rebuilds");

    div(context, mk(root.ent(), 10),
        box(kCanvasX, kCanvasY, kWorldW * kUnit, kWorldH * kUnit)
            .with_background(Theme::Usage::Surface)
            .with_border(theme.subtle_border(), s)
            .with_ignore_pointer_events().with_debug_name("sgl_canvas"));
    for (int i = 1; i < 10; ++i)
      div(context, mk(root.ent(), 20 + i),
          box(kCanvasX + static_cast<float>(i) * kCell * kUnit, kCanvasY, 1,
              kWorldH * kUnit)
              .with_custom_background(theme.subtle_border())
              .with_ignore_pointer_events());
    for (int i = 1; i < 6; ++i)
      div(context, mk(root.ent(), 40 + i),
          box(kCanvasX, kCanvasY + static_cast<float>(i) * kCell * kUnit,
              kWorldW * kUnit, 1)
              .with_custom_background(theme.subtle_border())
              .with_ignore_pointer_events());

    for (int i = 0; i < 16; ++i) {
      const Box &b = kBoxes[i];
      const bool hit = is_hit(b.id);
      div(context, mk(root.ent(), 100 + i),
          box(kCanvasX + b.min_x * kUnit, kCanvasY + b.min_z * kUnit,
              (b.max_x - b.min_x) * kUnit, (b.max_z - b.min_z) * kUnit)
              .with_label(std::to_string(b.id))
              .with_font("AtkinsonMock", pixels(16 * s))
              .with_custom_text_color(theme.font)
              .with_alignment(TextAlignment::Center)
              .with_custom_background(hit ? theme.success
                                          : theme.raised_surface())
              .with_border(hit ? theme.font : theme.control_border(),
                            (hit ? 2.f : 1.f) * s)
              .with_ignore_pointer_events()
              .with_debug_name(std::format("sgl_box_{}", b.id)));
    }

    div(context, mk(root.ent(), 200),
        box(kCanvasX + min_x * kUnit, kCanvasY + min_z * kUnit,
            (max_x - min_x) * kUnit, (max_z - min_z) * kUnit)
            .with_custom_background(
                afterhours::colors::opacity_pct(theme.font, 0.16f))
            .with_border(theme.warning, 3 * s)
            .with_ignore_pointer_events().with_debug_name("sgl_query"));
    if (radius_mode)
      div(context, mk(root.ent(), 201),
          box(kCanvasX + min_x * kUnit, kCanvasY + min_z * kUnit,
              radius * 2 * kUnit, radius * 2 * kUnit)
              .with_custom_background(afterhours::colors::transparent())
              .with_border(theme.font, 2 * s)
              .with_corner_radius(radius * kUnit * s)
              .with_ignore_pointer_events().with_debug_name("sgl_circle"));
    div(context, mk(root.ent(), 202),
        box(kCanvasX + center_x * kUnit - 5, kCanvasY + center_z * kUnit - 5,
            10, 10)
            .with_custom_background(theme.warning)
            .with_corner_radius(5 * s).with_ignore_pointer_events());

    div(context, mk(root.ent(), 400), box(24, 586, 18, 18)
        .with_custom_background(theme.success)
        .with_border(theme.font, s).with_ignore_pointer_events());
    text(401, "returned by the query", 50, 584, 230, 24, 16, theme.font_muted);
    div(context, mk(root.ent(), 402), box(292, 586, 18, 18)
        .with_custom_background(theme.raised_surface())
        .with_border(theme.control_border(), s).with_ignore_pointer_events());
    text(403, "inserted, not returned", 318, 584, 260, 24, 16,
         theme.font_muted);
    text(404, "Touching an edge counts as a hit: box 6 ends at x=16, "
              "exactly where the first query starts.",
         24, 618, 1000, 24, 16, theme.font_muted);
    text(405, "query_radius is exact: a box near a corner of the bounding "
              "square only counts when its bounds meet the circle.",
         24, 646, 1000, 24, 16, theme.font_muted);
  }
};

REGISTER_EXAMPLE_SCREEN(spatial_grid_lab, "System Demos",
                        "SpatialGrid2D AABB and radius queries", SpatialGridLab)
