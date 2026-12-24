#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <array>
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// afterhours #817, drawn as the transcript it was for. Each bubble asks
// the cache once and then has every answer it needs: how big the bubble
// is before the bubble exists, where a found word landed, which byte a
// click aimed at. The geometry panel paints the stored boxes themselves,
// because that's the part a caller can't get from a label.
struct PreparedTextLab : ScreenSystem<UIContext<InputAction>> {
  PreparedTextCache cache{8};
  bool narrow = false;
  size_t caret = 0;
  int repeat_hits = -1;
  int repeat_misses = 0;
  std::string caret_note = "Click the long bubble";

  static constexpr std::array<const char *, 6> MESSAGES{{
      "The harbour light is on.",
      "Ferry leaves at dawn, so be at the harbour gate five minutes "
      "early and bring the field guide.",
      "Got it — tickets too?",
      "Tickets live in the harbour office. The crossing takes forty "
      "minutes when the tide is with us.",
      "The guide says the harbour office opens at six, so we can buy "
      "them there.",
      "Then we have time for coffee.",
  }};

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto theme = Theme{};
    apply_wm_defaults(theme);
    auto frame = begin_screen(
        context, entity, theme,
        ScreenOptions{.bg_name = "prepared_text_bg",
                      .text_overflow = TextOverflow::Clip,
                      .lab_defaults = true});
    const float s = frame.s;
    auto *fonts = afterhours::EntityHelper::get_singleton_cmp<FontManager>();
    const auto action = lab::header(
        frame, "Prepared text",
        "A layout measured once and kept: bubble sizes, find bands and a "
        "caret all read the same stored boxes.",
        {.title_name = "prepared_text_title",
         .x = 48, .y = 18, .w = 1184, .h = 88, .title_w = 980,
         .action_w = 190});
    if (frame.button(narrow ? "Wide column" : "Narrow column", action.x,
                     action.y, action.w,
                     {.name = "prep_width", .height = 42}))
      narrow = !narrow;
    if (!fonts)
      return;

    const float column = (narrow ? 300.f : 430.f) * s;
    const auto prepare = [&](const char *text, float width, float size) {
      PreparedTextRequest request;
      request.text = text;
      request.width = width;
      request.font = "AtkinsonMock";
      request.font_size = size * s;
      request.color = theme.font;
      request.overflow = TextOverflow::Wrap;
      request.inset = Vector2Type{0.f, 0.f};
      // Copied out of the cache: a row keeps its own layout, and the
      // draw closures below outlive this call either way.
      return cache.prepare(*fonts, request);
    };

    lab::section(frame, {48, 122, 700, 562}, "Bubbles sized by their layout  ·  #817",
                 {.name = "prep_bubbles_panel"});
    float y = 182;
    PreparedText long_message;
    float long_x = 0, long_y = 0;
    for (size_t i = 0; i < MESSAGES.size(); ++i) {
      const PreparedText text = prepare(MESSAGES[i], column, 20);
      const auto size = text.laid_out_size();
      const float bubble_w = size.x / s + 32;
      const float bubble_h = size.y / s + 24;
      const bool mine = i % 2 == 1;
      const float x = mine ? 724 - bubble_w : 72.f;
      // The find band for every "harbour", straight from rects_for().
      std::vector<RectangleType> bands;
      for (size_t at = text.source.find("harbour"); at != std::string::npos;
           at = text.source.find("harbour", at + 1)) {
        auto rects = text.rects_for(at, at + 7, {16 * s, 12 * s});
        bands.insert(bands.end(), rects.begin(), rects.end());
      }
      auto band_color = theme.accent;
      band_color.a = 80;
      const bool is_long = i == 1;
      if (is_long) {
        long_message = text;
        long_x = x;
        long_y = y;
      }
      auto bubble = button(
          context, mk(frame.root.ent(), 10 + static_cast<int>(i)),
          frame.layout(x, y, bubble_w, bubble_h)
              .with_custom_background(mine ? theme.secondary
                                           : theme.raised_surface())
              .with_border(theme.control_border(), 1.f)
              .with_corner_radius(14 * s)
              .with_on_draw_fg([fonts, text, bands, band_color, s, is_long,
                                caret = caret,
                                caret_color = theme.accent](
                                   RectangleType r) {
                for (auto band : bands) {
                  band.x += r.x;
                  band.y += r.y;
                  afterhours::draw_rectangle(band, band_color);
                }
                draw_prepared_text(*fonts, text, {r.x + 16 * s, r.y + 12 * s});
                if (is_long && caret > 0) {
                  const auto at = text.rects_for(
                      caret - 1, caret, {r.x + 16 * s, r.y + 12 * s});
                  if (!at.empty())
                    afterhours::draw_rectangle(
                        {at.back().x + at.back().width, at.back().y, 2 * s,
                         at.back().height},
                        caret_color);
                }
              })
              .with_debug_name(std::format("prep_bubble_{}", i)));
      if (bubble && is_long) {
        const Vector2Type local{
            afterhours::input::get_mouse_position().x - (long_x + 16) * s,
            afterhours::input::get_mouse_position().y - (long_y + 12) * s};
        caret = long_message.byte_offset_at(local);
        caret_note = std::format("Caret: byte {} of {}", caret,
                                 long_message.source.size());
      }
      y += bubble_h + 18;
    }
    if (repeat_hits < 0) {
      const auto before_hits = cache.hits();
      const auto before_misses = cache.misses();
      prepare(MESSAGES[0], column, 20);
      repeat_hits = static_cast<int>(cache.hits() - before_hits);
      repeat_misses = static_cast<int>(cache.misses() - before_misses);
    }
    frame.text(std::format("Cache keeps {} layouts; asking again is {} hit, "
                           "{} misses.",
                           cache.size(), repeat_hits, repeat_misses),
               72, 652, 640, 24, 15,
               {.name = "prep_cache_readout", .muted = true});

