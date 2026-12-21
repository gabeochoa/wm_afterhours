#pragma once

#include "../../external.h"
#include "../../input_mapping.h"
#include "../../theme_presets.h"
#include <afterhours/ah.h>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

#include "../../plugins/screen_kit/screen_scaffold.h"
#include "../ExampleScreenRegistry.h"
#include "../shapes.h"
#include <afterhours/src/arc_segments.h>
#include <afterhours/src/path.h>
#include <bitset>
#include <cmath>
#include <string>

// Paths, circle chords and pixel radii. The path specimens are widget
// paint rather than a draw callback, so they keep the renderer's clip and
// order; the rim strip is a real r=900 circle at one to one, with the 36
// chords raylib used to ask for painted over it, because at the sizes a
// screen usually draws the difference is the point and also invisible.
struct VectorLab : ScreenSystem<UIContext<InputAction>> {
  bool show_old_chords = true;

  void reset() { show_old_chords = true; }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto theme = Theme{};
    apply_wm_defaults(theme);
    auto frame = begin_screen(context, entity, theme,
                              ScreenOptions{.bg_name = "vector_lab_bg"});
    const float s = frame.s;
    UIStylingDefaults::get().set_grid_snapping(false);
    UIStylingDefaults::get().set_default_font("AtkinsonMock", pixels(20 * s));

    const auto warm = afterhours::colors::lighten(theme.warning, 0.35f);
    const auto mint = afterhours::colors::lighten(theme.success, 0.40f);

    auto text = [&](int id, const std::string &label, float x, float y,
                    float w, float h, float size,
                    const std::string &name = "", bool muted = false,
                    bool bold = false) {
      auto config = frame.layout(x, y, w, h)
                        .with_label(label)
                        .with_font("AtkinsonMock", pixels(size * s))
                        .with_custom_text_color(muted ? theme.font_muted
                                                      : theme.font)
                        .with_text_overflow(TextOverflow::Wrap)
                        .with_ignore_pointer_events()
                        .with_debug_name(name);
      if (bold)
        config.with_font_weight(afterhours::colors::FontWeight::Bold);
      return div(context, mk(frame.root.ent(), id), config);
    };
    auto panel = [&](int id, float x, float y, float w, float h,
                     const std::string &name) {
      return div(context, mk(frame.root.ent(), id),
                 shapes::card(theme)
                     .with_size({pixels(w * s), pixels(h * s)})
                     .with_absolute_position(x * s, y * s)
                     .with_corner_radius(12 * s)
                     .with_ignore_pointer_events()
                     .with_debug_name(name));
    };

    text(0, "Vector shapes", 48, 20, 700, 42, 32, "vector_lab_title", false,
         true);
    if (button(context, mk(frame.root.ent(), 1),
               frame.layout(1000, 20, 232, 40)
                   .with_label(show_old_chords ? "36 chords: shown"
                                               : "36 chords: hidden")
                   .with_font("AtkinsonMock", pixels(17 * s))
                   .with_background(Theme::Usage::Secondary)
                   .with_corner_radius(8 * s)
                   .with_debug_name("vector_old_chords")))
      show_old_chords = !show_old_chords;

    panel(2, 48, 80, 568, 368, "vector_path_panel");
    panel(3, 640, 80, 592, 368, "vector_circle_panel");
    panel(4, 48, 472, 1184, 224, "vector_rounded_panel");
    text(10, "Filled and dashed paths", 72, 96, 460, 30, 20, "", false, true);
    text(11, "Circle chords from the radius", 664, 96, 500, 30, 20, "",
         false, true);
    text(12, "Rounded rectangles in pixels", 72, 488, 500, 30, 20, "", false,
         true);

    // A speech tail is two concave corners, which is what a fan cannot
    // fill. Authored in design units and scaled as a path, corners and
    // all, rather than by multiplying every point at the call site.
    afterhours::Path bubble;
    bubble.move_to(44, 16)
        .line_to(288, 16)
        .quad_to(316, 16, 316, 44)
        .line_to(316, 156)
        .quad_to(316, 184, 288, 184)
        .line_to(148, 184)
        .line_to(104, 232)
        .line_to(92, 184)
        .line_to(44, 184)
        .quad_to(16, 184, 16, 156)
        .line_to(16, 44)
        .quad_to(16, 16, 44, 16)
        .close();
    afterhours::Path star;
    for (int i = 0; i < 10; ++i) {
      const float radius = i % 2 ? 35.f : 84.f;
      const float angle =
          -1.5707963f + static_cast<float>(i) * 0.6283185f;
      const float x = 428.f + radius * std::cos(angle);
      const float y = 104.f + radius * std::sin(angle);
      if (i == 0)
        star.move_to(x, y);
      else
        star.line_to(x, y);
    }
    star.close();
    afterhours::Path route;
    route.move_to(24, 276)
        .cubic_to(140, 228, 200, 304, 300, 264)
        .cubic_to(380, 232, 430, 280, 500, 252);
    const auto scaled = [s](const afterhours::Path &path) {
      return path.transformed({0.f, 0.f}, {s, s});
    };
    div(context, mk(frame.root.ent(), 20),
        frame.layout(72, 136, 520, 296)
            .with_path_filled(scaled(bubble), theme.primary)
            .with_path_filled(scaled(star), warm)
            .with_path_stroked(
                scaled(route), 4 * s, mint,
                afterhours::DashPattern{14 * s, 6 * s, 2 * s, 6 * s})
            .with_ignore_pointer_events()
            .with_debug_name("vector_paths"));
    text(21, "One outline,", 120, 196, 240, 30, 22, "", false, true);
    text(22, "tail and all", 120, 230, 240, 30, 22, "", false, true);

