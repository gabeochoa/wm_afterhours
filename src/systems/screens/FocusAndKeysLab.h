#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <array>
#include <cmath>
#include <format>
#include <string>
#include <vector>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// Three keyboard doors in one room: disabled controls leave the Tab
// order (#842), an opted-in slider gets Shift, Page, Home and End
// (#814), and a long dropdown caps its visible rows without losing
// any choices (#833). Tree order matches the columns, so Tab reads
// the left column first and then the dropdowns.
struct FocusAndKeysLab : ScreenSystem<UIContext<InputAction>> {
  bool self_disabled = false;
  float keyboard_volume = 0.5f;
  float arrows_volume = 0.5f;
  size_t preset = 0;
  size_t quality = 1;

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{.bg_name = "focus_keys_bg",
                      .centered_stage = true,
                      .stage_width = 1144,
                      .lab_defaults = true});
    const float s = frame.s;
    lab::header(frame, "Focus and keys",
                "Tab skips disabled controls, the slider gets the full "
                "keyboard, and twenty presets fit in five rows.",
                {.title_name = "focus_keys_title"});

    const auto control = [&](int id, const std::string &label, float x,
                             float y, float w, const std::string &name,
                             bool disabled = false) {
      return button(context, mk(frame.root.ent(), id),
                    frame.layout(x, y, w, 44)
                        .with_label(label)
                        .with_font(frame.font, pixels(17 * s))
                        .with_background(Theme::Usage::Primary)
                        .with_corner_radius(8 * s)
                        .with_disabled(disabled)
                        .with_debug_name(name));
    };

    lab::section(frame, {0, 138, 700, 244}, "Disabled controls and Tab",
                 {.name = "focus_keys_tab_panel"});
    lab::section(frame, {0, 398, 700, 298}, "Slider keyboard, when asked",
                 {.name = "focus_keys_slider_panel"});
    lab::section(frame, {724, 138, 420, 558}, "Dropdown row cap",
                 {.name = "focus_keys_dropdown_panel"});

    // These six stay adjacent in the tree. That's what lets the e2e
    // prove the order instead of hoping nothing else slipped between.
    control(10, "Start here", 20, 192, 200, "focus_keys_start");
    control(11, "Disabled", 240, 192, 200, "focus_keys_disabled", true);
    control(12, "After disabled", 460, 192, 220, "focus_keys_after");
    frame.text("Tab from Start here lands on After disabled. The disabled "
               "button still shields what's under it; it just isn't a stop.",
               20, 248, 660, 48, 16, {.muted = true, .key = 13});
    if (control(14, self_disabled ? "Disabled now" : "Disable me (Enter)",
                20, 306, 220, "focus_keys_disable_me", self_disabled))
      self_disabled = true;
    control(15, "Landing spot", 260, 306, 200, "focus_keys_landing");
    if (control(16, "Reset", 500, 306, 140, "focus_keys_reset"))
      self_disabled = false;
    frame.text("Press Enter on Disable me and focus hands itself to "
               "Landing spot, rather than stranding Tab.",
               20, 358, 660, 24, 16, {.muted = true, .key = 17});

    frame.text("With with_slider_keys()", 20, 452, 360, 26, 19,
               {.bold = true, .key = 20});
    slider(context, mk(frame.root.ent(), 21), keyboard_volume,
           frame.layout(20, 486, 660, 44)
               .with_slider_keys()
               .with_debug_name("focus_keys_keyboard_slider"));
    frame.text(std::format(
                   "Keyboard slider: {}%   Right 1, Shift+Right 10, "
                   "Page 10, Home/End to the ends",
                   std::lround(keyboard_volume * 100.f)),
               20, 540, 660, 26, 17, {.name = "focus_keys_keyboard_value"});

    frame.text("Nobody asked this one", 20, 586, 360, 26, 19,
               {.bold = true, .key = 22});
    slider(context, mk(frame.root.ent(), 23), arrows_volume,
           frame.layout(20, 620, 660, 44)
               .with_debug_name("focus_keys_arrows_slider"));
    frame.text(std::format("Arrows slider: {}%   End and Page do nothing",
                           std::lround(arrows_volume * 100.f)),
               20, 670, 660, 24, 17,
               {.name = "focus_keys_arrows_value", .muted = true});

    std::vector<std::string> presets;
    for (int i = 1; i <= 20; ++i)
      presets.push_back(std::format("Preset {:02d}", i));
    frame.text("Twenty presets, five rows", 744, 184, 380, 26, 19,
               {.bold = true, .key = 30});
    dropdown(context, mk(frame.root.ent(), 31), presets, preset,
             frame.layout(744, 218, 380, 44)
                 .with_font(frame.font, pixels(19 * s))
                 .with_background(Theme::Usage::Primary)
                 .with_corner_radius(8 * s)
                 .with_dropdown_max_visible_rows(5)
                 .with_render_layer(10)
                 .with_debug_name("focus_keys_presets"));
    frame.text(std::format("Selected preset: {}", presets[preset]), 744,
               272, 380, 26, 17, {.name = "focus_keys_preset_value"});
    frame.text("Open it and keep pressing Down. The tray stays five rows "
               "tall, scrolls as selection moves, and Preset 20 is still "
               "there at the end.",
               744, 306, 380, 76, 16, {.muted = true, .key = 32});

    const std::vector<std::string> qualities{"Draft", "Balanced", "Best"};
    frame.text("Three choices, same cap", 744, 500, 380, 26, 19,
               {.bold = true, .key = 33});
    dropdown(context, mk(frame.root.ent(), 34), qualities, quality,
             frame.layout(744, 534, 380, 44)
                 .with_font(frame.font, pixels(19 * s))
                 .with_background(Theme::Usage::Primary)
                 .with_corner_radius(8 * s)
                 .with_dropdown_max_visible_rows(5)
                 .with_render_layer(10)
                 .with_debug_name("focus_keys_quality"));
    frame.text(std::format("Quality: {}   The cap is a ceiling, not a floor",
                           qualities[quality]),
               744, 592, 380, 48, 16,
               {.name = "focus_keys_quality_value", .muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(focus_and_keys_lab, "System Demos",
                        "disabled controls out of Tab, slider keys, and a "
                        "dropdown capped at five visible rows",
                        FocusAndKeysLab)
