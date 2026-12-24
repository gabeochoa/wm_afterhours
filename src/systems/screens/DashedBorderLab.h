#pragma once

#include "../ExampleScreenRegistry.h"
#include "../shapes.h"
#include <array>
#include <format>
#include <string>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

#include "../../plugins/screen_kit/screen_scaffold.h"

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
    const std::array<BorderDashPattern, 4> playground{
        {BorderDashPattern{{24 * s, 14 * s}},
         BorderDashPattern{{28 * s, 10 * s, 4 * s, 10 * s}},
         BorderDashPattern{{6 * s, 6 * s}},
         BorderDashPattern{{4 * s, 12 * s}}}};
    auto card = [&](float x, float y, float w, float h, float radius,
                    const std::string &name) {
      return frame.layout(x, y, w, h)
          .with_custom_background(theme.secondary)
          .with_rounded_corners(RoundedCorners().all_round())
          .with_corner_radius(radius * s)
          .with_ignore_pointer_events()
          .with_debug_name(name);
    };

    const auto place = [&](auto config) {
      return div(context, mk(frame.root.ent(), next++), config);
    };
    text("Dashed borders", 48, 20, 600, 42, 32, "dashed_title", false, true);
    if (control("Next pattern", 1040, 20, 192, "dashed_next_pattern"))
      pattern_index = (pattern_index + 1) % NAMES.size();

    panel(48, 84, 760, 336, "dashed_main_panel");
    panel(840, 84, 392, 336, "dashed_side_panel");
    text("Around the corners", 72, 100, 400, 30, 20, "", false, true);
    text("Per side, and dotted", 864, 100, 344, 30, 20, "", false, true);

    place(card(88, 150, 680, 208, 48, "dashed_playground")
            .with_border(theme.accent, pixels(6 * s), playground[pattern_index]));
    place(frame.layout(132, 146, 9, 9)
            .with_custom_background(theme.warning)
            .with_corner_radius(5 * s)
            .with_ignore_pointer_events()
            .with_debug_name("dashed_phase_zero"));
    text(NAMES[pattern_index], 72, 376, 420, 24, 17, "dashed_pattern_value");
    text("6px, radius 48, one run", 492, 376, 292, 24, 16, "", true);

    // A lone side starts its own phase.
    place(card(864, 150, 344, 84, 12, "dashed_top_only")
            .with_border_top(theme.accent, pixels(5 * s),
                             BorderDashPattern{{18 * s, 10 * s}}));
    text("Top side only, 18 / 10", 864, 242, 344, 24, 16, "", true);
    place(card(864, 286, 344, 84, 24, "dashed_dotted")
            .with_border(theme.font_muted, pixels(3 * s), BorderStyle::Dotted));
    text("Dotted, derived from thickness", 864, 378, 344, 24, 16, "", true);

    struct Specimen {
      const char *heading, *caption, *name;
      BorderDashPattern pattern;
    };
    const std::array<Specimen, 4> specimens{{
        {"Queued bubble", "[3, 3] at 1px, radius 10", "dashed_bubble",
         BorderDashPattern{{3 * s, 3 * s}}},
        {"Element card", "[6, 4] at 2px", "dashed_card",
         BorderDashPattern{{6 * s, 4 * s}}},
        {"Fine", "[1, 3] at 2px", "dashed_fine",
         BorderDashPattern{{1 * s, 3 * s}}},
        {"Dash-dot", "[6, 3, 1, 3] at 2px", "dashed_dash_dot",
         BorderDashPattern{{6 * s, 3 * s, 1 * s, 3 * s}}},
    }};
    for (size_t i = 0; i < specimens.size(); ++i) {
      const float x = 48 + i * 303.f;
      panel(x, 444, 275, 228, std::format("dashed_panel_{}", i));
      text(specimens[i].heading, x + 20, 460, 235, 30, 20, "", false, true);
      place(card(x + 20, 508, 235, 104, i == 0 ? 10.f : 18.f, specimens[i].name)
                .with_border(theme.accent, pixels((i == 0 ? 1.f : 2.f) * s),
                             specimens[i].pattern));
      text(specimens[i].caption, x + 20, 628, 235, 24, 15, "", true);
    }
  }
};

REGISTER_EXAMPLE_SCREEN(dashed_border_lab, "System Demos",
                        "BorderDashPattern: one run around rounded corners, "
                        "per-side dashes, the stated patterns",
                        DashedBorderLab)
