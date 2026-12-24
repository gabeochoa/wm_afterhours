#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <array>
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// afterhours #805: a span can say it's a link, a struck price, or a
// script, and measurement believes the script half. The specimens are
// sentences a ferry app would actually set, because rules that only look
// right on one word aren't the claim -- a wrapped link needs a rule on
// each line, and a cut one keeps its dots underlined.
struct TextDecorationsLab : ScreenSystem<UIContext<InputAction>> {
  bool rules = true;

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto theme = Theme{};
    apply_wm_defaults(theme);
    auto frame = begin_screen(
        context, entity, theme,
        ScreenOptions{.bg_name = "text_decorations_bg",
                      .text_overflow = TextOverflow::Clip,
                      .lab_defaults = true});
    const float s = frame.s;
    const auto warm = afterhours::colors::lighten(theme.warning, 0.35f);
    const auto cool = afterhours::colors::lighten(theme.success, 0.40f);
    const auto action = lab::header(
        frame, "Text decorations",
        "Rules and scripts on spans, with measurement that believes the "
        "scripts.",
        {.title_name = "text_decorations_title",
         .x = 48, .y = 18, .w = 1184, .h = 88, .title_w = 900,
         .action_w = 180});
    if (frame.button(rules ? "Rules: on" : "Rules: off", action.x, action.y,
                     action.w, {.name = "dec_rules", .height = 42}))
      rules = !rules;

    const auto span = [&](const char *text, afterhours::Color color) {
      return TextSpan{text, color};
    };
    const auto link = [&](const char *text) {
      TextSpan out{text, theme.accent};
      out.underline = rules;
      out.decoration_color = warm;
      return out;
    };
    const auto struck = [&](const char *text, afterhours::Color color) {
      TextSpan out{text, color};
      out.strikethrough = rules;
      return out;
    };
    const auto script = [](const char *text, TextBaseline where,
                           afterhours::Color color) {
      TextSpan out{text, color};
      out.baseline = where;
      return out;
    };
    const auto styled = [&](int id, std::vector<TextSpan> spans, float x,
                            float y, float w, float h, float size,
                            const std::string &name,
                            TextOverflow overflow = TextOverflow::Clip) {
      div(context, mk(frame.root.ent(), id),
          frame.layout(x, y, w, h)
              .with_styled_label(std::move(spans))
              .with_font("AtkinsonMock", pixels(size * s))
              .with_font_size(size * s)
              .with_custom_text_color(theme.font)
              .with_alignment(TextAlignment::Left)
              .with_text_overflow(overflow)
              .with_text_inset(0, 0)
              .with_ignore_pointer_events()
              .with_debug_name(name));
    };

    // --- rules in sentences ----------------------------------------------
    lab::section(frame, {48, 122, 700, 270}, "Links and prices  ·  #805",
                 {.name = "dec_rules_panel"});
    styled(10,
           {span("Read the ", theme.font), link("field guide"),
            span(" before the crossing.", theme.font)},
           72, 182, 640, 44, 28, "dec_link");
    frame.text("Accent text over a warm rule: the rule has its own colour.",
               72, 228, 640, 24, 16, {.muted = true});
    styled(11,
           {span("Ferry fare ", theme.font), struck("$48", theme.font_muted),
            span("  ", theme.font),
            TextSpan{"$36", cool, afterhours::colors::FontWeight::Bold},
            span(" today", theme.font)},
           72, 268, 640, 44, 28, "dec_price");
    TextSpan both{"both rules", theme.font};
    both.underline = rules;
    both.strikethrough = rules;
    styled(12,
           {span("One span can carry ", theme.font), both,
            span(", and a g descends through it.", theme.font)},
           72, 324, 640, 44, 24, "dec_both");

    // --- scripts ----------------------------------------------------------
    lab::section(frame, {764, 122, 468, 270}, "Scripts",
                 {.name = "dec_scripts_panel"});
    styled(20,
           {span("H", theme.font),
            script("2", TextBaseline::Subscript, theme.font),
            span("O   CO", theme.font),
            script("2", TextBaseline::Subscript, theme.font)},
           788, 178, 400, 56, 40, "dec_water");
    styled(21,
           {span("E = mc", theme.font),
            script("2", TextBaseline::Superscript, theme.font),
            span("   x", theme.font),
            script("2", TextBaseline::Superscript, theme.font),
            span(" + y", theme.font),
            script("2", TextBaseline::Superscript, theme.font)},
           788, 240, 400, 56, 40, "dec_math");
    styled(22,
           {span("The harbour", theme.font),
            script("1", TextBaseline::Superscript, theme.accent),
            span(" opens at dawn.", theme.font)},
           788, 312, 430, 40, 24, "dec_footnote");
    frame.text("Smaller real text, raised and lowered off the baseline.",
               788, 356, 430, 24, 15, {.muted = true});