    div(context, mk(frame.root.ent(), 30),
        frame.layout(664, 132, 544, 144)
            .with_ignore_pointer_events()
            .with_debug_name("vector_circles")
            .with_on_draw_fg([s, theme, warm](RectangleType r) {
              const float y = r.y + 72 * s;
              afterhours::draw_circle_v({r.x + 92 * s, y}, 68 * s,
                                        theme.primary);
              // No count asked for, so the ring gets the disc's rim rather
              // than the coarser heuristic raylib would have picked.
              afterhours::draw_ring(r.x + 272 * s, y, 46 * s, 68 * s, 0,
                                    theme.accent);
              // An explicit count is still that polygon.
              afterhours::draw_ring_segment(r.x + 452 * s, y, 0.f, 68 * s,
                                            0.f, 360.f, 8, warm);
            }));
    text(31, "Disc", 738, 282, 184, 24, 16, "", true);
    text(32, "Ring, same rim", 880, 282, 184, 24, 16, "", true);
    text(33, "8 segments asked for", 1024, 282, 184, 24, 16, "", true);

    const float rim_radius = 900 * s;
    text(34,
         fmt::format("r={} rim / {} chords / light slivers are what 36 cut "
                     "off",
                     std::lround(rim_radius),
                     afterhours::arc::segments_for_radius(rim_radius)),
         664, 314, 544, 24, 16, "vector_rim_readout", true);
    div(context, mk(frame.root.ent(), 35),
        frame.layout(664, 344, 544, 80)
            .with_custom_background(theme.background)
            .with_ignore_pointer_events()
            .with_debug_name("vector_rim")
            .with_on_draw_fg(
                [s, theme, rim_radius, old = show_old_chords](RectangleType r) {
                  const Vector2Type centre{r.x + r.width / 2.f,
                                           r.y + 12 * s + rim_radius};
                  {
                    afterhours::ScopedScissor clip(
                        static_cast<int>(r.x), static_cast<int>(r.y),
                        static_cast<int>(r.width),
                        static_cast<int>(r.height));
                    afterhours::draw_circle_v(centre, rim_radius, theme.accent);
                    if (old)
                      afterhours::draw_circle_sector(centre, rim_radius, 0.f,
                                                     360.f, 36, theme.primary);
                  }
                  afterhours::draw_rectangle_lines(r, theme.control_border());
                }));

    text(40, "16 px radius, both sizes", 72, 524, 360, 24, 16, "", true);
    text(41, "Capsule", 484, 524, 208, 24, 16, "", true);
    text(42, "Top corners only", 732, 524, 200, 24, 16, "", true);
    text(43, "Rotated", 948, 524, 208, 24, 16, "", true);
    div(context, mk(frame.root.ent(), 44),
        frame.layout(72, 556, 1136, 124)
            .with_ignore_pointer_events()
            .with_debug_name("vector_rounded")
            .with_on_draw_fg([s, theme, warm, mint](RectangleType r) {
              const auto rect = [r, s](float x, float y, float w, float h) {
                return RectangleType{r.x + x * s, r.y + y * s, w * s, h * s};
              };
              // One token, two heights: a fraction of the short side would
              // have given these different corners.
              afterhours::draw_rectangle_rounded_radius(
                  rect(0, 8, 220, 108), 16 * s, theme.primary, 16);
              afterhours::draw_rectangle_rounded_radius(
                  rect(240, 8, 132, 44), 16 * s, theme.primary, 16);
              // Half the short side. The old fraction cap stopped at a
              // quarter of it, so this shape could not be asked for.
              afterhours::draw_rectangle_rounded_radius(
                  rect(412, 36, 208, 56), 28 * s, mint, 16);
              afterhours::draw_rectangle_rounded_lines_radius(
                  rect(660, 4, 176, 116), 24 * s, 3 * s, theme.accent, 16,
                  std::bitset<4>(0b1100));
              afterhours::draw_rectangle_rounded_rotated_radius(
                  rect(876, 30, 208, 64), 16 * s, warm, -10.f, 16);
            }));
  }
};

REGISTER_EXAMPLE_SCREEN(vector_lab, "System Demos",
                        "filled paths, circle chords and pixel radii",
                        VectorLab)
