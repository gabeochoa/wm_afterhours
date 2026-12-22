#pragma once

#include "../../plugins/screen_kit/screen_scaffold.h"
#include <bitset>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

struct CheckboxShowcase : ScreenSystem<UIContext<InputAction>> {
  // Checkbox with label values
  bool labeled_primary = true;
  bool labeled_secondary = false;
  bool labeled_accent = true;

  // No-label checkbox values
  bool no_label_1 = true;
  bool no_label_2 = false;
  bool no_label_3 = true;
  bool no_label_4 = false;

  // Disabled checkbox values
  bool disabled_checked = true;
  bool disabled_unchecked = false;

  // Checkbox group values
  std::bitset<4> options_group{0b0101};
  std::bitset<3> min_max_group{0b001};
  std::string last_change = "none";

  void reset() {
    labeled_primary = labeled_accent = no_label_1 = no_label_3 = disabled_checked = true;
    labeled_secondary = no_label_2 = no_label_4 = disabled_unchecked = false;
    options_group = 0b0101;
    min_max_group = 0b001;
    last_change = "Demo defaults restored";
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    const auto theme = afterhours::ui::theme_presets::neon_dark();
    // The screen's own text colours ride ScreenOptions, and the centred
    // 1144 root is the content card it used to centre by hand. The guard
    // stays before begin_screen so a degenerate scale still draws nothing.
    if (std::min(context.screen_height / 720.f, context.screen_width / 1280.f) <= 0.f)
      return;
    auto frame = begin_screen(
        context, entity, theme,
        ScreenOptions{.ink = afterhours::Color{236, 242, 251, 255},
                      .muted = afterhours::Color{182, 197, 219, 255},
                      .root_name = "card",
                      .centered_stage = true,
                      .stage_width = 1144,
                      .text_overflow = TextOverflow::Clip});
    const float s = frame.s;
    const auto ink = frame.ink;
    const auto muted = frame.muted;
    const auto box = [frame](float x, float y, float w, float h) {
      return frame.layout(x, y, w, h);
    };
    int id = 0;
    const auto outline = [&](afterhours::Entity &parent, float x, float y, bool disabled,
                             afterhours::Color accent_color = {236, 242, 251, 255}) {
      div(context, mk(parent, id++), box(x, y, 22, 22).with_ignore_pointer_events()
          .with_border(disabled ? afterhours::colors::darken(ink, .5f) : accent_color, pixels(2 * s))
          .with_corner_radius(4 * s));
    };
    const auto check_row = [&](afterhours::Entity &parent, bool &value, const std::string &text,
                               float y, afterhours::Color role_color, const std::string &name,
                               bool disabled = false, const std::string &lock_reason = "") {
      const afterhours::Color row_bg = disabled ? afterhours::Color{18, 24, 36, 255}
                                                : afterhours::Color{28, 39, 58, 255};
      const afterhours::Color row_border = disabled ? afterhours::Color{36, 46, 64, 255}
                                                    : afterhours::Color{52, 68, 94, 255};
      const auto changed = checkbox(context, mk(parent, id++), value,
          box(20, y, 516, 44).with_label("").with_custom_background(row_bg)
              .with_border(row_border, s)
              .with_alignment(TextAlignment::Left).with_text_inset(14 * s, 0)
              .with_custom_text_color(disabled ? afterhours::colors::darken(ink, .5f) : ink)
              .with_corner_radius(8 * s)
              .with_font("AtkinsonMock", pixels(23 * s)).with_disabled(disabled)
              .with_click_activation(ClickActivationMode::Release).with_debug_name(name));
      // Quiet left role bar so theme role is unmistakable without flooding the row
      div(context, mk(parent, id++), box(20, y + 6, 4, 32).with_ignore_pointer_events()
          .with_custom_background(disabled ? afterhours::colors::darken(role_color, .55f) : role_color)
          .with_corner_radius(2 * s));
      outline(parent, 34, y + 11, disabled, value ? role_color : ink);
      frame.text(parent, text, 72, y + 7, 328, 30, 22, {.name = name + "_label", .muted = disabled});
      div(context, mk(parent, id++), box(404, y + 10, 118, 26)
          .with_label(disabled ? (lock_reason.empty() ? "Disabled" : lock_reason) : (value ? "Checked" : "Unchecked"))
          .with_font("AtkinsonMock", pixels(17 * s))
          .with_custom_text_color(disabled ? afterhours::colors::darken(muted, .45f) : (value ? ink : muted))
          .with_alignment(TextAlignment::Right).with_ignore_pointer_events().with_debug_name(name + "_state"));
      if (changed) last_change = text + (value ? " checked" : " unchecked");
      return static_cast<bool>(changed);
    };

    auto header = div(context, mk(frame.root.ent()), box(0, 24, 1144, 88)
        .with_custom_background({30, 42, 62, 255}).with_corner_radius(12 * s));
    // Title
    frame.text(header.ent(), "Checkbox Components", 20, 8, 850, 40, 33, {.name = "checkbox_title"});
    frame.text(header.ent(), "Neon Dark / square marks, independent states, and group limits", 20, 52, 740, 26, 20, {.muted = true});
    if (button(context, mk(header.ent()), box(778, 10, 210, 36)
        .with_label("Reset demo").with_font("AtkinsonMock", pixels(21 * s))
        .with_custom_background({53, 70, 97, 255}).with_custom_text_color(ink)
        .with_corner_radius(4 * s).with_debug_name("checkbox_reset"))) reset();
    frame.text(header.ent(), "Last: " + last_change, 774, 52, 350, 26, 18, {.name = "checkbox_feedback", .muted = true});

    // ========== LEFT COLUMN ==========
    auto left_col = div(context, mk(frame.root.ent()), box(0, 132, 556, 568)
        .with_background(Theme::Usage::Surface).with_corner_radius(12 * s).with_debug_name("left_col"));
    frame.text(left_col.ent(), "Individual controls", 20, 12, 516, 33, 27);
    frame.text(left_col.ent(), "Theme roles", 20, 54, 300, 27, 23);
    if (button(context, mk(left_col.ent()), box(366, 52, 170, 30)
        .with_label("Match checked").with_font("AtkinsonMock", pixels(18 * s))
        .with_custom_background({53, 70, 97, 255}).with_custom_text_color(ink)
        .with_corner_radius(4 * s).with_debug_name("checkbox_match_roles"))) {
      labeled_primary = labeled_secondary = labeled_accent = true;
      last_change = "Role states matched";
    }
    check_row(left_col.ent(), labeled_primary, "Primary", 90, theme.primary, "labeled_primary");
    check_row(left_col.ent(), labeled_secondary, "Secondary", 142, theme.secondary, "labeled_secondary");
    check_row(left_col.ent(), labeled_accent, "Accent", 194, theme.accent, "labeled_accent");
    frame.text(left_col.ent(), "Box Only / 44 x 44 design px", 20, 250, 516, 28, 23, {.name = "box_only_heading"});
    std::array<bool *, 4> box_values{&no_label_1, &no_label_2, &no_label_3, &no_label_4};
    const std::array<Theme::Usage, 4> box_roles{Theme::Usage::Primary, Theme::Usage::Secondary,
        Theme::Usage::Accent, Theme::Usage::Primary};
    const std::array<const char *, 4> role_names{"Primary", "Secondary", "Accent", "Primary"};
    for (size_t i = 0; i < box_values.size(); ++i) {
      const float x = 20 + static_cast<float>(i) * 129;
      frame.text(left_col.ent(), std::to_string(i + 1) + " / " + role_names[i], x, 282, 120, 23, 17, {.muted = true, .key = static_cast<int>(i)});
      if (checkbox(context, mk(left_col.ent(), id++), *box_values[i], box(x + 38, 311, 44, 44)
          .with_label("").with_background(box_roles[i]).with_corner_radius(4 * s)
          .with_custom_text_color(ink).with_font("AtkinsonMock", pixels(23 * s))
          .with_click_activation(ClickActivationMode::Release).with_debug_name("nl_option_" + std::to_string(i + 1))))
        last_change = "Box " + std::to_string(i + 1) + (*box_values[i] ? " checked" : " unchecked");
      outline(left_col.ent(), x + 49, 322, false);
      frame.text(left_col.ent(), *box_values[i] ? "Checked" : "Unchecked", x, 363, 120, 23, 18, {.name = "nl_state_" + std::to_string(i + 1), .muted = true});
    }
    frame.text(left_col.ent(), "Disabled", 20, 395, 516, 28, 23, {.name = "disabled_heading"});
    const auto disabled_bg = afterhours::colors::darken(theme.primary, .7f);
    check_row(left_col.ent(), disabled_checked, "Checked specimen", 426, disabled_bg, "disabled_checked", true);
    check_row(left_col.ent(), disabled_unchecked, "Unchecked specimen", 478, disabled_bg, "disabled_unchecked", true);
    frame.text(left_col.ent(), std::string("Disabled values: ") + (disabled_checked ? "checked" : "unchecked") + " / " + (disabled_unchecked ? "checked" : "unchecked"), 20, 535, 516, 25, 19, {.name = "disabled_values", .muted = true});

    // ========== RIGHT COLUMN ==========
    auto right_col = div(context, mk(frame.root.ent(), id++), box(588, 132, 556, 568)
        .with_background(Theme::Usage::Surface).with_corner_radius(12 * s).with_debug_name("right_col"));
    frame.text(right_col.ent(), "Grouped preferences", 20, 12, 516, 33, 27);
    frame.text(right_col.ent(), "News preferences", 20, 54, 344, 27, 23);
    auto multi_count = div(context, mk(right_col.ent(), id++), box(374, 51, 162, 31)
        .with_custom_background({40, 57, 80, 255}).with_corner_radius(8 * s));
    frame.text(multi_count.ent(), std::to_string(options_group.count()) + " of 4 selected", 8, 2, 146, 27, 20, {.name = "options_count"});
    const std::array<const char *, 4> option_names{"Product updates", "Security alerts", "Tips and guides", "Event reminders"};
    const std::array<const char *, 4> option_debug{"opt_a", "opt_b", "opt_c", "opt_d"};
    for (size_t i = 0; i < option_names.size(); ++i) {
      bool value = options_group.test(i);
      if (check_row(right_col.ent(), value, option_names[i], 90 + static_cast<float>(i) * 52,
                    theme.primary, option_debug[i])) options_group.set(i, value);
    }
    frame.text(right_col.ent(), "Delivery channels", 20, 314, 330, 28, 23);
    auto limit_count = div(context, mk(right_col.ent(), id++), box(374, 311, 162, 31)
        .with_custom_background({40, 57, 80, 255}).with_corner_radius(8 * s));
    frame.text(limit_count.ent(), std::to_string(min_max_group.count()) + " selected", 8, 2, 146, 27, 20, {.name = "channels_count"});
    frame.text(right_col.ent(), "Min 1, max 2 / Secondary fill marks this group", 20, 346, 516, 26, 19, {.name = "channel_rules", .muted = true});
    const std::array<const char *, 3> channel_names{"Email", "Push notifications", "SMS"};
    for (size_t i = 0; i < channel_names.size(); ++i) {
      bool value = min_max_group.test(i);
      const auto count = min_max_group.count();
      const bool disabled = (value && count <= 1) || (!value && count >= 2);
      const auto background = disabled ? afterhours::colors::darken(theme.secondary, .7f) : theme.secondary;
      if (check_row(right_col.ent(), value, channel_names[i], 378 + static_cast<float>(i) * 52,
                    background, "ch_" + std::to_string(i + 1), disabled, value ? "Min 1" : "Max 2"))
        min_max_group.set(i, value);
    }
    frame.text(right_col.ent(), min_max_group.count() == 1 ? "Keep one channel selected. Add another to unlock it." : "Maximum reached. Uncheck a channel to choose another.", 20, 534, 516, 27, 18, {.name = "channel_reason", .muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(checkboxes, "Component Galleries",
                        "All checkbox component types and variations",
                        CheckboxShowcase)