    // --- wrapped and cut --------------------------------------------------
    lab::section(frame, {48, 408, 700, 276}, "A link that wraps, one that's cut",
                 {.name = "dec_wrap_panel"});
    div(context, mk(frame.root.ent(), 30),
        ComponentConfig{}
            .with_size({pixels(330 * s), Size{Dim::Text, 0.f, 1.f}})
            .with_absolute_position(72 * s, 468 * s)
            .with_background(Theme::Usage::None)
            .with_corner_radius(0)
            .with_skip_grid_snap(true)
            .with_styled_label(
                {span("Tickets live in the ", theme.font),
                 link("harbour office field guide"),
                 span(", past the old customs house.", theme.font)})
            .with_font("AtkinsonMock", pixels(24 * s))
            .with_font_size(24 * s)
            .with_custom_text_color(theme.font)
            .with_alignment(TextAlignment::Left)
            .with_text_overflow(TextOverflow::Wrap)
            .with_text_inset(0, 0)
            .with_ignore_pointer_events()
            .with_debug_name("dec_wrapped_link"));
    frame.text("A rule on each line the link occupies.", 72, 630, 330, 24,
               15, {.muted = true});
    styled(31,
           {span("See ", theme.font),
            link("the full harbour timetable and fare table")},
           440, 468, 280, 44, 24, "dec_cut_link", TextOverflow::Ellipsis);
    frame.text("Cut at 280px. The dots joined the run they were cut from, "
               "so they stay underlined.",
               440, 526, 280, 60, 15,
               {.muted = true, .overflow = TextOverflow::Wrap});
    styled(32,
           {span("H", theme.font),
            script("2", TextBaseline::Subscript, theme.font),
            span("O in a sentence long enough to wrap around the script "
                 "without moving it.",
                 theme.font)},
           440, 600, 280, 76, 19, "dec_wrapped_script", TextOverflow::Wrap);

    // --- measurement -------------------------------------------------------
    lab::section(frame, {764, 408, 468, 276}, "Measurement believes it",
                 {.name = "dec_measure_panel"});
    const auto measured = [&](int id, std::vector<TextSpan> spans, float y,
                              const std::string &name, bool scripted) {
      return div(context, mk(frame.root.ent(), id),
                 ComponentConfig{}
                     .with_size({Size{Dim::Text}, pixels(48 * s)})
                     .with_absolute_position(788 * s, y * s)
                     .with_custom_background(theme.raised_surface())
                     .with_corner_radius(6 * s)
                     .with_skip_grid_snap(true)
                     .with_styled_label(std::move(spans))
                     .with_font("AtkinsonMock", pixels(34 * s))
                     .with_font_size(34 * s)
                     .with_custom_text_color(theme.font)
                     .with_alignment(TextAlignment::Left)
                     // The debug overflow check still measures the joined
                     // plain text, so a scripted box that fits gets marked
                     // red. Ellipsis asks the span-aware path.
                     .with_text_overflow(scripted ? TextOverflow::Ellipsis
                                                   : TextOverflow::Clip)
                     .with_text_inset(8 * s, 0)
                     .with_ignore_pointer_events()
                     .with_debug_name(name));
    };
    frame.text("Flat", 788, 462, 200, 24, 16, {.muted = true});
    auto flat = measured(40, {span("H2O + x2", theme.font)}, 490, "dec_flat", false);
    frame.text("Scripts", 788, 554, 200, 24, 16, {.muted = true});
    auto scripts = measured(
        41,
        {span("H", theme.font),
         script("2", TextBaseline::Subscript, theme.font),
         span("O + x", theme.font),
         script("2", TextBaseline::Superscript, theme.font)},
        582, "dec_scripted", true);
    frame.text(std::format("The scripted box is {:.0f}px against {:.0f}px "
                           "flat, at 720p.",
                           scripts.cmp().rect().width / s,
                           flat.cmp().rect().width / s),
               788, 646, 430, 24, 15,
               {.name = "dec_measure_readout", .muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(text_decorations_lab, "System Demos",
                        "underlined and struck spans, super- and subscripts, "
                        "and measurement that believes them",
                        TextDecorationsLab)
