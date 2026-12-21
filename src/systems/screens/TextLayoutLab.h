#pragma once

#include "../../external.h"
#include "../../input_mapping.h"
#include "../../plugins/screen_kit/screen_scaffold.h"
#include "../../theme_presets.h"
#include "../ExampleScreenRegistry.h"
#include "../shapes.h"
#include <afterhours/ah.h>
#include <array>
#include <string>
#include <utility>
#include <vector>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// text_rects(): byte ranges answered by the layout the renderer drew.
// Every band below is painted from those rects in on_draw_bg, so a phrase
// split by a wrap, a bold run and a right-aligned line all hug their
// glyphs without this screen knowing an inset or a line pitch.
struct TextLayoutLab : ScreenSystem<UIContext<InputAction>> {
  int term_index = 0;
  size_t find_rect_count = 0;
  size_t styled_rect_count = 0;
  size_t ellipsis_rect_count = 0;
  size_t cut_rect_count = 0;

  using Range = std::pair<size_t, size_t>;

  static std::vector<Range> ranges_for(const std::string &text,
                                       const std::string &term) {
    std::vector<Range> out;
    for (size_t at = text.find(term); at != std::string::npos;
         at = text.find(term, at + term.size()))
      out.emplace_back(at, at + term.size());
    return out;
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto theme = Theme{};
    apply_wm_defaults(theme);
    auto frame = begin_screen(context, entity, theme,
                              ScreenOptions{.bg_name = "text_layout_bg"});
    const float s = frame.s;
    UIStylingDefaults::get().set_grid_snapping(false);
    UIStylingDefaults::get().set_default_font("AtkinsonMock", pixels(20 * s));

    auto band = theme.warning;
    band.a = 170;

    auto text = [&](int id, const std::string &label, float x, float y,
                    float w, float h, float size,
                    const std::string &name = "", bool muted = false,
                    bool bold = false) {
      auto config = frame.layout(x, y, w, h)
                        .with_label(label)
                        .with_font("AtkinsonMock", pixels(size * s))
                        .with_custom_text_color(muted ? theme.font_muted
                                                      : theme.font)
                        .with_text_overflow(TextOverflow::Wrap)
                        .with_ignore_pointer_events()
                        .with_debug_name(name);
      if (bold)
        config.with_font_weight(afterhours::colors::FontWeight::Bold);
      return div(context, mk(frame.root.ent(), id), config);
    };
    auto card = [&](int id, float x, float y, float w, float h,
                    const std::string &name) {
      return div(context, mk(frame.root.ent(), id),
                 shapes::card(theme)
                     .with_size({pixels(w * s), pixels(h * s)})
                     .with_absolute_position(x * s, y * s)
                     .with_corner_radius(12 * s)
                     .with_ignore_pointer_events()
                     .with_debug_name(name));
    };
    // The count is written at draw time and read next frame: text_rects()
    // wants a laid-out entity, and building is before layout.
    auto paint = [band](ElementResult &result,
                              std::vector<Range> ranges,
                              size_t *count = nullptr) {
      const auto id = result.ent().id;
      result.ent().addComponentIfMissing<HasOnDraw>().bg =
          [id, ranges, band, count](RectangleType) {
            auto found = UICollectionHolder::getEntityForID(id);
            if (!found.valid())
              return;
            size_t total = 0;
            for (const auto &[begin, end] : ranges) {
              const auto rects = text_rects(found.asE(), begin, end);
              total += rects.size();
              for (const auto &rect : rects)
                afterhours::draw_rectangle(rect, band);
            }
            if (count)
              *count = total;
          };
    };

    text(0, "Text layout", 48, 24, 700, 42, 32, "text_layout_title", false,
         true);

    text(1, "Find", 48, 84, 300, 30, 20, "", false, true);
    text(2, "Styled runs", 680, 84, 300, 30, 20, "", false, true);
    card(3, 48, 120, 600, 308, "text_layout_find_panel");
    card(4, 680, 120, 552, 308, "text_layout_styled_panel");

    static constexpr std::array<const char *, 3> terms{
        {"migration landed", "north gate", "market"}};
    static constexpr std::array<float, 3> term_x{{72.f, 284.f, 436.f}};
    static constexpr std::array<float, 3> term_w{{196.f, 136.f, 104.f}};
    for (int i = 0; i < 3; ++i) {
      if (button(context, mk(frame.root.ent(), 10 + i),
                 frame.layout(term_x[static_cast<size_t>(i)], 140,
                              term_w[static_cast<size_t>(i)], 36)
                     .with_label(terms[static_cast<size_t>(i)])
                     .with_font("AtkinsonMock", pixels(17 * s))
                     .with_background(term_index == i
                                          ? Theme::Usage::Primary
                                          : Theme::Usage::Secondary)
                     .with_corner_radius(8 * s)
                     .with_debug_name("text_layout_term_" +
                                      std::to_string(i))))
        term_index = i;
    }

    const std::string message =
        "We checked the north gate twice before the migration landed, then "
        "walked the market road home. By noon the migration landed in the "
        "second village too, and the north gate crew had already chalked "
        "the new map beside the market bell.";
    auto found = div(context, mk(frame.root.ent(), 20),
                     frame.layout(72, 200, 552, 176)
                         .with_label(message)
                         .with_font("AtkinsonMock", pixels(24 * s))
                         .with_line_height(pixels(34 * s))
                         .with_custom_text_color(theme.font)
                         .with_text_overflow(TextOverflow::Wrap)
                         .with_ignore_pointer_events()
                         .with_debug_name("text_layout_message"));
    const auto matches =
        ranges_for(message, terms[static_cast<size_t>(term_index)]);
    paint(found, matches, &find_rect_count);
    text(21,
         fmt::format("{} matches / {} rects", matches.size(),
                     find_rect_count),
         72, 388, 420, 24, 17, "text_layout_find_count", true);

    const std::string before = "The crew chalked ";
    const std::string bold = "the new map";
    const std::string middle = " beside the bell and left the ";
    const std::string link = "gate book";
    const std::string after = " open for anyone crossing after dark.";
    const std::string styled = before + bold + middle + link + after;
    auto runs = div(
        context, mk(frame.root.ent(), 30),
        frame.layout(704, 152, 504, 150)
            .with_styled_label({
                TextSpan{before, theme.font},
                TextSpan{bold, theme.font,
                         afterhours::colors::FontWeight::Bold},
                TextSpan{middle, theme.font},
                TextSpan{link, theme.accent},
                TextSpan{after, theme.font},
            })
            .with_font("AtkinsonMock", pixels(24 * s))
            .with_line_height(pixels(34 * s))
            .with_text_overflow(TextOverflow::Wrap)
            .with_ignore_pointer_events()
            .with_debug_name("text_layout_styled"));
    paint(runs, ranges_for(styled, bold), &styled_rect_count);
    const auto runs_id = runs.ent().id;
    const auto link_ranges = ranges_for(styled, link);
    runs.ent().get<HasOnDraw>().fg = [runs_id, link_ranges, s,
                                      accent = theme.accent](RectangleType) {
      auto found_entity = UICollectionHolder::getEntityForID(runs_id);
      if (!found_entity.valid())
        return;
      for (const auto &[begin, end] : link_ranges)
        for (const auto &rect : text_rects(found_entity.asE(), begin, end))
          afterhours::draw_rectangle(
              {rect.x, rect.y + rect.height - 4 * s, rect.width, 2 * s},
              accent);
    };
    const std::string crossing_before = "A band can begin in regular text and end ";
    const std::string crossing_bold = "inside the bold run";
    const std::string crossing = crossing_before + crossing_bold + ".";
    auto crossed = div(
        context, mk(frame.root.ent(), 32),
        frame.layout(704, 304, 504, 64)
            .with_styled_label({
                TextSpan{crossing_before, theme.font},
                TextSpan{crossing_bold, theme.font,
                         afterhours::colors::FontWeight::Bold},
                TextSpan{".", theme.font},
            })
            .with_font("AtkinsonMock", pixels(20 * s))
            .with_line_height(pixels(28 * s))
            .with_text_overflow(TextOverflow::Wrap)
            .with_ignore_pointer_events()
            .with_debug_name("text_layout_crossing"));
    paint(crossed, ranges_for(crossing, "regular text and end inside"));
    text(31, fmt::format("{} rect / bold run, underlined link",
                         styled_rect_count),
         704, 388, 480, 24, 17, "text_layout_styled_count", true);

    text(40, "Alignment", 48, 452, 300, 30, 20, "", false, true);
    text(41, "Ellipsis", 680, 452, 300, 30, 20, "", false, true);
    card(42, 48, 488, 600, 184, "text_layout_alignment_panel");
    card(43, 680, 488, 552, 184, "text_layout_ellipsis_panel");

    const std::string line = "the north gate opens at nine";
    static constexpr std::array<TextAlignment, 3> alignments{
        {TextAlignment::Left, TextAlignment::Center, TextAlignment::Right}};
    static constexpr std::array<const char *, 3> aligned_names{
        {"text_layout_left", "text_layout_center", "text_layout_right"}};
    for (int i = 0; i < 3; ++i) {
      auto aligned = div(
          context, mk(frame.root.ent(), 50 + i),
          frame.layout(72, 512 + static_cast<float>(i) * 52, 552, 38)
              .with_label(line)
              .with_font("AtkinsonMock", pixels(21 * s))
              .with_custom_text_color(theme.font)
              .with_alignment(alignments[static_cast<size_t>(i)])
              .with_border(theme.subtle_border(), 1.f)
              .with_ignore_pointer_events()
              .with_debug_name(aligned_names[static_cast<size_t>(i)]));
      paint(aligned, ranges_for(line, "north gate"));
    }

    const std::string cut =
        "The north gate market opens before sunrise and closes after the "
        "last cart crosses";
    auto ellipsis = div(context, mk(frame.root.ent(), 60),
                        frame.layout(704, 528, 504, 38)
                            .with_label(cut)
                            .with_font("AtkinsonMock", pixels(21 * s))
                            .with_custom_text_color(theme.font)
                            .with_text_overflow(TextOverflow::Ellipsis)
                            .with_border(theme.subtle_border(), 1.f)
                            .with_ignore_pointer_events()
                            .with_debug_name("text_layout_ellipsis"));
    // One paint for both answers, so the tail is asked about the same
    // layout the visible band came from.
    const auto ellipsis_id = ellipsis.ent().id;
    const auto visible = ranges_for(cut, "north gate");
    const auto tail = ranges_for(cut, "last cart crosses");
    ellipsis.ent().addComponentIfMissing<HasOnDraw>().bg =
        [this, ellipsis_id, visible, tail, band](RectangleType) {
          auto found_entity = UICollectionHolder::getEntityForID(ellipsis_id);
          if (!found_entity.valid())
            return;
          ellipsis_rect_count = 0;
          for (const auto &[begin, end] : visible) {
            const auto rects = text_rects(found_entity.asE(), begin, end);
            ellipsis_rect_count += rects.size();
            for (const auto &rect : rects)
              afterhours::draw_rectangle(rect, band);
          }
          cut_rect_count = 0;
          for (const auto &[begin, end] : tail)
            cut_rect_count += text_rects(found_entity.asE(), begin, end).size();
        };
    auto ellipsis_short = div(context, mk(frame.root.ent(), 62),
                              frame.layout(704, 584, 300, 38)
                                  .with_label(cut)
                                  .with_font("AtkinsonMock", pixels(21 * s))
                                  .with_custom_text_color(theme.font)
                                  .with_text_overflow(TextOverflow::Ellipsis)
                                  .with_border(theme.subtle_border(), 1.f)
                                  .with_ignore_pointer_events()
                                  .with_debug_name("text_layout_ellipsis_short"));
    paint(ellipsis_short, visible);
    text(61,
         fmt::format("{} rect visible / {} for the cut tail",
                     ellipsis_rect_count, cut_rect_count),
         704, 636, 480, 24, 17, "text_layout_cut_count", true);
  }
};

REGISTER_EXAMPLE_SCREEN(text_layout_lab, "System Demos",
                        "text_rects: find bands, styled runs, alignment and "
                        "the ellipsis cut",
                        TextLayoutLab)
