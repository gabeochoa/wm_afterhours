#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/plugins/clipboard.h>
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// A file reader whose selection lives on the source. The rows are a virtual
// list, so almost none of them exist; the controller keeps line-and-byte
// endpoints, paints highlights for the rows that happen to be built, and
// copies by reading the source back in bounded chunks.
struct SourceSelectionLab : ScreenSystem<UIContext<InputAction>> {
  using Controller = source_selection::Controller;
  using Row = source_selection::Row;

  Controller controller;
  std::string copy_status = "Copy reads the source, not the rows.";
  bool seeded_scroll = false;
  float elapsed = 0.f;
  size_t built = 0;

  static constexpr float ROW_HEIGHT = 24.f;
  static constexpr float LIST_W = 764.f;
  static constexpr float LIST_Y = 140.f;
  static constexpr float LIST_H = 512.f;
  static constexpr float TEXT_X = 76.f;
  static constexpr size_t FIRST_LINE = 464;

  SourceSelectionLab() {
    controller.bind(source_selection::memory_source(
        "afterhours@976ad8b:src/plugins/ui/imm_virtual_list.h", source_text()));
    restore_selection();
  }

  void restore_selection() {
    controller.anchor = {14, 3};
    controller.head = {480, 38};
    controller.has_caret = true;
    controller.dragging = false;
  }

