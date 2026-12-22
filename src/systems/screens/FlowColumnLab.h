#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// A screen whose shape really is a column, written in flow. Nothing here
// knows a y coordinate or guesses how many lines a sentence takes:
// frame.flow_text measures itself with Dim::Text, and the toggle proves
// it by making the copy longer while everything below simply moves.
struct FlowColumnLab : ScreenSystem<UIContext<InputAction>> {
  bool long_copy = false;
  bool notifications = true;
  float volume = .6f;
  int saves = 0;

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{
            .bg_name = "flow_column_bg",
            .centered_stage = true,
            .stage_width = 1144,
            .lab_defaults = true,
        });
    const float s = frame.s;
    const auto action = lab::header(
        frame, "Flow column",
        "Measured text in a column. Make the copy longer and watch the "
        "rest move.",
        {.title_name = "flow_column_title", .action_w = 220});
    if (frame.button(long_copy ? "Short copy" : "Long copy", action.x,
                     action.y, action.w,
                     {.name = "flow_column_toggle", .height = action.h}))
      long_copy = !long_copy;

    auto card = frame.column(frame.root.ent(), 0, 140, 720, 520, 14,
                             "flow_column_card", frame.theme.surface);
    auto inner = frame.column(card.ent(), 24, 24, 672, 472, 14);
    frame.flow_text(inner.ent(), "Workspace", 672, 24, {.bold = true});
    frame.flow_text(
        inner.ent(),
        long_copy
            ? "This paragraph is deliberately long enough to wrap several "
              "times, because that's the case absolute layouts handle "
              "worst. In a hand-placed screen someone guessed a height "
              "for it, then guessed again when the wording changed, and "
              "every control below carries a y coordinate that encodes "
              "the guess. Here the text measures itself and the column "
              "does the rest."
            : "Short copy. The controls sit right under it.",
        672, 18, {.name = "flow_column_intro", .muted = true});
    frame.flow_text(inner.ent(), "Notification volume", 672, 18);
    slider(context, mk(inner.ent()), volume,
           ComponentConfig{}
               .with_size({pixels(672 * s), pixels(44 * s)})
               .with_debug_name("flow_column_volume"));
    frame.flow_text(
        inner.ent(),
        "Volume: " + std::to_string(static_cast<int>(volume * 100)) + "%",
        672, 16, {.name = "flow_column_volume_value", .muted = true});
    toggle_switch(context, mk(inner.ent()), notifications,
                  ComponentConfig{}
                      .with_size({pixels(672 * s), pixels(48 * s)})
                      .with_label("Email notifications")
                      .with_debug_name("flow_column_notifications"));
    frame.flow_text(inner.ent(),
                    notifications ? "Email notifications are on."
                                  : "Email notifications are off.",
                    672, 16, {.muted = true});

    auto side = frame.column(frame.root.ent(), 744, 140, 400, 520, 14,
                             "flow_column_side", frame.theme.surface);
    auto notes = frame.column(side.ent(), 24, 24, 352, 472, 14);
    frame.flow_text(notes.ent(), "What flow costs", 352, 24,
                    {.bold = true});
    frame.flow_text(
        notes.ent(),
        "Auto height makes a screenshot diff harder to predict from the "
        "source, and absolute coordinates in existing screens are pinned "
        "by geometry assertions. This suits new column-shaped labs.",
        352, 17, {.muted = true});
    frame.flow_text(notes.ent(),
                    "No library change was needed. Dim::Text, a pinned font "
                    "size and Wrap were already there.",
                    352, 17, {.muted = true});
    frame.flow_text(notes.ent(),
                    "Saves: " + std::to_string(saves), 352, 17,
                    {.name = "flow_column_saves"});
    if (button(context, mk(notes.ent()),
               ComponentConfig{}
                   .with_size({pixels(180 * s), pixels(42 * s)})
                   .with_label("Save")
                   .with_background(Theme::Usage::Primary)
                   .with_debug_name("flow_column_save")))
      ++saves;
  }
};

REGISTER_EXAMPLE_SCREEN(flow_column_lab, "System Demos",
                        "measured text in a flowing column, with copy that "
                        "can grow",
                        FlowColumnLab)
