#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <array>
#include <format>
#include <utility>
#include <vector>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// A puzzle menu with the section navigation puzzle used to hand-roll.
// Puzzles and Options are focus groups, so each is one Tab stop and the
// arrows wrap inside it, while Difficulty stays a tray: the pointer can
// now focus one of its items directly, and the locked row still refuses.
struct PuzzleFocusGroupsLab : ScreenSystem<UIContext<InputAction>> {
  bool initial_focus = true;
  std::array<bool, 5> options{true, false, false, true, true};

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto theme = theme_presets::neon_dark();
    // A game menu lets the mouse drive the ring on purpose. In Split mode
    // the tray item below would take focus without ever showing it.
    theme.highlight_mode = HighlightMode::FollowsMostRecentInput;
    auto frame = begin_screen(
        context, entity, theme,
        ScreenOptions{
            .bg_name = "puzzle_focus_bg",
            .centered_stage = true,
            .stage_width = 1144,
            .lab_defaults = true,
        });
    const float s = frame.s;
    lab::header(frame, "Focus groups",
                "Arrows stay in a group, and Tab moves between them.",
                {.title_name = "puzzle_focus_title"});

    std::vector<std::pair<afterhours::EntityID, std::string>> names;
    const auto panel = [&](float x, const std::string &title,
                           const std::string &name, bool group,
                           int key) {
      auto config = frame.layout(x, 140, 368, 440)
                        .with_custom_background(frame.theme.surface)
                        .with_corner_radius(12 * s)
                        .with_debug_name(name);
      if (group)
        config.with_focus_group();
      auto result = div(context, mk(frame.root.ent(), key), config);
      frame.text(result.ent(), title, 20, 16, 328, 34, 25,
                 {.bold = true, .key = 90});
      return result;
    };
    const auto row = [&](afterhours::Entity &parent, int key, int index,
                         const std::string &label, const std::string &name,
                         bool locked = false, bool disabled = false,
                         bool selected = false) {
      auto config =
          frame.layout(20, 72 + static_cast<float>(index) * 68, 328, 56)
              .with_label(label)
              .with_font(frame.font, pixels(20 * s))
              .with_alignment(TextAlignment::Left)
              .with_text_inset(16 * s, 0)
              .with_custom_background(selected
                                          ? frame.theme.primary
                                          : frame.theme.raised_surface())
              .with_border(frame.theme.subtle_border(), 1.f)
              .with_corner_radius(8 * s)
              .with_debug_name(name);
      if (locked)
        config.with_skip_tabbing(true)
            .with_custom_text_color(frame.theme.font_muted);
      if (disabled)
        config.with_disabled(true);
      auto result = button(context, mk(parent, key), config);
      names.emplace_back(result.ent().id, label);
      return result;
    };

    auto puzzles = panel(0, "Puzzles", "puzzle_focus_puzzles", true, 0);
    struct Puzzle {
      const char *label;
      const char *name;
      bool locked;
      bool disabled;
    };
    static constexpr std::array<Puzzle, 5> PUZZLES{{
        {"Lighthouse at dusk", "puzzle_focus_lighthouse", false, false},
        {"Finale — locked", "puzzle_focus_locked", true, false},
        {"Harbour in autumn", "puzzle_focus_harbour", false, false},
        {"Sunday market", "puzzle_focus_market", false, false},
        {"Winter set", "puzzle_focus_winter", false, true},
    }};
    for (int i = 0; i < 5; ++i) {
      auto result = row(puzzles.ent(), i, i, PUZZLES[static_cast<size_t>(i)].label,
                        PUZZLES[static_cast<size_t>(i)].name,
                        PUZZLES[static_cast<size_t>(i)].locked,
                        PUZZLES[static_cast<size_t>(i)].disabled);
      if (i == 0 && initial_focus) {
        context.set_focus(result.ent().id);
        initial_focus = false;
      }
    }

    auto settings = panel(388, "Options", "puzzle_focus_options", true, 1);
    static constexpr std::array<const char *, 5> OPTION_LABELS{
        "Music", "Reduce motion", "Larger text", "Hint sounds",
        "Confirm before quitting"};
    for (int i = 0; i < 5; ++i) {
      const size_t index = static_cast<size_t>(i);
      const std::string label = std::format(
          "{}: {}", OPTION_LABELS[index], options[index] ? "on" : "off");
      if (row(settings.ent(), i, i, label,
              std::format("puzzle_focus_option_{}", i)))
        options[index] = !options[index];
    }

    // The tray itself is the panel, because a direct child of an entity
    // with HasTray is what the pointer rule reads.
    auto tray_panel = tray(
        context, mk(frame.root.ent(), 2),
        frame.layout(776, 140, 368, 440)
            .with_custom_background(frame.theme.surface)
            .with_corner_radius(12 * s)
            .with_flex_direction(FlexDirection::Column)
            .with_debug_name("puzzle_focus_tray"));
    frame.text(tray_panel.ent(), "Difficulty", 20, 16, 328, 34, 25,
               {.bold = true, .key = 90});
    names.emplace_back(tray_panel.ent().id, "Difficulty tray");
    static constexpr std::array<Puzzle, 5> LEVELS{{
        {"Relaxed", "puzzle_focus_relaxed", false, false},
        {"Broadcast", "puzzle_focus_broadcast", false, false},
        {"Expert — locked", "puzzle_focus_tray_locked", true, false},
        {"Live", "puzzle_focus_live", false, false},
        {"Tournament", "puzzle_focus_tournament", false, true},
    }};
    // Only the three reachable rows are navigable, so the selection index
    // counts those and not the rows on screen.
    static constexpr std::array<int, 3> NAVIGABLE{0, 1, 3};
    const int chosen = std::clamp(
        tray_panel.ent().get<HasTray>().selection_index, 0, 2);
    for (int i = 0; i < 5; ++i)
      row(tray_panel.ent(), i, i, LEVELS[static_cast<size_t>(i)].label,
          LEVELS[static_cast<size_t>(i)].name,
          LEVELS[static_cast<size_t>(i)].locked,
          LEVELS[static_cast<size_t>(i)].disabled,
          i == NAVIGABLE[static_cast<size_t>(chosen)]);

    std::string focused = "nothing";
    for (const auto &[id, label] : names)
      if (context.has_focus(id))
        focused = label;
    frame.text(
        std::format("Focus: {}   ·   Difficulty: {}", focused,
                    LEVELS[static_cast<size_t>(
                               NAVIGABLE[static_cast<size_t>(chosen)])]
                        .label),
        0, 604, 1144, 32, 21, {.name = "puzzle_focus_readout"});
    lab::status(frame,
                "Down skips the locked puzzle and wraps in its group. Tab "
                "remembers where it left each group, and hovering Broadcast "
                "focuses that tray item itself.",
                0, 648, 1144, "puzzle_focus_status", 18);
  }
};

REGISTER_EXAMPLE_SCREEN(puzzle_focus_groups_lab, "System Demos",
                        "focus groups with one Tab stop each, beside a tray "
                        "the pointer can focus",
                        PuzzleFocusGroupsLab)
