#pragma once

#include "../../plugins/screen_kit/screen_scaffold.h"
#include <string_view>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// imm::segmented_control. The main control drives a small activity preview
// so selection does something visible, and the specimens below cover the
// option counts and states a caller is likely to ask for. Widths are
// n*segment + 6, because the track keeps 3px of padding on each side.
struct SegmentedControlLab : ScreenSystem<UIContext<InputAction>> {
  size_t view = 1;
  size_t two = 1;
  size_t four = 1;
  size_t five = 2;
  size_t grouped = 0;
  size_t disabled = 0;
  size_t default_size = 0;
  int changes = 0;

  void reset() {
    view = 1;
    two = 1;
    four = 1;
    five = 2;
    grouped = 0;
    disabled = 0;
    default_size = 0;
    changes = 0;
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto theme = Theme{};
    apply_wm_defaults(theme);
    auto frame = begin_screen(context, entity, theme,
                              ScreenOptions{.bg_name = "segmented_lab_bg",
                                              .lab_defaults = true});
    const float s = frame.s;

    // No label here: segmented_control doesn't clear config.label the way
    // rating and alert do, so naming the control that way would paint the
    // text on the track behind the segments.
    auto track = [&](float x, float y, float w, float h, float font,
                     const std::string &name) {
      return ComponentConfig{}
          .with_size({pixels(w * s), pixels(h * s)})
          .with_absolute_position(x * s, y * s)
          .with_font("AtkinsonMock", pixels(font * s))
          .with_debug_name(name);
    };

    static constexpr std::array<std::string_view, 3> views{"Day", "Week",
                                                           "Month"};
    static constexpr std::array<std::string_view, 3> view_notes{
        "Hourly activity for today.", "Daily activity for this week.",
        "Activity across the month, in seven buckets."};
    static constexpr std::array<std::array<float, 7>, 3> view_bars{{
        {{18.f, 30.f, 44.f, 38.f, 48.f, 34.f, 20.f}},
        {{34.f, 42.f, 28.f, 48.f, 40.f, 22.f, 14.f}},
        {{24.f, 30.f, 36.f, 32.f, 42.f, 48.f, 44.f}},
    }};
    static constexpr std::array<std::string_view, 2> two_options{"List",
                                                                 "Map"};
    static constexpr std::array<std::string_view, 4> four_options{
        "Small", "Medium", "Large", "X-Large"};
    static constexpr std::array<std::string_view, 5> five_options{
        "Mon", "Tue", "Wed", "Thu", "Fri"};
    static constexpr std::array<std::string_view, 6> grouped_options{
        "Space", "Folder", "Status", "Origin", "Node", "None"};
    static constexpr std::array<std::string_view, 3> disabled_options{
        "Auto", "Manual", "Off"};
    static constexpr std::array<std::string_view, 2> default_options{"Draft",
                                                                     "Final"};

    frame.text("Segmented control lab", 48, 24, 700, 42, 32,
          {.name = "segmented_title", .bold = true});
    frame.text("imm::segmented_control, with the selected index kept by the "
         "caller.", 48, 70, 1184, 26, 18,
          {.muted = true});

    frame.panel(48, 112, 720, 272, "segmented_main_panel");
    frame.panel(800, 112, 432, 272, "segmented_keyboard_panel");
    frame.text("Activity", 72, 128, 300, 30, 20, {.bold = true});
    if (frame.button("Set to Month", 440, 124, 160, {.name = "segmented_set_month"}))
      view = 2;
    if (frame.button("Reset all", 616, 124, 122, {.name = "segmented_reset"}))
      reset();

    auto main_control = segmented_control(
        context, mk(frame.root.ent(), 13), views, view,
        track(72, 180, 666, 44, 18, "segmented_main"));
    if (main_control)
      ++changes;
    frame.text("Selected view: " + std::string(views[view]) + ", index " +
             std::to_string(view), 72, 240, 420, 30, 20,
          {.name = "segmented_main_value", .bold = true});
    frame.text("Widget changes: " + std::to_string(changes), 520, 244, 218, 24, 17,
          {.name = "segmented_main_changes", .muted = true});
    frame.text(std::string(view_notes[view]), 72, 276, 666, 24, 17,
          {.name = "segmented_main_note", .muted = true});
    for (int i = 0; i < 7; ++i) {
      const float h = view_bars[view][static_cast<size_t>(i)];
      div(context, mk(frame.root.ent(), 20 + i),
          frame.layout(72 + static_cast<float>(i) * 99, 360 - h, 72, h)
              .with_background(Theme::Usage::Primary)
              .with_corner_radius(6 * s)
              .with_ignore_pointer_events()
              .with_debug_name("segmented_bar_" + std::to_string(i)));
    }

    // The track is one tray stop, and the ring sits on the selected segment.
    std::string focused = "none";
    const auto &segment_ids = main_control.ent().get<UIComponent>().children;
    for (size_t i = 0; i < segment_ids.size() && i < views.size(); ++i)
      if (segment_ids[i] == context.visual_focus_id)
        focused = std::string(views[i]);
    frame.text("Keyboard", 824, 128, 300, 30, 20, {.bold = true});
    frame.text("Tab stops on the track once. Left and Right select the next "
         "segment, and the ring stays on it.\n\nHover moves the ring "
         "without changing the selection.", 824, 168, 384, 160, 17,
          {.muted = true});
    frame.text("Focused main segment: " + focused, 824, 340, 384, 28, 18,
          {.name = "segmented_focused"});

    frame.text("Option counts and states", 48, 402, 460, 30, 20, {.bold = true});

    frame.text("2 options: " + std::string(two_options[two]), 48, 430, 560, 22, 17);
    segmented_control(context, mk(frame.root.ent(), 42), two_options, two,
                      track(48, 452, 326, 38, 17, "segmented_two"));
    frame.text("Hugged labels: " + std::string(four_options[four]), 48, 500, 560, 22, 17);
    segmented_control(
        context, mk(frame.root.ent(), 44), four_options, four,
        track(48, 522, 486, 38, 17, "segmented_four")
            .with_size({children(), pixels(38 * s)})
            .with_segmented_style({.selection = theme.primary,
                                   .sizing = SegmentedSizing::Hug,
                                   .segment_padding = 14 * s}));
    frame.text("Wrapped in a 300px pane: " + std::string(grouped_options[grouped]), 48, 570, 560, 22, 17);
    // Height stated is one packed line's.
    segmented_control(
        context, mk(frame.root.ent(), 46), grouped_options, grouped,
        track(48, 592, 300, 36, 17, "segmented_grouped")
            .with_segmented_style({.sizing = SegmentedSizing::Hug,
                                   .segment_padding = 10 * s,
                                   .wrap = true,
                                   .line_gap = pixels(4 * s)}));

    frame.text("5 options: " + std::string(five_options[five]), 672, 430, 560, 22, 17);
    segmented_control(context, mk(frame.root.ent(), 51), five_options, five,
                      track(672, 452, 506, 38, 17, "segmented_five"));
    frame.text("Manual disabled: " + std::string(disabled_options[disabled]), 672, 500, 560, 22, 17);
    segmented_control(context, mk(frame.root.ent(), 53), disabled_options,
                      disabled,
                      track(672, 522, 366, 38, 17, "segmented_disabled")
                          .with_segmented_style({.disabled_segments = {1}}));

    frame.text("Default size in a 360px slot: " +
             std::string(default_options[default_size]), 672, 570, 560, 22, 17);
    // The slot is the parent, so the control's default percent(1) width
    // means the slot rather than the whole screen. Its 40px height and 3px
    // track padding don't scale, unlike the explicit boxes above.
    auto slot = div(context, mk(frame.root.ent(), 55),
                    frame.layout(672, 592, 360, 40)
                        .with_debug_name("segmented_default_slot"));
    segmented_control(context, mk(slot.ent(), 0), default_options,
                      default_size,
                      ComponentConfig{}.with_debug_name("segmented_default"));

    frame.text("An empty option list is safe and draws nothing. A stale index "
         "clamps to the last option, though the library logs an error.", 48, 684, 1184, 24, 16,
          {.muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(segmented_control_lab, "System Demos",
                        "imm::segmented_control: option counts, live "
                        "selection, hug, wrap, disabled segment",
                        SegmentedControlLab)
