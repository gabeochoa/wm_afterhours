#pragma once

#include "../../external.h"
#include "../../input_mapping.h"
#include "../../theme_presets.h"
#include "../ExampleScreenRegistry.h"
#include "../shapes.h"
#include <afterhours/ah.h>
#include <array>
#include <format>
#include <string>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

#include "../../plugins/screen_kit/screen_scaffold.h"

// CornerRadii and CornerCurve. The overlay is the specimen that matters: a
// continuous corner starts bending before a circle of the same radius and
// still sits outside it at the diagonal, so neither shape contains the
// other. Underneath, the flush tab takes its card's radius on the outside
// and its own on the inside.
struct CornerLab : ScreenSystem<UIContext<InputAction>> {
  size_t radius_index = 1;

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto theme = Theme{};
    apply_wm_defaults(theme);
    auto frame = begin_screen(context, entity, theme,
                              ScreenOptions{.bg_name = "corner_lab_bg"});
    const float s = frame.s;
    UIStylingDefaults::get().set_grid_snapping(false);
    UIStylingDefaults::get().set_default_font("AtkinsonMock", pixels(20 * s));

    int next = 0;
    auto text = [&](const std::string &label, float x, float y, float w,
                    float h, float size, const std::string &name = "",
                    bool muted = false, bool bold = false) {
      auto config =
          frame.layout(x, y, w, h)
              .with_label(label)
              .with_font("AtkinsonMock", pixels(size * s))
              .with_custom_text_color(muted ? theme.font_muted : theme.font)
              .with_text_overflow(TextOverflow::Wrap)
              .with_ignore_pointer_events()
              .with_debug_name(name);
      if (bold)
        config.with_font_weight(afterhours::colors::FontWeight::Bold);
      return div(context, mk(frame.root.ent(), next++), config);
    };
    auto panel = [&](float x, float y, float w, float h,
                     const std::string &name) {
      return div(context, mk(frame.root.ent(), next++),
                 shapes::card(theme)
                     .with_size({pixels(w * s), pixels(h * s)})
                     .with_absolute_position(x * s, y * s)
                     .with_corner_radius(12 * s)
                     .with_ignore_pointer_events()
                     .with_debug_name(name));
    };
    auto shape = [&](float x, float y, float w, float h,
                     afterhours::CornerRadii radii,
                     afterhours::CornerCurve curve, const std::string &name) {
      return frame.layout(x, y, w, h)
          .with_custom_background(theme.primary)
          .with_border(theme.accent, 3 * s)
          .with_rounded_corners(RoundedCorners().all_round())
          .with_corner_radii(radii.scaled(s))
          .with_corner_curve(curve)
          .with_ignore_pointer_events()
          .with_debug_name(name);
    };

    static constexpr std::array<float, 3> RADII{{44.f, 64.f, 84.f}};
    const float radius = RADII[radius_index];
    using afterhours::CornerCurve;
    using afterhours::CornerRadii;

    text("Corners", 48, 20, 500, 42, 32, "corner_title", false, true);
    if (button(context, mk(frame.root.ent(), next++),
               frame.layout(1040, 20, 192, 40)
                   .with_label("Next radius")
                   .with_font("AtkinsonMock", pixels(17 * s))
                   .with_background(Theme::Usage::Secondary)
                   .with_corner_radius(8 * s)
                   .with_debug_name("corner_next_radius")))
      radius_index = (radius_index + 1) % RADII.size();

    const std::array<float, 3> columns{{48.f, 451.f, 854.f}};
    const std::array<const char *, 3> headings{
        {"Circular", "Continuous", "Overlay"}};
    for (size_t i = 0; i < columns.size(); ++i) {
      panel(columns[i], 84, 378, 336, std::format("corner_panel_{}", i));
      text(headings[i], columns[i] + 24, 100, 330, 30, 20, "", false, true);
    }
    div(context, mk(frame.root.ent(), next++),
        shape(97, 138, 280, 220, CornerRadii::all(radius),
              CornerCurve::Circular, "corner_circular"));
    div(context, mk(frame.root.ent(), next++),
        shape(500, 138, 280, 220, CornerRadii::all(radius),
              CornerCurve::Continuous, "corner_continuous"));

