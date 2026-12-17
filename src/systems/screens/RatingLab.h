#pragma once

#include "../../external.h"
#include "../../input_mapping.h"
#include "../../plugins/screen_kit/screen_scaffold.h"
#include "../../theme_presets.h"
#include "../ExampleScreenRegistry.h"
#include "../shapes.h"
#include <afterhours/ah.h>
#include <string>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// imm::rating. The caller owns the int, so the lab keeps one per specimen
// and lets buttons write the main one directly -- an external write syncs
// the stars without counting as a widget change. There's no read-only
// mode in the API; disabled is the closest state, and it still takes focus.
struct RatingLab : ScreenSystem<UIContext<InputAction>> {
  int main_value = 3;
  bool allow_clear = true;
  int changes = 0;
  int small_value = 2;
  int default_value = 3;
  int large_value = 4;
  int narrow_value = 3;
  int ten_value = 7;
  int blocked_value = 4;
  int disabled_value = 3;
  int one_value = 1;

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto theme = Theme{};
    apply_wm_defaults(theme);
    auto frame = begin_screen(context, entity, theme,
                              ScreenOptions{.bg_name = "rating_lab_bg"});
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
                       float w, const std::string &name,
                       bool primary = false) {
      return button(context, mk(frame.root.ent(), id),
                    frame.layout(x, y, w, 40)
                        .with_label(label)
                        .with_font("AtkinsonMock", pixels(17 * s))
                        .with_background(primary ? Theme::Usage::Primary
                                                 : Theme::Usage::Secondary)
                        .with_corner_radius(8 * s)
                        .with_debug_name(name));
    };
    // Fresh config on purpose, not frame.layout: the widget should see the
    // same defaults a caller gets, with only its box and gap named. The
    // star size falls out of the box, so each width below is
    // max*star + (max-1)*gap unless the point is that it isn't.
    auto rating_box = [&](float x, float y, float w, float h, float gap,
                          const std::string &name,
                          const std::string &accessible_name) {
      return ComponentConfig{}
          .with_size({pixels(w * s), pixels(h * s)})
          .with_absolute_position(x * s, y * s)
          .with_gap(pixels(gap * s))
          .with_label(accessible_name)
          .with_debug_name(name);
    };
    auto stars = [](int value, int max_value) {
      return std::to_string(value) + " of " + std::to_string(max_value);
    };

    text(0, "Rating lab", 48, 24, 600, 42, 32, "rating_lab_title", false,
         true);
    text(1,
         "imm::rating, with the value kept by the caller. Filled stars use "
         "theme accent, and empty stars are muted outlines.",
         48, 70, 1184, 26, 18, "", true);

    panel(2, 48, 112, 720, 264, "rating_main_panel");
    panel(3, 800, 112, 432, 264, "rating_keyboard_panel");
    text(10, "Try it", 72, 128, 300, 30, 20, "", false, true);

    // 5 stars at 56px with 8px gaps. Clicking the top filled star clears
    // to 0 while clearing is allowed; ElementResult says whether the
    // widget itself changed the value on this frame.
    auto main_rating =
        rating(context, mk(frame.root.ent(), 11), main_value, 5,
               rating_box(72, 176, 312, 56, 8, "rating_main", "Main rating"),
               allow_clear);
    if (main_rating)
      ++changes;
    text(12, "Main value: " + stars(main_value, 5), 416, 180, 320, 34, 24,
         "rating_main_value", false, true);
    text(13, "Widget changes: " + std::to_string(changes), 416, 220, 320, 26,
         17, "rating_main_changes", true);
    text(14,
         "Click the top filled star again to clear it. A lower star just "
         "lowers the value, and there's no hover preview to guess from.",
         72, 248, 672, 44, 17, "", true);
    if (control(15,
                allow_clear ? "Clearing: allowed" : "Clearing: blocked", 72,
                312, 224, "rating_allow_clear"))
      allow_clear = !allow_clear;
    if (control(16, "Set to 5", 312, 312, 136, "rating_set_five"))
      main_value = 5;
    if (control(17, "Set to 0", 464, 312, 136, "rating_set_zero"))
      main_value = 0;
    text(18, "Set buttons write the int directly.", 616, 320, 128, 48, 16, "",
         true);

    // The library puts every star in a focus cluster, and the visual ring
    // climbs to the cluster root. That leaves keyboard users without a
    // per-star indicator, so the lab reports the focused child itself.
    int focused_star = 0;
    const auto &star_ids = main_rating.ent().get<UIComponent>().children;
    for (size_t i = 0; i < star_ids.size(); ++i)
      if (star_ids[i] == context.focus_id)
        focused_star = static_cast<int>(i) + 1;
    text(20, "Keyboard", 824, 128, 300, 30, 20, "", false, true);
    text(21,
         "Tab stops on every star. Down and Up move the same way, and "
         "Enter presses the focused star.\n\nThe ring covers the whole "
         "rating, so it won't tell you which star you're on. Left and "
         "Right don't move focus.",
         824, 168, 384, 156, 17, "", true);
    text(22,
         focused_star == 0
             ? "Focused main star: none"
             : "Focused main star: " + stars(focused_star, 5),
         824, 332, 384, 28, 18, "rating_focused_star");

    text(30, "Sizes", 48, 400, 300, 30, 20, "", false, true);
    text(31, "Small, 28px", 48, 444, 176, 26, 17);
    rating(context, mk(frame.root.ent(), 32), small_value, 5,
           rating_box(240, 442, 156, 28, 4, "rating_small", "Small rating"));
    text(33, stars(small_value, 5), 412, 444, 90, 26, 17, "", true);

    text(34, "Default, 36px", 48, 488, 176, 26, 17);
    // No size and no gap: 36px stars with 4px gaps, whatever the screen does.
    rating(context, mk(frame.root.ent(), 35), default_value, 5,
           ComponentConfig{}
               .with_absolute_position(240 * s, 484 * s)
               .with_label("Default rating")
               .with_debug_name("rating_default"));
    text(36, stars(default_value, 5), 452, 488, 90, 26, 17, "", true);

    text(37, "Large, 48px", 48, 542, 176, 26, 17);
    rating(context, mk(frame.root.ent(), 38), large_value, 5,
           rating_box(240, 532, 272, 48, 8, "rating_large", "Large rating"));
    text(39, stars(large_value, 5), 528, 542, 90, 26, 17, "", true);

    text(40, "Narrow, clamped", 48, 604, 176, 26, 17);
    // A 44px-tall box asks for 44px stars, but 160px of width only leaves
    // 25.6px each once the gaps come out. The widget takes the smaller.
    rating(context, mk(frame.root.ent(), 41), narrow_value, 5,
           rating_box(240, 596, 160, 44, 8, "rating_narrow",
                      "Narrow rating"));
    text(42, stars(narrow_value, 5), 416, 604, 90, 26, 17, "", true);
    text(43,
         "Explicit boxes scale with the screen. The library default stays "
         "36px.",
         48, 656, 560, 36, 16, "", true);

    text(50, "Range and states", 672, 400, 340, 30, 20, "", false, true);
    text(51, "10 stars", 672, 444, 176, 26, 17);
    rating(context, mk(frame.root.ent(), 52), ten_value, 10,
           rating_box(864, 442, 356, 32, 4, "rating_ten", "Ten star rating"));

    text(53, "Clearing blocked", 672, 488, 176, 26, 17);
    rating(context, mk(frame.root.ent(), 54), blocked_value, 5,
           rating_box(864, 484, 196, 36, 4, "rating_blocked",
                      "Rating without clearing"),
           false);
    text(55, stars(blocked_value, 5), 1076, 488, 90, 26, 17, "", true);

    text(56, "Disabled", 672, 542, 176, 26, 17);
    auto disabled_config = rating_box(864, 538, 196, 36, 4, "rating_disabled",
                                      "Disabled rating");
    disabled_config.with_disabled(true);
    rating(context, mk(frame.root.ent(), 57), disabled_value, 5,
           disabled_config);
    text(58, "Still " + stars(disabled_value, 5), 1076, 542, 156, 26, 17,
         "rating_disabled_value", true);

    text(59, "1 star", 672, 604, 176, 26, 17);
    rating(context, mk(frame.root.ent(), 60), one_value, 1,
           rating_box(864, 600, 36, 36, 4, "rating_one", "One star rating"));
    text(61, stars(one_value, 1), 916, 604, 90, 26, 17, "", true);
    text(62,
         "Range is 1 to 10. There's no read-only mode; disabled still takes "
         "focus, but clicks and Enter won't change it.",
         672, 656, 560, 36, 16, "", true);
  }
};

REGISTER_EXAMPLE_SCREEN(rating_lab, "System Demos",
                        "imm::rating: sizes, clear-on-reclick, keyboard, "
                        "disabled",
                        RatingLab)
