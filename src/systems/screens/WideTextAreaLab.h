#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <format>
#include <string>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// An unwrapped text area that scrolls to the end of its own line
// (afterhours #775). The view follows the caret, the horizontal wheel
// moves it too, and clicks map to the text you can actually see. The
// wrapped copy below is the control: it never travels sideways.
struct WideTextAreaLab : ScreenSystem<UIContext<InputAction>> {
  static constexpr const char *LOG =
      "render frame 1842  scene=harbor_dusk  "
      "materials=weathered_oak,brushed_steel,matte_black  "
      "lights=key,fill,rim  status=all passes finished cleanly\n"
      "cache  textures=128  meshes=46  shaders=19  hit rate=98.2%  "
      "evictions=none during this frame at all\n"
      "audio  voices=12  buses=master,ambience,foley  peak=-3.1 dB";
  std::string wide = LOG;
  std::string wrapped = LOG;
  std::string short_line = "short line, nothing to scroll";

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{.bg_name = "wide_text_bg",
                      .centered_stage = true,
                      .stage_width = 1144,
                      .lab_defaults = true});
    const float s = frame.s;
    lab::header(frame, "Wide text area",
                "Wrapping is off in the log, so End carries the view to "
                "the tail of the line instead of pinning a lying caret.",
                {.title_name = "wide_text_title"});

    lab::section(frame, {0, 138, 800, 282}, "Render log (wrap off)",
                 {.name = "wide_text_panel"});
    lab::section(frame, {0, 436, 800, 260}, "Same log, wrapping on",
                 {.name = "wide_text_wrapped_panel"});
    lab::section(frame, {824, 138, 320, 558}, "What follows",
                 {.name = "wide_text_notes_panel"});

    auto area = text_area(
        context, mk(frame.root.ent(), 10), wide,
        frame.layout(20, 196, 760, 132)
            .with_font(frame.font, pixels(18 * s))
            .with_line_height(pixels(27 * s))
            .with_custom_background(frame.theme.raised_surface())
            .with_word_wrap(false)
            .with_debug_name("wide_text_area"));
    const auto &state =
        area.ent().get<afterhours::text_input::HasTextAreaState>();
    const bool tail = state.scroll_offset_x > 100.f;
    frame.text(std::format("Sideways scroll: {:.0f}px{}    Caret: byte {}",
                           state.scroll_offset_x,
                           tail ? " (scrolled sideways)" : "",
                           state.cursor_position),
               20, 342, 760, 26, 17, {.name = "wide_text_readout"});
    frame.text("Click in the log and press End. Home brings the start "
               "back; Shift+wheel scrolls without moving the caret.",
               20, 376, 760, 26, 16, {.muted = true, .key = 11});

    auto control = text_area(context, mk(frame.root.ent(), 20), wrapped,
                             frame.layout(20, 494, 760, 124)
                                 .with_font(frame.font, pixels(18 * s))
                                 .with_line_height(pixels(27 * s))
            .with_custom_background(frame.theme.raised_surface())
                                 .with_word_wrap(true)
                                 .with_debug_name("wide_text_wrapped"));
    frame.text(std::format(
                   "Wrapped scroll: {:.0f}px    Rows take the width instead",
                   control.ent()
                       .get<afterhours::text_input::HasTextAreaState>()
                       .scroll_offset_x),
               20, 634, 760, 26, 17,
               {.name = "wide_text_wrapped_readout", .muted = true});

    frame.text("One offset runs the rows, the selection, the caret and "
               "click mapping, so they can't disagree about where the "
               "text is. A caret the wheel leaves behind hides rather "
               "than clamping to the edge.",
               844, 196, 280, 150, 16, {.muted = true, .key = 30});
    frame.text("Nothing to travel", 844, 372, 280, 26, 19,
               {.bold = true, .key = 31});
    auto small = text_area(context, mk(frame.root.ent(), 32), short_line,
                           frame.layout(844, 406, 280, 76)
                               .with_font(frame.font, pixels(17 * s))
                               .with_line_height(pixels(25 * s))
            .with_custom_background(frame.theme.raised_surface())
                               .with_word_wrap(false)
                               .with_debug_name("wide_text_short"));
    frame.text(std::format("Short scroll: {:.0f}px",
                           small.ent()
                               .get<afterhours::text_input::HasTextAreaState>()
                               .scroll_offset_x),
               844, 496, 280, 26, 16,
               {.name = "wide_text_short_readout", .muted = true});
    frame.text("There's no horizontal scrollbar, matching the vertical "
               "axis, and no drag autoscroll at the edge yet.",
               844, 556, 280, 90, 16, {.muted = true, .key = 33});
  }
};

REGISTER_EXAMPLE_SCREEN(wide_text_area_lab, "System Demos",
                        "an unwrapped text area scrolling to the end of "
                        "the line, beside its wrapped control",
                        WideTextAreaLab)
