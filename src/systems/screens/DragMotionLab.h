#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <algorithm>
#include <format>
#include <map>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// Named drag groups and the composite that moves them. Archive refuses
// every drop, so no gap opens there at all; Ready takes cards from the
// backlog, the gap grows, siblings glide, and a thrown card lands with
// the pointer's velocity in it. The tab strip at the bottom is a group
// of its own, drag-out included.
struct DragMotionLab : ScreenSystem<UIContext<InputAction>> {
  struct Card {
    std::string key;
    std::string title;
    std::string badge;
  };
  std::map<std::string, std::vector<Card>> board = {
      {"backlog",
       {{"notes", "Ship notes", "docs"},
        {"icons", "Refresh the icons", "art"},
        {"search", "Index old builds", "search"}}},
      {"ready",
       {{"export", "Export layers", "core"},
        {"shortcuts", "Shortcut sheet", "help"}}},
      {"archive", {{"launch", "2024 launch", "done"}}},
  };
  std::vector<std::string> tabs = {"main.cpp", "ui.cpp", "notes.md",
                                   "build.log"};
  size_t active_tab = 0;

  std::string last_drop = "No drop yet. Drag a card, or a tab.";
  std::string last_rects = "Landing rects arrive with the drop event.";
  std::string last_out = "Drag a tab out of its strip to see a drag-out.";
  bool refused_seen = false;
  bool settling_seen = false;
  bool glide_seen = false;
  float lift_seen = 1.f;
  float tilt_seen = 0.f;

  void reset() {
    board = {
        {"backlog",
         {{"notes", "Ship notes", "docs"},
          {"icons", "Refresh the icons", "art"},
          {"search", "Index old builds", "search"}}},
        {"ready",
         {{"export", "Export layers", "core"},
          {"shortcuts", "Shortcut sheet", "help"}}},
        {"archive", {{"launch", "2024 launch", "done"}}},
    };
    tabs = {"main.cpp", "ui.cpp", "notes.md", "build.log"};
    active_tab = 0;
    last_drop = "No drop yet. Drag a card, or a tab.";
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto *state =
        afterhours::EntityHelper::get_singleton_cmp<DragGroupState>();
    // Consume before building, the way an app does: the flying preview
    // points at the card, and mk_item keeps that card the same entity
    // whichever column it lands in.
    if (state) {
      for (const auto &e : state->events) {
        if (e.source_group_id == "drag_lab_tabs") {
          if (e.source_index < 0 ||
              e.source_index >= static_cast<int>(tabs.size()))
            continue;
          std::string moved = tabs[static_cast<size_t>(e.source_index)];
          tabs.erase(tabs.begin() + e.source_index);
          const int at =
              std::clamp(e.target_index, 0, static_cast<int>(tabs.size()));
          tabs.insert(tabs.begin() + at, moved);
          active_tab = static_cast<size_t>(at);
          last_drop = std::format("Tab {} moved to position {}", moved,
                                  at + 1);
        } else if (board.contains(e.source_group_id) &&
                   board.contains(e.target_group_id)) {
          auto &from = board[e.source_group_id];
          if (e.source_index < 0 ||
              e.source_index >= static_cast<int>(from.size()))
            continue;
          Card moved = from[static_cast<size_t>(e.source_index)];
          from.erase(from.begin() + e.source_index);
          auto &to = board[e.target_group_id];
          const int at =
              std::clamp(e.target_index, 0, static_cast<int>(to.size()));
          to.insert(to.begin() + at, moved);
          last_drop = std::format("{}: {} to {}, position {}", moved.title,
                                  e.source_group_id, e.target_group_id,
                                  at + 1);
        } else {
          continue;
        }
        last_rects = std::format(
            "source {:.0f},{:.0f}  release {:.0f},{:.0f}  target "
            "{:.0f},{:.0f}  thrown at {:.0f} px/s",
            e.source_rect.x, e.source_rect.y, e.release_rect.x,
            e.release_rect.y, e.target_rect.x, e.target_rect.y,
            std::hypot(e.release_velocity.x, e.release_velocity.y));
      }
      state->events.clear();
      for (const auto &e : state->drag_outs)
        last_out = std::format(
            "Drag-out from {} index {}: a workspace would float it",
            e.source_group_id, e.source_index);
      state->drag_outs.clear();

      refused_seen = refused_seen || (state->dragging && state->drop_blocked);
      settling_seen = settling_seen || state->settling;
      glide_seen = glide_seen || !state->glides.empty();
      lift_seen = std::max(lift_seen, state->lift);
      tilt_seen = std::max(tilt_seen, std::abs(state->tilt));
    }

    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{.bg_name = "dr_bg",
                      .centered_stage = true,
                      .stage_width = 1144,
                      .lab_defaults = true});
    const float s = frame.s;
    const auto action = lab::header(
        frame, "Drag motion",
        "Groups that can say no, a preview that lifts, and tabs that "
        "drag.",
        {.title_name = "dr_title", .action_w = 180});
    if (frame.button("Reset the board", action.x, action.y, action.w,
                     {.name = "dr_reset", .height = action.h}))
      reset();
    const auto line = [&](const std::string &text, float x, float y, float w,
                          const std::string &name, bool muted = false) {
      frame.text(text, x, y, w, 24, 16, {.name = name, .muted = muted});
    };

