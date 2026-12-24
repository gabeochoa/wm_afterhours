#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/plugins/polyline.h>
#include <format>
#include <functional>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// One novel outline, driven both ways. The tree takes arrows, Home/End
// and Shift ranges while it holds focus, and a row can also be dragged to
// a line between rows. The widget never edits the outline itself, so this
// screen applies each queued drop to its own roots, the way any consumer
// would.
struct OutlineTreeLab : ScreenSystem<UIContext<InputAction>> {
  struct Entry {
    std::string id;
    std::string title;
    std::string words;
  };
  using Node = TreeNode<Entry>;

  std::vector<Node> roots = default_outline();
  bool seeded = false;
  bool reset_requested = false;
  std::string last_move = "Nothing moved yet.";

  static Node scene(const char *id, const char *title, const char *words) {
    return Node{Entry{id, title, words}, {}, true};
  }

  static std::vector<Node> default_outline() {
    return {
        Node{Entry{"chapter_1", "Chapter 1: The harbour", "6,240"},
             {scene("scene_1", "Scene 1: Arrival", "1,480"),
              scene("scene_2", "Scene 2: The ledger", "1,720"),
              scene("scene_3", "Scene 3: Low tide", "1,390"),
              scene("scene_4", "Scene 4: The letter", "1,650")},
             false},
        Node{Entry{"chapter_2", "Chapter 2: Winter", "4,910"},
             {scene("scene_5", "Scene 5: First snow", "1,610"),
              scene("scene_6", "Scene 6: Frozen ink", "1,540"),
              scene("scene_7", "Scene 7: The claim", "1,760")},
             false},
        Node{Entry{"chapter_3", "Chapter 3: The crossing", "3,180"},
             {scene("scene_8", "Scene 8: The ferry", "1,590"),
              scene("scene_9", "Scene 9: What the tide took", "1,590")},
             false},
        Node{Entry{"appendix", "Appendix", "820"},
             {scene("tides", "Tide tables", "820")},
             false},
        scene("notes", "Notes", ""),
    };
  }

  static void seed(HasTreeViewState &state) {
    state.expanded_nodes = {"chapter_1", "chapter_2"};
    // A restored session with two scenes picked. select_only can't say
    // this, so the fields are set together and stay consistent.
    state.selected_node_ids = {"scene_2", "scene_3"};
    state.selected_node_id = "scene_3";
    state.cursor_node_id = "scene_3";
    state.selection_anchor_id = "scene_2";
    state.drop_events.clear();
    state.drag.reset();
    state.drag_armed.reset();
  }

  static std::string title_of(const std::vector<Node> &nodes,
                              const std::string &id) {
    for (const auto &node : nodes) {
      if (node.data.id == id)
        return node.data.title;
      if (auto found = title_of(node.children, id); !found.empty())
        return found;
    }
    return {};
  }

  // The caller's half of a drop. target_index counts the sibling list
  // without the dragged node, so this is an erase and an insert with no
  // adjustment for which way the node travelled.
  static bool apply_drop(std::vector<Node> &roots,
                         const TreeDropEvent &event) {
    std::function<std::vector<Node> *(std::vector<Node> &,
                                      const std::string &)>
        children_of = [&](std::vector<Node> &nodes,
                          const std::string &id) -> std::vector<Node> * {
      for (auto &node : nodes) {
        if (node.data.id == id)
          return &node.children;
        if (auto *found = children_of(node.children, id))
          return found;
      }
      return nullptr;
    };
    std::function<bool(std::vector<Node> &, Node &)> take =
        [&](std::vector<Node> &nodes, Node &out) {
          for (size_t i = 0; i < nodes.size(); i++) {
            if (nodes[i].data.id == event.dragged_id) {
              out = std::move(nodes[i]);
              nodes.erase(nodes.begin() + static_cast<long>(i));
              return true;
            }
            if (take(nodes[i].children, out))
              return true;
          }
          return false;
        };
    Node moved;
    if (!take(roots, moved))
      return false;
    auto *target =
        event.target_parent_id ? children_of(roots, *event.target_parent_id)
                               : &roots;
    if (!target)
      return false;
    const int at =
        std::clamp(event.target_index, 0, static_cast<int>(target->size()));
    target->insert(target->begin() + at, std::move(moved));
    return true;
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{
            .bg_name = "outline_bg",
            .centered_stage = true,
            .stage_width = 1144,
            .lab_defaults = true,
        });
    const float s = frame.s;
    const auto action = lab::header(
        frame, "Outline",
        "Arrows and Shift work the tree from the keyboard. Rows also drag.",
        {.title_name = "outline_title", .action_w = 200});
    if (frame.button("Reset outline", action.x, action.y, action.w,
                     {.name = "outline_reset", .height = action.h}))
      reset_requested = true;

    div(context, mk(frame.root.ent()),
        frame.layout(0, 140, 712, 536)
            .with_custom_background(frame.theme.surface)
            .with_corner_radius(12 * s)
            .with_debug_name("outline_panel"));
    frame.text("Harbour ledger", 20, 156, 400, 28, 20, {.bold = true});
    frame.text("Words", 592, 158, 100, 26, 17,
               {.muted = true, .alignment = TextAlignment::Right});
    // The frame sits behind the tree rather than on its config, because a
    // config border is inherited by every row.
    div(context, mk(frame.root.ent()),
        frame.layout(16, 198, 680, 452)
            .with_custom_background(frame.theme.background)
            .with_border(frame.theme.control_border(), 1.f)
            .with_debug_name("outline_tree_frame"));

