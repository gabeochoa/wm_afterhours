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

// BorderDashPattern. A dash is the border the widget would have drawn with
// pieces missing, so it rounds the corners, miters, and keeps one phase all
// the way around instead of restarting at every side. The amber dot is
// phase zero, at the top-left tangent. Underneath are the four patterns the
// gap named, at the sizes it named them.
struct DashedBorderLab : ScreenSystem<UIContext<InputAction>> {
  size_t pattern_index = 0;

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto theme = Theme{};
    apply_wm_defaults(theme);
    auto frame = begin_screen(context, entity, theme,
                              ScreenOptions{.bg_name = "dashed_lab_bg"});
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
    auto control = [&](const std::string &label, float x, float y, float w,
                       const std::string &name, bool selected = false) {
      return button(context, mk(frame.root.ent(), next++),
                    frame.layout(x, y, w, 40)
                        .with_label(label)
                        .with_font("AtkinsonMock", pixels(17 * s))
                        .with_custom_background(selected ? theme.primary
                                                         : theme.secondary)
                        .with_corner_radius(8 * s)
                        .with_debug_name(name));
    };

    static constexpr std::array<const char *, 4> NAMES{
        {"24 on, 14 off", "Dash-dot, 28 / 10 / 4 / 10", "6 on, 6 off",
         "4 on, 12 off"}};
    const auto playground_pattern = [&] {
      switch (pattern_index) {
      case 1:
        return BorderDashPattern{{28 * s, 10 * s, 4 * s, 10 * s}};
      case 2:
        return BorderDashPattern{{6 * s, 6 * s}};
      case 3:
        return BorderDashPattern{{4 * s, 12 * s}};
      default:
        return BorderDashPattern{{24 * s, 14 * s}};
      }
    };
    auto card = [&](float x, float y, float w, float h, float radius,
                    const std::string &name) {
      return frame.layout(x, y, w, h)
          .with_custom_background(theme.secondary)
          .with_rounded_corners(RoundedCorners().all_round())
          .with_corner_radius(radius * s)
          .with_ignore_pointer_events()
          .with_debug_name(name);
    };

    text("Dashed borders", 48, 20, 600, 42, 32, "dashed_title", false, true);
    if (control("Next pattern", 1040, 20, 192, "dashed_next_pattern"))
      pattern_index = (pattern_index + 1) % NAMES.size();

    panel(48, 84, 760, 336, "dashed_main_panel");
    panel(840, 84, 392, 336, "dashed_side_panel");
    text("Around the corners", 72, 100, 400, 30, 20, "", false, true);
    text("Per side, and dotted", 864, 100, 344, 30, 20, "", false, true);

    div(context, mk(frame.root.ent(), next++),
        card(88, 150, 680, 208, 48, "dashed_playground")
            .with_border(theme.accent, pixels(6 * s), playground_pattern()));
    div(context, mk(frame.root.ent(), next++),
        frame.layout(132, 146, 9, 9)
            .with_custom_background(theme.warning)
            .with_corner_radius(5 * s)
            .with_ignore_pointer_events()
            .with_debug_name("dashed_phase_zero"));
    text(NAMES[pattern_index], 72, 376, 420, 24, 17, "dashed_pattern_value");
    text("6px, radius 48, one run", 492, 376, 292, 24, 16, "", true);

    // A lone side keeps its straight run across the full width, corners
    // included, and starts its own phase.
    div(context, mk(frame.root.ent(), next++),
        card(864, 150, 344, 84, 12, "dashed_top_only")
            .with_border_top(theme.accent, pixels(5 * s),
                             BorderDashPattern{{18 * s, 10 * s}}));
    text("Top side only, 18 / 10", 864, 242, 344, 24, 16, "", true);
    div(context, mk(frame.root.ent(), next++),
        card(864, 286, 344, 84, 24, "dashed_dotted")
            .with_border(theme.font_muted, pixels(3 * s), BorderStyle::Dotted));
    text("Dotted, derived from thickness", 864, 378, 344, 24, 16, "", true);

    const std::array<float, 4> columns{{48.f, 351.f, 654.f, 957.f}};
    const std::array<const char *, 4> headings{
        {"Queued bubble", "Element card", "Fine", "Dash-dot"}};
    const std::array<const char *, 4> captions{
        {"[3, 3] at 1px, radius 10", "[6, 4] at 2px", "[1, 3] at 2px",
         "[6, 3, 1, 3] at 2px"}};
    const std::array<const char *, 4> names{
        {"dashed_bubble", "dashed_card", "dashed_fine", "dashed_dash_dot"}};
    const std::array<BorderDashPattern, 4> patterns{
        {BorderDashPattern{{3 * s, 3 * s}}, BorderDashPattern{{6 * s, 4 * s}},
         BorderDashPattern{{1 * s, 3 * s}},
         BorderDashPattern{{6 * s, 3 * s, 1 * s, 3 * s}}}};
    for (size_t i = 0; i < columns.size(); ++i) {
      panel(columns[i], 444, 275, 228, std::format("dashed_panel_{}", i));
      text(headings[i], columns[i] + 20, 460, 235, 30, 20, "", false, true);
      div(context, mk(frame.root.ent(), next++),
          card(columns[i] + 20, 508, 235, 104, i == 0 ? 10.f : 18.f, names[i])
              .with_border(theme.accent, pixels((i == 0 ? 1.f : 2.f) * s),
                           patterns[i]));
      text(captions[i], columns[i] + 20, 628, 235, 24, 15, "", true);
    }
  }
};

REGISTER_EXAMPLE_SCREEN(dashed_border_lab, "System Demos",
                        "BorderDashPattern: one run around rounded corners, "
                        "per-side dashes, the stated patterns",
                        DashedBorderLab)
