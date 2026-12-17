#pragma once

#include "../../external.h"
#include "../../input_mapping.h"
#include "../ExampleScreenRegistry.h"
#include <afterhours/ah.h>
#include <afterhours/src/plugins/files.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <initializer_list>
#include <string>
#include <vector>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

struct FighterMenuScreen : ScreenSystem<UIContext<InputAction>> {
  size_t selected_tab = 3;
  size_t active_option = 0;
  int currency = 25000;
  bool texture_loaded = false;
  raylib::Texture2D lobby_texture{};
  std::array<raylib::Texture2D, 7> icons{};

  const afterhours::Color black{3, 4, 4, 255};
  const afterhours::Color deep_black{0, 0, 0, 235};
  const afterhours::Color green{40, 238, 36, 255};
  const afterhours::Color lime{165, 255, 42, 255};
  const afterhours::Color yellow{255, 225, 51, 255};
  const afterhours::Color white{255, 255, 248, 255};
  const afterhours::Color muted{216, 219, 211, 255};
  const afterhours::Color ink{15, 15, 15, 255};
  const afterhours::Color icon_panel{37, 48, 54, 245};
  const afterhours::Color icon_light{232, 251, 255, 255};
  const afterhours::Color holo{141, 252, 220, 110};
  const afterhours::Color holo_edge{129, 215, 71, 255};
  const afterhours::Color title_fill{238, 255, 205, 255};
  const afterhours::Color title_stroke{41, 41, 41, 255};
  const afterhours::Color name_shadow{156, 255, 17, 255};
  const afterhours::Color tab_active_text{190, 85, 0, 255};
  const afterhours::Color tab_text{168, 170, 167, 255};
  const afterhours::Color active_label_shadow{18, 96, 20, 255};
  const afterhours::Color holo_caption{202, 255, 236, 255};
  const afterhours::Color holo_caption_shadow{24, 84, 76, 190};
  const afterhours::Color strip_lime{167, 255, 42, 255};

  std::array<std::string, 4> tabs = {"Offline", "Online", "Customize",
                                     "Options"};

  struct MenuOption {
    const char *icon;
    const char *label;
    const char *short_label;
    const char *description;
  };

  std::array<MenuOption, 6> menu_options = {{
      {"S", "System Options", "SYSTEM",
       "Change various settings in the game, such as vibration, save, and "
       "autosave functions."},
      {"G", "Game Options", "GAME",
       "Adjust gameplay difficulty, match rounds, and training settings."},
      {"D", "Display Options", "DISPLAY",
       "Modify screen resolution, window mode, and visual effects."},
      {"M", "Sound & Language", "SOUND",
       "Set music and sound levels, voices, and language preferences."},
      {"N", "Network Options", "NETWORK",
       "Configure online play and connection settings."},
      {"B", "Button Settings", "BUTTONS",
       "Remap your controller layout and keyboard bindings."},
  }};

  const std::array<std::array<MenuOption, 6>, 3> tab_options{{
      {{{"G", "Arcade", "ARCADE", "Fight a series of opponents and climb to the final match."},
        {"G", "Versus", "VERSUS", "Challenge a friend in a local head-to-head match."},
        {"G", "Training", "TRAINING", "Practice combos, movement, and matchups at your own pace."},
        {"G", "Survival", "SURVIVAL", "Win consecutive matches with one shared health bar."},
        {"G", "Missions", "MISSIONS", "Learn techniques through focused combat challenges."},
        {"G", "Replay Theater", "REPLAYS", "Watch saved matches and study your best rounds."}}},
      {{{"N", "Ranked Match", "RANKED", "Find an opponent at your level and compete for rank points."},
        {"N", "Player Match", "CASUAL", "Play an unranked match with another online fighter."},
        {"N", "Create Lobby", "HOST", "Create a room and invite friends to play together."},
        {"N", "Find Lobby", "LOBBIES", "Browse public rooms and join an open match."},
        {"N", "Rankings", "RANKINGS", "Compare your standing with fighters around the world."},
        {"N", "Friends", "FRIENDS", "See your friends and manage match invitations."}}},
      {{{"D", "Character Color", "COLORS", "Choose a color palette for your favorite fighter."},
        {"D", "Player Card", "CARD", "Personalize the player card shown before every match."},
        {"D", "Avatar", "AVATAR", "Choose the avatar that represents you in online lobbies."},
        {"D", "Titles", "TITLES", "Equip a title earned through your achievements."},
        {"D", "Gallery", "GALLERY", "Browse unlocked artwork and character illustrations."},
        {"D", "Music Library", "MUSIC", "Choose the soundtrack for your menu and matches."}}},
  }};

