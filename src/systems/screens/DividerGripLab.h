#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// The review sidebar: changed files above, commit history below, and a 1px
// line between them. imm::divider expands the grip around the line, and the
// history header button sits directly under it, which is where half that
// grip used to belong to the wrong pane.
struct DividerGripLab : ScreenSystem<UIContext<InputAction>> {
  float divider_y = 412.f;
  size_t selected = 0;
  bool newest_first = true;

  static constexpr float TOP = 140.f;
  static constexpr float BOTTOM = 652.f;
  static constexpr float MIN_Y = 260.f;
  static constexpr float MAX_Y = 548.f;

  struct File {
    const char *name;
    const char *path;
    const char *stat;
    std::vector<std::pair<char, const char *>> lines;
  };

  static const std::vector<File> &files() {
    static const std::vector<File> FILES = {
        {"tree_view.h",
         "src/plugins/ui/tree_view.h",
         "+417",
         {{' ', "@@ -190,6 +190,10 @@"},
          {'+', "struct VirtualTreeState {"},
          {'+', "  std::set<std::string, std::less<>> collapsed;"},
          {'+', "  std::string focused_id;"},
          {'+', "  std::string selected_id;"},
          {'+', "  void request_reveal(std::string id, bool focus);"},
          {' ', "};"},
          {' ', "@@ -350,4 +356,10 @@"},
          {'+', "VirtualTreeResult virtual_tree(HasUIContext auto &ctx,"},
          {'+', "    std::span<const VirtualTreeRow> rows,"},
          {'+', "    VirtualTreeState &state, VirtualTreeConfig config) {"},
          {'+', "  apply_pending_reveal();"},
          {'+', "  handle_keyboard();"},
          {' ', "  return result;"},
          {' ', "}"}}},
        {"imm_virtual_list.h",
         "src/plugins/ui/imm_virtual_list.h",
         "+86 -4",
         {{' ', "@@ -260,6 +260,9 @@"},
          {' ', "  const long overscan = config.virtual_list_overscan;"},
          {'+', "  if (sv.virtual_reveal_row && view_h > 0.f) {"},
          {'+', "    const float top = rows.offset_of(row);"},
          {'-', "  lo = sv.scroll_offset.y;"},
          {'+', "    sv.virtual_reveal_row.reset();"},
          {' ', "  }"}}},
        {"source_selection.h",
         "src/plugins/ui/source_selection.h",
         "+613",
         {{' ', "@@ -0,0 +1,8 @@"},
          {'+', "struct Position {"},
          {'+', "  size_t line = 0;"},
          {'+', "  size_t byte = 0;"},
          {'+', "};"},
          {'+', ""},
          {'+', "struct Controller {"},
          {'+', "  Source source;"},
          {'+', "  Position anchor;"},
          {'+', "  Position head;"},
          {'+', "  CopyResult copy(std::stop_token stop = {}) const;"},
          {'+', "};"}}},
        {"systems.h",
         "src/plugins/ui/systems.h",
         "+67 -11",
         {{' ', "@@ -1000,5 +1000,7 @@"},
          {' ', "  const bool band = entity.has<HasHitExpand>();"},
          {'-', "  if (later_painted) return other;"},
          {'+', "  if (band && same_layer) return entity;"},
          {' ', "  return resolve_tie(a, b);"}}},
        {"rendering.h",
         "src/plugins/ui/rendering.h",
         "+142",
         {{' ', "@@ -820,4 +820,7 @@"},
          {' ', "  paint_scrollbar(list);"},
          {'+', "  for (const auto &region : built_regions)"},
          {'+', "    stroke_region(region);"},
          {' ', "}"}}},
        {"virtual_tree_test.cpp",
         "tests/virtual_tree_test.cpp",
         "+494",
         {{' ', "@@ -0,0 +1,6 @@"},
          {'+', "TEST(ten_thousand_rows_build_only_the_window) {"},
          {'+', "  Fixture f;"},
          {'+', "  CHECK(f.built.size() <= 24);"},
          {'+', "}"}}},
        {"components.h",
         "src/plugins/ui/components.h",
         "+47",
         {{' ', "@@ -640,4 +640,6 @@"},
          {' ', "  size_t virtual_count = 0;"},
          {'+', "  std::optional<size_t> virtual_reveal_row;"},
          {' ', "};"}}},
        {"plugins.md",
         "docs/plugins.md",
         "+9",
         {{' ', "@@ -40,3 +40,5 @@"},
          {' ', "## ui"},
          {'+', "virtual_tree builds one window of a flattened tree."},
          {' ', "See tree_view.h."}}},
        {"CHANGELOG.md",
         "CHANGELOG.md",
         "+7",
         {{' ', "@@ -1,3 +1,6 @@"},
          {'+', "- Virtual trees, source selection, row cards."},
          {' ', "- Identity collisions warn once per call site."}}},
    };
    return FILES;
  }

