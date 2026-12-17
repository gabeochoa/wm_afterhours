#pragma once

#include "../../external.h"
#include "../../input_mapping.h"
#include "../ExampleScreenRegistry.h"
#include "KirbyArtwork.h"
#include <afterhours/ah.h>
#include <afterhours/src/plugins/files.h>
#include <afterhours/src/plugins/ui/text_input/text_input.h>
#include <algorithm>
#include <array>
#include <string>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

struct KirbyOptionsScreen : ScreenSystem<UIContext<InputAction>> {
  enum class Detail { None, Name, Controller, Display, Accessibility, Sound,
                      Online, Data, Messages, Favorites };
  struct Profile {
    std::string name = "Poppy";
    std::array<size_t, 10> preferences{};
    int races = 12;
    int records = 8;
    size_t favorite = 0;
  };
  struct Art {
    const char *name;
    float x, y, w, h;
  };
  struct ArtworkCache : afterhours::BaseComponent {
    raylib::Texture2D texture{};
    ~ArtworkCache() override {
      if (texture.id != 0 && afterhours::graphics::is_window_ready()) afterhours::unload_texture(texture);
    }
  };
  raylib::Texture2D atlas{};
  Profile profile;
  Detail detail = Detail::None;
  size_t selected_tab = 5;
  bool confirm_delete = false, focus_name = false;
  std::string editing_name = "Poppy", status;
  std::array<Art, 25> art{{
      {"desk", 0.f, 0.f, 1280.f, 720.f},
      {"board", 378.f, 126.f, 836.f, 536.f},
      {"notebook", 30.f, 151.f, 362.f, 491.f},
      {"name", 585.f, 175.f, 423.f, 105.f},
      {"delete", 1082.f, 170.f, 102.f, 95.f},
      {"options_label", 931.f, 123.f, 199.f, 37.f},
      {"common_label", 412.f, 303.f, 102.f, 24.f},
      {"message_line", 398.f, 668.f, 816.f, 42.f},
      {"option_0", 506.f, 381.f, 68.f, 68.f},
      {"option_1", 762.f, 381.f, 68.f, 68.f},
      {"option_2", 1018.f, 381.f, 68.f, 68.f},
      {"option_3", 516.f, 558.f, 68.f, 68.f},
      {"option_4", 898.f, 558.f, 68.f, 68.f},
      {"tab_0_off", 400.f, 54.f, 115.f, 72.f},
      {"tab_0_on", 400.f, 37.f, 115.f, 93.f},
      {"tab_1_off", 525.f, 54.f, 115.f, 72.f},
      {"tab_1_on", 525.f, 37.f, 115.f, 93.f},
      {"tab_2_off", 650.f, 54.f, 115.f, 72.f},
      {"tab_2_on", 650.f, 37.f, 115.f, 93.f},
      {"tab_3_off", 775.f, 54.f, 115.f, 72.f},
      {"tab_3_on", 775.f, 37.f, 115.f, 93.f},
      {"tab_4_off", 900.f, 54.f, 115.f, 72.f},
      {"tab_4_on", 900.f, 37.f, 115.f, 93.f},
      {"tab_5_off", 1025.f, 54.f, 115.f, 72.f},
      {"tab_5_on", 1025.f, 37.f, 115.f, 93.f},
  }};
  const afterhours::Color ink{69, 64, 67, 255};
  const afterhours::Color purple{149, 96, 211, 255};
  const afterhours::Color paper{255, 253, 241, 255};

  void load(afterhours::Entity &entity) {
    auto &cache = entity.addComponentIfMissing<ArtworkCache>();
    if (cache.texture.id == 0) {
      cache.texture = afterhours::load_texture(afterhours::files::get_resource_path(
          "images", "kirby_options/atlas.png").string().c_str());
      if (cache.texture.id != 0)
        afterhours::set_texture_filter(cache.texture, raylib::TEXTURE_FILTER_BILINEAR);
    }
    atlas = cache.texture;
  }
  void open(Detail next) {
    detail = next;
    status.clear();
    confirm_delete = false;
    if (next == Detail::Name) { editing_name = profile.name; focus_name = true; }
  }
  void choose_tab(size_t i) {
    selected_tab = i;
    constexpr std::array<Detail, 6> panels{
        Detail::Online, Detail::Controller, Detail::None, Detail::Messages,
        Detail::Favorites, Detail::None};
    open(panels[i]);
  }
  static void paint(raylib::Texture2D texture, raylib::Rectangle frame, RectangleType r) {
    if (texture.id == 0) return;
    afterhours::draw_texture_pro(texture, frame, r, {0, 0}, 0, raylib::WHITE);
  }
  ComponentConfig box(float scale, float x, float y, float w, float h) const {
    return ComponentConfig{}.with_size({pixels(w * scale), pixels(h * scale)})
        .with_absolute_position(x * scale, y * scale)
        .with_background(Theme::Usage::None).with_corner_radius(0);
  }

