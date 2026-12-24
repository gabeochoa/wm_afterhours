#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <array>
#include <cmath>
#include <format>
#include <utility>
#include <vector>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// ValueUp/ValueDown with WM's own bindings. Down still moves the tray and
// still leaves a stepper, because the brackets are the keys that change a
// value; the mapping explains why they aren't Page Up and Page Down here.
struct PuzzleValueKeysLab : ScreenSystem<UIContext<InputAction>> {
  bool initial_focus = true;
  int volume = 5;
  float music = .65f;
  int hints = 3;

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    // WM's mapping is layered, so the frame loop can't check it for
    // collisions. Asking about the active layer is the app's job.
    refresh_layered_value_actions(context);
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{
            .bg_name = "puzzle_value_bg",
            .centered_stage = true,
            .stage_width = 1144,
            .lab_defaults = true,
        });
    const float s = frame.s;
    lab::header(frame, "Value keys",
                "The brackets change a value. The arrows keep navigating.",
                {.title_name = "puzzle_value_title"});

    std::vector<std::pair<afterhours::EntityID, std::string>> names;
    auto difficulty = tray(
        context, mk(frame.root.ent(), 0),
        frame.layout(0, 140, 460, 440)
            .with_custom_background(frame.theme.surface)
            .with_corner_radius(12 * s)
            .with_flex_direction(FlexDirection::Column)
            .with_debug_name("puzzle_value_tray"));
    frame.text(difficulty.ent(), "Difficulty", 20, 16, 420, 34, 25,
               {.bold = true, .key = 90});
    frame.text(difficulty.ent(), "Up and Down move this tray.", 20, 56, 420,
               28, 18, {.muted = true, .key = 91});
    names.emplace_back(difficulty.ent().id, "Difficulty tray");
    if (initial_focus) {
      context.set_focus(difficulty.ent().id);
      initial_focus = false;
    }
    static constexpr std::array<const char *, 3> LEVELS{"Relaxed",
                                                        "Broadcast", "Live"};
    const int chosen =
        std::clamp(difficulty.ent().get<HasTray>().selection_index, 0, 2);
    for (int i = 0; i < 3; ++i) {
      auto result = button(
          context, mk(difficulty.ent(), i),
          frame.layout(20, 108 + static_cast<float>(i) * 84, 420, 68)
              .with_label(LEVELS[static_cast<size_t>(i)])
              .with_font(frame.font, pixels(22 * s))
              .with_alignment(TextAlignment::Left)
              .with_text_inset(16 * s, 0)
              .with_custom_background(i == chosen
                                          ? frame.theme.primary
                                          : frame.theme.raised_surface())
              .with_border(frame.theme.subtle_border(), 1.f)
              .with_corner_radius(8 * s)
              .with_debug_name(std::format("puzzle_value_level_{}", i)));
      names.emplace_back(result.ent().id, LEVELS[static_cast<size_t>(i)]);
    }

    auto panel = div(context, mk(frame.root.ent(), 1),
                     frame.layout(484, 140, 660, 440)
                         .with_custom_background(frame.theme.surface)
                         .with_corner_radius(12 * s)
                         .with_debug_name("puzzle_value_panel"));
    frame.text(panel.ent(), "Sound and hints", 20, 16, 620, 34, 25,
               {.bold = true, .key = 90});
    frame.text(panel.ent(), "[ lowers the focused value, ] raises it.", 20,
               56, 620, 28, 18, {.muted = true, .key = 91});

    frame.text(panel.ent(), "Volume", 20, 116, 220, 32, 20, {.key = 92});
    auto volume_result = integer_stepper(
        context, mk(panel.ent(), 0), volume, 0, 10,
        frame.layout(260, 108, 360, 56)
            .with_accessible_name("Volume")
            .with_font(frame.font, pixels(22 * s))
            .with_custom_background(frame.theme.raised_surface())
            .with_border(frame.theme.subtle_border(), 1.f)
            .with_corner_radius(8 * s)
            .with_debug_name("puzzle_value_volume"));
    names.emplace_back(volume_result.ent().id, "Volume");
    for (const auto child : volume_result.cmp().children)
      names.emplace_back(child, "Volume arrow");

    frame.text(panel.ent(), "Music", 20, 216, 220, 32, 20, {.key = 93});
    auto music_result = slider(
        context, mk(panel.ent(), 1), music,
        frame.layout(260, 208, 360, 48)
            .with_font(frame.font, pixels(20 * s))
            .with_slider_style(SliderStyle{.track = frame.theme.subtle_border(),
                                           .fill = frame.theme.primary,
                                           .handle = frame.theme.font,
                                           .handle_size = pixels(22 * s),
                                           .track_thickness = pixels(8 * s)})
            .with_debug_name("puzzle_value_music"));
    // The slider's value listener lives on its background, and that's also
    // the entity Tab lands on.
    for (const auto child : music_result.cmp().children)
      names.emplace_back(child, "Music");
    names.emplace_back(music_result.ent().id, "Music");

    frame.text(panel.ent(), "Hint tokens", 20, 316, 220, 32, 20,
               {.key = 94});
    auto tokens = div(
        context, mk(panel.ent(), 2),
        frame.layout(260, 308, 360, 56)
            .with_label(std::format("{} tokens", hints))
            .with_font(frame.font, pixels(22 * s))
            .with_alignment(TextAlignment::Center)
            .with_custom_background(frame.theme.raised_surface())
            .with_border(frame.theme.subtle_border(), 1.f)
            .with_corner_radius(8 * s)
            .with_debug_name("puzzle_value_hints"));
    // A caller-built control opts in the way sliders and steppers do. The
    // callback is rebound every frame, since the entity can outlive this
    // screen instance.
    const auto adjust = [this](afterhours::Entity &, int dir) {
      hints = std::clamp(hints + dir, 0, 9);
    };
    tokens.ent().addComponentIfMissing<HasValueListener>(adjust);
    tokens.ent().get<HasValueListener>().cb = adjust;
    names.emplace_back(tokens.ent().id, "Hint tokens");

    std::string focused = "nothing";
    for (const auto &[id, label] : names)
      if (context.has_focus(id))
        focused = label;
    frame.text(
        std::format("Focus: {}   ·   {}   ·   Volume {}   ·   Music {}%   "
                    "·   {} hint tokens",
                    focused, LEVELS[static_cast<size_t>(chosen)], volume,
                    std::lround(music * 100), hints),
        0, 604, 1144, 32, 21, {.name = "puzzle_value_readout"});
    lab::status(frame,
                "Page Up and Page Down already move between WM screens, so "
                "this app binds the brackets instead.",
                0, 648, 1144, "puzzle_value_status", 18);
  }
};

REGISTER_EXAMPLE_SCREEN(puzzle_value_keys_lab, "System Demos",
                        "ValueUp and ValueDown on the brackets, while the "
                        "arrows keep navigating",
                        PuzzleValueKeysLab)
