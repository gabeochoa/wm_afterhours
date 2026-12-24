#pragma once

#include "../../plugins/screen_kit/art_kit.h"
#include "../../plugins/screen_kit/lab_chrome.h"
#include <array>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// A pack and a journal page. Nothing here became a button to earn an icon:
// rows are divs, the notes are labels whose text clears the picture, and
// the pressed specimen is a sprite wearing a star.
struct SurveyorsPack : ScreenSystem<UIContext<InputAction>> {
  bool moss_packed = false;

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(context, entity, theme_presets::sage_natural(),
                              ScreenOptions{.bg_name = "pack_icons_bg",
                                            .centered_stage = true,
                                            .stage_width = 1144,
                                            .lab_defaults = true});
    const float s = frame.s;
    const auto &theme = frame.theme;
    lab::header(frame, "Surveyor's pack",
                "Gathered between Lowford and the signal ruin.",
                {.title_name = "pack_icons_title"});
    const auto whole = [](raylib::Texture2D texture) {
      return afterhours::texture_manager::Rectangle{
          0.f, 0.f, static_cast<float>(texture.width),
          static_cast<float>(texture.height)};
    };
    const auto face = [&](ComponentConfig config) {
      return config.with_custom_background(theme.raised_surface())
          .with_border(theme.subtle_border(), 1 * s)
          .with_corner_radius(12 * s);
    };

    lab::section(frame, {0, 140, 650, 540}, "In the pack",
                 {.name = "pack_icons_panel"});
    struct Item {
      const char *name;
      const char *path;
      const char *text;
    };
    const std::array<Item, 4> items{{
        {"pack_moonpetal", "potion_crafting/moonpetal.png", "Moonpetal  x3"},
        {"pack_fire_root", "potion_crafting/fire_root.png", "Fire root  x2"},
        {"pack_honey_dew", "potion_crafting/honey_dew.png", "Honey dew  x1"},
        {"pack_sea_salt", "potion_crafting/sea_salt.png", "Sea salt  x4"},
    }};
    for (int i = 0; i < static_cast<int>(items.size()); ++i) {
      const auto &item = items[static_cast<size_t>(i)];
      const auto texture = art::texture(item.path);
      auto row = div(
          context, mk(frame.root.ent(), ScreenFrame::identity(item.name, {})),
          face(frame.layout(28, 196 + static_cast<float>(i) * 88, 594, 74))
              .with_padding(Padding::all(pixels(12 * s)))
              .with_gap(pixels(18 * s))
              .with_icon(texture, whole(texture))
              .with_icon_size({pixels(48 * s), pixels(48 * s)})
              .with_debug_name(item.name));
      div(context,
          mk(row.ent(),
             ScreenFrame::identity(std::string(item.name) + "_text", {})),
          ComponentConfig{}
              .with_size({pixels(430 * s), pixels(48 * s)})
              .with_label(item.text)
              .with_font(frame.font, pixels(23 * s))
              .with_custom_text_color(theme.font)
              .with_background(Theme::Usage::None)
              .with_corner_radius(0)
              .with_skip_grid_snap(true)
              .with_self_align(SelfAlign::Center)
              .with_ignore_pointer_events()
              .with_debug_name(std::string(item.name) + "_text"));
    }

    // The pocket starts empty, which is also the state a pack spends most
    // of a walk in.
    if (moss_packed) {
      const auto moss = art::texture("potion_crafting/shadow_moss.png");
      auto row = div(
          context,
          mk(frame.root.ent(), ScreenFrame::identity("pack_shadow_moss", {})),
          face(frame.layout(28, 548, 380, 74))
              .with_padding(Padding::all(pixels(12 * s)))
              .with_gap(pixels(18 * s))
              .with_icon(moss, whole(moss))
              .with_icon_size({pixels(48 * s), pixels(48 * s)})
              .with_debug_name("pack_shadow_moss"));
      div(context,
          mk(row.ent(), ScreenFrame::identity("pack_shadow_moss_text", {})),
          ComponentConfig{}
              .with_size({pixels(250 * s), pixels(48 * s)})
              .with_label("Shadow moss  x1")
              .with_font(frame.font, pixels(23 * s))
              .with_custom_text_color(theme.font)
              .with_background(Theme::Usage::None)
              .with_corner_radius(0)
              .with_skip_grid_snap(true)
              .with_self_align(SelfAlign::Center)
              .with_ignore_pointer_events()
              .with_debug_name("pack_shadow_moss_text"));
    } else {
      frame.text("One pocket is still empty.", 28, 570, 380, 32, 19,
                 {.name = "pack_icons_empty", .muted = true});
    }
    const auto moss = art::texture("potion_crafting/shadow_moss.png");
    if (button(context, mk(frame.root.ent()),
               frame.layout(428, 560, 194, 52)
                   .with_label(moss_packed ? "Leave it" : "Pack the moss")
                   .with_font(frame.font, pixels(18 * s))
                   .with_background(Theme::Usage::Primary)
                   .with_padding(Padding::all(pixels(8 * s)))
                   .with_corner_radius(10 * s)
                   .with_icon(moss, whole(moss))
                   .with_icon_size({pixels(30 * s), pixels(30 * s)})
                   .with_debug_name("pack_icons_toggle")))
      moss_packed = !moss_packed;