  void for_each_with(afterhours::Entity &entity, UIContext<InputAction> &context, float) override {
    load(entity);
    const float scale = std::min(context.screen_width / 1280.f, context.screen_height / 720.f);
    Theme theme;
    theme.font = ink;
    theme.darkfont = {255, 255, 255, 255};
    theme.background = {231, 213, 183, 255};
    theme.surface = paper;
    theme.primary = purple;
    theme.accent = {255, 237, 79, 255};
    theme.corner_radius = 0;
    theme.roundness = 0;
    context.set_theme(theme);
    context.scaling_mode = ScalingMode::Proportional;
    UIStylingDefaults::get().set_grid_snapping(false);
    UIStylingDefaults::get().set_default_font("FredokaMockBold", pixels((28) * scale));
    if (context.pressed(InputAction::MenuBack)) {
      if (confirm_delete) confirm_delete = false;
      else detail = Detail::None;
    }
    if (detail == Detail::None) {
      if (context.pressed(InputAction::WidgetLeft)) choose_tab((selected_tab + 5) % 6);
      if (context.pressed(InputAction::WidgetRight)) choose_tab((selected_tab + 1) % 6);
    }
    div(context, mk(entity), ComponentConfig{}
        .with_size({pixels(context.screen_width), pixels(context.screen_height)})
        .with_custom_background({231, 213, 183, 255}).with_corner_radius(0)
        .with_debug_name("kirby_canvas"));
    auto root = div(context, mk(entity), box(scale, 0, 0, 1280, 720)
        .with_absolute_position((context.screen_width - 1280 * scale) / 2,
                                (context.screen_height - 720 * scale) / 2)
        .with_debug_name("kirby_root"));
    const std::array<const char *, 10> help{
        "Enter a new name and customize your controls.", "Edit the name shown on this profile.",
        "Choose your control style and rumble preference.", "Adjust screen brightness and camera distance.",
        "Choose text size and color assistance.", "Set music and sound effects levels.",
        "Choose who can see your player in this local demo.", "Review saved data before choosing whether to delete it.",
        "Messages are unavailable during local play.", "Choose the game mode you want to keep handy."};
    std::string hover_help;

    auto decoration = [&](size_t i, float rotation = 0.f,
                          const std::string &name = "") {
      const auto &asset = art[i];
      // Custom draw callbacks ignore div rotation, so tilted art (the
      // notebook at +3 degrees, the active tab, the option badges) is
      // drawn with a real rotation about its centre instead.
      div(context, mk(root.ent(), 100 + static_cast<int>(i)),
          box(scale, asset.x, asset.y, asset.w, asset.h).with_ignore_pointer_events()
          .with_debug_name(name)
          .with_on_draw_bg([texture = atlas, frame = kirby_artwork_frames[i], rotation](RectangleType r) {
            if (rotation == 0.f) { paint(texture, frame, r); return; }
            if (texture.id == 0) return;
            // MarloKart's paint() pattern: pivot on the centre by shifting
            // the dest rect by the origin before DrawTexturePro.
            const raylib::Vector2 center{r.width / 2.f, r.height / 2.f};
            afterhours::draw_texture_pro(texture, frame,
                                   {r.x + center.x, r.y + center.y, r.width, r.height},
                                   center, rotation, raylib::WHITE);
          }));
    };
    auto label = [&](int id, const std::string &text, float x, float y, float w, float h,
                     float size, afterhours::Color color,
                     const std::string &name = "", const std::string &font = "FredokaMockBold",
                     TextAlignment align = TextAlignment::Center) {
      return div(context, mk(root.ent(), id), box(scale, x, y, w, h).with_label(text)
          .with_font(font, pixels((size * 1.25f) * scale)).with_custom_text_color(color)
          .with_text_overflow(TextOverflow::Ellipsis)
          .with_alignment(align).with_ignore_pointer_events()
          .with_debug_name(name));
    };
    auto action = [&](int id, const std::string &text, float x, float y, float w, float h,
                      const std::string &name, bool filled = false, float size = 22,
                      const std::string &hint = "", float radius = 0,
                      const std::string &accessible = "", bool hover_fill = false) {
      auto config = box(scale, x, y, w, h).with_label(text)
          .with_font("FredokaMockBold", pixels((size * 1.25f) * scale))
          .with_custom_text_color(filled ? afterhours::Color{255, 255, 255, 255} : ink)
          .with_custom_background(filled ? purple : afterhours::Color{0, 0, 0, 0})
          .with_corner_radius(filled ? 5 * scale : radius * scale)
          .with_alignment(TextAlignment::Center).with_click_activation(ClickActivationMode::Release)
          .with_debug_name(name);
      if (!accessible.empty()) config.with_accessible_name(accessible);
      if (hover_fill) config.with_custom_hover_bg({255, 245, 184, 255});
      auto result = button(context, mk(root.ent(), id), config);
      if (!hint.empty() && (context.was_hot(result.ent().id) || context.has_focus(result.ent().id)))
        hover_help = hint;
      return result;
    };
    decoration(0);
    // Tabs sit flush on the board (inactive 115x72, the active one 93 tall
    // and tilted, as the mock lifts it). The board itself stays unrotated:
    // the mock's -2 degrees would fight the atlas art and the hit areas.
    for (size_t i = 0; i < 6; ++i)
      decoration(13 + i * 2 + (selected_tab == i ? 1 : 0), selected_tab == i ? -5.f : 0.f);
    div(context, mk(root.ent()), box(scale, 380, 134, 836, 536)
        .with_ignore_pointer_events().with_debug_name("kirby_board_shadow")
        .with_on_draw_bg([](RectangleType r) {
          afterhours::draw_rectangle_rounded(r, .02f, 12,
                                             afterhours::Color{104, 78, 48, 70},
                                             RoundedCorners().all_round());
        }));
    decoration(1);
    decoration(3);
    // The notebook grows to overlap the board edge with a +3 degree tilt.
    // Its baked-in handwriting still isn't the reference's blank checklist
    // rows -- that needs regenerated art -- but the second set of checkbox
    // squares that used to land on the letters is gone.
    decoration(2, 3.f);
    constexpr std::array<const char *, 6> tab_names{"Network", "Controller", "Home", "Messages", "Favorites", "Options"};
    // Reference tabs are large unlabeled icon tabs; the selected tab is named
    // by the purple banner overlapping the board's top edge instead.
    for (size_t i = 0; i < 6; ++i) {
      const auto &a = art[13 + i * 2 + (selected_tab == i ? 1 : 0)];
      if (action(10 + static_cast<int>(i), "", a.x, a.y, a.w, a.h,
                 "kirby_tab_" + std::to_string(i), false, 22, "", 0, tab_names[i])) choose_tab(i);
    }
    {
      const auto &a = art[13 + selected_tab * 2 + 1];
      // The mock's 199x37 plate sits at x=931 for Options; other tabs keep
      // the same offset from the tab, clamped inside the board.
      const float banner_x = std::clamp(a.x - 94.f, 386.f, 1007.f);
      div(context, mk(root.ent()), box(scale, banner_x, 123, 199, 37)
          .with_custom_background({165, 113, 224, 255})
          .with_ignore_pointer_events().with_debug_name("kirby_banner"));
      label(150, tab_names[selected_tab], banner_x, 123, 199, 37, 18.4f,
            raylib::WHITE, "kirby_title");
    }
    // L and R are small dark key caps flanking the tab row.
    const auto key_cap = [&](int id, const char *text, float x, const char *name,
                             const char *accessible) {
      return button(context, mk(root.ent(), id), box(scale, x, 63, 25, 26)
          .with_label(text).with_font("ArchivoMockBold", pixels(20 * scale))
          .with_custom_text_color(raylib::WHITE)
          .with_custom_background({60, 56, 53, 255})
          .with_custom_hover_bg({84, 79, 75, 255}).with_corner_radius(3 * scale)
          .with_alignment(TextAlignment::Center)
          .with_click_activation(ClickActivationMode::Release)
          .with_accessible_name(accessible).with_debug_name(name));
    };
    if (key_cap(20, "L", 375, "kirby_previous_tab", "Previous tab"))
      choose_tab((selected_tab + 5) % 6);
    if (key_cap(21, "R", 1144, "kirby_next_tab", "Next tab"))
      choose_tab((selected_tab + 1) % 6);
    // Label sizes pass through the lambda's 1.25 multiplier, so 30.4 here
    // renders the mock's 38px name.
    label(23, profile.name, 754, 204, 240, 48, 30.4f, ink, "kirby_profile_name",
          "FredokaMockBold", TextAlignment::Left);
    div(context, mk(root.ent()), box(scale, 1082, 170, 102, 95)
        .with_custom_background({255, 254, 250, 255})
        .with_border({201, 196, 181, 255}, scale).with_ignore_pointer_events()
        .with_on_draw_fg([scale](RectangleType r) {
          const float s = scale, cx = r.x + r.width / 2;
          // Solid purple icon plate with a white trash glyph, like the
          // option badges below.
          afterhours::draw_rectangle_rounded({cx - 19.5f * s, r.y + 17 * s, 39 * s, 42 * s},
                                             .28f, 12, afterhours::Color{155, 110, 195, 255},
                                             RoundedCorners().all_round());
          afterhours::draw_rectangle({cx - 11 * s, r.y + 25 * s, 22 * s, 3 * s}, raylib::WHITE);
          afterhours::draw_rectangle({cx - 4 * s, r.y + 21.5f * s, 8 * s, 3.5f * s}, raylib::WHITE);
          afterhours::draw_rectangle({cx - 9 * s, r.y + 30 * s, 18 * s, 21 * s}, raylib::WHITE);
          for (float dx : {-5.f, 0.f, 5.f})
            afterhours::draw_line_ex({cx + dx * s, r.y + 33 * s}, {cx + dx * s, r.y + 48 * s},
                                     2 * s, afterhours::Color{155, 110, 195, 255});
        }));
    label(24, "Delete Data", 1082, 233, 102, 22, 11.2f, ink, "kirby_delete_label");
    div(context, mk(root.ent()), box(scale, 412, 303, 102, 24)
        .with_custom_background({112, 102, 84, 255}));
    label(25, "Common", 412, 303, 102, 24, 14.4f, raylib::WHITE, "kirby_common", "AtkinsonMock@bold");
    if (action(26, "", 585, 175, 423, 105, "kirby_name", false, 22, help[1], 52, "Edit profile name")) open(Detail::Name);
    if (action(27, "", 1082, 170, 102, 95, "kirby_data", false, 22, help[7], 0, "Delete Data")) open(Detail::Data);
    // The notebook's green oval, wherever the +3 degree tilt puts it.
    if (action(28, "", 244, 273, 105, 53, "kirby_customize", false, 22, help[1], 26, "Customize profile")) open(Detail::Name);
    if (detail == Detail::None) {
      constexpr std::array<const char *, 5> names{"Controller", "Display", "Accessibility", "Sound", "Online"};
      // One bordered table, as the mock has it: thirds over halves inside
      // 412,349 768x310, with no gap between the rows.
      constexpr std::array<std::array<float, 4>, 5> cells{{
          {412, 349, 256, 175}, {668, 349, 256, 175}, {924, 349, 256, 175},
          {412, 524, 384, 135}, {796, 524, 384, 135}}};
      // The hover fill has to paint behind the badges and labels, so the
      // cell buttons come first and the shared frame goes over everything.
      // The focus ring insets 4px, so the frame can't swallow it.
      for (size_t i = 0; i < 5; ++i) {
        const auto &c = cells[i];
        if (action(40 + static_cast<int>(i), "", c[0], c[1], c[2], c[3],
                   "kirby_option_" + std::to_string(i), false, 22, help[i + 2], 0,
                   names[i], true))
          open(static_cast<Detail>(static_cast<int>(Detail::Controller) + i));
      }
      for (size_t i = 0; i < 5; ++i) {
        // The atlas already holds the solid purple badges (frames 8-12);
        // the reference really does draw the badge, not a bare glyph.
        decoration(8 + i, -4.f, "kirby_option_icon_" + std::to_string(i));
        const auto &c = cells[i];
        if (i < 3)
          label(30 + static_cast<int>(i), names[i], c[0] + 8, 460, c[2] - 16, 36,
                20.8f, ink, "kirby_option_label_" + std::to_string(i));
        else
          // The bottom row puts the badge left of the label on one line.
          label(30 + static_cast<int>(i), names[i], art[8 + i].x + 85, 574, 130, 36,
                20.8f, ink, "kirby_option_label_" + std::to_string(i),
                "FredokaMockBold", TextAlignment::Left);
      }
      div(context, mk(root.ent()), box(scale, 412, 349, 768, 310)
          .with_ignore_pointer_events().with_debug_name("kirby_grid_frame")
          .with_on_draw_fg([scale](RectangleType r) {
            const float s = scale;
            const afterhours::Color line{184, 173, 150, 255};
            const auto rule = [&](float x, float y, float w, float h) {
              afterhours::draw_rectangle({r.x + x * s, r.y + y * s, w * s, h * s}, line);
            };
            // 1px shared dividers, then the 2px square frame over them.
            rule(255.5f, 0, 1, 175);
            rule(511.5f, 0, 1, 175);
            rule(383.5f, 175, 1, 135);
            rule(0, 174.5f, 768, 1);
            rule(0, 0, 768, 2);
            rule(0, 308, 768, 2);
            rule(0, 0, 2, 310);
            rule(766, 0, 2, 310);
          }));
    } else {
      // The detail panel takes the same rect as the grid.
      div(context, mk(root.ent(), 50), box(scale, 412, 349, 768, 310)
          .with_custom_background(paper).with_border({197, 185, 152, 255}, 2 * scale)
          .with_debug_name("kirby_detail"));
      if (action(51, "< Common options", 430, 363, 244, 34, "kirby_detail_back", true, 18))
        detail = Detail::None;
      constexpr std::array<const char *, 10> titles{
          "Common", "Your name", "Controller", "Display", "Accessibility", "Sound",
          "Online", "Save data", "Messages", "Favorites"};
      label(52, titles[static_cast<size_t>(detail)], 430, 402, 732, 42, 29, ink, "kirby_detail_title");
      if (detail == Detail::Name) {
        label(53, "Name", 443, 462, 150, 47, 23, ink);
        auto input = text_input(context, mk(root.ent()), editing_name,
            box(scale, 626, 459, 502, 52).with_font("FredokaMockBold", pixels((28) * scale))
                .with_custom_background(raylib::WHITE).with_custom_text_color(ink)
                .with_border({200, 184, 147, 255}, 2 * scale).with_corner_radius(5 * scale)
                .with_debug_name("kirby_name_input"));
        input.ent().get<afterhours::text_input::HasTextInputState>().max_length = 24;
        if (focus_name) { context.set_focus(input.ent().id); focus_name = false; }
        label(55, "Choose the name your friends will see.", 447, 528, 695, 38, 20, ink, "", "Atkinson");
        if (action(56, "SAVE NAME", 812, 592, 306, 46, "kirby_name_save", true)) {
          profile.name = editing_name.empty() ? "Poppy" : editing_name;
          detail = Detail::None;
          status = "Name saved: " + profile.name;
        }
        if (action(57, "CANCEL", 466, 592, 270, 46, "kirby_name_cancel", true)) detail = Detail::None;
      } else if (detail >= Detail::Controller && detail <= Detail::Online) {
        constexpr std::array<const char *, 10> row_names{
            "Control style", "Rumble", "Screen brightness", "Camera distance", "Text size",
            "Color assistance", "Music volume", "Sound effects", "Connection", "Player visibility"};
        const std::array<std::array<const char *, 3>, 10> values{{
            {"Standard", "Alternate", "Southpaw"}, {"On", "Off", "On"},
            {"75%", "100%", "50%"}, {"Standard", "Near", "Far"},
            {"Normal", "Large", "Normal"}, {"None", "Deuteranopia", "Protanopia"},
            {"100%", "50%", "Off"}, {"100%", "50%", "Off"},
            {"Local play", "Local play", "Local play"}, {"Friends", "Private", "Everyone"}}};
        const size_t offset = (static_cast<size_t>(detail) - static_cast<size_t>(Detail::Controller)) * 2;
        for (size_t r = 0; r < 2; ++r) {
          const size_t index = offset + r;
          label(53 + static_cast<int>(r), row_names[index], 444, 464 + 70 * r, 325, 48, 22, ink);
          const std::string value = values[index][profile.preferences[index]];
          if (index == 8) label(60, value, 820, 464, 325, 48, 22, ink, "kirby_local_connection");
          else if (action(60 + static_cast<int>(r), value, 820, 464 + 70 * r, 325, 48,
                          "kirby_value_" + std::to_string(r), true, 22)) {
            profile.preferences[index] = (profile.preferences[index] + 1) % (index == 1 || index == 4 ? 2 : 3);
            status = std::string(row_names[index]) + ": " + values[index][profile.preferences[index]];
          }
        }
        if (detail == Detail::Online)
          label(62, "Local play only. No network connection is made.", 446, 600, 708, 39, 18, ink, "", "Atkinson");
      } else if (detail == Detail::Data) {
        if (confirm_delete) {
          label(53, "Delete this profile's saved data?", 443, 464, 701, 46, 24, ink);
          label(54, "Your name, records and preferences will be reset.", 443, 518, 701, 45, 20, ink, "", "Atkinson");
          if (action(55, "DELETE DATA", 809, 592, 321, 47, "kirby_delete_confirm", true)) {
            profile = Profile{};
            profile.races = 0;
            profile.records = 0;
            confirm_delete = false;
            status = "Data deleted. Your profile is ready for a new adventure.";
          }
          if (action(56, "CANCEL", 462, 592, 295, 47, "kirby_delete_cancel", true)) confirm_delete = false;
        } else {
          label(53, "Rider: " + profile.name, 447, 466, 694, 42, 22, ink);
          label(54, "Races completed: " + std::to_string(profile.races) +
                    "    Records: " + std::to_string(profile.records), 447, 520, 694, 43, 22, ink, "kirby_saved_data");
          if (action(55, "RESET SAVED DATA", 620, 592, 353, 47, "kirby_delete_request", true)) confirm_delete = true;
        }
      } else if (detail == Detail::Messages) {
        label(53, "No messages", 449, 472, 694, 44, 25, ink);
        label(54, "Messages are unavailable while playing locally.", 444, 532, 705, 44, 20, ink, "", "Atkinson");
      } else if (detail == Detail::Favorites) {
        constexpr std::array<const char *, 3> modes{"Air Ride", "Top Ride", "City Trial"};
        label(53, "Favorite mode", 440, 466, 706, 43, 22, ink);
        if (action(54, modes[profile.favorite], 619, 538, 354, 49, "kirby_favorite", true))
          profile.favorite = (profile.favorite + 1) % modes.size();
      }
    }
    // The footer line lives below the board on the desk, in Atkinson
    // regular with the mock's 6px purple rule under it.
    div(context, mk(root.ent()), box(scale, 398, 668, 816, 36)
        .with_label(!status.empty() ? status : !hover_help.empty() ? hover_help : help[static_cast<size_t>(detail)])
        .with_font("Atkinson", pixels(26 * scale)).with_text_overflow(TextOverflow::Wrap)
        .with_custom_text_color({51, 47, 49, 255})
        .with_alignment(TextAlignment::Left).with_ignore_pointer_events()
        .with_debug_name("kirby_message"));
    div(context, mk(root.ent()), box(scale, 398, 704, 816, 6)
        .with_custom_background({173, 126, 228, 255}).with_ignore_pointer_events()
        .with_debug_name("kirby_footer_rule"));
  }
};

REGISTER_EXAMPLE_SCREEN(kirby_options, "Game Mockups",
                        "Kirby style options board with profile and preferences",
                        KirbyOptionsScreen)
