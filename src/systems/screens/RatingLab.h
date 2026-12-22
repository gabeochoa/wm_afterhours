#pragma once

#include "../../plugins/screen_kit/screen_scaffold.h"

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// imm::rating. The caller owns the int, so the lab keeps one per specimen
// and lets buttons write the main one directly -- an external write syncs
// the stars without counting as a widget change. RatingOptions carries
// read-only and star colours; the disabled specimen below is the dimmed one.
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
                              ScreenOptions{.bg_name = "rating_lab_bg",
                                              .lab_defaults = true});
    const float s = frame.s;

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

    frame.text("Rating lab", 48, 24, 600, 42, 32,
          {.name = "rating_lab_title", .bold = true});
    frame.text("imm::rating, with the value kept by the caller. Filled stars use "
         "theme accent, and empty stars are muted outlines.", 48, 70, 1184, 26, 18,
          {.muted = true});

    frame.panel(48, 112, 720, 264, "rating_main_panel");
    frame.panel(800, 112, 432, 264, "rating_keyboard_panel");
    frame.text("Try it", 72, 128, 300, 30, 20, {.bold = true});

    // 5 stars at 56px with 8px gaps. Clicking the top filled star clears
    // to 0 while clearing is allowed; ElementResult says whether the
    // widget itself changed the value on this frame.
    auto main_rating =
        rating(context, mk(frame.root.ent(), 11), main_value, 5,
               rating_box(72, 176, 312, 56, 8, "rating_main", "Main rating"),
               allow_clear);
    if (main_rating)
      ++changes;
    frame.text("Main value: " + stars(main_value, 5), 416, 180, 320, 34, 24,
          {.name = "rating_main_value", .bold = true});
    frame.text("Widget changes: " + std::to_string(changes), 416, 220, 320, 26, 17,
          {.name = "rating_main_changes", .muted = true});
    frame.text("Click the top filled star again to clear it. Hover previews the "
         "value a click would choose.", 72, 248, 672, 44, 17,
          {.muted = true});
    if (frame.button(allow_clear ? "Clearing: allowed" : "Clearing: blocked", 72, 312, 224,
          {.name = "rating_allow_clear"}))
      allow_clear = !allow_clear;
    if (frame.button("Set to 5", 312, 312, 136, {.name = "rating_set_five"}))
      main_value = 5;
    if (frame.button("Set to 0", 464, 312, 136, {.name = "rating_set_zero"}))
      main_value = 0;
    frame.text("Set buttons write the int directly.", 616, 320, 128, 48, 16,
          {.muted = true});

    // The rating is one tray stop, and the ring sits on the selected star.
    // The readout follows that visual child.
    int focused_star = 0;
    const auto &star_ids = main_rating.ent().get<UIComponent>().children;
    for (size_t i = 0; i < star_ids.size(); ++i)
      if (star_ids[i] == context.visual_focus_id)
        focused_star = static_cast<int>(i) + 1;
    frame.text("Keyboard", 824, 128, 300, 30, 20, {.bold = true});
    frame.text("Tab stops on the rating once. Left and Right change the value, "
         "and the ring stays on the selected star.\n\nHovering previews "
         "the value a click would choose.", 824, 168, 384, 156, 17,
          {.muted = true});
    frame.text(focused_star == 0
             ? "Focused main star: none"
             : "Focused main star: " + stars(focused_star, 5), 824, 332, 384, 28, 18,
          {.name = "rating_focused_star"});

    frame.text("Sizes", 48, 400, 300, 30, 20, {.bold = true});
    frame.text("Small, 28px", 48, 444, 176, 26, 17);
    rating(context, mk(frame.root.ent(), 32), small_value, 5,
           rating_box(240, 442, 156, 28, 4, "rating_small", "Small rating"));
    frame.text(stars(small_value, 5), 412, 444, 90, 26, 17, {.muted = true});

    frame.text("Default, 36px", 48, 488, 176, 26, 17);
    // No size and no gap: 36px stars with 4px gaps, whatever the screen does.
    rating(context, mk(frame.root.ent(), 35), default_value, 5,
           ComponentConfig{}
               .with_absolute_position(240 * s, 484 * s)
               .with_label("Default rating")
               .with_debug_name("rating_default"));
    frame.text(stars(default_value, 5), 452, 488, 90, 26, 17, {.muted = true});

    frame.text("Large, 48px", 48, 542, 176, 26, 17);
    rating(context, mk(frame.root.ent(), 38), large_value, 5,
           rating_box(240, 532, 272, 48, 8, "rating_large", "Large rating"));
    frame.text(stars(large_value, 5), 528, 542, 90, 26, 17, {.muted = true});

    frame.text("Narrow, clamped", 48, 604, 176, 26, 17);
    // A 44px-tall box asks for 44px stars, but 160px of width only leaves
    // 25.6px each once the gaps come out. The widget takes the smaller.
    rating(context, mk(frame.root.ent(), 41), narrow_value, 5,
           rating_box(240, 596, 160, 44, 8, "rating_narrow",
                      "Narrow rating"));
    frame.text(stars(narrow_value, 5), 416, 604, 90, 26, 17, {.muted = true});
    frame.text("Explicit boxes scale with the screen. The library default stays "
         "36px.", 48, 656, 560, 36, 16,
          {.muted = true});

    frame.text("Range and states", 672, 400, 340, 30, 20, {.bold = true});
    frame.text("10 stars", 672, 444, 176, 26, 17);
    rating(context, mk(frame.root.ent(), 52), ten_value, 10,
           rating_box(864, 442, 356, 32, 4, "rating_ten", "Ten star rating"));

    frame.text("Clearing blocked", 672, 488, 176, 26, 17);
    rating(context, mk(frame.root.ent(), 54), blocked_value, 5,
           rating_box(864, 484, 196, 36, 4, "rating_blocked",
                      "Rating without clearing"),
           false);
    frame.text(stars(blocked_value, 5), 1076, 488, 90, 26, 17, {.muted = true});

    frame.text("Disabled", 672, 542, 176, 26, 17);
    auto disabled_config = rating_box(864, 538, 196, 36, 4, "rating_disabled",
                                      "Disabled rating");
    disabled_config.with_disabled(true);
    rating(context, mk(frame.root.ent(), 57), disabled_value, 5,
           disabled_config);
    frame.text("Still " + stars(disabled_value, 5), 1076, 542, 156, 26, 17,
          {.name = "rating_disabled_value", .muted = true});

    frame.text("1 star", 672, 604, 176, 26, 17);
    rating(context, mk(frame.root.ent(), 60), one_value, 1,
           rating_box(864, 600, 36, 36, 4, "rating_one", "One star rating"));
    frame.text(stars(one_value, 1), 916, 604, 90, 26, 17, {.muted = true});
    frame.text("Range is 1 to 10. RatingOptions adds read-only and star colours; "
         "disabled still takes focus, but nothing changes it.", 672, 656, 560, 36, 16,
          {.muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(rating_lab, "System Demos",
                        "imm::rating: sizes, clear-on-reclick, keyboard, "
                        "disabled",
                        RatingLab)
