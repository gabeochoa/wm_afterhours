#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/drawing_helpers.h>
#include <afterhours/src/plugins/immediate_modal.h>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// immediate_modal::row over a scene, with no entity and no UI context
// anywhere near the prompt itself. This screen owns the state, calls row()
// while the question is open, and closes it by stopping. The input is the
// real thing: read_input() in update, handed to row() in the draw, so the
// arrows and clicks the e2e injects go through the door a player's would.
struct ImmediateModalLab : ScreenSystem<UIContext<InputAction>> {
  static constexpr float SCENE_W = 800.f;
  static constexpr float SCENE_H = 540.f;

  afterhours::immediate_modal::State state{};
  afterhours::immediate_modal::Input pending{};
  bool open = true;
  std::string answer = "No answer yet";

  static afterhours::immediate_modal::Spec spec() {
    afterhours::immediate_modal::Spec out;
    out.title = "Something is growing";
    out.body = "A pale shoot came up through the salt overnight. It is "
               "drinking from the cistern, and the cistern only has three "
               "days left in it.";
    out.choices = {"Water it", "Study it", "Leave it"};
    out.cancel_choice = 2;
    return out;
  }

  // The default style at this panel's scale. The font stays unset, which is
  // the backend default the library resolves each frame.
  static afterhours::immediate_modal::Style style(float s) {
    afterhours::immediate_modal::Style out;
    out.title_size *= s;
    out.body_size *= s;
    out.choice_size *= s;
    out.panel_width *= s;
    out.padding *= s;
    out.gap *= s;
    out.choice_height *= s;
    return out;
  }

  static void draw_scene(RectangleType r) {
    using namespace afterhours;
    const float k = r.width / SCENE_W;
    const auto at = [&](float x, float y) {
      return Vector2Type{r.x + x * k, r.y + y * k};
    };
    const auto rect = [&](float x, float y, float w, float h) {
      return RectangleType{r.x + x * k, r.y + y * k, w * k, h * k};
    };
    draw_rectangle_gradient_v(r, {246, 206, 148, 255}, {238, 184, 122, 255});
    draw_circle_v(at(680.f, 96.f), 54.f * k, {250, 226, 160, 255});
    draw_circle_v(at(680.f, 96.f), 40.f * k, {255, 240, 190, 255});
    draw_rectangle(rect(0.f, 330.f, 800.f, 210.f), {196, 140, 92, 255});
    draw_rectangle(rect(0.f, 330.f, 800.f, 7.f), {160, 108, 70, 255});
    for (int i = 0; i < 9; ++i) {
      const float x = 60.f + static_cast<float>(i) * 88.f;
      const float y = 386.f + static_cast<float>(i % 3) * 40.f;
      draw_rectangle(rect(x - 3.f, y - 54.f, 6.f, 56.f), {74, 104, 62, 255});
      draw_circle_v(at(x, y - 68.f), 24.f * k, {96, 142, 76, 255});
      draw_circle_v(at(x - 17.f, y - 50.f), 16.f * k, {120, 166, 88, 255});
      draw_circle_v(at(x + 18.f, y - 54.f), 14.f * k, {82, 126, 68, 255});
    }
    // The cistern the question is about.
    draw_rectangle(rect(612.f, 262.f, 112.f, 96.f), {112, 128, 144, 255});
    draw_rectangle(rect(600.f, 242.f, 136.f, 24.f), {70, 80, 96, 255});
    draw_rectangle(rect(612.f, 300.f, 112.f, 12.f), {70, 80, 96, 255});
    draw_rectangle(rect(0.f, 0.f, 800.f, 46.f), {52, 44, 38, 255});
    draw_text("SALT FLAT   day 14   water 3", r.x + 18.f * k,
              r.y + 12.f * k, 22.f * k, {246, 232, 200, 255});
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{.bg_name = "immediate_modal_bg",
                      .centered_stage = true,
                      .stage_width = 1144,
                      .lab_defaults = true});
    const float s = frame.s;
    lab::header(frame, "Immediate modal",
                "One row() call a frame, and the state is this screen's. "
                "Closing it is stopping calling it.",
                {.title_name = "immediate_modal_title"});

