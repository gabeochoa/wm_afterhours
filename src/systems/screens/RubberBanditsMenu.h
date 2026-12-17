#pragma once

#include "../../external.h"
#include "../../input_mapping.h"
#include "../ExampleScreenRegistry.h"
#include <afterhours/ah.h>
#include <afterhours/src/plugins/files.h>
#include <algorithm>
#include <array>
#include <string>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

struct RubberBanditsMenuScreen : ScreenSystem<UIContext<InputAction>> {
  size_t selected_item = 0;
  size_t character_index = 0;
  int player_count = 1;
  int coins = 20;
  bool loaded = false;
  bool supporter_selected = false;
  bool menu_open = true;
  raylib::Texture2D cast_texture{};
  raylib::Texture2D logo_texture{};
  std::string footer_message = "Change the game's settings";

  const std::array<std::string, 7> menu_items{
      "OPTIONS", "CONTROLS", "LEADERBOARD", "ARMORY", "REPORT PLAYER",
      "PLAY CREDITS", "BACK"};
  const std::array<std::string, 7> menu_hints{
      "Change the game's settings", "Learn the controls",
      "See the best bandits", "Choose your loadout", "Report a player",
      "Meet the team", "Return to the character lineup"};
  const std::array<std::string, 4> character_names{
      "EARL THE BIRD", "THE GENTLEMAN", "HOT HEAD", "THE OUTLAW"};

  ComponentConfig box(float scale, float x, float y, float width,
                      float height) const {
    return ComponentConfig{}
        .with_size({pixels(width * scale), pixels(height * scale)})
        .with_absolute_position(pixels(x * scale), pixels(y * scale))
        .with_background(Theme::Usage::None)
        .with_corner_radius(0);
  }

  static void draw_background(RectangleType r, float scale) {
    afterhours::draw_rectangle_gradient_v(
        {r.x, r.y, r.width, 302.f * scale},
        afterhours::Color{255, 233, 85, 255},
        afterhours::Color{255, 213, 25, 255});
    afterhours::draw_rectangle_gradient_v(
        {r.x, r.y + 302.f * scale, r.width, 274.f * scale},
        afterhours::Color{255, 213, 25, 255},
        afterhours::Color{255, 191, 0, 255});
    afterhours::draw_rectangle_gradient_v(
        {r.x, r.y + 576.f * scale, r.width, 144.f * scale},
        afterhours::Color{255, 191, 0, 255},
        afterhours::Color{245, 173, 5, 255});
  }

  static void draw_selected_row(RectangleType r, float scale) {
    afterhours::draw_rectangle_rounded(
        {r.x, r.y + 3.f * scale, r.width, r.height}, 1.f, 24,
        afterhours::Color{118, 189, 60, 255},
        RoundedCorners().all_round());
    afterhours::draw_rectangle_rounded(r, 1.f, 24,
                                       afterhours::Color{12, 202, 210, 255},
                                       RoundedCorners().all_round());
  }

  static void draw_diamond(RectangleType r, float scale) {
    const float cx = r.x + r.width - 26.f * scale;
    const float cy = r.y + r.height * .5f;
    const float radius = 12.f * scale;
    const float stroke = 3.f * scale;
    const afterhours::Color white{255, 255, 255, 255};
    afterhours::draw_line_ex({cx, cy - radius}, {cx + radius, cy}, stroke,
                             white);
    afterhours::draw_line_ex({cx + radius, cy}, {cx, cy + radius}, stroke,
                             white);
    afterhours::draw_line_ex({cx, cy + radius}, {cx - radius, cy}, stroke,
                             white);
    afterhours::draw_line_ex({cx - radius, cy}, {cx, cy - radius}, stroke,
                             white);
    afterhours::draw_line_ex(
        {cx, cy - 7.f * scale}, {cx + 7.f * scale, cy}, 1.5f * scale,
        afterhours::Color{225, 203, 76, 255});
    afterhours::draw_line_ex(
        {cx + 7.f * scale, cy}, {cx, cy + 7.f * scale}, 1.5f * scale,
        afterhours::Color{225, 203, 76, 255});
    afterhours::draw_line_ex(
        {cx, cy + 7.f * scale}, {cx - 7.f * scale, cy}, 1.5f * scale,
        afterhours::Color{225, 203, 76, 255});
    afterhours::draw_line_ex(
        {cx - 7.f * scale, cy}, {cx, cy - 7.f * scale}, 1.5f * scale,
        afterhours::Color{225, 203, 76, 255});
  }

