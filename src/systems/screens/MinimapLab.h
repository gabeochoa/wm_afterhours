#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// The library minimap over the strip (afterhours #1016), driving a real
// scrolling document.
//
// WM already has showcase minimap work built by hand on the strip and a
// drag listener. This screen is the other half of that comparison: the
// viewport rectangle and what a press means come from imm::minimap, so
// the consumer only supplies the lines, says how a line should look at
// map scale, and applies the scroll the map answers with. A press
// outside the rectangle jumps and centres; a press inside grabs where
// it took hold.
struct MinimapLab : ScreenSystem<UIContext<InputAction>> {
  bool opening_scroll = true;

  struct Row {
    std::string text;
    int kind; // 0 line, 1 chapter, 2 warning
    int chapter;
    float offset;
    float height;
  };

  static constexpr float LINE_H = 31.f;
  static constexpr float CHAPTER_H = 48.f;

  static const std::vector<Row> &document() {
    static const std::vector<Row> rows = [] {
      const std::vector<std::pair<std::string, std::vector<std::string>>>
          chapters{
              {"1 · Tides",
               {"High water at the pier runs forty minutes behind the "
                "headland.",
                "The ebb sets hardest along the old ferry wall.",
                "Expect two knots through the narrows on a spring tide.",
                "Warning: the drying bank off Gull Point covers late.",
                "Neaps give you an hour of slack either side of high "
                "water.",
                "The tide gauge reads from chart datum, not from the "
                "quay.",
                "A southerly gale holds the tide in and delays the ebb.",
                "Low water leaves the inner basin with a metre to spare.",
                "Check the board by the harbour office before you leave.",
                "Tide tables for the headland will mislead you here."}},
              {"2 · The channel",
               {"Stay between the red cans until the lighthouse bears "
                "north.",
                "The deepest water follows the line of the moored "
                "yachts.",
                "Warning: a wreck lies just east of the second marker.",
                "Give the dredger a wide berth when her lights are up.",
                "The channel narrows where the river meets the ebb.",
                "Ferry wash reaches the pontoons a minute after she "
                "passes.",
                "Keep to starboard and mind the boats leaving the marina.",
                "The leading lights line up at the end of the breakwater.",
                "Mud at the edges is soft enough to forgive a touch.",
                "Rock near the lighthouse is not."}},
              {"3 · Signals",
               {"Three flashes from the pier head means the ferry is "
                "turning.",
                "A red light over the office closes the inner basin.",
                "Call the harbour on channel twelve before you enter.",
                "Warning: the fog bell has been silent since November.",
                "Visitors fly a green ensign from the starboard spreader.",
                "The dredger shows two black balls when she is working.",
                "One long blast at the narrows saves everyone trouble.",
                "Signal flags come down at sunset, whatever the weather.",
                "The lighthouse sector turns red over the wreck.",
                "If you cannot see it, you are probably over the wreck."}},
              {"4 · Weather",
               {"A clear dawn here usually means fog by the afternoon.",
                "Southerlies build a short, spiteful sea off the pier.",
                "The headland shelters the moorings from anything "
                "westerly.",
                "Warning: catabatic gusts fall off the hill after dark.",
                "Watch the cloud on the hill; it arrives before the wind.",
                "Rain clears the fog faster than wind ever does.",
                "Winter easterlies put spray over the whole breakwater.",
                "The barometer in the office is older than the building.",
                "It is still the best forecast in the harbour.",
                "Ask Mara if the glass is falling. She always knows."}},
              {"5 · Moorings",
               {"Visitors take the outer row, bows to the prevailing "
                "wind.",
                "The harbour launch will show you to a buoy until dusk.",
                "Warning: the third pontoon floods on spring tides.",
                "Tenders belong on the beach, not across the fairway.",
                "Water and power run to every berth on the north side.",
                "The fuel berth opens an hour after high water.",
                "Rafting is expected in August, so leave your fenders "
                "out.",
                "Quiet after ten, and no generators before seven.",
                "The shower block key lives under the third flowerpot.",
                "Everyone pretends not to know that."}},
              {"6 · Winter",
               {"Boats staying afloat want two lines on every cleat.",
                "Ice forms first in the inner basin, near the river.",
                "Warning: unlit mooring buoys drift after the first "
                "storm.",
                "The crane comes out in October and back in March.",
                "Check your lines after every easterly, without fail.",
                "A riding light saves arguments on the darkest nights.",
                "The office keeps a list of who holds whose spare key.",
                "Storm boards go in when the glass drops below 980.",
                "By February the harbour belongs to the seals again.",
                "They have never once read this guide."}},
          };
      std::vector<Row> out;
      float y = 0;
      for (size_t c = 0; c < chapters.size(); ++c) {
        out.push_back({chapters[c].first, 1, static_cast<int>(c), y,
                       CHAPTER_H});
        y += CHAPTER_H;
        for (const auto &line : chapters[c].second) {
          out.push_back({line, line.starts_with("Warning:") ? 2 : 0,
                         static_cast<int>(c), y, LINE_H});
          y += LINE_H;
        }
      }
      return out;
    }();
    return rows;
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto theme = Theme{};
    apply_wm_defaults(theme);
    auto frame = begin_screen(
        context, entity, theme,
        ScreenOptions{
            .bg_name = "minimap_bg",
            .centered_stage = true,
            .stage_width = 1144,
            .lab_defaults = true,
        });
    const float s = frame.s;
    lab::header(frame, "The document, at a glance",
                "Press the map to jump there, or drag its rectangle to "
                "scrub through the harbour guide.",
                {.title_name = "minimap_title"});

    const auto &rows = document();
    const auto ink = frame.theme.darkfont;
    const auto page_muted = afterhours::colors::mix(frame.theme.darkfont,
                                                    frame.theme.font, 0.12f);
    auto doc = vstack(
        context, mk(frame.root.ent()),
        frame.layout(0, 140, 700, 536)
            .with_custom_background(frame.theme.font)
            .with_gap(pixels(0))
            .with_overflow(Overflow::Scroll, Axis::Y)
            .with_debug_name("minimap_document"));
    if (doc.ent().has<HasScrollView>()) {
      auto &scroll = doc.ent().get<HasScrollView>();
      scroll.show_scrollbar = false; // the map is the bar here
      if (opening_scroll) {
        opening_scroll = false;
        scroll.scroll_to({0, 592 * s});
      }
    }
    for (size_t i = 0; i < rows.size(); ++i) {
      const auto &row = rows[i];
      auto config =
          ComponentConfig{}
              .with_size({percent(1.f), pixels(row.height * s)})
              .with_skip_grid_snap(true)
              .with_background(Theme::Usage::None)
              .with_corner_radius(0)
              .with_label(row.text)
              .with_alignment(TextAlignment::Left)
              .with_text_inset(36 * s, row.kind == 1 ? 8 * s : 0)
              .with_font(frame.font,
                         pixels((row.kind == 1 ? 25.f : 19.f) * s))
              .with_custom_text_color(row.kind == 1   ? ink
                                      : row.kind == 2 ? frame.theme.error
                                                      : page_muted)
              .with_ignore_pointer_events()
              .with_debug_name(std::format("minimap_row_{}", i));
      if (row.kind == 1)
        config.with_font_weight(afterhours::colors::FontWeight::Bold);
      div(context, mk(doc.ent(), static_cast<int>(i)), config);
    }

    // One mark per line, in content pixels. The callback is the only
    // place that knows a chapter from a warning from an ordinary line,
    // and how long that line runs.
    struct Mark {
      int kind;
      float share;
    };
    std::vector<StripItem<Mark>> marks;
    for (const auto &row : rows)
      marks.push_back({row.offset * s, row.height * s,
                       {row.kind,
                        std::min(1.f, static_cast<float>(row.text.size()) /
                                          72.f)}});
    const auto accent = frame.theme.accent;
    const auto error = frame.theme.error;
    const auto muted = frame.theme.font_muted;
    MinimapView view;
    if (doc.ent().has<HasScrollView>())
      view = minimap_view(doc.ent().get<HasScrollView>(), Axis::Y);
    auto map = minimap(
        context, mk(frame.root.ent()), Axis::Y, marks,
        [accent, error, muted, s](const StripDraw &d,
                                  const StripItem<Mark> &mark, size_t) {
          const float inset = mark.payload.kind == 1 ? 8 * s : 14 * s;
          const float width = mark.payload.kind == 1
                                  ? (d.rect.width - 16 * s) * 0.55f
                                  : (d.rect.width - 28 * s) *
                                        (0.35f + 0.65f * mark.payload.share);
          afterhours::draw_rectangle(
              {d.rect.x + inset, d.rect.y + d.rect.height * 0.25f, width,
               std::max(1.5f, d.rect.height *
                                   (mark.payload.kind == 1 ? 0.5f : 0.32f))},
              mark.payload.kind == 1   ? accent
              : mark.payload.kind == 2 ? error
                                       : muted);
        },
        view,
        MinimapOptions{
            .viewport_fill = afterhours::colors::opacity_pct(accent, 0.16f),
            .viewport_border = accent,
            .border_thickness = std::max(1.f, 1.5f * s)},
        frame.layout(724, 140, 148, 536)
            .with_custom_background(frame.theme.surface)
            .with_border(frame.theme.subtle_border(), 1.f)
            .with_accessible_name("Document minimap")
            .with_debug_name("minimap_map"));
    if (map.scroll_to && doc.ent().has<HasScrollView>()) {
      apply_minimap_scroll(doc.ent().get<HasScrollView>(), Axis::Y,
                           *map.scroll_to);
      view = minimap_view(doc.ent().get<HasScrollView>(), Axis::Y);
    }

    const float offset = s > 0 ? view.offset / s : 0;
    size_t first = 0, last = rows.size() - 1;
    for (size_t i = 0; i < rows.size(); ++i) {
      if (rows[i].offset + rows[i].height > offset) {
        first = i;
        break;
      }
    }
    for (size_t i = 0; i < rows.size(); ++i)
      if (rows[i].offset < offset + 536)
        last = i;
    const std::string chapter =
        rows[static_cast<size_t>(rows[first].chapter) * 11].text;

    lab::section(frame, {896, 140, 248, 536}, "Viewing",
                 {.name = "minimap_panel"});
    frame.text(chapter, 920, 196, 200, 30, 22,
               {.name = "minimap_chapter", .bold = true});
    frame.text(std::format("Lines {} to {} of {}", first + 1, last + 1,
                           rows.size()),
               920, 234, 200, 28, 19, {.name = "minimap_lines"});
    frame.text(map.scrubbing ? "Scrubbing" : "Not scrubbing", 920, 270, 200,
               28, 19, {.name = "minimap_state", .muted = true});
    const std::vector<std::pair<afterhours::Color, const char *>> legend{
        {accent, "Chapter"}, {error, "Warning"}, {muted, "Line"}};
    for (size_t i = 0; i < legend.size(); ++i) {
      div(context, mk(frame.root.ent(), 500 + static_cast<int>(i)),
          frame.layout(920, 340 + static_cast<float>(i) * 36, 36, 6)
              .with_custom_background(legend[i].first)
              .with_ignore_pointer_events());
      frame.text(legend[i].second, 972, 330 + static_cast<float>(i) * 36,
                 140, 26, 18,
                 {.muted = true, .key = 510 + static_cast<int>(i)});
    }
    frame.text("The map shows the whole guide. Gaps between lines aren't "
               "dead points, and a drag off either end clamps.",
               920, 466, 200, 110, 18, {.muted = true});
    if (frame.button("Back to top", 920, 606, 180,
                     {.name = "minimap_top", .height = 44}) &&
        doc.ent().has<HasScrollView>())
      doc.ent().get<HasScrollView>().scroll_to_top();
  }
};

REGISTER_EXAMPLE_SCREEN(minimap_lab, "System Demos",
                        "the library minimap jumping and scrubbing a real "
                        "document",
                        MinimapLab)
