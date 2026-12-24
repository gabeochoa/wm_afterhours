#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <array>
#include <cmath>
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// One document wearing classic scrollbars: raised thumbs and arrow
// buttons over a sunken track, with the search's matches, the spell
// checker's errors and a bookmark painted into the track itself. The
// marks are stated in content pixels where their lines sit, so the
// track stays a map of the document however the view moves.
struct EditorScrollMarksLab : ScreenSystem<UIContext<InputAction>> {
  bool posed = false;

  static constexpr float LINE_H = 34.f;
  static constexpr std::array HITS{2, 5, 9, 14, 19, 24, 28, 35};
  static constexpr std::array ERRORS{7, 16, 26};
  static constexpr int BOOKMARK = 12;

  static constexpr std::array LINES{
      "The ferry left before the gulls had settled on the pilings.",
      "Mara counted the crates twice and still came up one short.",
      "By six the harbor lights were on, though the sky stayed pale.",
      "She wrote the count in pencil, in the margin of last week's list.",
      "The radio in the office played weather for a coast farther north.",
      "A harbor seal surfaced beside the fuel dock and watched her work.",
      "Nobody had swept the ramp since the storm took the awning down.",
      "The manifest listed seprate crates for the island and the mainland.",
      "Tomas arrived with coffee and the keys to the smaller boat.",
      "He said the harbor master wanted the channel markers checked.",
      "They cast off slowly, because the tide was doing most of the work.",
      "The first marker leaned, its number faded to a ghost of itself.",
      "Here the draft turns: Mara stops counting crates and starts "
      "counting people.",
      "The second marker had a gull's nest tucked inside its frame.",
      "From the water the harbor looked smaller than it felt on foot.",
      "Tomas knew every hull by the sound its rigging made at anchor.",
      "The logbook's last entry was dated tommorrow, in her own hand.",
      "The wind picked up just enough to make the flags useful again.",
      "A school group waved from the pier, all of them in yellow coats.",
      "The harbor ferry answered with two short blasts and a long one.",
      "Mara thought about the winter schedule and the people it stranded.",
      "The clinic boat came Tuesdays, weather permitting, which it rarely "
      "did.",
      "She could name the families who timed their lives to that crossing.",
      "The radio crackled: fog by evening, clearing before the first run.",
      "Back at the dock the harbor office smelled of diesel and paper.",
      "Tomas tied off with the knot his grandfather had taught everyone.",
      "The invoice adress was wrong again, and nobody seemed surprised.",
      "She fixed it in ink this time, so the correction would stay put.",
      "Evening brought the harbor lights up for real, one row at a time.",
      "The missing crate turned up under a tarp, exactly where she'd left "
      "it.",
      "She laughed loud enough that the seal came back to look.",
      "Tomorrow she would argue for the winter ferry at the town meeting.",
      "Tonight she wrote the argument down while it still sounded simple.",
      "The tide turned, and every boat in the basin swung with it.",
      "She locked the office and left the porch light on for the night crew.",
      "The last ferry crossed a black harbor under a sky full of stars.",
  };

