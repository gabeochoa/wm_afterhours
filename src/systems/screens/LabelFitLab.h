#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <array>
#include <cmath>
#include <format>
#include <string>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// An editor whose tab strip the renderer can vouch for, over the release
// notes it opens. A tab can sit inside its parent and still ellipsize.
struct LabelFitLab : ScreenSystem<UIContext<InputAction>> {
  bool wide_tabs = false;
  bool guides = false;
  int selected = 1;
  std::string status = "tooltip.h is open";

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(context, entity, theme_presets::sage_natural(),
                              ScreenOptions{.bg_name = "label_fit_bg",
                                            .centered_stage = true,
                                            .stage_width = 1144,
                                            .lab_defaults = true});
    const float s = frame.s;
    const auto &theme = frame.theme;
    const auto action = lab::header(
        frame, "Label fit", "Whether a tab title fit, from the renderer.",
        {.title_name = "label_fit_title", .action_w = 190});
    if (frame.button(wide_tabs ? "Narrow tabs" : "Widen tabs", action.x,
                     action.y, action.w,
                     {.name = "label_fit_widen", .height = action.h}))
      wide_tabs = !wide_tabs;

    static constexpr std::array<std::array<const char *, 2>, 3> TABS{{
        {"label_fit_tab_context", "context.h"},
        {"label_fit_tab_long",
         "src/plugins/ui/really/quite/long/parent/path/tooltip.h"},
        {"label_fit_tab_notes", "release-notes.md"},
    }};
    const std::array<float, 3> widths{170, wide_tabs ? 610.f : 240.f, 190};
    div(context, mk(frame.root.ent(), 90),
        frame.layout(0, 140, 1144, 64)
            .with_custom_background(theme.raised_surface())
            .with_corner_radius(10 * s)
            .with_ignore_pointer_events()
            .with_debug_name("label_fit_strip"));
    std::array<afterhours::Entity *, 3> tabs{};
    float x = 12;
    for (size_t i = 0; i < TABS.size(); ++i) {
      auto tab =
          button(context, mk(frame.root.ent(), 100 + static_cast<int>(i)),
                 frame.layout(x, 150, widths[i], 44)
                     .with_label(TABS[i][1])
                     .with_font(frame.font, pixels(18 * s))
                     .with_custom_background(selected == static_cast<int>(i)
                                                 ? theme.surface
                                                 : theme.raised_surface())
                     .with_custom_text_color(theme.font)
                     .with_corner_radius(8 * s)
                     .with_alignment(TextAlignment::Left)
                     .with_text_inset(12 * s, 4 * s)
                     .with_text_overflow(TextOverflow::Ellipsis)
                     .with_debug_name(TABS[i][0]));
      tabs[i] = &tab.ent();
      if (tab) {
        selected = static_cast<int>(i);
        status = std::format("{} is open", TABS[i][1]);
      }
      x += widths[i] + 10;
    }

    frame.panel(0, 220, 1144, 92, "label_fit_readout");
    for (size_t i = 0; i < tabs.size(); ++i) {
      const auto &label = tabs[i]->get<HasLabel>();
      const float column = 20 + static_cast<float>(i) * 380;
      frame.text(i == 1 ? "Long path tab" : TABS[i][1], column, 236, 340, 26,
                 17, {.muted = true, .key = 200 + static_cast<int>(i)});
      frame.text(std::format("{}px of text in {}px · {}",
                             std::lround(label.measured_text_width),
                             std::lround(widths[i] * s),
                             label.truncated ? "ellipsized" : "fits"),
                 column, 266, 360, 28, 19,
                 {.name = std::format("label_fit_row_{}", i),
                  .bold = true,
                  .color = label.truncated ? theme.error : theme.primary,
                  .key = 300 + static_cast<int>(i)});
    }

    frame.panel(0, 328, 1144, 352, "label_fit_document");
    frame.text("Release notes", 28, 348, 400, 32, 25, {.bold = true});
    if (frame.button(guides ? "Hide guides" : "Show guides", 946, 348, 170,
                     {.name = "label_fit_guides", .height = 40}))
      guides = !guides;

    using afterhours::colors::FontWeight;
    const auto line = [&](float y, float h, float size, const char *name) {
      return frame.layout(28, y, 1088, h)
          .with_font(frame.font, pixels(size * s))
          .with_text_inset(0.f)
          .with_alignment(TextAlignment::Left)
          .with_text_overflow(TextOverflow::Clip)
          .with_ignore_pointer_events()
          .with_debug_name(name);
    };
    div(context, mk(frame.root.ent(), 400),
        line(402, 56, 38, "label_fit_bold_run")
            .with_styled_label({
                TextSpan{"FOCUS RETURNS ", theme.font, FontWeight::Regular},
                TextSpan{"BY IDENTITY", theme.primary, FontWeight::Bold},
                TextSpan{" NOW", theme.font, FontWeight::Regular},
            }));
    div(context, mk(frame.root.ent(), 401),
        frame.layout(28, 470, 1088, 56)
            .with_label("BY IDENTITY, WHOLE LABEL")
            .with_font("AtkinsonMock@bold", pixels(38 * s))
            .with_text_inset(0.f)
            .with_custom_text_color(theme.primary)
            .with_alignment(TextAlignment::Left)
            .with_text_overflow(TextOverflow::Clip)
            .with_ignore_pointer_events()
            .with_debug_name("label_fit_whole_bold"));
    if (guides) {
      for (int i = 0; i < 2; ++i)
        div(context, mk(frame.root.ent(), 410 + i),
            frame.layout(28, i == 0 ? 452.f : 520.f, 760, 2)
                .with_custom_background(theme.accent)
                .with_ignore_pointer_events());
    }
    div(context, mk(frame.root.ent(), 402),
        line(550, 32, 21, "label_fit_sentence_1")
            .with_styled_label({
                TextSpan{"The picker can close after the reader ",
                         theme.font_muted, FontWeight::Regular},
                TextSpan{"rebuilds its rows", theme.primary, FontWeight::Bold},
                TextSpan{", and focus finds the control again.",
                         theme.font_muted, FontWeight::Regular},
            }));
    div(context, mk(frame.root.ent(), 403),
        line(592, 32, 21, "label_fit_sentence_2")
            .with_styled_label({
                TextSpan{"Accepted work ", theme.font_muted,
                         FontWeight::Regular},
                TextSpan{"drains on shutdown", theme.primary, FontWeight::Bold},
                TextSpan{" rather than waiting for a second pass.",
                         theme.font_muted, FontWeight::Regular},
            }));
    frame.text(status, 28, 642, 1088, 26, 17,
               {.name = "label_fit_status", .muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(label_fit_lab, "System Demos",
                        "renderer-measured tab fit over bold release notes",
                        LabelFitLab)