  void choose_tab(size_t index) {
    selected_tab = index;
    active_option = 0;
  }

  void load_texture_if_needed() {
    if (texture_loaded)
      return;
    texture_loaded = true;
    lobby_texture = afterhours::load_texture(
        afterhours::files::get_resource_path("images", "fighter_menu/lobby.png")
            .string()
            .c_str());
    const std::array<const char *, 7> names{
        "save", "gamepad", "monitor", "music", "globe", "buttons", "gear"};
    for (size_t i = 0; i < names.size(); ++i) {
      icons[i] = afterhours::load_texture(
          afterhours::files::get_resource_path(
              "images", std::string("fighter_menu/") + names[i] + ".png")
              .string()
              .c_str());
      afterhours::set_texture_filter(icons[i], raylib::TEXTURE_FILTER_BILINEAR);
    }
  }

  static void paint(raylib::Texture2D texture, RectangleType r) {
    if (texture.id == 0)
      return;
    afterhours::draw_texture_pro(texture,
                           {0, 0, static_cast<float>(texture.width),
                            static_cast<float>(texture.height)},
                           r, {0, 0}, 0, raylib::WHITE);
  }

  static void draw_triangle_ccw(Vector2Type a, Vector2Type b, Vector2Type c,
                                afterhours::Color color) {
    if ((b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x) > 0)
      std::swap(b, c);
    afterhours::draw_triangle(a, b, c, color);
  }

  // Convex polygons only, which is every slanted shape on this screen.
  static void draw_polygon(std::initializer_list<Vector2Type> points,
                           afterhours::Color color) {
    const std::vector<Vector2Type> p(points);
    for (size_t i = 1; i + 1 < p.size(); ++i)
      draw_triangle_ccw(p[0], p[i], p[i + 1], color);
  }

  // Edges as lines, so a slanted cut keeps its slant instead of showing the
  // square corners of a rectangle outline across it.
  static void draw_polygon_outline(std::initializer_list<Vector2Type> points,
                                   float thickness, afterhours::Color color) {
    const std::vector<Vector2Type> p(points);
    for (size_t i = 0; i < p.size(); ++i)
      afterhours::draw_line_ex(p[i], p[(i + 1) % p.size()], thickness, color);
  }

  static void draw_slanted_bar(RectangleType r, afterhours::Color color,
                               afterhours::Color bottom, float left_cut,
                               float right_cut) {
    afterhours::draw_rectangle(
        {r.x + left_cut, r.y, r.width - left_cut - right_cut, r.height}, color);
    draw_triangle_ccw({r.x, r.y + r.height * 0.65f}, {r.x + left_cut, r.y},
                      {r.x + left_cut, r.y + r.height}, color);
    draw_triangle_ccw({r.x + r.width - right_cut, r.y}, {r.x + r.width, r.y},
                      {r.x + r.width - right_cut, r.y + r.height}, color);
    afterhours::draw_rectangle({r.x + left_cut, r.y + r.height - r.height / 16,
                                r.width - left_cut - right_cut, r.height / 16},
                               bottom);
  }