    // Red circle underneath, translucent continuous shape over it. The red
    // that survives near the tangents and the blue that passes it at the
    // diagonal are the whole difference between the two curves.
    div(context, mk(frame.root.ent(), next++),
        shape(903, 138, 280, 220, CornerRadii::all(radius),
              CornerCurve::Circular, "corner_overlay_circle")
            .with_custom_background(theme.error)
            .with_border(theme.error, 3 * s));
    div(context, mk(frame.root.ent(), next++),
        shape(903, 138, 280, 220, CornerRadii::all(radius),
              CornerCurve::Continuous, "corner_overlay_continuous")
            .with_custom_background(
                afterhours::colors::set_opacity(theme.accent, 165))
            .with_border(theme.font, 2 * s));

    text(std::format("{:.0f}px on every corner", radius), 72, 376, 330, 24, 16,
         "corner_radius_value", true);
    text("1.6 radii of tangent", 475, 376, 330, 24, 16, "", true);
    text("Red circle underneath", 878, 376, 330, 24, 16, "", true);

    for (size_t i = 0; i < columns.size(); ++i)
      panel(columns[i], 444, 378, 228, std::format("corner_lower_panel_{}", i));
    text("Four radii", 72, 460, 330, 30, 20, "", false, true);
    text("Sharp and round", 475, 460, 330, 30, 20, "", false, true);
    text("Flush tab", 878, 460, 330, 30, 20, "", false, true);

    // A gradient and a border walk the same outline as the fill, so the
    // asymmetric shape needs no second spelling for either.
    div(context, mk(frame.root.ent(), next++),
        shape(72, 504, 330, 112, CornerRadii{64, 12, 64, 12},
              CornerCurve::Continuous, "corner_four_radii")
            .with_gradient(theme.primary, theme.success, true));
    div(context, mk(frame.root.ent(), next++),
        shape(475, 504, 330, 112, CornerRadii{0, 62, 0, 62},
              CornerCurve::Continuous, "corner_sharp_round")
            .with_custom_background(theme.success));
    text("64 / 12 / 64 / 12, gradient", 72, 630, 330, 24, 16, "", true);
    text("0 / 62 / 0 / 62", 475, 630, 330, 24, 16, "", true);

    auto card = div(context, mk(frame.root.ent(), next++),
                    frame.layout(878, 504, 330, 112)
                        .with_custom_background(theme.secondary)
                        .with_border(theme.control_border(), s)
                        .with_rounded_corners(RoundedCorners().all_round())
                        .with_corner_radius(26 * s)
                        .with_corner_curve(CornerCurve::Continuous)
                        .with_ignore_pointer_events()
                        .with_debug_name("corner_tab_card"));
    const auto tab = [&](float x, float w, CornerRadii radii,
                         const std::string &label, const std::string &name,
                         bool selected) {
      return div(
          context, mk(card.ent(), next++),
          frame.layout(x, 0, w, 44)
              .with_custom_background(selected ? theme.primary : theme.surface)
              .with_rounded_corners(RoundedCorners().all_round())
              .with_corner_radii(radii.scaled(s))
              .with_corner_curve(CornerCurve::Continuous)
              .with_label(label)
              .with_font("AtkinsonMock", pixels(16 * s))
              .with_custom_text_color(theme.font)
              .with_alignment(TextAlignment::Center)
              .with_ignore_pointer_events()
              .with_debug_name(name));
    };
    // 26 where the first tab meets the card, 16 where it meets the next tab.
    tab(0, 108, CornerRadii{26, 16, 0, 0}, "Files", "corner_tab_flush", true);
    tab(116, 100, CornerRadii{16, 16, 0, 0}, "Search", "corner_tab_inner",
        false);
    tab(224, 100, CornerRadii{16, 16, 0, 0}, "Git", "corner_tab_last", false);
    text("Card 26 outside, tab 16 inside", 878, 630, 330, 24, 16, "", true);
  }
};

REGISTER_EXAMPLE_SCREEN(corner_lab, "System Demos",
                        "CornerRadii and CornerCurve: circular against "
                        "continuous, four radii, a flush tab",
                        CornerLab)