  static const std::vector<std::array<const char *, 3>> &commits() {
    static const std::vector<std::array<const char *, 3>> COMMITS = {
        {"976ad8b", "Merge the virtual-rows showcase", "2h"},
        {"0f2babe", "Put real cards over virtual rows", "3h"},
        {"57647b9", "Keep selection on the source", "3h"},
        {"5d117d7", "Give a 1px divider its grip", "4h"},
        {"843bbbd", "Virtualize the tree", "4h"},
        {"b069788", "Plan the bug and coverage pass", "1d"},
        {"0e22618", "Write down what the games duplicated", "1d"},
        {"79c05a7", "Identity collisions warn once", "2d"},
        {"f90bc94", "Hit testing applies HasHitExpand", "3d"},
        {"5383fc6", "Splitter test at the top clamp", "3d"},
    };
    return COMMITS;
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(context, entity, theme_presets::neon_dark(),
                              ScreenOptions{
                                  .bg_name = "dg_bg",
                                  .centered_stage = true,
                                  .stage_width = 1144,
                                  .lab_defaults = true,
                              });
    const float s = frame.s;
    const auto &theme = frame.theme;
    const auto well =
        afterhours::colors::mix(theme.surface, theme.background, 0.55f);
    const auto bright =
        afterhours::colors::mix(theme.primary, theme.font, 0.45f);
    const auto action =
        lab::header(frame, "Files and history",
                    "The line between them is 1px. Its grip isn't.",
                    {.title_name = "dg_title", .action_w = 150});
    if (frame.button("Reset split", action.x, action.y, action.w,
                     {.name = "dg_reset", .height = action.h})) {
      divider_y = 412.f;
      newest_first = true;
      selected = 0;
    }

    // Files, up to the line. Only the rows that fit are built, so dragging
    // the split really does reveal more of the list.
    auto files_pane = div(context, mk(frame.root.ent()),
                          frame.layout(0, TOP, 460, divider_y - TOP)
                              .with_custom_background(well)
                              .with_debug_name("dg_files"));
    frame.text(files_pane.ent(),
               std::format("Changed files  {}", files().size()), 16, 6, 300, 26,
               17, {.name = "dg_files_header", .bold = true});
    const float files_room = divider_y - TOP - 40;
    const size_t shown = std::min(
        files().size(), static_cast<size_t>(std::max(0.f, files_room) / 30.f));
    for (size_t i = 0; i < shown; ++i) {
      const auto &file = files()[i];
      if (button(
              context, mk(files_pane.ent(), static_cast<int>(i)),
              frame.layout(0, 40 + static_cast<float>(i) * 30, 460, 30)
                  .with_label(std::format("{}    {}", file.name, file.stat))
                  .with_font("AtkinsonMock", pixels(16 * s))
                  .with_alignment(TextAlignment::Left)
                  .with_text_inset(16 * s, 0)
                  .with_custom_background(i == selected ? theme.primary : well)
                  .with_custom_text_color(frame.ink)
                  .with_debug_name(std::format("dg_file_{}", i))))
        selected = i;
    }

    auto grip =
        divider(context, mk(frame.root.ent()), Axis::Y,
                frame.layout(0, divider_y, 460, 1)
                    .with_size({pixels(460 * s), pixels(1.f)})
                    .with_custom_background(bright)
                    .with_debug_name("dg_divider")
                    .with_on_draw_fg([s, bright](RectangleType r) {
                      for (int i = -1; i <= 1; ++i)
                        afterhours::draw_circle_v(
                            {r.x + r.width / 2 + static_cast<float>(i) * 12 * s,
                             r.y + 0.5f},
                            2.5f * s, bright);
                    }));
    if (grip)
      divider_y = std::clamp(divider_y + grip.as<float>() / s, MIN_Y, MAX_Y);

    // The header button starts immediately under the line, so a press a few
    // pixels below it lands in the grip and over this button at once.
    const float history_y = divider_y + 1;
    auto history = div(context, mk(frame.root.ent()),
                       frame.layout(0, history_y, 460, BOTTOM - history_y)
                           .with_custom_background(theme.surface)
                           .with_debug_name("dg_history"));
    if (button(context, mk(history.ent()),
               frame.layout(0, 0, 460, 34)
                   .with_label(newest_first ? "COMMIT HISTORY · newest first"
                                            : "COMMIT HISTORY · oldest first")
                   .with_font("AtkinsonMock", pixels(14 * s))
                   .with_alignment(TextAlignment::Left)
                   .with_text_inset(16 * s, 0)
                   .with_custom_background(theme.surface)
                   .with_custom_text_color(frame.muted)
                   .with_debug_name("dg_history_header")))
      newest_first = !newest_first;
    const float history_room = BOTTOM - history_y - 40;
    const size_t shown_commits =
        std::min(commits().size(),
                 static_cast<size_t>(std::max(0.f, history_room) / 30.f));
    for (size_t i = 0; i < shown_commits; ++i) {
      const auto &commit =
          commits()[newest_first ? i : commits().size() - 1 - i];
      frame.text(history.ent(), std::format("{}  {}", commit[0], commit[1]), 16,
                 42 + static_cast<float>(i) * 30, 380, 26, 16,
                 {.key = static_cast<int>(i) * 2});
      frame.text(history.ent(), commit[2], 404, 42 + static_cast<float>(i) * 30,
                 40, 26, 15,
                 {.muted = true, .key = static_cast<int>(i) * 2 + 1});
    }

    // The diff the sidebar is steering.
    frame.panel(476, TOP, 668, BOTTOM - TOP, "dg_diff");
    const auto &file = files()[selected];
    frame.text(file.path, 504, 164, 520, 32, 22,
               {.name = "dg_diff_path", .bold = true});
    frame.text(
        file.stat, 1024, 166, 90, 28, 17,
        {.color = afterhours::colors::mix(theme.success, theme.font, 0.35f),
         .alignment = TextAlignment::Right});
    float y = 216;
    int key = 0;
    for (const auto &[kind, text] : file.lines) {
      const auto background =
          kind == '+'   ? afterhours::colors::mix(well, theme.success, 0.45f)
          : kind == '-' ? afterhours::colors::mix(well, theme.error, 0.45f)
                        : well;
      div(context, mk(frame.root.ent(), 400 + key),
          frame.layout(504, y, 612, 28)
              .with_custom_background(background)
              .with_label(std::format("{} {}", kind, text))
              .with_font("AtkinsonMock", pixels(16 * s))
              .with_alignment(TextAlignment::Left)
              .with_text_inset(12 * s, 0)
              .with_text_overflow(TextOverflow::Ellipsis)
              .with_custom_text_color(frame.ink)
              .with_ignore_pointer_events());
      y += 28;
      ++key;
    }

    frame.text(std::format("Divider at {:.0f} · {} files · {} commits",
                           divider_y, shown, shown_commits),
               0, 668, 560, 26, 17, {.name = "dg_position", .muted = true});
    frame.text("Press just below the line and drag across the history.", 564,
               668, 580, 26, 17, {.muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(divider_grip_lab, "System Demos",
                        "a 1px divider whose grip survives the pane below "
                        "it, with clamps and reversals",
                        DividerGripLab)
