#pragma once

#include "../ExampleScreenRegistry.h"
#include "../shapes.h"
#include <array>
#include <format>
#include <string>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

#include "../../plugins/screen_kit/screen_scaffold.h"

struct BackgroundInsetLab : ScreenSystem<UIContext<InputAction>> {
  size_t trailing_index = 1;

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto theme = Theme{};
    apply_wm_defaults(theme);
    auto frame = begin_screen(context, entity, theme,
                              ScreenOptions{.bg_name = "inset_lab_bg"});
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

    auto specimen = [&](float x, float y, float w, float h,
                        const std::string &name) {
      return frame.layout(x, y, w, h)
          .with_custom_background(theme.primary)
          .with_border(theme.accent, 2 * s)
          .with_rounded_corners(RoundedCorners().all_round())
          .with_corner_radius(20 * s)
          .with_ignore_pointer_events()
          .with_debug_name(name);
    };

    const auto place = [&](auto config) {
      return div(context, mk(frame.root.ent(), next++), config);
    };
    const auto inset = [&](float top, float left, float bottom, float right) {
      return Padding{.top = pixels(top * s), .left = pixels(left * s),
                     .bottom = pixels(bottom * s), .right = pixels(right * s)};
    };
    static constexpr std::array<float, 3> TRAILING{{32.f, 144.f, 272.f}};
    const float trailing = TRAILING[trailing_index];

    text("Background insets", 48, 20, 600, 42, 32, "inset_title", false, true);
    if (control("Next trailing", 1040, 20, 192, "inset_next_trailing"))
      trailing_index = (trailing_index + 1) % TRAILING.size();

    panel(48, 84, 760, 336, "inset_main_panel");
    panel(840, 84, 392, 336, "inset_row_panel");
    text("Four sides", 72, 100, 400, 30, 20, "", false, true);
    text("The row", 864, 100, 344, 30, 20, "", false, true);

    place(specimen(88, 160, 680, 192, "inset_playground")
            .with_background_inset(inset(18, 28, 52, trailing))
            .with_label("Content stays put")
            .with_font("AtkinsonMock", pixels(20 * s))
            .with_custom_text_color(theme.font)
            .with_alignment(TextAlignment::Center));
    text(std::format("Top 18, left 28, bottom 52, right {:.0f}", trailing), 72,
         376, 520, 24, 16, "inset_value", true);

    const std::array<std::array<const char *, 2>, 4> rows{{{{"All projects", "128"}},
        {{"Drafts", "12"}}, {{"Shared", "34"}}, {{"Archived", "9"}}}};
    for (size_t i = 0; i < rows.size(); ++i) {
      const float y = 150.f + static_cast<float>(i) * 56.f;
      auto row = frame.layout(864, y, 344, 48)
                     .with_rounded_corners(RoundedCorners().all_round())
                     .with_corner_radius(16 * s)
                     .with_ignore_pointer_events()
                     .with_debug_name(std::format("inset_row_{}", i));
      if (i == 1)
        row.with_custom_background(theme.primary)
            .with_background_inset(inset(4, 8, 4, 72));
      place(row);
      text(rows[i][0], 888, y + 10, 220, 26, 18);
      text(rows[i][1], 1144, y + 10, 48, 26, 17, "", true);
    }
    text("Chip right 72, pitch unchanged", 864, 382, 344, 24, 16, "", true);

    const std::array<const char *, 3> headings{
        {"Gradient, by percent", "Negative", "Collapsed"}};
    for (size_t i = 0; i < headings.size(); ++i) {
      panel(48 + i * 403.f, 444, 378, 228, std::format("inset_panel_{}", i));
      text(headings[i], 72 + i * 403.f, 460, 330, 30, 20, "", false, true);
    }

    place(specimen(72, 508, 330, 104, "inset_gradient")
            .with_gradient(theme.primary, theme.success, true)
            .with_background_inset(Padding{.top = percent(0.18f),
                                           .left = percent(0.10f),
                                           .bottom = percent(0.18f),
                                           .right = percent(0.30f)}));
    place(specimen(523, 526, 234, 68, "inset_negative")
            .with_custom_background(theme.success)
            .with_background_inset(Padding::all(pixels(-18 * s))));
    place(specimen(878, 508, 330, 104, "inset_collapsed")
            .with_background_inset(inset(20, 190, 20, 190))
            .with_label("No fill")
            .with_font("AtkinsonMock", pixels(18 * s))
            .with_custom_text_color(theme.font)
            .with_alignment(TextAlignment::Center));
    text("18% / 10% / 18% / 30%", 72, 630, 330, 24, 16, "", true);
    text("-18 on every side", 475, 630, 330, 24, 16, "", true);
    text("190 + 190 in a 330 box", 878, 630, 330, 24, 16, "", true);
  }
};

REGISTER_EXAMPLE_SCREEN(background_inset_lab, "System Demos",
                        "with_background_inset(Padding): four sides, the "
                        "selected row, percent, negative and collapsed",
                        BackgroundInsetLab)