    struct Column {
      const char *id;
      const char *title;
      const char *note;
      float x;
    };
    const std::array<Column, 3> columns{{
        {"backlog", "Backlog", "takes backlog, ready", 0},
        {"ready", "Ready", "takes backlog, ready", 388},
        {"archive", "Archive", "accepts nothing", 776},
    }};
    for (const auto &column : columns) {
      lab::section(frame, {column.x, 138, 368, 356}, column.title,
                   {.name = std::format("dr_{}_panel", column.id)});
      line(column.note, column.x + 20, 188, 328,
           std::format("dr_{}_note", column.id), true);
      auto config = frame.layout(column.x + 16, 222, 336, 256)
                        .with_flex_direction(FlexDirection::Column)
                        .with_gap(pixels(10 * s))
                        .with_no_wrap()
                        .with_drag_group_id(column.id)
                        .with_debug_name(std::format("dr_{}", column.id));
      if (std::string(column.id) == "archive")
        config.with_drag_accept_from(std::vector<std::string>{});
      else
        config.with_drag_accept_from({"backlog", "ready"});
      config.with_drag_motion(DragMotion{.lift_scale = 1.08f,
                                         .max_tilt_degrees = 5.f});
      auto group = div(context, mk(frame.root.ent(),
                                   8500 + static_cast<int>(column.x)),
                       config);
      for (const auto &card : board[column.id]) {
        auto card_ui = div(
            context, mk_item(group.ent(), card.key),
            ComponentConfig{}
                .with_size({pixels(336 * s), pixels(62 * s)})
                .with_custom_background(frame.theme.raised_surface())
                .with_border(frame.theme.control_border(), 1.f)
                .with_corner_radius(9 * s)
                .with_label(card.title)
                .with_font(frame.font, pixels(18 * s))
                .with_custom_text_color(frame.ink)
                .with_text_inset(16 * s, 0)
                .with_skip_grid_snap()
                .with_debug_name(std::format("dr_card_{}", card.key)));
        // A child, so the preview has to carry the subtree rather than a
        // flat copy of the card.
        div(context, mk(card_ui.ent(), 0),
            ComponentConfig{}
                .with_size({pixels(74 * s), pixels(24 * s)})
                .with_absolute_position(246 * s, 19 * s)
                .with_label(card.badge)
                .with_font(frame.font, pixels(14 * s))
                .with_alignment(TextAlignment::Center)
                .with_custom_background(frame.theme.primary)
                .with_corner_radius(12 * s)
                .with_ignore_pointer_events()
                .with_debug_name(std::format("dr_badge_{}", card.key)));
      }
    }

    const bool dragging = state && state->dragging;
    line(dragging && state->drop_blocked
             ? "Archive refuses this card, so no gap opens anywhere."
             : dragging ? "The gap is where it will land. Throw it."
                        : last_drop,
         0, 508, 800, "dr_status");
    line(last_rects, 0, 534, 900, "dr_rects", true);
    line(std::format("Refusal {}   glide {}   flight {}   lift {:.2f}   "
                     "lean {:.1f} degrees",
                     refused_seen ? "seen" : "not yet",
                     glide_seen ? "seen" : "not yet",
                     settling_seen ? "seen" : "not yet", lift_seen,
                     tilt_seen),
         0, 560, 900, "dr_composite", true);

    tab_container(context, mk(frame.root.ent(), 8510), tabs, active_tab,
                  frame.layout(0, 600, 1144, 50)
                      .with_font(frame.font, pixels(17 * s))
                      .with_custom_background(frame.theme.surface)
                      .with_draggable_tabs()
                      .with_drag_group_id("drag_lab_tabs")
                      .with_drag_motion()
                      .with_debug_name("dr_tabs"));
    line(std::format("Active tab: {}", tabs[active_tab]), 0, 664, 400,
         "dr_active_tab");
    line(last_out, 420, 664, 724, "dr_drag_out", true);
  }
};

REGISTER_EXAMPLE_SCREEN(drag_motion_lab, "System Demos",
                        "named drag groups that refuse drops, lift and "
                        "glide, and draggable tabs",
                        DragMotionLab)
