#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <array>
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// A word processor's square, pale tooltips, set once on the theme. One
// control changes only its edge and corners, so the rest of its tooltip
// still comes from the theme. Only one tooltip can be up at a time, and
// none is up until something is hovered, so the resting screen shows the
// controls and the hover captures show the paint.
struct TooltipStyleLab : ScreenSystem<UIContext<InputAction>> {
  bool theme_style = true;

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto theme = theme_presets::neon_dark();
    if (theme_style) {
      // Pale amber from the theme's own warning token. The foreground
      // stays unset on purpose: the library judges it against the
      // background that actually got picked, so dark text lands on the
      // pale box even under a dark theme.
      theme.tooltip_style = TooltipStyle{
          .background =
              afterhours::colors::mix(theme.warning, theme.font, 0.68f),
          .foreground = std::nullopt,
          .border = theme.darkfont,
          .corner_radius = 0.f,
      };
    }
    auto frame = begin_screen(
        context, entity, theme,
        ScreenOptions{
            .bg_name = "tooltip_style_bg",
            .centered_stage = true,
            .stage_width = 1144,
            .lab_defaults = true,
        });
    const float s = frame.s;
    const auto action = lab::header(
        frame, "Tooltip style",
        "One style for the whole editor, with one control allowed to differ.",
        {.title_name = "tooltip_style_title", .action_w = 240});
    if (frame.button(theme_style ? "Turn theme style off"
                                 : "Turn theme style on",
                     action.x, action.y, action.w,
                     {.name = "tooltip_style_toggle", .height = action.h}))
      theme_style = !theme_style;

    const auto trigger = [&](const std::string &label, float x, float y,
                             float w, const std::string &name,
                             const std::string &tip,
                             std::optional<TooltipStyle> style = {}) {
      auto config = frame.layout(x, y, w, 44)
                        .with_label(label)
                        .with_font(frame.font, pixels(18 * s))
                        .with_background(Theme::Usage::Primary)
                        .with_custom_text_color(frame.theme.font)
                        .with_corner_radius(8 * s)
                        .with_tooltip(tip, 0.25f)
                        .with_debug_name(name);
      if (style)
        config.with_tooltip_style(*style);
      return button(context,
                    mk(frame.root.ent(), ScreenFrame::identity(name, {})),
                    config);
    };

    div(context, mk(frame.root.ent()),
        frame.layout(0, 140, 560, 216)
            .with_custom_background(frame.theme.surface)
            .with_corner_radius(12 * s)
            .with_debug_name("tooltip_style_theme_panel"));
    frame.text("Theme style", 24, 160, 400, 30, 22, {.bold = true});
    frame.text(theme_style ? "Square, pale amber, dark edge. Nobody set a "
                             "text colour."
                           : "Off. Tooltips are back to the library's own "
                             "raised surface and corners.",
               24, 198, 512, 54, 17,
               {.name = "tooltip_style_state", .muted = true});
    trigger("Bold", 24, 262, 132, "tooltip_style_bold", "Bold (Ctrl+B)");
    trigger("Italic", 172, 262, 132, "tooltip_style_italic",
             "Italic (Ctrl+I)");
    trigger("Link", 320, 262, 132, "tooltip_style_link",
             "Link to a harbour record");

    div(context, mk(frame.root.ent()),
        frame.layout(584, 140, 560, 216)
            .with_custom_background(frame.theme.surface)
            .with_corner_radius(12 * s)
            .with_debug_name("tooltip_style_widget_panel"));
    frame.text("Widget override", 608, 160, 400, 30, 22, {.bold = true});
    frame.text("This control changes only the edge and the corners. Its "
               "background and text still come from the theme.",
               608, 198, 512, 54, 17, {.muted = true});
    trigger("Track changes", 608, 262, 200, "tooltip_style_track",
             "Record every edit to the ledger",
             TooltipStyle{.background = std::nullopt,
                          .foreground = std::nullopt,
                          .border = frame.theme.accent,
                          .corner_radius = 16.f * s});
    trigger("Comment", 824, 262, 160, "tooltip_style_comment",
             "Leave a note for the harbour master");

    const auto *state =
        afterhours::EntityHelper::get_singleton_cmp<TooltipState>();
    const bool showing = state && state->is_showing();
    frame.text(showing ? std::format("Tooltip up: {}", state->text)
                       : "Tooltip up: none",
               0, 372, 1144, 28, 17,
               {.name = "tooltip_style_up", .muted = true});

    div(context, mk(frame.root.ent()),
        frame.layout(0, 416, 1144, 260)
            .with_custom_background(frame.theme.surface)
            .with_corner_radius(12 * s)
            .with_debug_name("tooltip_style_document"));
    frame.text("harbour-ledger.txt", 236, 436, 500, 28, 20, {.bold = true});
    const std::array<const char *, 6> lines = {
        "The harbour office kept its ledger by hand long after the rest of "
        "the port had given in.",
        "Every tide got a line, and every line got a number, so a clerk "
        "could name a morning",
        "without describing it. Maren learned the numbers before she "
        "learned the names of",
        "the boats, and she trusted them more. A number could not be "
        "flattered or hurried.",
        "",
        "On the last day of November the ink froze in the well.",
    };
    for (size_t i = 0; i < lines.size(); i++)
      frame.text(lines[i], 236, 482 + static_cast<float>(i) * 30, 760, 28,
                 18,
                 {.muted = true,
                  .key = static_cast<int>(i),
                  .overflow = TextOverflow::Ellipsis});
  }
};

REGISTER_EXAMPLE_SCREEN(tooltip_style_lab, "System Demos",
                        "theme tooltip paint, with one widget override",
                        TooltipStyleLab)
