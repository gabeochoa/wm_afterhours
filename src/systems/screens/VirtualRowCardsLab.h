#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// A diff of 200 files. Each file card is a range of virtual rows rather
// than a container, so culled cards cost no entity, rows clip to their
// card, and a card cut by the viewport doesn't grow a border across it.
struct VirtualRowCardsLab : ScreenSystem<UIContext<InputAction>> {
  struct Row {
    char kind = ' ';
    std::string text;
    size_t file = 0;
    bool header = false;
    bool blank = false;
  };
  struct File {
    std::string path;
    std::string stat;
    size_t first = 0;
    size_t last = 0;
  };

  std::vector<Row> rows;
  std::vector<File> files;
  bool seeded_scroll = false;
  size_t built = 0;

  static constexpr float ROW_HEIGHT = 24.f;

  VirtualRowCardsLab() { build_diff(); }

  void add_card(const std::string &path, const std::string &stat,
                const std::vector<std::pair<char, std::string>> &lines) {
    File file{path, stat, rows.size(), 0};
    rows.push_back({' ', path, files.size(), true, false});
    for (const auto &[kind, text] : lines)
      rows.push_back({kind, text, files.size(), false, false});
    file.last = rows.size();
    files.push_back(file);
    rows.push_back({' ', "", files.size(), false, true});
  }