  static void draw_lightning(RectangleType r, float scale) {
    // A 76px coin: gold rim, white border, cream face, yellow bolt. The
    // bolt keeps a thin brown under-stroke, since yellow on cream alone
    // nearly disappears at this size.
    const float cx = r.x + r.width - 51.f * scale;
    const float cy = r.y + r.height * .5f;
    afterhours::draw_circle(static_cast<int>(cx), static_cast<int>(cy),
                            41.f * scale, {222, 199, 98, 255});
    afterhours::draw_circle(static_cast<int>(cx), static_cast<int>(cy),
                            38.f * scale, {255, 255, 255, 255});
    afterhours::draw_circle(static_cast<int>(cx), static_cast<int>(cy),
                            35.f * scale, {255, 255, 222, 255});
    const std::array<Vector2Type, 6> bolt{{
        {cx + 9.f * scale, cy - 28.f * scale},
        {cx - 11.f * scale, cy + 3.f * scale},
        {cx - 1.f * scale, cy + 3.f * scale},
        {cx - 7.f * scale, cy + 28.f * scale},
        {cx + 13.f * scale, cy - 4.f * scale},
        {cx + 2.f * scale, cy - 4.f * scale},
    }};
    for (size_t i = 1; i + 1 < bolt.size(); ++i) {
      Vector2Type a = bolt[0], b = bolt[i], c = bolt[i + 1];
      if ((b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x) > 0)
        std::swap(b, c);
      afterhours::draw_triangle(a, b, c, {239, 193, 20, 255});
    }
    for (size_t i = 0; i < bolt.size(); ++i)
      afterhours::draw_line_ex(bolt[i], bolt[(i + 1) % bolt.size()],
                               2.f * scale, {150, 108, 24, 255});
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    const float scale = std::min(context.screen_width / 1280.f,
                                 context.screen_height / 720.f);
    const afterhours::Color white{255, 255, 255, 255};
    const afterhours::Color dark{63, 52, 28, 255};
    const afterhours::Color cyan{9, 200, 211, 255};
    Theme theme;
    theme.font = white;
    theme.darkfont = dark;
    theme.background = afterhours::Color{255, 213, 25, 255};
    theme.surface = theme.background;
    theme.primary = cyan;
    theme.secondary = afterhours::Color{73, 185, 233, 255};
    theme.accent = afterhours::Color{118, 189, 60, 255};
    theme.corner_radius = 0;
    context.set_theme(theme);
    context.scaling_mode = ScalingMode::Proportional;
    UIStylingDefaults::get().set_grid_snapping(false);
    UIStylingDefaults::get().set_default_font("FredokaMockBold", pixels(24 * scale));
    if (!loaded) {
      loaded = true;
      cast_texture = afterhours::load_texture(afterhours::files::get_resource_path(
          "images", "rubber_bandits/cast.png").string().c_str());
      logo_texture = afterhours::load_texture(afterhours::files::get_resource_path(
          "images", "rubber_bandits/logo.png").string().c_str());
      afterhours::set_texture_filter(cast_texture, raylib::TEXTURE_FILTER_BILINEAR);
      afterhours::set_texture_filter(logo_texture, raylib::TEXTURE_FILTER_BILINEAR);
    }
    if (context.pressed(InputAction::MenuBack)) {
      menu_open = !menu_open;
      footer_message = menu_open ? menu_hints[selected_item] : "Character lineup";
    }
    if (menu_open && context.pressed(InputAction::WidgetDown)) {
      selected_item = (selected_item + 1) % menu_items.size();
      footer_message = menu_hints[selected_item];
    }
    if (menu_open && context.pressed(InputAction::WidgetUp)) {
      selected_item = (selected_item + menu_items.size() - 1) % menu_items.size();
      footer_message = menu_hints[selected_item];
    }
    div(context, mk(entity),
        ComponentConfig{}.with_size({pixels(context.screen_width), pixels(context.screen_height)})
            .with_custom_background(theme.background).with_corner_radius(0)
            .with_debug_name("rb_background"));
    auto root = div(context, mk(entity),
        box(scale, 0, 0, 1280, 720)
            .with_absolute_position(pixels((context.screen_width - 1280 * scale) / 2),
                                    pixels((context.screen_height - 720 * scale) / 2))
            .with_on_draw_bg([scale](RectangleType r) { draw_background(r, scale); })
            .with_debug_name("rb_root"));
    auto label = [&](int id, std::string value, float x, float y, float w, float h,
                     float size, afterhours::Color color, const std::string &name,
                     TextAlignment alignment = TextAlignment::Left,
                     afterhours::Color shadow = afterhours::Color{0, 0, 0, 0}) {
      return div(context, mk(root.ent(), id), box(scale, x, y, w, h)
          .with_label(value).with_font("FredokaMockBold", pixels(size * scale))
          .with_custom_text_color(color).with_alignment(alignment)
          .with_text_shadow(shadow, 0, 2 * scale)
          .with_text_inset(0, 0).with_ignore_pointer_events().with_debug_name(name));
    };
    sprite(context, mk(root.ent()), cast_texture,
        {0, 0, static_cast<float>(cast_texture.width), static_cast<float>(cast_texture.height)},
        box(scale, 0, 0, 1280, 720).with_ignore_pointer_events().with_debug_name("rb_cast"));
    // The cast texture already carries the shadows, an open briefcase, and
    // its own bills, so this adds only what the mock has beyond it: a second
    // open case, the bomb, and a scatter of rotated bills on the floor.
    div(context, mk(root.ent()), box(scale, 340, 540, 940, 145)
        .with_ignore_pointer_events().with_debug_name("rb_money_props")
        .with_on_draw_fg([scale](RectangleType r) {
          const float ox = r.x - 340.f * scale;
          const float oy = r.y - 540.f * scale;
          const auto at = [&](float x, float y) {
            return Vector2Type{ox + x * scale, oy + y * scale};
          };
          const auto bill = [&](float x, float y, float rotation) {
            const auto piece = [&](float dx, float dy, float w, float h,
                                   afterhours::Color color) {
              // draw_rectangle_pro pivots on the rect's position, so every
              // piece names the bill's centre and offsets itself from it.
              afterhours::draw_rectangle_pro(
                  {ox + (x + 18.5f) * scale, oy + (y + 8.5f) * scale, w * scale,
                   h * scale},
                  {(18.5f - dx) * scale, (8.5f - dy) * scale}, rotation, color);
            };
            piece(0, 0, 37, 17, {49, 119, 59, 255});
            piece(3, 2, 31, 13, {152, 189, 98, 255});
            piece(14, 0, 9, 17, {247, 228, 164, 255});
          };
          // Kept clear of the character cluster in the middle, so the name
          // still sits on plain floor.
          const std::array<std::array<float, 3>, 18> bills{{
              {360, 655, 18}, {385, 615, -22}, {425, 645, 16},
              {475, 620, -18}, {505, 660, 20}, {565, 605, -24},
              {640, 598, 18}, {720, 610, -20}, {800, 598, 22},
              {870, 618, -16}, {940, 652, 19}, {1010, 664, -22},
              {1080, 642, 17}, {1090, 600, -24}, {1140, 664, -19},
              {1200, 632, 21}, {1215, 595, 16}, {1230, 664, -15}}};
          for (const auto &b : bills)
            bill(b[0], b[1], b[2]);
          // The mock's second open case, tilted as a group around one pivot
          // so the lid, lining, and body stay together.
          afterhours::draw_ellipse(static_cast<int>(ox + 1025 * scale),
                                   static_cast<int>(oy + 652 * scale),
                                   72 * scale, 9 * scale, {183, 119, 7, 150});
          const auto case_piece = [&](float x, float y, float w, float h,
                                      afterhours::Color color) {
            afterhours::draw_rectangle_pro(
                {ox + 1025.f * scale, oy + 618.f * scale, w * scale, h * scale},
                {(1025.f - x) * scale, (618.f - y) * scale}, -11.f, color);
          };
          case_piece(966, 566, 122, 50, {90, 51, 50, 255});
          case_piece(973, 573, 108, 36, {170, 46, 46, 255});
          case_piece(981, 579, 92, 25, {232, 214, 178, 255});
          case_piece(990, 584, 34, 14, {152, 189, 98, 255});
          case_piece(1030, 582, 34, 14, {49, 119, 59, 255});
          case_piece(960, 612, 130, 38, {108, 46, 45, 255});
          case_piece(966, 608, 118, 12, {232, 214, 178, 255});
          case_piece(978, 602, 36, 12, {152, 189, 98, 255});
          case_piece(1022, 600, 36, 12, {49, 119, 59, 255});
          case_piece(968, 626, 114, 5, {73, 32, 33, 255});
          case_piece(992, 616, 10, 12, {222, 199, 98, 255});
          case_piece(1048, 616, 10, 12, {222, 199, 98, 255});
          // The bomb beside it, fuse and spark included.
          afterhours::draw_ellipse(static_cast<int>(ox + 1176 * scale),
                                   static_cast<int>(oy + 606 * scale),
                                   24 * scale, 6 * scale, {183, 119, 7, 150});
          afterhours::draw_circle(static_cast<int>(ox + 1176 * scale),
                                  static_cast<int>(oy + 583 * scale), 22 * scale,
                                  {54, 51, 41, 255});
          afterhours::draw_circle(static_cast<int>(ox + 1168 * scale),
                                  static_cast<int>(oy + 574 * scale), 6 * scale,
                                  {116, 112, 96, 255});
          afterhours::draw_rectangle(
              {ox + 1170 * scale, oy + 556 * scale, 12 * scale, 8 * scale},
              {73, 68, 54, 255});
          afterhours::draw_line_ex(at(1176, 558), at(1184, 543), 5 * scale,
                                   {139, 88, 44, 255});
          afterhours::draw_line_ex(at(1184, 543), at(1198, 544), 5 * scale,
                                   {139, 88, 44, 255});
          afterhours::draw_line_ex(at(1198, 544), at(1205, 536), 3 * scale,
                                   {255, 244, 160, 255});
          afterhours::draw_line_ex(at(1199, 544), at(1211, 545), 3 * scale,
                                   {255, 244, 160, 255});
          afterhours::draw_line_ex(at(1198, 545), at(1204, 553), 3 * scale,
                                   {255, 220, 110, 255});
        }));
    sprite(context, mk(root.ent()), logo_texture,
        {0, 0, static_cast<float>(logo_texture.width), static_cast<float>(logo_texture.height)},
        box(scale, 46, 72, 360, 190).with_ignore_pointer_events().with_debug_name("rb_logo"));
    div(context, mk(root.ent()), box(scale, 0, 0, 1280, 28)
        .with_custom_background(afterhours::Color{73, 185, 233, 255}).with_debug_name("rb_online_bar"));
    label(4, "thia9uers - Online", 490, 2, 300, 24, 16, white, "rb_online",
          TextAlignment::Center);
    // Keep player/coin labels clear of the launcher HUD corner (x1068..1268,
    // y8..40); they sit left of it as plain text in the bar.
    div(context, mk(root.ent()), box(scale, 884, 7, 14, 14)
        .with_ignore_pointer_events().with_debug_name("rb_coins_dot")
        .with_on_draw_fg([scale](RectangleType r) {
          afterhours::draw_circle(static_cast<int>(r.x + r.width / 2),
                                  static_cast<int>(r.y + r.height / 2), r.width / 2,
                                  afterhours::Color{255, 203, 46, 255});
        }));
    label(6, "Players  " + std::to_string(player_count), 770, 2, 104, 24, 16, white, "rb_player_count");
    label(7, "Coins  " + std::to_string(coins), 904, 2, 92, 24, 16, white, "rb_coins");
    auto promo = button(context, mk(root.ent()), box(scale, 952, 64, 284, 118)
        .with_custom_background(afterhours::Color{181, 147, 39, 160})
        .with_border(afterhours::Color{255, 249, 198, 255}, 3 * scale)
        .with_corner_radius(14 * scale)
        .with_on_draw_fg([scale](RectangleType r) {
          afterhours::draw_rectangle_rounded_lines_ex(
              {r.x + 5 * scale, r.y + 5 * scale, r.width - 10 * scale, r.height - 10 * scale},
              .18f, 24, 2 * scale, afterhours::Color{238, 211, 85, 255});
          draw_lightning(r, scale);
        }).with_debug_name("rb_promo"));
    label(11, "Get more bandits!", 965, 74, 184, 24, 19, white, "rb_promo_title");
    // One wrapping label per state: Fredoka Bold is wider than the mock's
    // 600 weight, so the description sits a size under its 19px and wraps
    // where the mock breaks rather than being split by hand.
    const auto promo_text = [&](int id, const std::string &value, float y,
                                float h, float size, const std::string &name) {
      div(context, mk(root.ent(), id), box(scale, 965, y, 176, h)
          .with_label(value).with_font("FredokaMockBold", pixels(size * scale))
          .with_line_height(pixels((size + 3) * scale))
          .with_text_overflow(TextOverflow::Wrap)
          .with_custom_text_color(white).with_text_inset(0, 0)
          .with_ignore_pointer_events().with_debug_name(name));
    };
    promo_text(12,
               supporter_selected ? "Cosmetic pack preview"
                                  : "Buy the supporter pack and show off!",
               97, 40, 17, "rb_promo_description");
    promo_text(13,
               supporter_selected ? "No purchase in this demo" : "View pack  >",
               138, 40, 17, "rb_promo_action");
    if (promo) {
      supporter_selected = !supporter_selected;
      footer_message = supporter_selected ? "Supporter pack preview" : menu_hints[selected_item];
    }
    if (menu_open) {
      // A 41px pitch with the mock's extra space before BACK, and no
      // divider: neither source has one.
      const std::array<float, 7> row_y{322, 363, 404, 445, 486, 527, 585};
      for (size_t i = 0; i < menu_items.size(); ++i) {
        const bool selected = i == selected_item;
        auto item = button(context, mk(root.ent(), 20 + static_cast<int>(i)),
            box(scale, 57, row_y[i], 308, 36).with_label(menu_items[i])
                .with_font("FredokaMockBold", pixels(30 * scale))
                .with_custom_text_color(white).with_alignment(TextAlignment::Left)
                .with_text_shadow(afterhours::Color{206, 170, 50, 255}, 0,
                                  2 * scale)
                .with_text_inset(0, 0).with_letter_spacing(-.3f * scale)
                .with_click_activation(ClickActivationMode::Release)
                .with_on_draw_bg([selected, scale](RectangleType r) {
                  if (!selected) return;
                  draw_selected_row(r, scale);
                }).with_on_draw_fg([selected, scale](RectangleType r) {
                  if (!selected) return;
                  draw_diamond(r, scale);
                }).with_debug_name("rb_menu_" + std::to_string(i)));
        item.ent().get<HasLabel>().text_x_offset = 13 * scale;
        if (!item) continue;
        selected_item = i;
        footer_message = menu_hints[i];
        if (i == 6) menu_open = false;
      }
    } else {
      if (button(context, mk(root.ent()), box(scale, 57, 322, 308, 40)
          .with_label("OPEN MENU").with_font("FredokaMockBold", pixels(28 * scale))
          .with_custom_background(cyan).with_corner_radius(12 * scale)
          .with_debug_name("rb_open_menu"))) {
        menu_open = true;
        selected_item = 0;
        footer_message = menu_hints[0];
      }
    }
    const std::array<float, 4> marker_x{708, 936, 1070, 1140};
    const std::array<float, 4> marker_y{564, 546, 558, 541};
    div(context, mk(root.ent()), box(scale, marker_x[character_index] - 49,
        marker_y[character_index], 98, 12)
        .with_on_draw_fg([scale, cyan](RectangleType r) {
          afterhours::draw_rectangle_rounded_lines_ex(r, 1, 32, 3 * scale, cyan);
        }).with_ignore_pointer_events().with_debug_name("rb_selected_marker"));
    // The cluster sits bare on the floor, as the mock and the original both
    // have it. The panel element stays as transparent bounds for the tests,
    // since a filled one covered the cast's feet and the money.
    div(context, mk(root.ent()), box(scale, 548, 632, 378, 44)
        .with_ignore_pointer_events().with_debug_name("rb_character_panel"));
    auto character_button = [&](int id, const char *caption, float x, int direction,
                                const std::string &name) {
      if (!button(context, mk(root.ent(), id), box(scale, x, 640, 44, 32)
          .with_label(caption).with_font("FredokaMockBold", pixels(16 * scale))
          .with_custom_background(afterhours::Color{54, 54, 43, 255})
          .with_border(white, 2 * scale)
          .with_corner_radius(5 * scale).with_custom_text_color(white)
          .with_debug_name(name))) return;
      character_index = (character_index + (direction > 0 ? 1 : character_names.size() - 1)) % character_names.size();
      footer_message = "Selected " + character_names[character_index];
    };
    character_button(60, "LB", 548, -1, "rb_character_prev");
    character_button(61, "RB", 816, 1, "rb_character_next");
    const afterhours::Color name_shadow{189, 141, 42, 255};
    label(62, character_names[character_index], 592, 634, 224, 24, 21, white,
          "rb_character_name", TextAlignment::Center, name_shadow);
    label(63, "FAVOURITE", 592, 660, 224, 16, 13, white,
          "rb_favourite", TextAlignment::Center, name_shadow);
    label(64, std::to_string(character_index + 1) + " of 4", 868, 647, 58, 18,
          16, white, "rb_character_count", TextAlignment::Left, name_shadow);
    label(70, "1.6.0 / RUBBER BANDITS", 12, 667, 260, 20, 14, dark, "rb_build");
    div(context, mk(root.ent()), box(scale, 0, 691, 1280, 29)
        .with_custom_background(cyan).with_debug_name("rb_footer"));
    label(72, footer_message, 340, 691, 600, 29, 17, white, "rb_footer_text",
          TextAlignment::Center, afterhours::Color{6, 105, 116, 255});
    // The key caps stay for discoverability, just at the strip's scale.
    div(context, mk(root.ent()), box(scale, 1012, 696, 46, 20)
        .with_label("Enter").with_font("FredokaMockBold", pixels(14 * scale))
        .with_custom_background(dark).with_custom_text_color(white)
        .with_alignment(TextAlignment::Center).with_corner_radius(4 * scale)
        .with_ignore_pointer_events().with_debug_name("rb_enter_keycap"));
    label(74, "Select", 1064, 694, 56, 22, 14, white, "rb_select_hint");
    div(context, mk(root.ent()), box(scale, 1128, 696, 36, 20)
        .with_label("Esc").with_font("FredokaMockBold", pixels(14 * scale))
        .with_custom_background(dark).with_custom_text_color(white)
        .with_alignment(TextAlignment::Center).with_corner_radius(4 * scale)
        .with_ignore_pointer_events().with_debug_name("rb_esc_keycap"));
    label(75, "Menu", 1170, 694, 60, 22, 14, white, "rb_menu_hint");
  }
};

REGISTER_EXAMPLE_SCREEN(rubber_bandits_menu, "Game Mockups",
                        "Cartoony party game menu (Rubber Bandits style)",
                        RubberBanditsMenuScreen)
