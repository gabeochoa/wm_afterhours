#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/plugins/ui_motion.h>
#include <array>
#include <format>

namespace control_motion = afterhours::motion;

// The real imm widgets with their own motion turned on, beside the defaults
// they would otherwise keep. Nothing here animates a widget from outside:
// every mark, knob, indicator and ring belongs to the library, which is the
// point of the opt-ins.
struct ControlMotionLab : ScreenSystem<afterhours::ui::UIContext<InputAction>> {

  size_t quality = 1;
  size_t tab = 0;
  bool receipts = false;
  bool locked = true;
  size_t period = 0;
  bool wifi = false;
  float long_value = 0.35f;
  float short_value = 0.35f;
  float default_value = 0.35f;
  size_t step_index = 1;
  size_t nav_index = 0;
  int presses = 0;
  control_motion::Track<float> theme_t;
  bool light = false;

  void for_each_with(afterhours::Entity &entity,
                     afterhours::ui::UIContext<InputAction> &context,
                     float dt) override {
    using namespace afterhours::ui;
    using namespace afterhours::ui::imm;
    if (!theme_t.started())
      theme_t.from(0.f);
    theme_t.advance(control_motion::scaled_dt(dt));

    // AH #864's theme half: the whole screen travels between two real
    // presets. The interaction fields go on afterwards, because neither
    // preset asks for them and the lerp would average them away.
    auto theme = Theme::lerp(Theme{},
                             theme_presets::sage_natural(), theme_t.value());
    apply_wm_defaults(theme);
    theme.focus_ring_motion = true;
    theme.press_scale = 0.97f;
    theme.click_hysteresis_px = 10.f;
    auto frame = begin_screen(context, entity, theme,
                              ScreenOptions{.bg_name = "control_motion_bg",
                                            .centered_stage = true,
                                            .stage_width = 1144,
                                            .lab_defaults = true});
    const float s = frame.s;
    const auto panel = [&](lab::Rect rect, const std::string &title,
                           const std::string &name) {
      lab::section(frame, rect, title,
                   {.name = name, .title_y = 12, .title_size = 20});
    };
    const auto action = [&](float x, float y, float w, float h,
                            const std::string &label,
                            const std::string &name) {
      return frame.layout(x, y, w, h)
          .with_label(label)
          .with_font("AtkinsonMock", pixels(16 * s))
          .with_background(Theme::Usage::Secondary)
          .with_corner_radius(8 * s)
          .with_debug_name(name);
    };

    const auto header_action = lab::header(
        frame, "Control motion",
        "The library's widgets, with the motion they own turned on.",
        {.title_name = "control_motion_title", .action_w = 186});
    const bool reduced = control_motion::is_reduced();
    if (frame.button(reduced ? "Reduced: on" : "Reduced: off",
                     header_action.x, header_action.y, 186,
                     {.name = "cm_reduced", .height = 40}))
      control_motion::set_reduced(!reduced);

    // AH #881. The tray stays mounted through its exit and the chevron is a
    // drawn entity, not a swapped glyph. The tabs are uneven on purpose, so
    // the one indicator has to stretch as well as glide.
    panel({0, 136, 564, 270}, "Dropdown and tabs   #881", "cm_dropdown_tabs");
    const std::vector<std::string> qualities{"Low", "Medium", "High",
                                             "Ultra"};
    dropdown(context,
             mk(frame.root.ent(), ScreenFrame::identity("cm_dropdown", {})),
             qualities, quality,
             frame.layout(20, 188, 360, 44)
                 .with_label("Quality")
                 .with_dropdown_label_width(pixels(90 * s))
                 .with_widget_motion()
                 .with_debug_name("cm_dropdown"));
    frame.text("90px label", 396, 200, 140, 20, 14, {.muted = true});
    const std::vector<std::string> tabs{"A", "Reports", "LongCategoryNameHere",
                                        "D"};
    auto tab_bar = tab_container(
        context, mk(frame.root.ent(), ScreenFrame::identity("cm_tabs", {})),
        tabs, tab,
        frame.layout(20, 278, 524, 46)
            .with_widget_motion()
            .with_debug_name("cm_tabs"));
    const std::array<const char *, 4> pages{
        "A short tab, so the indicator starts narrow.",
        "Reports, and the indicator follows.",
        "A long category. The same rect glides and stretches.",
        "D, back to narrow."};
    frame.text(pages[tab], 20, 340, 524, 24, 17,
               {.name = "cm_tab_page"});
    const auto previous = tab_previous_index(tab_bar.ent());
    frame.text(
        std::format("tab_previous_index: {}   ·   quality: {}",
                    previous ? std::to_string(*previous) : "none",
                    qualities[quality]),
        20, 374, 524, 20, 14, {.name = "cm_tab_readout", .muted = true});

    // AH #883.
    panel({580, 136, 564, 270}, "Marks, dots and knobs   #883", "cm_marks");
    // An unchecked animated box is the surface colour, so it needs a
    // darker ground than the panel before anyone can see it.
    div(context, mk(frame.root.ent(), ScreenFrame::identity("cm_marks_inset", {})),
        frame.layout(592, 178, 532, 56)
            .with_custom_background(theme.background)
            .with_corner_radius(10 * s)
            .with_ignore_pointer_events()
            .with_debug_name("cm_marks_inset"));
    checkbox(context,
             mk(frame.root.ent(), ScreenFrame::identity("cm_checkbox", {})),
             receipts,
             frame.layout(600, 182, 48, 48)
                 .with_background(Theme::Usage::Primary)
                 .with_corner_radius(8 * s)
                 .with_widget_motion()
                 .with_debug_name("cm_checkbox"));
    frame.text("Email receipts", 664, 194, 220, 24, 17);
    checkbox(context,
             mk(frame.root.ent(), ScreenFrame::identity("cm_locked", {})),
             locked,
             frame.layout(920, 182, 48, 48)
                 .with_background(Theme::Usage::Primary)
                 .with_corner_radius(8 * s)
                 .with_widget_motion()
                 .with_disabled(true)
                 .with_debug_name("cm_locked"));
    frame.text("Locked", 984, 194, 140, 24, 17, {.muted = true});
    {
      auto holder = div(
          context,
          mk(frame.root.ent(), ScreenFrame::identity("cm_radio_holder", {})),
          frame.layout(600, 234, 260, 168)
              .with_flex_direction(FlexDirection::Column)
              .with_debug_name("cm_radio_holder"));
      radio_group(context, mk(holder.ent(), 0),
                  std::array<std::string_view, 3>{"Day", "Week", "Month"},
                  period,
                  ComponentConfig{}
                      .with_size({pixels(260 * s), pixels(44 * s)})
                      .with_font("AtkinsonMock", pixels(17 * s))
                      .with_widget_motion()
                      .with_debug_name("cm_radio"));
    }
    toggle_switch(context,
                  mk(frame.root.ent(), ScreenFrame::identity("cm_wifi", {})),
                  wifi,
                  frame.layout(880, 252, 244, 52)
                      .with_label("Wi-Fi")
                      .with_widget_motion()
                      .with_toggle_row_target()
                      .with_debug_name("cm_wifi"));
    frame.text("Hold the knob: it widens towards the middle. The whole row "
               "toggles.",
               880, 318, 244, 44, 14, {.muted = true});
    frame.text(std::format("receipts {}   ·   period {}   ·   Wi-Fi {}",
                           receipts ? "on" : "off", period,
                           wifi ? "on" : "off"),
               880, 374, 244, 20, 14,
               {.name = "cm_marks_readout", .muted = true});

    // AH #885. The fixed thumb is the same size on both tracks; the default
    // beside it is still a quarter of whatever it was given.
    panel({0, 420, 564, 272}, "Slider and stepper   #885", "cm_values");
    frame.text(std::format("Fixed thumb, long track   {:.0f}%",
                           long_value * 100.f),
               20, 468, 400, 20, 14, {.name = "cm_long_label", .muted = true});
    slider(context,
           mk(frame.root.ent(), ScreenFrame::identity("cm_slider_long", {})),
           long_value,
           frame.layout(20, 488, 524, 44)
               .with_fixed_slider_thumb()
               .with_widget_motion()
               .with_debug_name("cm_slider_long"));
    frame.text("Fixed, short", 20, 540, 240, 20, 14, {.muted = true});
    frame.text("Default handle", 304, 540, 240, 20, 14, {.muted = true});
    slider(context,
           mk(frame.root.ent(), ScreenFrame::identity("cm_slider_short", {})),
           short_value,
           frame.layout(20, 560, 240, 44)
               .with_fixed_slider_thumb()
               .with_widget_motion()
               .with_debug_name("cm_slider_short"));
    slider(context,
           mk(frame.root.ent(),
              ScreenFrame::identity("cm_slider_default", {})),
           default_value,
           frame.layout(304, 560, 240, 44)
               .with_debug_name("cm_slider_default"));
    frame.text("Stepper", 20, 612, 200, 20, 14, {.muted = true});
    frame.text("Navigation", 340, 612, 200, 20, 14, {.muted = true});
    const std::vector<std::string> levels{"Low", "Medium", "High", "Ultra"};
    stepper(context,
            mk(frame.root.ent(), ScreenFrame::identity("cm_stepper", {})),
            levels, step_index,
            frame.layout(20, 634, 300, 48)
                .with_widget_motion()
                .with_debug_name("cm_stepper"),
            3);
    const std::vector<std::string> pages_nav{"One", "Two", "Three"};
    navigation_bar(
        context, mk(frame.root.ent(), ScreenFrame::identity("cm_nav", {})),
        pages_nav, nav_index,
        frame.layout(340, 634, 204, 48)
            .with_widget_motion()
            .with_debug_name("cm_nav"));

    // AH #864.
    panel({580, 420, 564, 272}, "Press, hover, focus, theme   #864",
          "cm_feedback");
    button(context,
           mk(frame.root.ent(), ScreenFrame::identity("cm_hover", {})),
           action(600, 480, 160, 48, "Hover me", "cm_hover")
               .with_custom_hover_bg(
                   afterhours::colors::lighten(theme.success, 0.25f))
               .with_hover_motion(0.45f));
    if (button(context,
               mk(frame.root.ent(), ScreenFrame::identity("cm_press", {})),
               action(780, 480, 160, 48, "Press me", "cm_press")
                   .with_press_scale(0.86f)
                   .with_custom_pressed_bg(
                       afterhours::colors::lighten(theme.warning, 0.2f))))
      ++presses;
    button(context,
           mk(frame.root.ent(), ScreenFrame::identity("cm_disabled", {})),
           action(960, 480, 164, 48, "Disabled", "cm_disabled")
               .with_disabled(true));
    frame.text("Hover crossfades. A press scales and repaints.",
               600, 536, 524, 20, 14, {.muted = true});
    const std::array<std::pair<const char *, const char *>, 3> focus{
        {{"First", "cm_focus_0"},
         {"Second", "cm_focus_1"},
         {"A wider third button", "cm_focus_2"}}};
    const std::array<float, 3> focus_x{600, 740, 900};
    const std::array<float, 3> focus_w{124, 144, 224};
    for (size_t i = 0; i < focus.size(); ++i)
      button(context,
             mk(frame.root.ent(),
                ScreenFrame::identity(focus[i].second, {})),
             action(focus_x[i], 572, focus_w[i], 44, focus[i].first,
                    focus[i].second));
    frame.text("Tab or click through them. One ring travels.", 600, 624, 400,
               20, 14, {.muted = true});
    if (frame.button(light ? "Lerp to dark" : "Lerp to light", 600, 650, 180,
                     {.name = "cm_theme", .height = 36, .font_size = 15})) {
      light = !light;
      theme_t.to(light ? 1.f : 0.f,
                 control_motion::ease(1.2f, control_motion::ease_in_out_strong()));
    }
    frame.text(std::format("Theme::lerp {:.2f}   ·   presses {}",
                           theme_t.value(), presses),
               800, 658, 324, 20, 14,
               {.name = "cm_theme_readout", .muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(control_motion_lab, "System Demos",
                        "widget motion: dropdown and tabs, checkbox, radio "
                        "and toggle, slider and stepper, press and focus",
                        ControlMotionLab)
