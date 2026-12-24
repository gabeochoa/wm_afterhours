#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <algorithm>
#include <array>
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// A turned container clipping to the rectangle it paints. Puzzle hit
// this on a camera feed and overpainted a thick frame instead, so
// the feed here is deliberately bigger than its card on every side,
// with a nested card hanging past the edge. The unturned twin is the
// control: same flag, same content, and the square scissor stays.
struct PuzzleRotatedClipLab : ScreenSystem<UIContext<InputAction>> {
  int angle = 18;

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{
            .bg_name = "puzzle_rotated_clip_bg",
            .centered_stage = true,
            .stage_width = 1144,
            .lab_defaults = true,
        });
    const float s = frame.s;
    const auto action = lab::header(
        frame, "Rotated clip",
        "A turned card clips its feed to its own rounded rectangle. "
        "Turn it and the clip turns with it.",
        {.title_name = "puzzle_rotated_clip_title", .action_w = 340});
    if (frame.button("-6 degrees", action.x, action.y, 164,
                     {.name = "puzzle_rotated_clip_back",
                      .height = action.h}))
      angle = std::max(0, angle - 6);
    if (frame.button("+6 degrees", action.x + 176, action.y, 164,
                     {.name = "puzzle_rotated_clip_more",
                      .height = action.h}))
      angle = std::min(24, angle + 6);

    // Specimen colour comes from status tokens, lightened toward the
    // font colour so the clip edge reads against the dark panel.
    const auto amber =
        afterhours::colors::mix(frame.theme.warning, frame.theme.font, 0.25f);
    const auto stripe =
        afterhours::colors::mix(frame.theme.error, frame.theme.font, 0.15f);
    const auto sea = frame.theme.success;

    const auto scene = [&](float panel_x, int rotation,
                           const std::string &prefix, int key) {
      if (rotation != 0)
        // The axis-aligned box a scissor had to use. It stays put
        // while the card turns away from it.
        div(context, mk(frame.root.ent(), key),
            frame.layout(panel_x + 72, 258, 420, 260)
                .with_border(frame.theme.font_muted, 1.f)
                .with_ignore_pointer_events()
                .with_debug_name(prefix + "_scissor_box"));
      auto config = frame.layout(panel_x + 72, 258, 420, 260)
                        .with_custom_background(frame.theme.secondary)
                        .with_corner_radius(36 * s)
                        .with_overflow(Overflow::Hidden)
                        .with_rotated_clip()
                        .with_debug_name(prefix + "_card");
      if (rotation != 0)
        config.with_rotation(static_cast<float>(rotation));
      auto card = div(context, mk(frame.root.ent(), key + 1), config);

      div(context, mk(card.ent(), 0),
          frame.layout(-80, -60, 580, 380)
              .with_custom_background(amber)
              .with_ignore_pointer_events()
              .with_debug_name(prefix + "_feed"));
      constexpr std::array<float, 4> bands{-36, 60, 156, 252};
      for (int i = 0; i < 4; ++i)
        div(context, mk(card.ent(), 10 + i),
            frame.layout(-80, bands[i], 580, 34)
                .with_custom_background(stripe)
                .with_ignore_pointer_events());
      div(context, mk(card.ent(), 20),
          frame.layout(262, 26, 118, 118)
              .with_custom_background(frame.theme.primary)
              .with_corner_radius(59 * s)
              .with_ignore_pointer_events());
      div(context, mk(card.ent(), 21),
          frame.layout(296, 60, 50, 50)
              .with_custom_background(frame.theme.focus)
              .with_corner_radius(25 * s)
              .with_ignore_pointer_events());
      frame.text(card.ent(), "STUDIO FEED", 28, 20, 220, 36, 27,
                 {.name = prefix + "_feed_label",
                  .bold = true,
                  .color = frame.theme.darkfont,
                  .key = 30});
      frame.text(card.ent(), "Harbour camera, live", 28, 208, 230, 28, 19,
                 {.color = frame.theme.darkfont, .key = 31});

      // Hanging past the right and bottom edges on purpose. Its own
      // content is bigger again, so both clips have work to do and
      // the outer one should still have the last word.
      auto nested = div(context, mk(card.ent(), 40),
                        frame.layout(286, 158, 170, 128)
                            .with_custom_background(frame.theme.primary)
                            .with_corner_radius(20 * s)
                            .with_overflow(Overflow::Hidden)
                            .with_rotated_clip()
                            .with_debug_name(prefix + "_nested"));
      div(context, mk(nested.ent(), 0),
          frame.layout(-50, -36, 270, 200)
              .with_custom_background(sea)
              .with_ignore_pointer_events()
              .with_debug_name(prefix + "_nested_feed"));
      frame.text(nested.ent(), "Nested", 16, 12, 120, 28, 21,
                 {.bold = true, .color = frame.theme.font, .key = 10});
      frame.text(nested.ent(), "Cut by the outer card too", 16, 44, 112, 54,
                 16, {.color = frame.theme.font, .key = 11});
    };

    lab::card(frame, {0, 138, 564, 548},
              std::format("Turned {} degrees", angle),
              {.name = "puzzle_rotated_clip_turned_panel", .key = 200});
    lab::card(frame, {580, 138, 564, 548}, "The same card, unturned",
              {.name = "puzzle_rotated_clip_control_panel", .key = 300});
    scene(0, angle, "puzzle_rotated_clip", 210);
    scene(580, 0, "puzzle_rotated_clip_control", 310);

    frame.text("The feed stops at the turned, rounded edge, well past "
               "where the muted scissor box would have cut it.",
               24, 606, 500, 58, 18,
               {.name = "puzzle_rotated_clip_note", .muted = true});
    frame.text("Unturned, the flag changes nothing. The square scissor "
               "stays, rounded corner and all.",
               604, 606, 500, 58, 18,
               {.name = "puzzle_rotated_clip_control_note", .muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(puzzle_rotated_clip_lab, "System Demos",
                        "a turned studio feed clipped to its own rounded "
                        "rectangle, beside an unturned control",
                        PuzzleRotatedClipLab)
