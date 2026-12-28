#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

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

    const auto plain = [&](const char *text) {
      return TextSpan{text, theme.font};
    };
    const auto link = [&](const char *text) {
      return TextSpan{.text = text, .color = theme.accent,
                      .underline = rules, .decoration_color = warm};
    };
    const auto script = [](const char *text, TextBaseline where,
                           afterhours::Color color) {
      return TextSpan{.text = text, .color = color, .baseline = where};
    };
    const auto labelled = [&](ComponentConfig config,
                              std::vector<TextSpan> spans, float size,
                              TextOverflow overflow, float inset,
                              const std::string &name) {
      return config.with_styled_label(std::move(spans))
          .with_font("AtkinsonMock", pixels(size * s))
          .with_font_size(size * s)
          .with_custom_text_color(theme.font)
          .with_alignment(TextAlignment::Left)
          .with_text_overflow(overflow)
          .with_text_inset(inset, 0)
          .with_ignore_pointer_events()
          .with_debug_name(name);
    };
    const auto styled = [&](int id, std::vector<TextSpan> spans, float x,
                            float y, float w, float h, float size,
                            const std::string &name,
                            TextOverflow overflow = TextOverflow::Clip) {
      div(context, mk(frame.root.ent(), id),
          labelled(frame.layout(x, y, w, h), std::move(spans), size,
                   overflow, 0, name));
    };

    lab::section(frame, {48, 122, 700, 270}, "Links and prices  ·  #805",
                 {.name = "dec_rules_panel"});
    styled(10,
           {plain("Read the "), link("field guide"),
            plain(" before the crossing.")},
           72, 182, 640, 44, 28, "dec_link");
    frame.text("Accent text over a warm rule: the rule has its own colour.",
               72, 228, 640, 24, 16, {.muted = true});
    styled(11,
           {plain("Ferry fare "), TextSpan{.text = "$48", .color = theme.font_muted,
                     .strikethrough = rules},
            plain("  "),
            TextSpan{"$36", cool, afterhours::colors::FontWeight::Bold},
            plain(" today")},
           72, 268, 640, 44, 28, "dec_price");
    styled(12,
           {plain("One span can carry "),
            TextSpan{.text = "both rules", .color = theme.font,
                     .underline = rules, .strikethrough = rules},
            plain(", and a g descends through it.")},
           72, 324, 640, 44, 24, "dec_both");

    lab::section(frame, {764, 122, 468, 270}, "Scripts",
                 {.name = "dec_scripts_panel"});
    styled(20,
           {plain("H"),
            script("2", TextBaseline::Subscript, theme.font),
            plain("O   CO"),
            script("2", TextBaseline::Subscript, theme.font)},
           788, 178, 400, 56, 40, "dec_water");
    styled(21,
           {plain("E = mc"),
            script("2", TextBaseline::Superscript, theme.font),
            plain("   x"),
            script("2", TextBaseline::Superscript, theme.font),
            plain(" + y"),
            script("2", TextBaseline::Superscript, theme.font)},
           788, 240, 400, 56, 40, "dec_math");
    styled(22,
           {plain("The harbour"),
            script("1", TextBaseline::Superscript, theme.accent),
            plain(" opens at dawn.")},
           788, 312, 430, 40, 24, "dec_footnote");
    frame.text("Smaller real text, raised and lowered off the baseline.",
               788, 356, 430, 24, 15, {.muted = true});

    lab::section(frame, {48, 408, 700, 276}, "A link that wraps, one that's cut",
                 {.name = "dec_wrap_panel"});
    div(context, mk(frame.root.ent(), 30),
        labelled(ComponentConfig{}
                     .with_size({pixels(330 * s), Size{Dim::Text, 0.f, 1.f}})
                     .with_absolute_position(72 * s, 468 * s)
                     .with_background(Theme::Usage::None)
                     .with_corner_radius(0)
                     .with_skip_grid_snap(true),
                 {plain("Tickets live in the "),
                  link("harbour office field guide"),
                  plain(", past the old customs house.")},
                 24, TextOverflow::Wrap, 0, "dec_wrapped_link"));
    frame.text("A rule on each line the link occupies.", 72, 630, 330, 24,
               15, {.muted = true});
    styled(31,
           {plain("See "),
            link("the full harbour timetable and fare table")},
           440, 468, 280, 44, 24, "dec_cut_link", TextOverflow::Ellipsis);
    frame.text("Cut at 280px. The dots joined the run they were cut from, "
               "so they stay underlined.",
               440, 526, 280, 60, 15,
               {.muted = true, .overflow = TextOverflow::Wrap});
    styled(32,
           {plain("H"),
            script("2", TextBaseline::Subscript, theme.font),
            plain("O in a sentence long enough to wrap around the script "
                  "without moving it.")},
           440, 600, 280, 76, 19, "dec_wrapped_script", TextOverflow::Wrap);

    lab::section(frame, {764, 408, 468, 276}, "Measurement believes it",
                 {.name = "dec_measure_panel"});
    // Ellipsis when scripted: Clip's debug check measures joined plain text.
    const auto measured = [&](int id, std::vector<TextSpan> spans, float y,
                              const std::string &name, bool scripted) {
      return div(context, mk(frame.root.ent(), id),
                 labelled(ComponentConfig{}
                              .with_size({Size{Dim::Text}, pixels(48 * s)})
                              .with_absolute_position(788 * s, y * s)
                              .with_custom_background(theme.raised_surface())
                              .with_corner_radius(6 * s)
                              .with_skip_grid_snap(true),
                          std::move(spans), 34,
                          scripted ? TextOverflow::Ellipsis
                                   : TextOverflow::Clip,
                          8 * s, name));
    };
    frame.text("Flat", 788, 462, 200, 24, 16, {.muted = true});
    auto flat = measured(40, {plain("H2O + x2")}, 490, "dec_flat", false);
    frame.text("Scripts", 788, 554, 200, 24, 16, {.muted = true});
    auto scripts = measured(
        41,
        {plain("H"),
         script("2", TextBaseline::Subscript, theme.font),
         plain("O + x"),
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
