#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include "../../plugins/screen_kit/text_lab_fonts.h"
#include <afterhours/src/plugins/ui/text_input/text_input.h>
#include <afterhours/src/plugins/ui/text_unit_motion.h>
#include <array>
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// afterhours #839 and #819 on faces WM ships: Japanese, Thai and Korean
// from the declared table, no devanagari or emoji, because WM has no face
// for either and a box would prove nothing. Thai draws unshaped here, the
// way the library draws it everywhere; the editing still keeps its marks
// whole, which is the part under test.
struct UnicodeEditingLab : ScreenSystem<UIContext<InputAction>> {
  std::string ideographs = "設定の画面";
  std::string kana = "ひらがなカタカナ";
  std::string capped = "あいう";
  std::string thai = "xที่";
  int fare = 1240;
  bool prefix = false;
  bool cleared = false;

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    text_lab_fonts::ensure_loaded();
    auto theme = Theme{};
    apply_wm_defaults(theme);
    auto frame = begin_screen(
        context, entity, theme,
        ScreenOptions{.bg_name = "unicode_editing_bg",
                      .text_overflow = TextOverflow::Clip,
                      .lab_defaults = true});
    const float s = frame.s;
    auto *fonts = afterhours::EntityHelper::get_singleton_cmp<FontManager>();
    lab::header(frame, "Unicode editing",
                "Line breaks and word stops by script, graphemes under "
                "the caret, and text that only moves what changed.",
                {.title_name = "unicode_editing_title",
                 .x = 48, .y = 18, .w = 1184, .h = 88, .title_w = 1100});

    // --- #839 wrapping --------------------------------------------------
    lab::section(frame, {48, 122, 760, 250}, "Lines break where the script allows  ·  #839",
                 {.name = "ue_wrap_panel"});
    const auto wrapped = [&](int id, const std::string &label, float x,
                             float w, const std::string &font, float size,
                             const std::string &name) {
      div(context, mk(frame.root.ent(), id + 500),
          frame.layout(x - 10, 196, w + 20, 118)
              .with_custom_background(theme.raised_surface())
              .with_corner_radius(8 * s)
              .with_ignore_pointer_events());
      // Dim::Text height, so the e2e can hold the line count.
      div(context, mk(frame.root.ent(), id),
          ComponentConfig{}
              .with_size({pixels(w * s), Size{Dim::Text, 0.f, 1.f}})
              .with_absolute_position(x * s, 204 * s)
              .with_background(Theme::Usage::None)
              .with_corner_radius(0)
              .with_skip_grid_snap(true)
              .with_label(label)
              .with_font(font, pixels(size * s))
              .with_font_size(size * s)
              .with_custom_text_color(theme.font)
              .with_alignment(TextAlignment::Left)
              .with_text_overflow(TextOverflow::Wrap)
              .with_text_inset(0, 0)
              .with_ignore_pointer_events()
              .with_debug_name(name));
    };
    frame.text("Japanese", 72, 170, 240, 24, 17, {.muted = true});
    wrapped(10,
            "設定の画面では文字の大きさを選べます。閉じる句読点は行の頭に来"
            "ません。",
            72, 252, text_lab_fonts::JAPANESE, 22, "ue_wrap_japanese");
    frame.text("Thai, breaks at U+200B", 356, 170, 220, 24, 17,
               {.muted = true});
    wrapped(11, "คลิกที่\u200Bแตงโมเพื่อ\u200Bกลับบ้าน\u200Bอีกครั้ง", 356, 190,
            text_lab_fonts::THAI, 24, "ue_wrap_thai");
    frame.text("A no-break space", 578, 170, 200, 24, 17, {.muted = true});
    wrapped(12,
            "The ferry runs 10\u00A0km past the well-known headland, then "
            "turns for home.",
            578, 200, "AtkinsonMock", 19, "ue_wrap_english");
    frame.text("CJK breaks between characters. Closing punctuation never "
               "opens a line, and 10 km stays together.",
               72, 330, 700, 24, 16, {.muted = true});

    // --- #839 word stops as chips ---------------------------------------
    lab::section(frame, {824, 122, 408, 250}, "Where a word stops",
                 {.name = "ue_words_panel"});
    const std::array<std::pair<const char *, const char *>, 4> word_rows{{
        {"設定の画面", text_lab_fonts::JAPANESE},
        {"ひらがなカタカナ", text_lab_fonts::JAPANESE},
        {"don't pay 3.14", "AtkinsonMock"},
        {"설정 화면에서", text_lab_fonts::KOREAN},
    }};
    int chip_id = 100;
    for (size_t row = 0; row < word_rows.size(); ++row) {
      float x = 848;
      const float y = 172 + static_cast<float>(row) * 44;
      size_t shown = 0;
      for (const auto &seg : split_word_segments(word_rows[row].first)) {
        const std::string piece = std::string(word_rows[row].first)
                                      .substr(seg.begin, seg.end - seg.begin);
        if (!seg.word)
          continue;
        const float text_w =
            fonts ? afterhours::measure_text(
                        fonts->get_font(word_rows[row].second), piece.c_str(),
                        20 * s, 1.f)
                        .x / s
                  : 40;
        const float w = text_w + 20;
        div(context, mk(frame.root.ent(), chip_id++),
            frame.layout(x, y, w, 36)
                .with_custom_background(theme.raised_surface())
                .with_border(theme.control_border(), 1.f)
                .with_corner_radius(8 * s)
                .with_label(piece)
                .with_font(word_rows[row].second, pixels(20 * s))
                .with_custom_text_color(theme.font)
                .with_alignment(TextAlignment::Center)
                .with_text_inset(0, 0)
                .with_ignore_pointer_events()
                .with_debug_name(std::format("ue_word_{}_{}", row, shown)));
        x += w + 8;
        ++shown;
      }
    }
    frame.text("Ideographs one at a time; kana and don't hold together.",
               848, 342, 370, 24, 15, {.muted = true});

