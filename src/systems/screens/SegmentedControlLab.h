#pragma once

#include "../../external.h"
#include "../../input_mapping.h"
#include "../../plugins/screen_kit/screen_scaffold.h"
#include "../../theme_presets.h"
#include "../ExampleScreenRegistry.h"
#include "../shapes.h"
#include <afterhours/ah.h>
#include <array>
#include <string>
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
                              ScreenOptions{.bg_name = "segmented_lab_bg"});
    const float s = frame.s;
    UIStylingDefaults::get().set_grid_snapping(false);
    UIStylingDefaults::get().set_default_font("AtkinsonMock", pixels(20 * s));

    auto text = [&](int id, const std::string &label, float x, float y,
                    float w, float h, float size,
                    const std::string &name = "", bool muted = false,
                    bool bold = false) {
      auto config = frame.layout(x, y, w, h)
                        .with_label(label)
                        .with_font("AtkinsonMock", pixels(size * s))
                        .with_custom_text_color(muted ? theme.font_muted
                                                      : theme.font)
                        .with_text_overflow(TextOverflow::Wrap)
                        .with_ignore_pointer_events()
                        .with_debug_name(name);
      if (bold)
        config.with_font_weight(afterhours::colors::FontWeight::Bold);
      return div(context, mk(frame.root.ent(), id), config);
    };
    auto panel = [&](int id, float x, float y, float w, float h,
                     const std::string &name) {
      return div(context, mk(frame.root.ent(), id),
                 shapes::card(theme)
                     .with_size({pixels(w * s), pixels(h * s)})
                     .with_absolute_position(x * s, y * s)
                     .with_corner_radius(12 * s)
                     .with_ignore_pointer_events()
                     .with_debug_name(name));
    };
    auto control = [&](int id, const std::string &label, float x, float y,
                       float w, const std::string &name) {
      return button(context, mk(frame.root.ent(), id),
                    frame.layout(x, y, w, 40)
                        .with_label(label)
                        .with_font("AtkinsonMock", pixels(17 * s))
                        .with_background(Theme::Usage::Secondary)
                        .with_corner_radius(8 * s)
                        .with_debug_name(name));
    };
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

    text(0, "Segmented control lab", 48, 24, 700, 42, 32, "segmented_title",
         false, true);
    text(1,
         "imm::segmented_control, with the selected index kept by the "
         "caller.",
         48, 70, 1184, 26, 18, "", true);

    panel(2, 48, 112, 720, 272, "segmented_main_panel");
    panel(3, 800, 112, 432, 272, "segmented_keyboard_panel");
    text(10, "Activity", 72, 128, 300, 30, 20, "", false, true);
    if (control(11, "Set to Month", 440, 124, 160, "segmented_set_month"))
      view = 2;
    if (control(12, "Reset all", 616, 124, 122, "segmented_reset"))
      reset();

    auto main_control = segmented_control(
        context, mk(frame.root.ent(), 13), views, view,
        track(72, 180, 666, 44, 18, "segmented_main"));
    if (main_control)
      ++changes;
    text(14,
         "Selected view: " + std::string(views[view]) + ", index " +
             std::to_string(view),
         72, 240, 420, 30, 20, "segmented_main_value", false, true);
    text(15, "Widget changes: " + std::to_string(changes), 520, 244, 218, 24,
         17, "segmented_main_changes", true);
    text(16, std::string(view_notes[view]), 72, 276, 666, 24, 17,
         "segmented_main_note", true);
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
    text(30, "Keyboard", 824, 128, 300, 30, 20, "", false, true);
    text(31,
         "Tab stops on the track once. Left and Right select the next "
         "segment, and the ring stays on it.\n\nHover moves the ring "
         "without changing the selection.",
         824, 168, 384, 160, 17, "", true);
    text(32, "Focused main segment: " + focused, 824, 340, 384, 28, 18,
         "segmented_focused");

    text(40, "Option counts and states", 48, 402, 460, 30, 20, "", false,
         true);

    text(41, "2 options: " + std::string(two_options[two]), 48, 430, 560, 22,
         17);
    segmented_control(context, mk(frame.root.ent(), 42), two_options, two,
                      track(48, 452, 326, 38, 17, "segmented_two"));
    text(43, "Hugged labels: " + std::string(four_options[four]), 48, 500,
         560, 22, 17);
    // SegmentedStyle: segments take their labels' widths, so the track can
    // hug them instead of pricing every label at the longest one.
    auto hug_config = track(48, 522, 486, 38, 17, "segmented_four");
    hug_config.with_size({children(), pixels(38 * s)})
        .with_segmented_style(SegmentedStyle{
            .selection = theme.primary,
            .sizing = SegmentedSizing::Hug,
            .segment_padding = 14 * s});
    segmented_control(context, mk(frame.root.ent(), 44), four_options, four,
                      hug_config);
    text(45,
         "Wrapped in a 300px pane: " + std::string(grouped_options[grouped]),
         48, 570, 560, 22, 17);
    // A track per packed line. The height stated here is one line's.
    auto wrap_config = track(48, 592, 300, 36, 17, "segmented_grouped");
    wrap_config.with_segmented_style(SegmentedStyle{
        .sizing = SegmentedSizing::Hug,
        .segment_padding = 10 * s,
        .wrap = true,
        .line_gap = pixels(4 * s)});
    segmented_control(context, mk(frame.root.ent(), 46), grouped_options,
                      grouped, wrap_config);

    text(50, "5 options: " + std::string(five_options[five]), 672, 430, 560,
         22, 17);
    segmented_control(context, mk(frame.root.ent(), 51), five_options, five,
                      track(672, 452, 506, 38, 17, "segmented_five"));
    text(52, "Manual disabled: " + std::string(disabled_options[disabled]),
         672, 500, 560, 22, 17);
    auto disabled_config =
        track(672, 522, 366, 38, 17, "segmented_disabled");
    disabled_config.with_segmented_style(
        SegmentedStyle{.disabled_segments = {1}});
    segmented_control(context, mk(frame.root.ent(), 53), disabled_options,
                      disabled, disabled_config);

    text(54,
         "Default size in a 360px slot: " +
             std::string(default_options[default_size]),
         672, 570, 560, 22, 17);
    // The slot is the parent, so the control's default percent(1) width
    // means the slot rather than the whole screen. Its 40px height and 3px
    // track padding don't scale, unlike the explicit boxes above.
    auto slot = div(context, mk(frame.root.ent(), 55),
                    frame.layout(672, 592, 360, 40)
                        .with_debug_name("segmented_default_slot"));
    segmented_control(context, mk(slot.ent(), 0), default_options,
                      default_size,
                      ComponentConfig{}.with_debug_name("segmented_default"));

    text(60,
         "An empty option list is safe and draws nothing. A stale index "
         "clamps to the last option, though the library logs an error.",
         48, 684, 1184, 24, 16, "", true);
  }
};

REGISTER_EXAMPLE_SCREEN(segmented_control_lab, "System Demos",
                        "imm::segmented_control: option counts, live "
                        "selection, hug, wrap, disabled segment",
                        SegmentedControlLab)
