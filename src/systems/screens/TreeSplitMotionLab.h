#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <algorithm>
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// Identity and goals. Tree rows belong to their node rather than to the
// line they happen to sit on, an empty virtual list gets a real slot in
// the middle of itself, and a split pane treats a ratio the code sets as
// somewhere to go. Dragging the divider still tracks the hand exactly.
struct TreeSplitMotionLab : ScreenSystem<UIContext<InputAction>> {
  bool inbox = false;
  bool seeded = false;
  size_t rows = 240;
  float ratio = 0.34f;
  bool split_mid_glide = false;
  float pane_width = 0.f;

  struct Node {
    std::string id;
    std::string label;
  };

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{.bg_name = "ts_bg",
                      .centered_stage = true,
                      .stage_width = 1144,
                      .lab_defaults = true});
    const float s = frame.s;
    lab::header(frame, "Tree, list and split pane",
                "Rows keep their identity, lists explain themselves when "
                "empty, and panes glide to a ratio.",
                {.title_name = "ts_title"});
    const auto caption = [&](const std::string &text, float x, float y,
                             float w, const std::string &name) {
      frame.text(text, x, y, w, 48, 16, {.name = name, .muted = true});
    };
    const auto line = [&](const std::string &text, float x, float y, float w,
                          const std::string &name, bool muted = false) {
      frame.text(text, x, y, w, 24, 16, {.name = name, .muted = muted});
    };

    lab::section(frame, {0, 138, 500, 348}, "Tree rows by identity",
                 {.name = "ts_tree_panel"});
    lab::section(frame, {516, 138, 628, 348}, "Virtual list",
                 {.name = "ts_list_panel"});
    lab::section(frame, {0, 502, 1144, 198}, "Split pane",
                 {.name = "ts_split_panel"});

    // --- Tree ------------------------------------------------------------
    caption("Insert a root above everything. Notes moves down a line and "
            "keeps its row, its selection and its chevron state.",
            20, 188, 300, "ts_tree_caption");
    if (frame.button(inbox ? "Take Inbox away" : "Insert Inbox above", 330,
                     188, 150, {.name = "ts_inbox", .height = 42}))
      inbox = !inbox;

    using Tree = TreeNode<Node>;
    const auto leaf = [](std::string id, std::string label) {
      return Tree{Node{std::move(id), std::move(label)}, {}, true};
    };
    std::vector<Tree> roots;
    if (inbox)
      roots.push_back(Tree{Node{"inbox", "Inbox"},
                           {leaf("inbox/new", "Two new files")},
                           false});
    roots.push_back(Tree{Node{"projects", "Projects"},
                         {leaf("projects/alpha", "Alpha"),
                          Tree{Node{"projects/gamma", "Gamma"},
                               {leaf("projects/gamma/plan", "Plan.md")},
                               false}},
                         false});
    roots.push_back(leaf("notes", "Notes"));
    roots.push_back(Tree{Node{"archive", "Archive"},
                         {leaf("archive/2024", "2024")},
                         false});

    auto tree_pair = mk(frame.root.ent(), 8401);
    auto &tree_state =
        deref(tree_pair).first.addComponentIfMissing<HasTreeViewState>();
    if (!seeded) {
      seeded = true;
      tree_state.expanded_nodes.insert("projects");
      tree_state.selected_node_id = "notes";
    }
    TreeViewConfig<Node> tree_config;
    tree_config.indent_width = 24 * s;
    tree_config.row_height = 30 * s;
    tree_config.animate_chevron = true;
    // The library's 150ms is right to use and too quick to look at.
    tree_config.chevron_seconds = 0.6f;
    tree_config.get_label = [](const Node &n) { return n.label; };
    tree_config.get_id = [](const Node &n) { return n.id; };
    tree_view(context, tree_pair, roots, tree_config,
              frame.layout(20, 242, 460, 196)
                  .with_font(frame.font, pixels(18 * s))
                  .with_custom_text_color(frame.ink)
                  .with_custom_background(frame.theme.raised_surface())
                  .with_corner_radius(8 * s)
                  .with_debug_name("ts_tree"));
    const auto slot_of = [&](const std::string &id) {
      const auto it = tree_state.row_slots.find(id);
      return it == tree_state.row_slots.end()
                 ? std::string("none")
                 : std::to_string(it->second);
    };
    line(std::format("Selected: {}   Notes row {}   Projects row {}",
                     tree_state.selected_node_id.empty()
                         ? "nothing"
                         : tree_state.selected_node_id,
                     slot_of("notes"), slot_of("projects")),
         20, 446, 460, "ts_tree_state");

    // --- Virtual list ------------------------------------------------------
    caption("240 rows, a bounded pool. Clear it and the list builds the "
            "empty slot itself, button included.",
            536, 188, 400, "ts_list_caption");
    if (frame.button(rows ? "Clear the list" : "Restore 240 rows", 962, 188,
                     162, {.name = "ts_list_toggle", .height = 42}))
      rows = rows ? 0 : 240;

    auto list = virtual_list(
        context, mk(frame.root.ent(), 8402), rows, 30.f * s,
        [&](size_t i, afterhours::Entity &row) {
          div(context, mk(row, 0),
              ComponentConfig{}
                  .with_size({percent(1.f), pixels(30 * s)})
                  .with_label(std::format("  Build {:03}    {}", i + 1,
                                           i % 7 == 0 ? "marked" : "plain"))
                  .with_font(frame.font, pixels(16 * s))
                  .with_custom_text_color(i % 7 == 0 ? frame.ink
                                                     : frame.muted)
                  .with_custom_background(i % 2 ? frame.theme.surface
                                                : frame.theme.raised_surface())
                  .with_ignore_pointer_events()
                  .with_debug_name(std::format("ts_row_{}", i)));
        },
        frame.layout(536, 242, 588, 190)
            .with_custom_background(frame.theme.raised_surface())
            .with_corner_radius(8 * s)
            .with_debug_name("ts_list")
            .with_empty_state([&](afterhours::Entity &slot) {
              div(context, mk(slot, 0),
                  ComponentConfig{}
                      .with_size({pixels(360 * s), pixels(30 * s)})
                      .with_label("No builds match this filter")
                      .with_font(frame.font, pixels(19 * s))
                      .with_alignment(TextAlignment::Center)
                      .with_custom_text_color(frame.ink)
                      .with_ignore_pointer_events()
                      .with_debug_name("ts_empty_message"));
              div(context, mk(slot, 1),
                  ComponentConfig{}
                      .with_size({pixels(360 * s), pixels(26 * s)})
                      .with_label("The scroll position went back to the top.")
                      .with_font(frame.font, pixels(15 * s))
                      .with_alignment(TextAlignment::Center)
                      .with_custom_text_color(frame.muted)
                      .with_ignore_pointer_events()
                      .with_debug_name("ts_empty_note"));
              if (button(context, mk(slot, 2),
                         ComponentConfig{}
                             .with_size({pixels(190 * s), pixels(40 * s)})
                             .with_label("Show every build")
                             .with_font(frame.font, pixels(16 * s))
                             .with_background(Theme::Usage::Primary)
                             .with_corner_radius(8 * s)
                             .with_debug_name("ts_empty_restore")))
                rows = 240;
            }));
    const auto range = virtual_list_range(list.ent());
    line(rows ? std::format("{} rows, {} built in the pool", rows,
                            range.last - range.first)
              : "0 rows, empty slot built by the list",
         536, 446, 500, "ts_list_state");

    // --- Split pane ----------------------------------------------------------
    caption("A preset is a goal the pane glides to over 0.9s. Grab the "
            "divider mid-glide and the drag takes over from what you see.",
            20, 552, 520, "ts_split_caption");
    const std::array<std::tuple<const char *, float, const char *>, 3>
        presets{{{"Collapse 16%", 0.16f, "ts_collapse"},
                 {"Even 50%", 0.50f, "ts_even"},
                 {"Wide sidebar 68%", 0.68f, "ts_wide"}}};
    for (size_t i = 0; i < presets.size(); ++i)
      if (frame.button(std::get<0>(presets[i]),
                       610 + static_cast<float>(i) * 176, 552, 164,
                       {.name = std::get<2>(presets[i]), .height = 40}))
        ratio = std::get<1>(presets[i]);

    auto [sidebar, bar, preview] = hsplit_pane(
        context, mk(frame.root.ent(), 8403), ratio,
        frame.layout(20, 604, 1104, 64)
            .with_custom_background(frame.theme.raised_surface())
            .with_debug_name("ts_split")
            .with_ratio_motion(0.9f),
        0.15f, 0.70f);
    sidebar.restyle(context, ComponentConfig{}
                                 .with_custom_background(frame.theme.secondary)
                                 .with_debug_name("ts_sidebar"));
    preview.restyle(context, ComponentConfig{}
                                 .with_custom_background(frame.theme.surface)
                                 .with_debug_name("ts_preview"));
    bar.ent().get<UIComponentDebug>().set("ts_divider");
    const auto pane_label = [&](afterhours::Entity &parent,
                                const std::string &text,
                                const std::string &name) {
      div(context, mk(parent, 0),
          ComponentConfig{}
              .with_size({pixels(260 * s), pixels(30 * s)})
              .with_absolute_position(16 * s, 12 * s)
              .with_label(text)
              .with_font(frame.font, pixels(18 * s))
              .with_custom_text_color(frame.ink)
              .with_ignore_pointer_events()
              .with_debug_name(name));
    };
    pane_width = sidebar.cmp().rect().width;
    pane_label(sidebar.ent(),
               std::format("Sidebar  {:.0f}px", pane_width / s),
               "ts_sidebar_label");
    pane_label(preview.ent(), "Preview", "ts_preview_label");
    const float container = 1104 * s;
    if (pane_width > 0.f && std::abs(pane_width / container - ratio) > 0.03f)
      split_mid_glide = true;
    line(std::format("Goal {:.0f}%   pane {:.0f}px   {}",
                     ratio * 100.f, pane_width / s,
                     split_mid_glide ? "caught mid-glide: yes"
                                     : "caught mid-glide: not yet"),
         20, 676, 700, "ts_split_state", true);
  }
};

REGISTER_EXAMPLE_SCREEN(tree_split_motion_lab, "System Demos",
                        "tree row identity and chevrons, a virtual list "
                        "empty slot, and a gliding split pane",
                        TreeSplitMotionLab)