  // The mock's clip-path, polygon(6% 0, 100% 0, 100% 100%, 0 100%, 0 30%),
  // filled in horizontal bands so the vertical gradient follows the cut
  // instead of spilling past it the way a gradient rectangle would.
  static void draw_tab_shape(RectangleType r, bool active, float scale) {
    const float cut = r.width * .06f;
    const auto left_at = [&](float y) {
      const float t = std::clamp(y / (r.height * .3f), 0.f, 1.f);
      return r.x + cut * (1.f - t);
    };
    const afterhours::Color top = active ? afterhours::Color{255, 255, 255, 255}
                                         : afterhours::Color{65, 67, 69, 245};
    const afterhours::Color mid = active ? afterhours::Color{226, 241, 255, 255}
                                         : afterhours::Color{6, 6, 6, 245};
    constexpr int bands = 8;
    for (int i = 0; i < bands; ++i) {
      const float y0 = r.height * static_cast<float>(i) / bands;
      const float y1 = r.height * static_cast<float>(i + 1) / bands;
      // The mock reaches the dark stop by 40% and the pale one by 75%, then
      // the active tab finishes in green; that strip is the last band.
      const float t = std::clamp((y0 / r.height) / (active ? .75f : .4f), 0.f, 1.f);
      const afterhours::Color fill =
          active && i == bands - 1
              ? afterhours::Color{54, 239, 25, 255}
              : afterhours::colors::lerp(top, mid, t);
      draw_polygon({{left_at(y0), r.y + y0},
                    {r.x + r.width, r.y + y0},
                    {r.x + r.width, r.y + y1},
                    {left_at(y1), r.y + y1}},
                   fill);
    }
    draw_polygon_outline({{r.x + cut, r.y},
                          {r.x + r.width, r.y},
                          {r.x + r.width, r.y + r.height},
                          {r.x, r.y + r.height},
                          {r.x, r.y + r.height * .3f}},
                         2 * scale, {156, 157, 149, 255});
  }

  const std::array<afterhours::texture_manager::Rectangle, 7> icon_sources{{
      {29, 19, 142, 162}, {13, 50, 174, 118}, {19, 25, 162, 146},
      {22, 22, 137, 137}, {19, 19, 162, 162}, {13, 50, 174, 118},
      {10, 0, 175, 177}}};

  static void draw_binding_icon(RectangleType r) {
    const float size = r.width * .39f;
    for (int i = 0; i < 4; ++i) {
      const float x = r.x + static_cast<float>(i % 2) * r.width * .61f;
      const float y = r.y + static_cast<float>(i / 2) * r.height * .61f;
      afterhours::draw_rectangle_rounded({x, y, size, size}, .2f, 4,
                                   i == 0 ? raylib::Color{165, 255, 42, 255}
                                          : raylib::Color{232, 251, 255, 255});
    }
    afterhours::draw_line_ex({r.x + r.width * .22f, r.y + r.height * .5f},
                       {r.x + r.width * .78f, r.y + r.height * .5f},
                       r.width * .05f, {17, 52, 43, 255});
  }