  void build_diff() {
    add_card("src/plugins/ui/tree_view.h", "+417",
             {{' ', "@@ -190,6 +190,12 @@"},
              {' ', "struct TreeRowInfo {"},
              {' ', "  int depth = 0;"},
              {' ', "};"},

              {'+', "struct VirtualTreeState {"},
              {'+', "  std::set<std::string, std::less<>> collapsed;"},
              {'+', "  std::string focused_id;"},
              {'+', "  std::string selected_id;"},
              {'+', "  void request_reveal(std::string id, bool focus);"},
              {'+', "};"}});
    add_card("src/plugins/ui/imm_virtual_list.h", "+86 -4",
             {{' ', "@@ -255,8 +255,11 @@"},
              {' ', "  const long overscan = config.virtual_list_overscan;"},
              {' ', "  float lo = 0.f, hi = 0.f;"},
              {'+', "  if (sv.virtual_reveal_row && view_h > 0.f)"},
              {'+', "    apply_pending_reveal(sv, rows, view_h);"},
              {'-', "  lo = sv.scroll_offset.y - top_padding;"},
              {'+', "  lo = std::min(sv.scroll_offset.y, sv.scroll_target.y);"},
              {' ', "  long first = rows.index_at(lo) - overscan;"},
              {'+', "  attach_row_regions(entity, first, last);"},
              {' ', "  for (size_t i = first; i < last; ++i)"},
              {' ', "    render_row(i, row.ent());"}});
    add_card("src/plugins/ui/source_selection.h", "+613",
             {{' ', "@@ -0,0 +1,10 @@"},
              {'+', "struct Position {"},
              {'+', "  size_t line = 0;"},
              {'+', "  size_t byte = 0;"},
              {'+', "};"},

              {'+', "struct Controller {"},
              {'+', "  Position anchor;"},
              {'+', "  Position head;"},
              {'+', "};"}});
    add_card("src/plugins/ui/systems.h", "+67 -11",
             {{' ', "@@ -998,6 +998,8 @@"},
              {' ', "  const bool band = entity.has<HasHitExpand>();"},
              {'-', "  if (later_painted) return other;"},
              {'+', "  if (band && same_layer) return entity;"},
              {' ', "  return resolve_tie(a, b);"}});

    const std::vector<const char *> folders = {
        "src/plugins/ui", "src/core", "src/graphics", "src/input",
        "tests",          "docs",     "tools"};
    const std::vector<const char *> stems = {
        "animation", "border", "cache",   "dispatch", "events",
        "focus",     "gutter", "handles", "layout",   "menu",
        "pool",      "queue",  "region",  "scroll",   "slider",
        "spacer",    "thumb",  "window",  "anchor",   "card"};
    const std::vector<const char *> parts = {"impl", "types", "util", "paint",
                                             "state"};
    for (size_t i = files.size(); i < 200; ++i) {
      const std::string stem =
          std::format("{}_{}", stems[i % stems.size()],
                      parts[(i / stems.size()) % parts.size()]);
      const std::string path = std::format(
          "{}/{}{}", folders[i % folders.size()], stem,
          folders[i % folders.size()] == std::string("docs")    ? ".md"
          : folders[i % folders.size()] == std::string("tests") ? "_test.cpp"
                                                                : ".h");
      std::vector<std::pair<char, std::string>> lines = {
          {' ', std::format("@@ -{},6 +{},8 @@", 40 + i * 3, 40 + i * 3)},
          {' ', std::format("  auto {} = collect_{}(viewport);", stem, stem)},
          {'-', "  paint_every_row(scroll, rows);"},
          {'+', "  paint_window(scroll, rows);"},
          {' ', "  update_scrollbar();"},
      };
      for (size_t extra = 0; extra < i % 5; ++extra)
        lines.push_back({extra % 2 ? ' ' : '+',
                         std::format("  settle_{}({});", stem, extra)});
      lines.push_back({' ', "}"});
      add_card(path, std::format("+{} -{}", 8 + i % 90, i % 17), lines);
    }
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(context, entity, theme_presets::neon_dark(),
                              ScreenOptions{
                                  .bg_name = "vc_bg",
                                  .centered_stage = true,
                                  .stage_width = 1144,
                                  .lab_defaults = true,
                              });
    const float s = frame.s;
    const auto &theme = frame.theme;
    const auto well =
        afterhours::colors::mix(theme.surface, theme.background, 0.55f);
    const auto action =
        lab::header(frame, "Changed files",
                    std::format("{} files · {} diff rows · one card per file",
                                files.size(), rows.size()),
                    {.title_name = "vc_title", .action_w = 440});
    std::optional<size_t> jump;
    if (frame.button("Top", action.x, action.y, 132,
                     {.name = "vc_top", .height = action.h}))
      jump = 0;
    if (frame.button("File 100", action.x + 146, action.y, 140,
                     {.name = "vc_middle", .height = action.h}))
      jump = files[99].first;
    if (frame.button("Last file", action.x + 300, action.y, 140,
                     {.name = "vc_last", .height = action.h}))
      jump = files.back().first;

    auto pair = mk(frame.root.ent());
    if (!seeded_scroll) {
      seeded_scroll = true;
      auto &scroll =
          deref(pair).first.template addComponentIfMissing<HasScrollView>();
      // Half a card in, so the viewport cuts the first one.
      scroll.scroll_offset.y = scroll.scroll_target.y =
          scroll.last_eased_offset.y = 5.5f * ROW_HEIGHT * s;
    }
    std::vector<VirtualRowRegion> cards;
    cards.reserve(files.size());
    for (const auto &file : files) {
      VirtualRowRegion card;
      card.first = file.first;
      card.last = file.last;
      card.border_color =
          afterhours::colors::mix(theme.primary, theme.font, 0.35f);
      card.border_thickness = std::max(1.f, 1.5f * s);
      card.corner_radius = 8 * s;
      card.left_inset = 16 * s;
      card.right_inset = 28 * s;
      card.background = theme.surface;
      cards.push_back(card);
    }
    set_virtual_row_regions(deref(pair).first, cards);

    built = 0;
    auto list = virtual_list(
        context, pair, rows.size(), ROW_HEIGHT * s,
        [&](size_t i, afterhours::Entity &row) {
          ++built;
          const Row &line = rows[i];
          if (line.blank)
            return;
          const auto background =
              line.header ? theme.raised_surface()
              : line.kind == '+'
                  ? afterhours::colors::mix(theme.surface, theme.success, 0.42f)
              : line.kind == '-'
                  ? afterhours::colors::mix(theme.surface, theme.error, 0.42f)
                  : theme.surface;
          // Full width on purpose: the card, not the row, decides where
          // the colour stops.
          div(context, mk(row, 0),
              ComponentConfig{}
                  .with_size({percent(1.f), percent(1.f)})
                  .with_skip_grid_snap(true)
                  .with_label(line.header
                                  ? line.text
                                  : std::format("{} {}", line.kind, line.text))
                  .with_font("AtkinsonMock",
                             pixels((line.header ? 17 : 16) * s))
                  .with_alignment(TextAlignment::Left)
                  .with_text_inset(36 * s, 0)
                  .with_text_overflow(TextOverflow::Ellipsis)
                  .with_custom_background(background)
                  .with_custom_text_color(frame.ink)
                  .with_corner_radius(0)
                  .with_ignore_pointer_events()
                  .with_debug_name(line.header
                                       ? std::format("vc_file_{}", line.file)
                                       : std::format("vc_row_{}", i)));
          if (line.header)
            div(context, mk(row, 1),
                ComponentConfig{}
                    .with_size({pixels(110 * s), percent(1.f)})
                    .with_absolute_position(980 * s, 0)
                    .with_skip_grid_snap(true)
                    .with_label(files[line.file].stat)
                    .with_font("AtkinsonMock", pixels(15 * s))
                    .with_alignment(TextAlignment::Right)
                    .with_text_inset(0, 0)
                    .with_background(Theme::Usage::None)
                    .with_custom_text_color(afterhours::colors::mix(
                        theme.success, theme.font, 0.35f))
                    .with_corner_radius(0)
                    .with_ignore_pointer_events());
        },
        frame.layout(0, 140, 1144, 512)
            .with_custom_background(well)
            .with_corner_radius(10 * s)
            .with_debug_name("vc_list"));
    if (jump)
      scroll_to_item(list.ent(), *jump);

    const auto &regions = list.ent().get<HasVirtualRowRegions>();
    const auto range = virtual_list_range(list.ent());
    frame.text(std::format("{} rows built · {} cards in the window", built,
                           regions.built.size()),
               0, 668, 560, 26, 17, {.name = "vc_counts", .muted = true});
    frame.text(std::format("Rows {}–{} of {}", range.visible_first + 1,
                           range.visible_last, rows.size()),
               564, 668, 300, 26, 17, {.name = "vc_range", .muted = true});
    frame.text("Scroll it. The borders belong to the ranges.", 820, 668, 324,
               26, 17, {.muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(virtual_row_cards_lab, "System Demos",
                        "200 diff file cards over ranges of virtual rows, "
                        "scrolled through one window",
                        VirtualRowCardsLab)
