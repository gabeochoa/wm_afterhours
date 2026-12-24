#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/plugins/ui_motion.h>
#include <format>

namespace progress_motion = afterhours::motion;

// Progress that admits what it knows. A changed value tweens to the truth, an
// unknown one sweeps instead of printing a percentage, and a skeleton holds
// the layout still until the content lands. The hold button is the same idea
// in reverse: the fill is a timer the person controls.
struct ProgressSkeletonLab
    : ScreenSystem<afterhours::ui::UIContext<InputAction>> {
  float value = 0.2f;
  bool loaded = false;
  int held = 0;

  void for_each_with(afterhours::Entity &entity,
                     afterhours::ui::UIContext<InputAction> &context,
                     float) override {
    using namespace afterhours::ui;
    using namespace afterhours::ui::imm;
    auto theme = Theme{};
    apply_wm_defaults(theme);
    auto frame = begin_screen(context, entity, theme,
                              ScreenOptions{.bg_name = "progress_bg",
                                            .centered_stage = true,
                                            .stage_width = 1144,
                                            .lab_defaults = true});
    const float s = frame.s;
    const auto panel = [&](lab::Rect rect, const std::string &title,
                           const std::string &name) {
      lab::section(frame, rect, title,
                   {.name = name, .title_y = 12, .title_size = 20});
    };
    const auto config = [&](float x, float y, float w, float h,
                            const std::string &name) {
      return frame.layout(x, y, w, h)
          .with_corner_radius(8 * s)
          .with_debug_name(name);
    };
    const auto mk_name = [&](const std::string &name) {
      return mk(frame.root.ent(), ScreenFrame::identity(name, {}));
    };

    const auto action = lab::header(
        frame, "Progress and skeletons",
        "Tweened values, honest unknowns, placeholders and a hold button.",
        {.title_name = "progress_title", .action_w = 330});
    if (frame.button("Advance", action.x, action.y, 130,
                     {.name = "ps_advance", .primary = true, .height = 40}))
      value = value < 0.4f ? 0.65f : value < 0.8f ? 0.92f : 0.2f;
    const bool reduced = progress_motion::is_reduced();
    if (frame.button(reduced ? "Reduced: on" : "Reduced: off",
                     action.x + 144, action.y, 186,
                     {.name = "ps_reduced", .height = 40}))
      progress_motion::set_reduced(!reduced);

    panel({0, 136, 564, 270}, "A changed value tweens   #862", "ps_determinate");
    frame.text(std::format("Caller says {:.0f}%. This bar travels there.",
                           value * 100.f),
               20, 190, 400, 20, 15,
               {.name = "ps_value_readout", .muted = true});
    progress_bar(context, mk_name("ps_bar"), value,
                 config(20, 218, 524, 34, "ps_bar").with_value_motion(0.9f));
    frame.text("The default beside it still jumps.", 20, 270, 400, 20, 15,
               {.muted = true});
    progress_bar(context, mk_name("ps_bar_plain"), value,
                 config(20, 298, 360, 34, "ps_bar_plain"));
    circular_progress(context, mk_name("ps_ring"), value,
                      config(430, 282, 92, 92, "ps_ring")
                          .with_background(Theme::Usage::Primary)
                          .with_border(theme.secondary, 10.f)
                          .with_value_motion(0.9f));
    frame.text("ring, same tween", 410, 378, 134, 20, 14, {.muted = true});

    // No percentage on either of these, because nobody has one to print.
    panel({580, 136, 564, 270}, "Unknown stays unknown", "ps_indeterminate");
    frame.text("A segment sweeps the track.", 600, 190, 400, 20, 15,
               {.muted = true});
    progress_bar(context, mk_name("ps_sweep"), 0.5f,
                 config(600, 218, 524, 34, "ps_sweep")
                     .with_indeterminate(1.4f));
    circular_progress(context, mk_name("ps_sweep_ring"), 0.5f,
                      config(600, 282, 92, 92, "ps_sweep_ring")
                          .with_background(Theme::Usage::Primary)
                          .with_border(theme.secondary, 10.f)
                          .with_indeterminate(1.4f));
    frame.text("A quarter arc keeps turning, including under reduced "
               "motion. It's the information.",
               720, 308, 390, 44, 15, {.muted = true});

    // The skeleton blocks and the loaded card share their geometry, so
    // landing content doesn't move the layout.
    panel({0, 420, 564, 272}, "Skeletons hold the layout", "ps_skeletons");
    if (frame.button(loaded ? "Back to loading" : "Finish loading", 380, 430,
                     164,
                     {.name = "ps_load", .height = 34, .font_size = 15}))
      loaded = !loaded;
    if (loaded) {
      div(context, mk_name("ps_avatar"),
          config(20, 488, 88, 88, "ps_avatar")
              .with_custom_background(theme.primary)
              .with_corner_radius(44 * s)
              .with_label("MO")
              .with_font("AtkinsonMock", pixels(24 * s))
              .with_alignment(TextAlignment::Center));
      frame.text("Mara Okonkwo", 132, 492, 400, 30, 22,
                 {.name = "ps_loaded_name", .bold = true});
      frame.text("Twelve worlds, most of them unfinished.", 132, 530, 412, 24,
                 16, {.muted = true});
      frame.text("Last edited a minute ago, from the meadow map. The card "
                 "took the blocks' exact places.",
                 20, 600, 524, 48, 16, {.muted = true});
    } else {
      skeleton(context, mk_name("ps_avatar"),
               config(20, 488, 88, 88, "ps_avatar")
                   .with_corner_radius(44 * s),
               1.4f);
      skeleton(context, mk_name("ps_line_name"),
               config(132, 492, 240, 28, "ps_line_name"), 1.4f);
      skeleton(context, mk_name("ps_line_sub"),
               config(132, 532, 360, 20, "ps_line_sub"), 1.4f);
      skeleton(context, mk_name("ps_line_body"),
               config(20, 600, 524, 20, "ps_line_body"), 1.4f);
      skeleton(context, mk_name("ps_line_body_2"),
               config(20, 632, 430, 20, "ps_line_body_2"), 1.4f);
      frame.text(reduced ? "Reduced motion: plain blocks, no shimmer."
                         : "A soft band travels each block.",
                 20, 664, 400, 20, 14,
                 {.name = "ps_skeleton_readout", .muted = true});
    }

    panel({580, 420, 564, 272}, "Hold to confirm", "ps_hold_panel");
    frame.text("Hold for 1.2 seconds. Let go or slide off and it drains.",
               600, 480, 524, 22, 15, {.muted = true});
    if (hold_button(context, mk_name("ps_hold"), 1.2f,
                    config(600, 522, 300, 58, "ps_hold")
                        .with_label("Hold to delete")
                        .with_font("AtkinsonMock", pixels(18 * s))
                        .with_custom_background(theme.error)))
      ++held;
    hold_button(context, mk_name("ps_hold_disabled"), 1.2f,
                config(924, 522, 200, 58, "ps_hold_disabled")
                    .with_label("Disabled")
                    .with_background(Theme::Usage::Secondary)
                    .with_font("AtkinsonMock", pixels(18 * s))
                    .with_disabled(true));
    frame.text(std::format("holds completed: {}", held), 600, 604, 300, 24,
               17, {.name = "ps_hold_readout"});
    frame.text("The fill is essential motion, so reduced motion keeps the "
               "timer honest. Focus plus WidgetPress holds too.",
               600, 640, 524, 40, 14, {.muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(progress_skeleton_lab, "System Demos",
                        "progress value motion, indeterminate sweeps, "
                        "skeletons and a hold button",
                        ProgressSkeletonLab)