    auto tree_pair = mk(frame.root.ent());
    auto [tree_entity, tree_parent] = deref(tree_pair);
    (void)tree_parent;
    auto &state = tree_entity.addComponentIfMissing<HasTreeViewState>();
    if (!seeded || reset_requested) {
      if (reset_requested) {
        roots = default_outline();
        last_move = "Nothing moved yet.";
      }
      seed(state);
      seeded = true;
      reset_requested = false;
    }

    TreeViewConfig<Entry> config;
    config.indent_width = 28 * s;
    config.row_height = 36 * s;
    config.selection_mode = TreeSelectionMode::Multiple;
    config.drag_and_drop = true;
    config.get_id = [](const Entry &entry) { return entry.id; };
    config.get_label = [](const Entry &entry) { return entry.title; };
    config.render_row = [&context, &frame, s](afterhours::Entity &row,
                                               const Entry &entry,
                                               const TreeRowInfo &info) {
      auto title = ComponentConfig{}
                       .with_size(ComponentSize{expand(), percent(1.f)})
                       .with_label(entry.title)
                       .with_alignment(TextAlignment::Left)
                       .with_text_inset(26.f * s, 0.f)
                       .with_font(frame.font, pixels(18 * s))
                       .with_text_overflow(TextOverflow::Ellipsis)
                       .with_custom_text_color(frame.theme.font)
                       .with_auto_text_color(false)
                       .with_transparent_bg()
                       .with_skip_tabbing(true)
                       .with_ignore_pointer_events()
                       .with_debug_name("outline_row_" + entry.id);
      if (info.expandable)
        title.with_font_weight(afterhours::colors::FontWeight::Bold);
      if (info.expandable)
        title.with_on_draw_fg([s, open = info.expanded,
                               color = frame.theme.font_muted](
                                  RectangleType r) {
          afterhours::polyline::draw_chevron_in_rect(
              RectangleType{r.x + 6.f * s, r.y + 12.f * s, 12.f * s,
                            12.f * s},
              open ? afterhours::polyline::ChevronDirection::Down
                   : afterhours::polyline::ChevronDirection::Right,
              2.f * s, color);
        });
      div(context, mk(row, 0), title);
      div(context, mk(row, 1),
          ComponentConfig{}
              .with_size(ComponentSize{pixels(92 * s), percent(1.f)})
              .with_label(entry.words)
              .with_alignment(TextAlignment::Right)
              .with_text_inset(14.f * s, 0.f)
              .with_font(frame.font, pixels(16 * s))
              .with_custom_text_color(info.selected ? frame.theme.font
                                                    : frame.theme.font_muted)
              .with_auto_text_color(false)
              .with_transparent_bg()
              .with_skip_tabbing(true)
              .with_ignore_pointer_events());
    };
    tree_view(context, tree_pair, roots, config,
              frame.layout(17, 199, 678, 450)
                  .with_font(frame.font, pixels(18 * s))
                  .with_custom_text_color(frame.theme.font)
                  .with_debug_name("outline_tree"));

    for (const auto &event : state.take_drop_events()) {
      if (!apply_drop(roots, event))
        continue;
      last_move = std::format(
          "Moved {} to {} ({}).", title_of(roots, event.dragged_id),
          event.target_parent_id ? title_of(roots, *event.target_parent_id)
                                 : std::string("the top level"),
          event.kind == TreeDropKind::Reparent ? "reparent" : "reorder");
    }

    div(context, mk(frame.root.ent()),
        frame.layout(736, 140, 408, 536)
            .with_custom_background(frame.theme.surface)
            .with_corner_radius(12 * s)
            .with_debug_name("outline_side"));

    const auto rows = tree_visible_rows(roots, config, state);
    std::string selected;
    size_t selected_count = 0;
    for (const auto &row : rows) {
      if (!state.is_selected(row.id))
        continue;
      selected +=
          std::format("{}{}", selected.empty() ? "" : "\n", row.node->data.title);
      ++selected_count;
    }
    frame.text(std::format("Selected ({})", selected_count), 760, 160, 360,
               30, 21, {.name = "outline_selected_count", .bold = true});
    frame.text(selected.empty() ? "Nothing selected." : selected, 760, 196,
               360, 76, 17, {.name = "outline_selected", .muted = true});
    frame.text("Cursor", 760, 292, 360, 28, 21, {.bold = true});
    frame.text(title_of(roots, state.cursor_node_id), 760, 326, 360, 28, 17,
               {.name = "outline_cursor", .muted = true});

    std::string drag = last_move;
    if (state.drag) {
      const std::string what = title_of(roots, state.drag->id);
      if (state.drag->target) {
        const auto &target = *state.drag->target;
        drag = std::format(
            "Dragging {}\n{} to {}", what,
            target.kind == TreeDropKind::Reparent ? "Reparent" : "Reorder",
            target.parent_id ? title_of(roots, *target.parent_id)
                             : std::string("the top level"));
      } else {
        drag = std::format("Dragging {}\nNowhere it can land here.", what);
      }
    }
    frame.text(state.drag ? "Drag" : "Last move", 760, 380, 360, 28, 21,
               {.bold = true});
    frame.text(drag, 760, 414, 360, 56, 17,
               {.name = "outline_drag", .muted = true});
    frame.text("Driving it", 760, 504, 360, 28, 21, {.bold = true});
    frame.text("Click a row, then use the arrows. Left and Right close, "
               "open and walk into chapters, Shift extends a range from "
               "its anchor, and Home and End take the ends. Drag a scene "
               "between two rows to move it.",
               760, 540, 360, 110, 17, {.muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(outline_tree_lab, "System Demos",
                        "a novel outline with tree keyboard, ranges and drag",
                        OutlineTreeLab)