  ComponentConfig box(float scale, float x, float y, float w, float h) const {
    return ComponentConfig{}
        .with_size({pixels(w * scale), pixels(h * scale)})
        .with_absolute_position(x * scale, y * scale)
        .with_background(Theme::Usage::None)
        .with_corner_radius(0);
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    load_texture_if_needed();

    const float screen_w =
        context.screen_width > 0.f
            ? context.screen_width
            : static_cast<float>(Settings::get().get_screen_width());
    const float screen_h =
        context.screen_height > 0.f
            ? context.screen_height
            : static_cast<float>(Settings::get().get_screen_height());
    const float scale = std::min(screen_w / 1280.f, screen_h / 720.f);

    if (context.pressed(InputAction::WidgetDown))
      active_option = (active_option + 1) % menu_options.size();
    if (context.pressed(InputAction::WidgetUp))
      active_option =
          (active_option + menu_options.size() - 1) % menu_options.size();
    if (context.pressed(InputAction::WidgetRight))
      choose_tab((selected_tab + 1) % tabs.size());
    if (context.pressed(InputAction::WidgetLeft))
      choose_tab((selected_tab + tabs.size() - 1) % tabs.size());

    if (context.pressed(InputAction::MenuBack)) {
      active_option = 0;
      selected_tab = 3;
    }

    Theme theme;
    theme.font = white;
    theme.darkfont = ink;
    theme.font_muted = muted;
    theme.background = black;
    theme.surface = deep_black;
    theme.primary = green;
    theme.secondary = holo;
    theme.accent = yellow;
    theme.roundness = 0.0f;
    theme.segments = 4;
    context.set_theme(theme);
    UIStylingDefaults::get().set_default_font("Garamond", pixels(25.f * scale));
    div(context, mk(entity, 999), ComponentConfig{}
        .with_size({pixels(screen_w), pixels(screen_h)})
        .with_custom_background(black).with_corner_radius(0)
        .with_debug_name("fighter_canvas"));

    auto root =
        div(context, mk(entity),
            box(scale, 0, 0, 1280, 720)
                .with_absolute_position((screen_w - 1280 * scale) / 2,
                                        (screen_h - 720 * scale) / 2)
                .with_on_draw_bg([texture = lobby_texture](RectangleType r) {
                  // lobby.png already holds the whole scene, so this draws
                  // nothing over it beyond the mock's cream wash; the SVG
                  // the texture came from doesn't include that final rect.
                  afterhours::draw_rectangle(
                      r, afterhours::Color{155, 150, 119, 255});
                  paint(texture, r);
                  afterhours::draw_rectangle(r, {255, 250, 220, 59});
                })
                .with_debug_name("fighter_root"));

    div(context, mk(root.ent()),
        box(scale, 0, 0, 615, 160)
            .with_on_draw_bg([c = black](RectangleType r) {
              draw_triangle_ccw({r.x, r.y}, {r.x + r.width, r.y},
                                {r.x, r.y + r.height}, c);
            })
            .with_ignore_pointer_events()
            .with_debug_name("title_wedge"));

    // The mock's gradient fill isn't something a label can do, so the pale
    // end of it stands in; the stroke and offset shadow carry the rest.
    auto title = div(context, mk(root.ent()),
        box(scale, 16, 8, 510, 124)
            .with_label("MainMenu")
            .with_font("ArchivoMockBoldItalic", pixels(120.f * scale))
            .with_custom_text_color(title_fill)
            .with_text_stroke(title_stroke, 4.f * scale)
            .with_text_shadow(black, 5.f * scale, 6.f * scale)
            .with_letter_spacing(-4.f * scale)
            .with_debug_name("fighter_title"));
    title.ent().addComponentIfMissing<HasUIModifiers>().rotation = -11.f;

    div(context, mk(root.ent()),
        box(scale, 942, 48, 282, 52)
            .with_on_draw_bg([bg = black](RectangleType r) {
              afterhours::draw_rectangle(
                  {r.x + 20.f, r.y, r.width - 40.f, r.height}, bg);
              draw_triangle_ccw({r.x + 20.f, r.y}, {r.x, r.y + r.height},
                                {r.x + 20.f, r.y + r.height}, bg);
              draw_triangle_ccw({r.x + r.width - 20.f, r.y},
                                {r.x + r.width, r.y},
                                {r.x + r.width - 20.f, r.y + r.height}, bg);
              afterhours::draw_line_ex({r.x + 24.f, r.y + 3.f},
                                       {r.x + r.width - 24.f, r.y + 3.f}, 3.f,
                                       afterhours::Color{105, 110, 100, 255});
            })
            .with_debug_name("currency_panel"));
    div(context, mk(root.ent()),
        box(scale, 976, 52, 224, 44)
            .with_label(fmt::format("{} P$", currency))
            .with_font("ArchivoMockBold", pixels(38.f * scale))
            .with_custom_text_color(afterhours::Color{241, 255, 199, 255})
            .with_alignment(TextAlignment::Right)
            .with_debug_name("fighter_currency"));

    div(context, mk(root.ent()),
        box(scale, 73, 130, 1135, 53)
            .with_custom_background(afterhours::Color{0, 0, 0, 0})
            .with_border(afterhours::Color{54, 85, 104, 255}, 0.f)
            .with_on_draw_bg([](RectangleType r) {
              afterhours::draw_line_ex({r.x, r.y + r.height - 5.f},
                                       {r.x + r.width, r.y + r.height - 5.f},
                                       4.f,
                                       afterhours::Color{54, 85, 104, 255});
              afterhours::draw_line_ex({r.x, r.y + r.height - 1.f},
                                       {r.x + r.width, r.y + r.height - 1.f},
                                       2.f,
                                       afterhours::Color{255, 255, 255, 220});
            })
            .with_ignore_pointer_events()
            .with_debug_name("fighter_tabs"));

    auto bumper = [&](int id, const char *text, float x, int direction) {
      if (button(context, mk(root.ent(), id),
          box(scale, x, 136, 38, 38)
              .with_label(text)
              .with_custom_background(white)
              .with_border(black, 3.f)
              .with_font("ArchivoMockBold", pixels(33.f * scale))
              .with_custom_text_color(black)
              .with_alignment(TextAlignment::Center)
              .with_debug_name(direction < 0 ? "fighter_previous_tab" : "fighter_next_tab"))) {
        choose_tab(direction < 0 ? (selected_tab + tabs.size() - 1) % tabs.size()
                                 : (selected_tab + 1) % tabs.size());
      }
    };
    bumper(21, "L", 78, -1);
    bumper(22, "R", 1172, 1);

    // One contiguous bar: tabs touch, and the active one is taller and
    // raised so all four still share a bottom edge. Its text is dark orange
    // rather than the mock's yellow, which doesn't hold up on white.
    for (size_t i = 0; i < tabs.size(); ++i) {
      const bool active = i == selected_tab;
      const float x = 128.f + static_cast<float>(i) * 260.f;
      const float y = active ? 130.f : 138.f;
      const float h = active ? 53.f : 45.f;
      auto cfg =
          box(scale, x, y, 260, h)
              .with_label(tabs[i])
              .with_font("Garamond", pixels(30.f * scale))
              .with_letter_spacing(3.f * scale)
              .with_custom_text_color(active ? tab_active_text : tab_text)
              .with_alignment(TextAlignment::Center)
              .with_on_draw_bg([active, scale](RectangleType r) {
                draw_tab_shape(r, active, scale);
              })
              .with_debug_name("fighter_tab_" + std::to_string(i));
      if (button(context, mk(root.ent(), 30 + static_cast<int>(i)), cfg))
        choose_tab(i);
    }

    div(context, mk(root.ent()),
        box(scale, 672, 258, 218, 34)
            .with_label(selected_tab == 1 ? "Online Mode" : "Offline Mode")
            .with_custom_background(afterhours::Color{238, 233, 203, 245})
            .with_border(afterhours::Color{175, 163, 132, 255}, 2.f)
            .with_corner_radius(7.f * scale)
            .with_font("Garamond", pixels(25.f * scale))
            .with_custom_text_color(afterhours::Color{56, 58, 46, 255})
            .with_letter_spacing(2.f * scale)
            .with_alignment(TextAlignment::Center)
            .with_debug_name("fighter_mode_tag"));

    const auto &options = selected_tab == 3 ? menu_options : tab_options[selected_tab];
    for (size_t i = 0; i < options.size(); ++i) {
      const bool active = i == active_option;
      const auto &opt = options[i];
      const float y = 256.f + static_cast<float>(i) * 58.f;
      // The active row runs longer than the others, which is what makes it
      // read as a selection cursor rather than a recolored row.
      const float w = active ? 657.f : 592.f;
      if (button(context, mk(root.ent(), 100 + static_cast<int>(i)),
                 box(scale, 0, y, w, 48)
                     .with_label("")
                     .with_custom_text_color(white)
                     .with_alignment(TextAlignment::Left)
                     .with_on_draw_bg([active, scale](RectangleType r) {
                       draw_slanted_bar(
                           r,
                           active ? afterhours::Color{40, 238, 36, 255}
                                  : afterhours::Color{0, 0, 0, 245},
                           active ? afterhours::Color{0, 0, 0, 255}
                                  : afterhours::Color{119, 123, 119, 255},
                           28.f * scale, 38.f * scale);
                     })
                     .with_debug_name("fighter_option_" + std::to_string(i)))) {
        active_option = i;
      }

      div(context, mk(root.ent(), 130 + static_cast<int>(i)),
          box(scale, 149, y + 2.f, 380, 44)
              .with_label(opt.label)
              .with_font("Garamond", pixels(32.f * scale))
              .with_letter_spacing(3.f * scale)
              .with_custom_text_color(active ? white : tab_text)
              // White on the mock's bright green needs the small dark offset
              // to stay legible; the black rows don't.
              .with_text_shadow(active ? active_label_shadow : black,
                                active ? 1.5f * scale : 0.f,
                                active ? 1.5f * scale : 0.f)
              .with_alignment(TextAlignment::Left)
              .with_ignore_pointer_events()
              .with_debug_name("fighter_option_label_" + std::to_string(i)));

      div(context, mk(root.ent(), 150 + static_cast<int>(i)),
          box(scale, 57, y, 75, 48)
              .with_label("")
              .with_font("Garamond", pixels(32.f * scale))
              .with_custom_text_color(icon_light)
              .with_alignment(TextAlignment::Center)
              .with_on_draw_bg([scale](RectangleType r) {
                // Skewed plate with the mock's metallic split: pale above a
                // hard diagonal, bright right at the break, near-black below.
                const float s = 8.f * scale;
                const Vector2Type tl{r.x + s, r.y};
                const Vector2Type tr{r.x + r.width, r.y};
                const Vector2Type br{r.x + r.width - s, r.y + r.height};
                const Vector2Type bl{r.x, r.y + r.height};
                const Vector2Type split_top{r.x + r.width * .62f, r.y};
                const Vector2Type split_bottom{r.x + r.width * .30f,
                                               r.y + r.height};
                draw_polygon({tl, tr, br, bl}, {19, 24, 27, 255});
                draw_polygon({tl, split_top, split_bottom, bl},
                             {169, 191, 204, 255});
                draw_polygon({{split_top.x - 10.f * scale, r.y},
                              split_top,
                              split_bottom,
                              {split_bottom.x - 10.f * scale,
                               r.y + r.height}},
                             {239, 253, 255, 255});
                draw_polygon({split_top, tr, br, split_bottom},
                             {34, 43, 49, 255});
                draw_polygon({{split_top.x + 16.f * scale, r.y}, tr, br,
                              {split_bottom.x + 16.f * scale,
                               r.y + r.height}},
                             {19, 24, 27, 255});
                draw_polygon_outline({tl, tr, br, bl}, 2.f * scale,
                                     {55, 71, 82, 255});
              })
              .with_ignore_pointer_events());
      if (i == 5) {
        div(context, mk(root.ent(), 170 + static_cast<int>(i)),
            box(scale, 76, y + 6, 36, 36)
                .with_on_draw_fg(draw_binding_icon)
                .with_ignore_pointer_events().with_debug_name("fighter_binding_icon"));
      } else {
        const auto texture = icons[i];
        const auto source = icon_sources[i];
        const float icon_scale = 42.f / std::max(source.width, source.height);
        const float width = source.width * icon_scale;
        const float height = source.height * icon_scale;
        sprite(context, mk(root.ent(), 170 + static_cast<int>(i)), texture, source,
               box(scale, 94 - width / 2, y + (48 - height) / 2, width, height)
                   .with_ignore_pointer_events());
      }
    }

    const auto &current = options[active_option];
    // One translucent sheet of glass. The corners bake in the mock's
    // rotate/skew, since the icon and caption above it shouldn't skew too.
    div(context, mk(root.ent()),
        box(scale, 872, 196, 356, 300)
            .with_on_draw_bg([scale, fill = holo, outline = holo_edge](RectangleType r) {
              const auto p = [&](float x, float y) {
                return Vector2Type{r.x + x * scale, r.y + y * scale};
              };
              const std::array<Vector2Type, 6> card{
                  p(70, 28), p(356, 0), p(340, 235),
                  p(285, 262), p(12, 300), p(0, 86)};
              draw_polygon({card[0], card[1], card[2], card[3], card[4], card[5]},
                           fill);
              // The bright diagonal the mock's gradient makes at its middle
              // stop, trimmed to the card's own top and bottom edges.
              draw_polygon({p(215, 14), p(260, 9), p(125, 284), p(80, 291)},
                           {197, 239, 255, 125});
              draw_polygon({p(232, 12), p(247, 11), p(108, 287), p(93, 289)},
                           {255, 255, 255, 150});
              const std::array<Vector2Type, 6> inner{
                  p(82, 44), p(334, 20), p(322, 224),
                  p(276, 246), p(30, 280), p(18, 92)};
              draw_polygon_outline(
                  {inner[0], inner[1], inner[2], inner[3], inner[4], inner[5]},
                  2 * scale, {167, 255, 234, 205});
              // Green outline first and wider, so the pale edge leaves about
              // three pixels of it showing on either side.
              draw_polygon_outline(
                  {card[0], card[1], card[2], card[3], card[4], card[5]},
                  10 * scale, outline);
              draw_polygon_outline(
                  {card[0], card[1], card[2], card[3], card[4], card[5]},
                  4 * scale, {220, 255, 215, 255});
            }).with_debug_name("fighter_holo_card"));
    if (active_option == 5) {
      div(context, mk(root.ent()), box(scale, 958, 252, 180, 180)
          .with_on_draw_fg(draw_binding_icon).with_ignore_pointer_events()
          .with_debug_name("fighter_holo_gear"));
    } else {
      const size_t icon = active_option == 0 ? 6 : active_option;
      const auto source = icon_sources[icon];
      const float ratio = 210.f / std::max(source.width, source.height);
      const float width = source.width * ratio;
      const float height = source.height * ratio;
      sprite(context, mk(root.ent()), icons[icon], source,
             box(scale, 1048 - width / 2, 342 - height / 2, width, height)
                 .with_ignore_pointer_events().with_debug_name("fighter_holo_gear"));
    }
    auto caption = div(context, mk(root.ent(), 250), box(scale, 976, 214, 180, 26)
        .with_label(current.short_label)
        .with_font("ArchivoMock", pixels(17 * scale))
        .with_letter_spacing(8 * scale).with_custom_text_color(holo_caption)
        .with_text_shadow(holo_caption_shadow, scale, scale)
        .with_ignore_pointer_events().with_debug_name("fighter_holo_label"));
    caption.ent().addComponentIfMissing<HasUIModifiers>().rotation = -8.f;

    // The description first and the selected name last, so the name can
    // cross the card and the panel's top corner without either painting
    // over it.
    div(context, mk(root.ent()), box(scale, 754, 458, 526, 203)
        .with_on_draw_bg([scale, strip = strip_lime](RectangleType r) {
          const auto left_at = [&](float y) {
            // polygon(19% 0, 100% 0, 100% 100%, 0 67%): the left edge walks
            // out to the corner, then the slanted bottom walks back in.
            return y <= 136.f ? 100.f - 100.f * y / 136.f
                              : (y - 136.f) * 526.f / 67.f;
          };
          constexpr int bands = 10;
          for (int i = 0; i < bands; ++i) {
            const float y0 = 203.f * static_cast<float>(i) / bands;
            const float y1 = 203.f * static_cast<float>(i + 1) / bands;
            const float t = std::clamp((y0 / 203.f) / .55f, 0.f, 1.f);
            const auto p = [&](float x, float y) {
              return Vector2Type{r.x + x * scale, r.y + y * scale};
            };
            draw_polygon({p(left_at(y0), y0), p(526, y0), p(526, y1),
                          p(left_at(y1), y1)},
                         afterhours::colors::lerp(
                             afterhours::Color{41, 41, 41, 255},
                             afterhours::Color{4, 4, 4, 255}, t));
          }
          const auto p = [&](float x, float y) {
            return Vector2Type{r.x + x * scale, r.y + y * scale};
          };
          draw_polygon({p(100, 0), p(526, 0), p(526, 25), p(82, 25)}, strip);
        }).with_debug_name("fighter_description"));
    div(context, mk(root.ent(), 251), box(scale, 860, 458, 400, 25)
        .with_label(current.label).with_font("Garamond", pixels(25 * scale))
        .with_letter_spacing(2 * scale).with_custom_text_color(black)
        .with_alignment(TextAlignment::Center).with_ignore_pointer_events()
        .with_debug_name("fighter_description_title"));
    div(context, mk(root.ent(), 252), box(scale, 869, 493, 377, 112)
        .with_label(current.description).with_font("Garamond", pixels(25 * scale))
        .with_line_height(pixels(36 * scale))
        .with_text_overflow(TextOverflow::Wrap).with_custom_text_color(white)
        .with_letter_spacing(2 * scale).with_alignment(TextAlignment::Center)
        .with_debug_name("fighter_description_text"));
    auto selected_name = div(context, mk(root.ent()), box(scale, 824, 383, 440, 70)
        .with_label(current.label)
        .with_font("ArchivoMockBoldItalic", pixels(68 * scale))
        .with_letter_spacing(-2 * scale).with_custom_text_color(title_fill)
        .with_text_stroke(black, 5 * scale)
        .with_text_shadow(name_shadow, 0, 6 * scale)
        .with_ignore_pointer_events()
        .with_debug_name("fighter_selected_name"));
    selected_name.ent().addComponentIfMissing<HasUIModifiers>().rotation = -10.f;

    div(context, mk(root.ent(), 300),
        box(scale, 0, 672, 1280, 48)
            .with_on_draw_bg([](RectangleType r) {
              afterhours::draw_rectangle_gradient_v(
                  r, afterhours::Color{0, 0, 0, 0},
                  afterhours::Color{5, 5, 5, 210});
            })
            .with_ignore_pointer_events());

    const auto keycap = [&](int id, const char *label, float x, float width) {
      return div(context, mk(root.ent(), id), box(scale, x, 679, width, 32)
          .with_label(label).with_custom_background(white).with_border(black, 2 * scale)
          .with_font("Garamond", pixels(23 * scale)).with_custom_text_color(black)
          .with_alignment(TextAlignment::Center).with_ignore_pointer_events()
          .with_debug_name("fighter_prompt_key_" + std::to_string(id)));
    };
    keycap(310, "", 250, 32);
    div(context, mk(root.ent()), box(scale, 254, 683, 24, 24)
        .with_on_draw_fg([](RectangleType r) {
          const auto p = [=](float x, float y) { return Vector2Type{r.x + r.width * x, r.y + r.height * y}; };
          const afterhours::Color c{15, 15, 15, 255};
          draw_triangle_ccw(p(.5f, 0), p(.25f, .3f), p(.75f, .3f), c);
          draw_triangle_ccw(p(.5f, 1), p(.25f, .7f), p(.75f, .7f), c);
          draw_triangle_ccw(p(0, .5f), p(.3f, .25f), p(.3f, .75f), c);
          draw_triangle_ccw(p(1, .5f), p(.7f, .25f), p(.7f, .75f), c);
        }).with_ignore_pointer_events());
    keycap(312, "Enter", 431, 61);
    keycap(314, "Esc", 637, 45);
    keycap(316, "L", 839, 32);
    keycap(318, "R", 879, 32);
    const std::array<const char *, 4> labels{"Select", "Confirm", "Return", "Change Entry"};
    const std::array<float, 4> positions{292, 502, 692, 921};
    for (size_t i = 0; i < labels.size(); ++i) {
      div(context, mk(root.ent(), 330 + static_cast<int>(i)),
          box(scale, positions[i], 681, i == 3 ? 185 : 129, 31)
              .with_label(labels[i]).with_font("Garamond", pixels(27 * scale))
              .with_custom_text_color(white).with_text_shadow(black, scale, scale)
              .with_debug_name("fighter_prompt_label_" + std::to_string(i)));
    }
  }
};

REGISTER_EXAMPLE_SCREEN(fighter_menu, "Game Mockups",
                        "Anime fighting game menu (Cross Tag style)",
                        FighterMenuScreen)