  template <size_t N>
  static bool listed(const std::array<int, N> &lines, int line) {
    return std::find(lines.begin(), lines.end(), line) != lines.end();
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(context, entity, Theme{},
                              ScreenOptions{.bg_name = "editor_scroll_bg",
                                            .centered_stage = true,
                                            .stage_width = 1144,
                                            .lab_defaults = true});
    const float s = frame.s;
    const auto &theme = frame.theme;
    lab::header(frame, "Scrollbars that know the document",
                "Raised thumbs, arrow buttons and a sunken track that "
                "carries the document's marks.",
                {.title_name = "editor_scroll_title"});

    // The editor window. Both bars come from one ScrollbarStyle; the
    // end inset is the bar's own thickness, so neither bar runs under
    // the other and the corner stays empty the way classic chrome left
    // it.
    div(context, mk(frame.root.ent()),
        frame.layout(0, 140, 800, 540)
            .with_custom_background(theme.surface)
            .with_corner_radius(12 * s)
            .with_debug_name("editor_scroll_window"));
    frame.text("harbor-lights.md", 20, 154, 400, 30, 21,
               {.name = "editor_scroll_file", .bold = true});
    frame.text("8 matches for harbor", 560, 156, 220, 28, 18,
               {.name = "editor_scroll_matches",
                .muted = true,
                .alignment = TextAlignment::Right});

    std::vector<ScrollMark> marks;
    for (const int line : HITS)
      marks.push_back({static_cast<float>(line) * LINE_H * s, LINE_H * s,
                       theme.warning, Axis::Y});
    for (const int line : ERRORS)
      marks.push_back({static_cast<float>(line) * LINE_H * s, LINE_H * s,
                       theme.error, Axis::Y});
    marks.push_back({static_cast<float>(BOOKMARK) * LINE_H * s, LINE_H * s,
                     theme.primary, Axis::Y});

    auto view = div(
        context, mk(frame.root.ent()),
        frame.layout(16, 196, 768, 468)
            .with_custom_background(theme.background)
            .with_border(theme.control_border(), 1.f)
            .with_overflow(Overflow::Scroll)
            .with_no_wrap()
            .with_scrollbar(ScrollbarStyle{
                .thickness = pixels(22 * s),
                .min_thumb = pixels(32 * s),
                .track_color = theme.secondary,
                .thumb_color = theme.font_muted,
                .track_inset_end = pixels(22 * s),
                .bevel = BevelBorder{theme.font, theme.darkfont, 2.f,
                                     BevelStyle::Raised},
                .track_bevel = BevelBorder{theme.font, theme.darkfont, 1.f,
                                           BevelStyle::Sunken},
                .arrow_buttons = true,
                .arrow_step = pixels(2 * LINE_H * s),
                .arrow_color = theme.darkfont})
            .with_scroll_marks(marks)
            .with_debug_name("editor_scroll_view"));
    auto &scroll = view.ent().get<HasScrollView>();
    if (!posed) {
      // Mid-document, where a hit, an error and the bookmark are all
      // on screen and neither vertical arrow sits at its limit.
      scroll.scroll_to({0, 8 * LINE_H * s});
      posed = true;
    }
    for (size_t i = 0; i < LINES.size(); ++i) {
      const int line = static_cast<int>(i);
      auto row = ComponentConfig{}
                     .with_size({pixels(980 * s), pixels(LINE_H * s)})
                     .with_label(std::format("{:>2}   {}", line + 1, LINES[i]))
                     .with_font(frame.font, pixels(21 * s))
                     .with_custom_text_color(theme.font)
                     .with_alignment(TextAlignment::Left)
                     .with_text_inset(14 * s, 0)
                     .with_corner_radius(0)
                     .with_skip_grid_snap(true)
                     .with_debug_name(std::format("editor_scroll_line_{}", i));
      // The same state the marks report, washed into the line itself,
      // so a reader can check the track against the document.
      if (listed(HITS, line))
        row.with_custom_background(
            afterhours::colors::opacity_pct(theme.warning, 0.22f));
      else if (listed(ERRORS, line))
        row.with_custom_background(
            afterhours::colors::opacity_pct(theme.error, 0.20f));
      else if (line == BOOKMARK)
        row.with_custom_background(
            afterhours::colors::opacity_pct(theme.primary, 0.25f));
      else
        row.with_background(Theme::Usage::None);
      div(context, mk(view.ent(), line), row);
    }

    auto legend = lab::section(frame, {824, 140, 320, 252}, "In the track",
                               {.name = "editor_scroll_legend"});
    const std::array<std::pair<afterhours::Color, const char *>, 3> entries{{
        {theme.warning, "Search match  ·  8"},
        {theme.error, "Spelling error  ·  3"},
        {theme.primary, "Bookmark  ·  line 13"},
    }};
    for (size_t i = 0; i < entries.size(); ++i) {
      const float y = legend.y + 14 + static_cast<float>(i) * 42;
      div(context, mk(frame.root.ent(), static_cast<int>(i)),
          frame.layout(844, y + 4, 28, 12)
              .with_custom_background(entries[i].first)
              .with_ignore_pointer_events()
              .with_debug_name(std::format("editor_scroll_swatch_{}", i)));
      frame.text(entries[i].second, 888, y, 236, 28, 18,
                 {.key = static_cast<int>(i)});
    }
    frame.text("Marks sit where their lines sit, so scrolling moves the "
               "thumb past them instead of moving them.",
               844, legend.y + 150, 280, 60, 17, {.muted = true});

    auto position = lab::section(frame, {824, 412, 320, 268}, "Position",
                                 {.name = "editor_scroll_position_panel"});
    const int top_line = static_cast<int>(
        std::floor(scroll.scroll_offset.y / (LINE_H * s)) + 1);
    frame.text(std::format("Top line {} of {}", top_line, LINES.size()), 844,
               position.y + 16, 280, 32, 22,
               {.name = "editor_scroll_top_line", .bold = true});
    frame.text(std::format("Across {:.0f}px", scroll.scroll_offset.x / s),
               844, position.y + 56, 280, 28, 18,
               {.name = "editor_scroll_across", .muted = true});
    frame.text("An arrow steps two lines and repeats while you hold it. "
               "The wheel and the thumbs move the same view, and a press "
               "in the track lands on the mark you aimed at.",
               844, position.y + 108, 280, 110, 17, {.muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(editor_scroll_marks_lab, "System Demos",
                        "classic bevelled scrollbars whose track carries "
                        "search hits, errors and a bookmark",
                        EditorScrollMarksLab)
