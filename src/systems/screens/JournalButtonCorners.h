#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// A journal menu whose buttons carry their own corners: an arrow, unread
// badges and shortcut chips. Every button has fat padding on purpose, so a
// chip that anchored to the content box instead of the button box would sit
// visibly inboard. Compact resizes the buttons and the trailing chips follow.
struct JournalButtonCorners : ScreenSystem<UIContext<InputAction>> {
  bool compact = false;
  std::string status = "Three new entries since Lowford.";

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(context, entity, theme_presets::sage_natural(),
                              ScreenOptions{.bg_name = "button_corners_bg",
                                            .centered_stage = true,
                                            .stage_width = 1144,
                                            .lab_defaults = true});
    const float s = frame.s;
    const auto &theme = frame.theme;
    const auto action = lab::header(
        frame, "Journal", "Badges and shortcuts sit in the corners they name.",
        {.title_name = "button_corners_title", .action_w = 190});
    if (frame.button(compact ? "Wide menu" : "Compact menu", action.x, action.y,
                     action.w,
                     {.name = "button_corners_resize", .height = action.h}))
      compact = !compact;

    lab::section(frame, {0, 140, 760, 540}, "",
                 {.name = "button_corners_panel"});
    const float width = compact ? 500.f : 680.f;

    // One chip, placed by the caller. Chips ignore the pointer so the whole
    // button stays clickable underneath them.
    const auto chip = [&](const std::string &name, const std::string &text,
                          float w, float h, afterhours::Color fill,
                          afterhours::Color ink) {
      return ComponentConfig{}
          .with_size({pixels(w * s), pixels(h * s)})
          .with_label(text)
          .with_font(frame.font, pixels(17 * s))
          .with_alignment(TextAlignment::Center)
          .with_custom_background(fill)
          .with_custom_text_color(ink)
          .with_auto_text_color(false)
          .with_corner_radius(8 * s)
          .with_skip_grid_snap(true)
          .with_skip_tabbing(true)
          .with_ignore_pointer_events()
          .with_debug_name(name);
    };
    const auto menu_button =
        [&](const std::string &name, const std::string &text, float y,
            afterhours::Color fill, bool disabled = false) {
          return button(context,
                        mk(frame.root.ent(), ScreenFrame::identity(name, {})),
                        frame.layout(40, y, width, 102)
                            .with_label(text)
                            .with_font(frame.font, pixels(26 * s))
                            .with_custom_background(fill)
                            .with_custom_text_color(theme.surface)
                            .with_auto_text_color(false)
                            .with_padding(Padding::all(pixels(28 * s)))
                            .with_corner_radius(14 * s)
                            .with_disabled(disabled)
                            .with_debug_name(name));
        };

    auto back =
        menu_button("journal_back", "Back to the map", 176, theme.secondary);
    if (back)
      status = "Back to the map.";
    // The cartographer case, in its original spelling.
    div(context,
        mk(back.ent(), ScreenFrame::identity("journal_back_arrow", {})),
        chip("journal_back_arrow", "<", 44, 36, theme.error, theme.surface)
            .with_absolute_position()
            .with_translate(12 * s, 10 * s));
    div(context, mk(back.ent(), ScreenFrame::identity("journal_back_key", {})),
        chip("journal_back_key", "Esc", 52, 30, theme.surface, theme.font)
            .with_absolute_position(AbsoluteAnchor::TrailingBottom,
                                    pixels(12 * s), pixels(10 * s)));

    auto quests =
        menu_button("journal_quests", "Quest journal", 298, theme.primary);
    if (quests)
      status = "Quest journal open. Three entries are new.";
    div(context,
        mk(quests.ent(), ScreenFrame::identity("journal_quest_badge", {})),
        chip("journal_quest_badge", "3 new", 74, 32, theme.accent,
             theme.surface)
            .with_absolute_position(AbsoluteAnchor::TrailingTop, pixels(12 * s),
                                    pixels(10 * s)));
    div(context,
        mk(quests.ent(), ScreenFrame::identity("journal_quest_key", {})),
        chip("journal_quest_key", "Q", 36, 30, theme.surface, theme.font)
            .with_absolute_position(AbsoluteAnchor::TrailingBottom,
                                    pixels(12 * s), pixels(10 * s)));

    auto satchel =
        menu_button("journal_satchel", "Satchel", 420, theme.secondary);
    if (satchel)
      status = "Satchel open. Twelve of twenty pockets are full.";
    div(context,
        mk(satchel.ent(), ScreenFrame::identity("journal_satchel_count", {})),
        chip("journal_satchel_count", "12 / 20", 82, 30, theme.surface,
             theme.font)
            .with_absolute_position(AbsoluteAnchor::LeadingBottom,
                                    pixels(12 * s), pixels(10 * s)));
    // A percent offset measures the button box too, so this marker stays at
    // the middle of the button rather than the middle of its padding.
    div(context,
        mk(satchel.ent(), ScreenFrame::identity("journal_satchel_middle", {})),
        chip("journal_satchel_middle", "", 14, 14, theme.accent, theme.surface)
            .with_corner_radius(7 * s)
            .with_absolute_position(percent(0.5f), pixels(10 * s)));

    auto camp = menu_button(
        "journal_camp", "Rest at camp", 542,
        afterhours::colors::mix(theme.primary, theme.background, 0.55f), true);
    div(context, mk(camp.ent(), ScreenFrame::identity("journal_camp_note", {})),
        chip("journal_camp_note", "after dark", 104, 30, theme.surface,
             theme.font_muted)
            .with_absolute_position(AbsoluteAnchor::TrailingTop, pixels(12 * s),
                                    pixels(10 * s)));

    auto side = lab::section(frame, {784, 140, 360, 540}, "Today",
                             {.name = "button_corners_side"});
    frame.text("Lowford to the signal ruin", side.x + 20, side.y + 8, 320, 30,
               20, {.bold = true});
    frame.text("Ferry at nine, then the north track through the pines. The "
               "mill keeper wants the parcel before the rain does.",
               side.x + 20, side.y + 48, 316, 100, 18, {.muted = true});
    frame.text("Menu width", side.x + 20, side.y + 180, 320, 28, 17,
               {.muted = true});
    frame.text(compact ? "Compact, 500" : "Wide, 680", side.x + 20,
               side.y + 208, 320, 32, 22,
               {.name = "button_corners_width", .bold = true});
    frame.text("New entries", side.x + 20, side.y + 286, 320, 28, 17,
               {.muted = true});
    frame.text("The ferry toll, again\nA parcel for the mill\nStars over "
               "the ruin",
               side.x + 20, side.y + 316, 316, 90, 19, {});
    frame.text(status, side.x + 20, side.y + 440, 316, 64, 18,
               {.name = "button_corners_status", .muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(journal_button_corners, "System Demos",
                        "journal buttons whose badges and keys anchor to "
                        "the button box",
                        JournalButtonCorners)