  static std::string source_text() {
    std::vector<std::string> lines = {
        "#pragma once",
        "",
        "#include <algorithm>",
        "#include <cmath>",
        "#include <optional>",
        "#include <span>",
        "",
        "#include \"components.h\"",
        "#include \"entity_management.h\"",
        "",
        "namespace afterhours {",
        "namespace ui {",
        "namespace imm {",
        "",
        "// A windowed list builds the rows on screen and nothing else,",
        "// while the scrollbar still spans the whole list.",
        "",
    };
    const auto block = [&lines](const std::string &name, size_t variant) {
      if (variant % 2 == 0) {
        lines.push_back(std::format(
            "inline float {}(const HasScrollView &scroll, float view_h) {{",
            name));
        lines.push_back("\tconst float lo = scroll.scroll_offset.y;");
        lines.push_back("\tconst float hi = lo + view_h;");
        lines.push_back("\tif (hi <= lo)");
        lines.push_back("\t\treturn lo;");
        lines.push_back("\tconst size_t first = rows.index_at(lo);");
        lines.push_back("\tconst size_t last = rows.index_at(hi) + 1;");
        lines.push_back("\tfloat total = 0.f;");
        lines.push_back("\tfor (size_t i = first; i < last; ++i)");
        lines.push_back("\t\ttotal += rows.height_of(i);");
        lines.push_back("\treturn std::clamp(total, 0.f, rows.total());");
        lines.push_back("}");
        lines.push_back("");
      } else {
        lines.push_back(std::format(
            "inline size_t {}(size_t count, long overscan) {{", name));
        lines.push_back("\tconst long n = static_cast<long>(count);");
        lines.push_back("\tlong first = rows.index_at(lo) - overscan;");
        lines.push_back("\tlong last = rows.index_at(hi) + overscan + 1;");
        lines.push_back("\tfirst = std::clamp<long>(first, 0, n);");
        lines.push_back("\tlast = std::clamp<long>(last, 0, n);");
        lines.push_back("\tif (last < first)");
        lines.push_back("\t\tlast = first;");
        lines.push_back("\treturn static_cast<size_t>(last - first);");
        lines.push_back("}");
        lines.push_back("");
      }
    };
    const std::vector<const char *> verbs = {"reveal",  "measure", "clip",
                                             "resolve", "paint",   "collect",
                                             "clamp",   "advance", "settle"};
    const std::vector<const char *> nouns = {"window", "region", "spacer",
                                             "thumb",  "anchor", "offset",
                                             "gutter", "card",   "selection"};
    size_t at = 0;
    const auto blocks = [&](size_t count) {
      for (size_t i = 0; i < count; ++i, ++at)
        block(std::format("{}_{}", verbs[at % verbs.size()],
                          nouns[(at / verbs.size()) % nouns.size()]),
              at);
    };
    blocks(36);
    for (const char *line :
         {"// Reveal runs inside the list build, which alone knows the",
          "// resolved viewport needed to place an unbuilt row.",
          "inline void reveal_virtual_row(Entity &list, size_t index) {",
          "\tlist.addComponentIfMissing<HasScrollView>()",
          "\t\t.virtual_reveal_row = index;",
          "}",
          "",
          "inline void apply_pending_reveal(HasScrollView &sv,",
          "\t\t\t\t\t\t\t\t const RowMetrics &rows, float view_h) {",
          "\tif (!sv.virtual_reveal_row || view_h <= 0.f)",
          "\t\treturn;",
          "\tconst size_t row =",
          "\t\tstd::min(*sv.virtual_reveal_row, rows.count - 1);",
          "\tconst float top = rows.offset_of(row);",
          "\tfloat target = sv.scroll_offset.y;",
          "\tif (top < target)",
          "\t\ttarget = top;",
          "\telse if (top + rows.height_of(row) > target + view_h)",
          "\t\ttarget = top + rows.height_of(row) - view_h;",
          "\tsv.scroll_offset.y = sv.scroll_target.y =",
          "\t\tstd::clamp(target, 0.f, max_offset);",
          "\tsv.anchor_child = -1;",
          "\tsv.virtual_reveal_row.reset();",
          "}",
          "",
          "// Cards are paint on the list rather than entities, so a card",
          "// nobody built costs nothing and its rows clip to it.",
          "inline void set_virtual_row_regions(",
          "\t\tEntity &list, std::span<const VirtualRowRegion> regions) {",
          "\tauto &state = list.addComponentIfMissing<",
          "\t\tHasVirtualRowRegions>();",
          "\tstate.regions.assign(regions.begin(), regions.end());",
          "\tstd::stable_sort(state.regions.begin(),",
          "\t\t\t\t\t\t\t state.regions.end(), by_first_row);",
          "}",
          "",
          "inline VirtualListRange virtual_list_range(const Entity &list) {",
          "\tif (!list.has<HasScrollView>())",
          "\t\treturn {};",
          "\tconst auto &sv = list.get<HasScrollView>();",
          "\treturn {sv.virtual_first, sv.virtual_last,",
          "\t\t\t\t\tsv.virtual_visible_first, sv.virtual_count};",
          "}",
          ""})
      lines.push_back(line);
    blocks(52);
    lines.push_back("} // namespace imm");
    lines.push_back("} // namespace ui");
    lines.push_back("} // namespace afterhours");

    std::string text;
    for (size_t i = 0; i < lines.size(); ++i) {
      text += lines[i];
      // Tabs and mixed endings in the source, because copy has to keep them.
      if (i + 1 < lines.size())
        text += i % 7 == 3 ? "\r\n" : "\n";
    }
    return text;
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float dt) override {
    elapsed += dt;
    auto frame = begin_screen(context, entity, theme_presets::neon_dark(),
                              ScreenOptions{
                                  .bg_name = "ss_bg",
                                  .centered_stage = true,
                                  .stage_width = 1144,
                                  .lab_defaults = true,
                              });
    const float s = frame.s;
    const auto &theme = frame.theme;
    // Surface, not a dark well: against a near-black pane the unselected
    // tail of a selected line reads as a redaction block.
    const auto well = theme.surface;
    // Opaque, because a translucent highlight leaves the captured frame
    // semi-transparent and viewers composite it into dark blocks.
    auto selection = afterhours::colors::mix(well, theme.selection, 0.65f);
    selection.a = 255;
    lab::header(frame, "imm_virtual_list.h",
                std::format("src/plugins/ui · {} lines · drag to select",
                            controller.source.line_count),
                {.title_name = "ss_title"});

    const auto measure = [s](const std::string &value) {
      return measure_text_line(value, "AtkinsonMock", 17 * s, 1.f).x;
    };
    std::vector<std::pair<size_t, std::string>> current;
    auto pair = mk(frame.root.ent());
    if (!seeded_scroll) {
      seeded_scroll = true;
      auto &scroll =
          deref(pair).first.template addComponentIfMissing<HasScrollView>();
      scroll.scroll_offset.y = scroll.scroll_target.y =
          scroll.last_eased_offset.y =
              static_cast<float>(FIRST_LINE) * ROW_HEIGHT * s;
    }
    built = 0;
    auto list = virtual_list(
        context, pair, controller.source.line_count, ROW_HEIGHT * s,
        [&](size_t i, afterhours::Entity &row) {
          ++built;
          const auto line = controller.read_line(i);
          const std::string text = line ? line->text : "";
          current.emplace_back(i, text);
          const Row geometry = source_selection::make_row(
              i, 0, text, RectangleType{0, 0, LIST_W * s, ROW_HEIGHT * s},
              TEXT_X * s);
          div(context, mk(row, 0),
              ComponentConfig{}
                  .with_size({percent(1.f), percent(1.f)})
                  .with_skip_grid_snap(true)
                  .with_custom_background(well)
                  .with_corner_radius(0)
                  .with_ignore_pointer_events()
                  .with_debug_name(std::format("ss_line_{}", i)));
          for (const auto &highlight :
               controller.rects(std::span<const Row>{&geometry, 1}, measure))
            div(context, mk(row, 1),
                ComponentConfig{}
                    .with_size({pixels(highlight.rect.width),
                                pixels(highlight.rect.height)})
                    .with_absolute_position(highlight.rect.x, highlight.rect.y)
                    .with_skip_grid_snap(true)
                    .with_custom_background(selection)
                    .with_corner_radius(2 * s)
                    .with_ignore_pointer_events()
                    .with_debug_name(std::format("ss_highlight_{}", i)));
          div(context, mk(row, 2),
              ComponentConfig{}
                  .with_size({pixels(56 * s), percent(1.f)})
                  .with_absolute_position(0, 0)
                  .with_skip_grid_snap(true)
                  .with_label(std::to_string(i + 1))
                  .with_font("AtkinsonMock", pixels(14 * s))
                  .with_alignment(TextAlignment::Right)
                  .with_text_inset(0, 0)
                  .with_background(Theme::Usage::None)
                  .with_custom_text_color(frame.muted)
                  .with_corner_radius(0)
                  .with_ignore_pointer_events());
          div(context, mk(row, 3),
              ComponentConfig{}
                  .with_size({pixels((LIST_W - TEXT_X - 18) * s), percent(1.f)})
                  .with_absolute_position(TEXT_X * s, 0)
                  .with_skip_grid_snap(true)
                  .with_label(geometry.display_text)
                  .with_font("AtkinsonMock", pixels(17 * s))
                  .with_alignment(TextAlignment::Left)
                  .with_text_inset(0, 0)
                  .with_text_overflow(TextOverflow::Ellipsis)
                  .with_background(Theme::Usage::None)
                  .with_custom_text_color(frame.ink)
                  .with_corner_radius(0)
                  .with_ignore_pointer_events());
        },
        frame.layout(0, LIST_Y, LIST_W, LIST_H)
            .with_custom_background(well)
            .with_corner_radius(10 * s)
            .with_debug_name("ss_list"));

    // Pointer input uses the geometry of the rows this build produced.
    auto &scroll = list.ent().get<HasScrollView>();
    const RectangleType viewport{frame.origin_x * s,
                                 frame.origin_y * s + LIST_Y * s, LIST_W * s,
                                 LIST_H * s};
    std::vector<Row> geometry;
    for (const auto &[i, text] : current)
      geometry.push_back(source_selection::make_row(
          i, 0, text,
          RectangleType{viewport.x,
                        viewport.y + static_cast<float>(i) * ROW_HEIGHT * s -
                            scroll.scroll_offset.y,
                        LIST_W * s, ROW_HEIGHT * s},
          viewport.x + TEXT_X * s));
    const Vector2Type pointer{context.mouse.pos.x, context.mouse.pos.y};
    const bool inside = pointer.x >= viewport.x &&
                        pointer.x < viewport.x + viewport.width - 16 * s &&
                        pointer.y >= viewport.y &&
                        pointer.y < viewport.y + viewport.height;
    if (context.mouse.just_pressed && inside) {
      const bool shift = afterhours::input::get_current_modifiers() &
                         afterhours::input::KeyChord::MOD_SHIFT;
      controller.press(geometry, pointer, measure, elapsed, shift);
    } else if (context.mouse.left_down && controller.dragging) {
      controller.edge_autoscroll(scroll, viewport, pointer, dt);
      controller.drag(geometry, pointer, measure);
    }
    if (context.mouse.just_released)
      controller.release();

    frame.panel(788, LIST_Y, 356, LIST_H, "ss_side");
    frame.text("Selection", 816, 164, 300, 32, 22, {.bold = true});
    const auto range = virtual_list_range(list.ent());
    std::string lines_label = "No selection";
    std::string where = "Drag across the code to make one.";
    if (controller.has_selection()) {
      const auto [first, last] = controller.range();
      lines_label = std::format("Lines {}–{}", first.line + 1, last.line + 1);
      where = first.line < range.visible_first
                  ? std::format("Start is {} lines above this window.",
                                range.visible_first - first.line)
              : last.line >= range.visible_last
                  ? std::format("End is {} lines below this window.",
                                last.line - range.visible_last + 1)
                  : "Both ends are in this window.";
    }
    frame.text(lines_label, 816, 206, 300, 30, 20,
               {.name = "ss_selection_lines"});
    frame.text(where, 816, 242, 300, 52, 16,
               {.name = "ss_selection_where", .muted = true});
    frame.text(
        copy_status, 816, 302, 300, 52, 16,
        {.name = "ss_copy_status",
         .color = afterhours::colors::mix(theme.primary, theme.font, 0.5f)});

    float y = 372;
    const auto side_button = [&](const std::string &label, const char *name,
                                 bool disabled = false) {
      auto result =
          button(context, mk(frame.root.ent(), ScreenFrame::identity(name, {})),
                 frame.layout(816, y, 300, 42)
                     .with_label(label)
                     .with_font("AtkinsonMock", pixels(16 * s))
                     .with_background(Theme::Usage::Secondary)
                     .with_corner_radius(8 * s)
                     .with_disabled(disabled)
                     .with_debug_name(name));
      y += 52;
      return static_cast<bool>(result);
    };
    if (side_button("Go to start", "ss_go_start", !controller.has_caret))
      reveal_virtual_row(list.ent(), controller.range().first.line);
    if (side_button("Go to end", "ss_go_end", !controller.has_caret))
      reveal_virtual_row(list.ent(), controller.range().second.line);
    if (side_button("Copy selection", "ss_copy", !controller.has_selection())) {
      const auto copy = controller.copy();
      if (copy.status == source_selection::CopyStatus::Ok) {
        afterhours::clipboard::set_text(copy.text);
        copy_status = std::format("Copied {} lines · {} bytes", copy.lines_read,
                                  copy.text.size());
      } else {
        copy_status = copy.error;
      }
    }
    if (side_button("Select all", "ss_select_all"))
      controller.select_all();
    if (side_button("Clear", "ss_clear", !controller.has_selection())) {
      controller.clear();
      copy_status = "Nothing to copy.";
    }

    frame.text(std::format("{} of {} lines built", built,
                           controller.source.line_count),
               0, 668, 540, 26, 17, {.name = "ss_counts", .muted = true});
    frame.text("Scroll away and back. The endpoints don't move.", 564, 668, 580,
               26, 17, {.muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(source_selection_lab, "System Demos",
                        "text selection that lives on the source while "
                        "its rows are culled",
                        SourceSelectionLab)