    lab::section(frame, {674, 140, 470, 540}, "Journal",
                 {.name = "pack_icons_journal"});
    const auto clock = art::texture("cozy_cafe/clock.png");
    const auto star = art::texture("cozy_cafe/star.png");
    const auto flower = art::texture("potion_crafting/moonpetal.png");
    label(context, mk(frame.root.ent()), "Picked at dawn, north track",
          face(frame.layout(702, 196, 414, 62))
              .with_padding(Padding::all(pixels(10 * s)))
              .with_font(frame.font, pixels(20 * s))
              .with_custom_text_color(theme.font)
              .with_auto_text_color(false)
              .with_icon(clock, whole(clock))
              .with_icon_size({pixels(38 * s), pixels(38 * s)})
              .with_debug_name("pack_journal_when"));
    // A right-aligned label with a right icon: the text gives the picture
    // its room instead of running under it.
    label(context, mk(frame.root.ent()), "Worth the climb",
          face(frame.layout(702, 270, 414, 62))
              .with_padding(Padding::all(pixels(10 * s)))
              .with_font(frame.font, pixels(20 * s))
              .with_alignment(TextAlignment::Right)
              .with_custom_text_color(theme.font)
              .with_auto_text_color(false)
              .with_icon(star, whole(star))
              .with_icon_size({pixels(38 * s), pixels(38 * s)})
              .with_icon_position(IconPosition::Right)
              .with_debug_name("pack_journal_worth"));
    sprite(context, mk(frame.root.ent()), flower, whole(flower),
           face(frame.layout(702, 356, 250, 196))
               .with_padding(Padding::all(pixels(12 * s)))
               .with_icon(star, whole(star))
               .with_icon_size({pixels(42 * s), pixels(42 * s)})
               .with_icon_position(IconPosition::Right)
               .with_debug_name("pack_journal_specimen"));
    frame.text("Pressed moonpetal", 702, 562, 250, 28, 17,
               {.name = "pack_journal_caption", .muted = true});

    // Wax stamps: a centred icon in a box that has no text and no click.
    const std::array<std::pair<const char *, const char *>, 3> stamps{{
        {"pack_stamp_flower", "cozy_cafe/flower.png"},
        {"pack_stamp_research", "cozy_cafe/research.png"},
        {"pack_stamp_inventory", "cozy_cafe/inventory.png"},
    }};
    for (int i = 0; i < static_cast<int>(stamps.size()); ++i) {
      const auto texture = art::texture(stamps[static_cast<size_t>(i)].second);
      div(context,
          mk(frame.root.ent(),
             ScreenFrame::identity(stamps[static_cast<size_t>(i)].first, {})),
          face(frame.layout(976, 356 + static_cast<float>(i) * 76, 64, 64))
              .with_icon(texture, whole(texture))
              .with_icon_size({pixels(38 * s), pixels(38 * s)})
              .with_icon_position(IconPosition::Center)
              .with_debug_name(stamps[static_cast<size_t>(i)].first));
    }
    frame.text(moss_packed ? "Five pockets full." : "Four pockets full.", 976,
               590, 150, 56, 17, {.name = "pack_icons_status", .muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(surveyors_pack, "System Demos",
                        "a pack and journal whose divs, labels and sprite "
                        "carry icons",
                        SurveyorsPack)