    // Raw backend input, taken in update and spent by the draw. WM lays
    // out in the window's own coordinates, so the mouse needs no letterbox
    // mapping here; a game that present-letterboxes would map it first and
    // pass the result in the same Input. Taking it here rather than in the
    // draw also means a second draw of the same frame can't move the
    // selection twice.
    pending = afterhours::immediate_modal::read_input();

    div(context, mk(frame.root.ent(), 10),
        frame.layout(0, 140, SCENE_W, SCENE_H)
            .with_custom_background(frame.theme.surface)
            .with_ignore_pointer_events()
            .with_debug_name("immediate_modal_scene")
            .with_on_draw_fg([this, s](RectangleType r) {
              draw_scene(r);
              if (!open)
                return;
              namespace modal = afterhours::immediate_modal;
              const modal::Input input = pending;
              pending.mouse_pressed = false;
              pending.left = pending.right = pending.accept = false;
              pending.cancel = false;
              const modal::Spec question = spec();
              const modal::Result out =
                  modal::row(state, question, r, input, style(s));
              if (out.status == modal::Status::Chosen) {
                open = false;
                answer = fmt::format("Chosen · {}",
                                     question.choices[static_cast<size_t>(
                                         out.choice)]);
              } else if (out.status == modal::Status::Cancelled) {
                open = false;
                answer = fmt::format("Cancelled · cancel choice {} ({})",
                                     out.choice,
                                     question.choices[static_cast<size_t>(
                                         out.choice)]);
              }
            }));

    lab::section(frame, {824, 140, 320, 540}, "The prompt",
                 {.name = "immediate_modal_readouts"});
    const auto question = spec();
    const auto layout = afterhours::immediate_modal::layout(
        question, {0.f, 0.f, SCENE_W, SCENE_H}, style(1.f));
    frame.text(answer, 844, 196, 284, 56, 20,
               {.name = "immediate_modal_answer", .bold = true});
    const std::array<std::string, 7> lines{
        open ? "Open · row() runs this frame"
             : "Closed · row() isn't called",
        fmt::format("selected {} · {}",
                    state.selected,
                    question.choices[static_cast<size_t>(std::clamp(
                        state.selected, 0, 2))]),
        fmt::format("panel ({:.0f}, {:.0f}) {:.0f}x{:.0f} in the scene",
                    layout.panel.x, layout.panel.y, layout.panel.width,
                    layout.panel.height),
        fmt::format("{} body lines, {} choice rects", layout.body_lines.size(),
                    layout.choices.size()),
        fmt::format("first choice ({:.0f}, {:.0f}) {:.0f}x{:.0f}",
                    layout.choices[0].x, layout.choices[0].y,
                    layout.choices[0].width, layout.choices[0].height),
        "One layout feeds the drawing and",
        "the hit test, so they can't drift.",
    };
    for (size_t i = 0; i < lines.size(); ++i)
      frame.text(lines[i], 844, 262 + static_cast<float>(i) * 28.f, 284, 26,
                 16,
                 {.name = fmt::format("immediate_modal_line_{}", i),
                  .muted = i > 1});

    frame.text("Arrows move · Enter answers", 844, 480, 284, 26, 17,
               {.name = "immediate_modal_keys"});
    frame.text("Escape cancels · a choice takes a click, the backdrop "
               "doesn't",
               844, 508, 284, 52, 16,
               {.name = "immediate_modal_keys_2", .muted = true});
    // Only while it's closed. A focusable button sitting beside an open
    // prompt takes the arrows and then eats the Enter meant for row(),
    // which the first e2e run demonstrated rather than theorised.
    if (!open &&
        frame.button("Ask again", 844, 584, 180,
                     {.name = "immediate_modal_again", .height = 44})) {
      state = {};
      open = true;
      answer = "No answer yet";
      pending = {};
    }
  }
};

REGISTER_EXAMPLE_SCREEN(immediate_modal_lab, "System Demos",
                        "a modal row driven by real keys and mouse, with no "
                        "UI context",
                        ImmediateModalLab)