    // --- #839 editing ----------------------------------------------------
    lab::section(frame, {48, 388, 640, 296}, "Editing by grapheme  ·  #839",
                 {.name = "ue_edit_panel"});
    const auto field = [&](int id, std::string &value, float y,
                           const std::string &font, const std::string &name,
                           const std::string &note) {
      auto result = text_input(
          context, mk(frame.root.ent(), id), value,
          frame.layout(72, y, 280, 44)
              .with_font(font, pixels(22 * s))
              .with_custom_background(theme.raised_surface())
              .with_border(theme.control_border(), 1.f)
              .with_corner_radius(8 * s)
              .with_debug_name(name));
      frame.text(note, 372, y + 10, 300, 24, 16,
                 {.muted = true, .key = id + 50});
      return result;
    };
    auto first = field(200, ideographs, 444, text_lab_fonts::JAPANESE,
                       "ue_ideographs", "Alt+Right: one ideograph a stop");
    field(201, kana, 502, text_lab_fonts::JAPANESE, "ue_kana",
          "Alt+Right: the hiragana run, then katakana");
    text_input(context, mk(frame.root.ent(), 202), capped,
               frame.layout(72, 560, 280, 44)
                   .with_font(text_lab_fonts::JAPANESE, pixels(22 * s))
                   .with_custom_background(theme.raised_surface())
                   .with_border(theme.control_border(), 1.f)
                   .with_corner_radius(8 * s)
                   .with_max_length(6)
                   .with_debug_name("ue_capped"));
    frame.text("Six codepoints, not six bytes", 372, 570, 300, 24, 16,
               {.muted = true});
    field(203, thai, 618, text_lab_fonts::THAI, "ue_thai",
          "Backspace: the whole Thai grapheme");
    const size_t caret =
        first.ent().get<afterhours::text_input::HasTextInputState>()
            .cursor_position;
    frame.text(std::format("First field caret: byte {} of {}", caret,
                           ideographs.size()),
               372, 444 - 28, 300, 22, 15,
               {.name = "ue_caret", .muted = true});

    // --- #819 only changed units move ------------------------------------
    lab::section(frame, {704, 388, 528, 296}, "Only what changed moves  ·  #819",
                 {.name = "ue_motion_panel"});
    const std::string line =
        cleared ? ""
                : std::format("{}harbour fare {} credits",
                              prefix ? "today " : "", fare);
    TextUnitMotion motion;
    motion.unit = TextUnit::Word;
    motion.from_y = 16.f;
    motion.duration = 0.85f;
    motion.stagger = 0.07f;
    motion.max_total = 1.f;
    auto moving = div(context, mk(frame.root.ent(), 300),
                      frame.layout(728, 452, 480, 52)
                          .with_label(line)
                          .with_font("AtkinsonMock", pixels(30 * s))
                          .with_custom_text_color(theme.font)
                          .with_alignment(TextAlignment::Left)
                          .with_text_inset(0, 0)
                          .with_unit_motion(motion)
                          .with_ignore_pointer_events()
                          .with_debug_name("ue_motion_line"));
    TextUnitMotion spring;
    spring.unit = TextUnit::Char;
    spring.from_y = 12.f;
    spring.stagger = 0.03f;
    spring.mode = afterhours::motion::Spring::bouncy();
    div(context, mk(frame.root.ent(), 301),
        frame.layout(728, 512, 480, 36)
            .with_label(cleared ? "" : std::format("spring: {}", fare))
            .with_font("AtkinsonMock", pixels(22 * s))
            .with_custom_text_color(theme.accent)
            .with_alignment(TextAlignment::Left)
            .with_text_inset(0, 0)
            .with_unit_motion(spring)
            .with_ignore_pointer_events()
            .with_debug_name("ue_motion_spring"));

    std::string leaving = "nothing leaving";
    if (moving.ent().has<HasTextUnitMotion>()) {
      const auto &exits = moving.ent().get<HasTextUnitMotion>().exits;
      if (!exits.empty()) {
        leaving = "leaving:";
        for (const auto &exit : exits)
          leaving += " " + exit.text;
      }
    }
    frame.text(std::format("{}  ·  {}", leaving,
                           text_units_active(moving.ent()) ? "in flight"
                                                           : "settled"),
               728, 556, 480, 24, 16,
               {.name = "ue_motion_state", .muted = true});

    if (frame.button(prefix ? "Drop today" : "Insert today", 728, 592, 150,
                     {.name = "ue_insert", .height = 42})) {
      prefix = !prefix;
      cleared = false;
    }
    if (frame.button("Change fare", 890, 592, 140,
                     {.name = "ue_fare", .height = 42})) {
      fare = fare == 1240 ? 1860 : 1240;
      cleared = false;
    }
    if (frame.button(cleared ? "Restore" : "Clear", 1042, 592, 110,
                     {.name = "ue_clear", .height = 42}))
      cleared = !cleared;
    frame.text(std::format("2,000 characters start within {:.1f}s, not 80s.",
                           stagger_delay(1999, 2000, 0.04f,
                                         StaggerOrder::Forward, 0, 1.f)),
               728, 648, 480, 24, 16,
               {.name = "ue_stagger_cap", .muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(unicode_editing_lab, "System Demos",
                        "line breaks, word stops and grapheme editing in "
                        "Japanese, Thai and Korean, plus diffed text motion",
                        UnicodeEditingLab)