    // --- the stored geometry ----------------------------------------------
    lab::section(frame, {764, 122, 468, 562}, "The boxes it hands back",
                 {.name = "prep_geometry_panel"});
    const PreparedText sample =
        prepare("Graphemés line up in their boxes", 300 * s, 27);
    auto line_color = theme.accent;
    auto glyph_color = theme.control_border();
    div(context, mk(frame.root.ent(), 100),
        frame.layout(788, 186, 420, 112)
            .with_custom_background(theme.raised_surface())
            .with_corner_radius(8 * s)
            .with_on_draw_fg([fonts, sample, line_color, glyph_color, s](
                                 RectangleType r) {
              const Vector2Type origin{r.x + 16 * s, r.y + 16 * s};
              for (const auto &line : sample.lines) {
                afterhours::draw_rectangle_lines(
                    {origin.x + line.rect.x, origin.y + line.rect.y,
                     line.rect.width, line.rect.height},
                    line_color);
                for (const auto &glyph : line.glyphs)
                  afterhours::draw_rectangle_lines(
                      {origin.x + glyph.x, origin.y + line.rect.y,
                       glyph.width, line.rect.height},
                      glyph_color);
              }
              draw_prepared_text(*fonts, sample, origin);
            })
            .with_ignore_pointer_events()
            .with_debug_name("prep_boxes"));
    size_t glyphs = 0;
    for (const auto &line : sample.lines)
      glyphs += line.glyphs.size();
    frame.text(std::format("{} lines, {} grapheme boxes. The accented "
                           "letter is one box.",
                           sample.line_count(), glyphs),
               788, 308, 420, 24, 15,
               {.name = "prep_boxes_readout", .muted = true});

    // A box too short for its text still reports the height it wanted.
    PreparedTextRequest short_request;
    short_request.text =
        "Every line counts, including the ones a short box dropped, "
        "because a list asks how much room a message wants before it "
        "knows the box it will get, and the answer shouldn't shrink to "
        "fit a row that hasn't been sized yet.";
    short_request.width = 380 * s;
    short_request.height = 44 * s;
    short_request.font = "AtkinsonMock";
    short_request.font_size = 19 * s;
    short_request.color = theme.font;
    short_request.overflow = TextOverflow::Wrap;
    short_request.inset = Vector2Type{0.f, 0.f};
    const PreparedText dropped =
        cache.prepare(*fonts, short_request);
    size_t drawn = 0;
    for (const auto &line : dropped.lines)
      drawn += line.drawn ? 1 : 0;
    div(context, mk(frame.root.ent(), 101),
        frame.layout(788, 344, 412, 84)
            .with_custom_background(theme.raised_surface())
            .with_corner_radius(8 * s)
            .with_on_draw_fg([fonts, dropped, s](RectangleType r) {
              draw_prepared_text(*fonts, dropped, {r.x + 16 * s, r.y + 16 * s});
            })
            .with_ignore_pointer_events()
            .with_debug_name("prep_dropped"));
    frame.text(std::format("A 44px box drew {} of {} lines; it wants "
                           "{:.0f}px.",
                           drawn, dropped.line_count(),
                           dropped.laid_out_height() / s),
               788, 438, 420, 24, 15,
               {.name = "prep_dropped_readout", .muted = true});

    // The same stored layout, drawn again somewhere else at no cost.
    div(context, mk(frame.root.ent(), 102),
        frame.layout(788, 482, 420, 86)
            .with_background(Theme::Usage::None)
            .with_on_draw_fg([fonts, sample, s](RectangleType r) {
              draw_prepared_text(*fonts, sample, {r.x, r.y + 8 * s});
            })
            .with_ignore_pointer_events()
            .with_debug_name("prep_again"));
    frame.text("Drawn again from the stored copy, not laid out again.", 788,
               576, 420, 24, 15, {.muted = true});
    frame.text(caret_note, 788, 640, 420, 24, 16,
               {.name = "prep_caret", .muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(prepared_text_lab, "System Demos",
                        "prepared text layouts sizing chat bubbles, with "
                        "find bands, carets and grapheme boxes",
                        PreparedTextLab)
