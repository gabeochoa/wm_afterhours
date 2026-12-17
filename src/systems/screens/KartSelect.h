#pragma once

#include "../../external.h"
#include "../../input_mapping.h"
#include "../ExampleScreenRegistry.h"
#include <afterhours/ah.h>
#include <afterhours/src/plugins/files.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <string>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// The racing mock's driver select: mocks.html's racingCSS with
// raceHead/driverMarkup/raceFoot, which is where every rectangle below
// comes from. The 583px card column and the 592px preview start at
// x=40 and x=648, and the unselected card grid hasn't moved.
struct KartSelectScreen : ScreenSystem<UIContext<InputAction>> {
  struct Character {
    std::string name;
    float speed;
    float acceleration;
    float handling;
    float weight;
  };

  size_t selected_character = 2;
  size_t selected_kart = 0;
  bool ready = false;
  bool loaded = false;
  std::string status;
  raylib::Texture2D portraits_texture{};
  raylib::Texture2D menu_texture{};
  raylib::Texture2D header_texture{};
  raylib::Texture2D footer_texture{};
  raylib::Texture2D platform_texture{};
  std::array<raylib::Texture2D, 8> kart_textures{};

  const std::array<Character, 8> characters{{
      {"Turbo", .9f, .5f, .4f, .7f},
      {"Blaze", .7f, .8f, .6f, .5f},
      {"Drift", .6f, .6f, .9f, .4f},
      {"Tank", .4f, .3f, .5f, 1.f},
      {"Zippy", .8f, .9f, .7f, .3f},
      {"Rumble", .5f, .4f, .7f, .9f},
      {"Flash", 1.f, .6f, .3f, .6f},
      {"Pebble", .3f, .7f, 1.f, .5f},
  }};
  const std::array<std::string, 4> kart_names{"Standard", "Speedster",
                                               "Off-Road", "Classic"};

  // The mock's own palette, named once. Static so the draw helpers below
  // can reach it without an instance.
  static constexpr afterhours::Color deep_blue{6, 71, 125, 255};
  static constexpr afterhours::Color bright_blue{18, 127, 190, 255};
  static constexpr afterhours::Color navy{22, 71, 117, 255};
  static constexpr afterhours::Color white{255, 255, 255, 255};
  static constexpr afterhours::Color yellow{255, 221, 54, 255};
  static constexpr afterhours::Color active_yellow{255, 213, 42, 255};
  static constexpr afterhours::Color ready_yellow{255, 224, 59, 255};
  static constexpr afterhours::Color card_ink{23, 79, 113, 255};
  static constexpr afterhours::Color vehicle_ink{34, 72, 100, 255};
  static constexpr afterhours::Color chip_ink{38, 60, 85, 255};
  static constexpr afterhours::Color badge_ink{54, 71, 81, 255};
  static constexpr afterhours::Color driver_top{159, 216, 238, 255};
  static constexpr afterhours::Color driver_mid{134, 189, 221, 255};
  static constexpr afterhours::Color driver_bottom{108, 162, 203, 255};
  static constexpr afterhours::Color card_border{218, 246, 255, 255};
  static constexpr afterhours::Color card_shadow{22, 77, 123, 255};
  static constexpr afterhours::Color active_mid{255, 250, 218, 255};
  static constexpr afterhours::Color active_bottom{255, 244, 180, 255};
  static constexpr afterhours::Color active_shadow{189, 139, 19, 255};
  static constexpr afterhours::Color name_strip{217, 242, 250, 238};
  static constexpr afterhours::Color vehicle_fill{228, 244, 250, 255};
  static constexpr afterhours::Color vehicle_active_border{255, 244, 172, 255};
  static constexpr afterhours::Color vehicle_ring{239, 181, 44, 255};
  static constexpr afterhours::Color stats_fill{0, 57, 101, 166};
  static constexpr afterhours::Color stats_border{116, 195, 238, 255};
  static constexpr afterhours::Color bar_empty{0, 44, 75, 255};
  static constexpr afterhours::Color bar_empty_sep{99, 147, 180, 255};
  static constexpr afterhours::Color bar_fill{255, 214, 56, 255};
  static constexpr afterhours::Color bar_fill_sep{255, 237, 143, 255};
  static constexpr afterhours::Color name_shadow{22, 62, 97, 255};
  static constexpr afterhours::Color kart_shadow{18, 67, 96, 85};
  static constexpr afterhours::Color back_blue{19, 104, 157, 255};
  static constexpr afterhours::Color ready_ink{30, 63, 84, 255};
  static constexpr afterhours::Color ready_shadow{205, 158, 9, 255};
  static constexpr afterhours::Color footer_ink{57, 101, 123, 255};
  static constexpr afterhours::Color hover_wash{255, 255, 255, 32};
  static constexpr afterhours::Color portrait_dark{35, 46, 64, 255};
  static constexpr afterhours::Color portrait_freckle{166, 81, 55, 255};

  ComponentConfig box(float scale, float x, float y, float width,
                      float height) const {
    return ComponentConfig{}
        .with_size({pixels(width * scale), pixels(height * scale)})
        .with_absolute_position(pixels(x * scale), pixels(y * scale))
        .with_background(Theme::Usage::None)
        .with_corner_radius(0);
  }

  // raylib's roundness is a fraction of half the short side, so a CSS
  // radius has to go through the rect it's applied to.
  static float roundness(RectangleType r, float radius) {
    return std::clamp(2.f * radius / std::min(r.width, r.height), 0.f, 1.f);
  }

  // There's no skew transform in afterhours, so the footer buttons are
  // parallelograms drawn behind rectangular widgets. Skewing by -8deg
  // shears a 47px button by about 7px top to bottom, which is the
  // offset the callers pass.
  static void draw_skew_plate(RectangleType r, float offset,
                              afterhours::Color color) {
    Vector2Type a{r.x + offset, r.y};
    Vector2Type b{r.x + r.width, r.y};
    Vector2Type c{r.x + r.width - offset, r.y + r.height};
    Vector2Type d{r.x, r.y + r.height};
    afterhours::draw_triangle(a, d, b, color);
    afterhours::draw_triangle(b, d, c, color);
  }

  // The chevrons in "‹ Back" and "READY! ›" aren't in the font atlas.
  static void draw_chevron(RectangleType r, bool points_left,
                           afterhours::Color color) {
    const float tip = points_left ? r.x : r.x + r.width;
    const float arms = points_left ? r.x + r.width : r.x;
    const float cy = r.y + r.height * .5f;
    const float thickness = r.height * .18f;
    afterhours::draw_line_ex({arms, r.y}, {tip, cy}, thickness, color);
    afterhours::draw_line_ex({tip, cy}, {arms, r.y + r.height}, thickness,
                             color);
  }

  // 4px corners, the 135deg gradient inside the border, and the hard
  // offset shadow the cards sat without. The active card's shadows are
  // a 2px white spread over 5px of gold, in that order.
  static void draw_driver_card(RectangleType r, bool selected, float scale) {
    if (selected) {
      afterhours::draw_rectangle_rounded(
          {r.x, r.y + 5.f * scale, r.width, r.height},
          roundness(r, 4.f * scale), 8, active_shadow);
      const RectangleType spread{r.x - 2.f * scale, r.y - 2.f * scale,
                                 r.width + 4.f * scale,
                                 r.height + 4.f * scale};
      afterhours::draw_rectangle_rounded(spread, roundness(spread, 6.f * scale),
                                         8, white);
    } else {
      afterhours::draw_rectangle_rounded(
          {r.x, r.y + 4.f * scale, r.width, r.height},
          roundness(r, 4.f * scale), 8, card_shadow);
    }
    afterhours::draw_rectangle_rounded(r, roundness(r, 4.f * scale), 8,
                                       selected ? active_yellow : card_border);
    const float border = (selected ? 5.f : 3.f) * scale;
    const RectangleType inner{r.x + border, r.y + border,
                              r.width - 2.f * border, r.height - 2.f * border};
    if (selected)
      afterhours::draw_rectangle_gradient_ex(inner, white, active_mid,
                                             active_mid, active_bottom);
    else
      afterhours::draw_rectangle_gradient_ex(inner, driver_top, driver_mid,
                                             driver_mid, driver_bottom);
  }

  // The yellow fill carries the selected vehicle, with the mock's pale
  // border and 2px gold spread around it. Hover arrives as a wash over
  // the top, so it stays yellow under the pointer too.
  static void draw_vehicle_card(RectangleType r, bool selected, float scale) {
    if (selected) {
      const RectangleType spread{r.x - 2.f * scale, r.y - 2.f * scale,
                                 r.width + 4.f * scale,
                                 r.height + 4.f * scale};
      afterhours::draw_rectangle_rounded(spread, roundness(spread, 5.f * scale),
                                         8, vehicle_ring);
    }
    afterhours::draw_rectangle_rounded(
        r, roundness(r, 3.f * scale), 8,
        selected ? vehicle_active_border : white);
    const RectangleType inner{r.x + 2.f * scale, r.y + 2.f * scale,
                              r.width - 4.f * scale, r.height - 4.f * scale};
    afterhours::draw_rectangle_rounded(inner, roundness(inner, scale), 8,
                                       selected ? yellow : vehicle_fill);
  }

  // The mock's repeating gradient: 25px segments on a 28px pitch, with
  // pale separators on the yellow and blue-grey ones on the empty track.
  // Dark ticks cut across both halves was the old reading, and the pitch
  // deliberately doesn't divide the 326px bar into ten.
  static void draw_stat_bar(RectangleType r, float value, float scale) {
    const auto separators = [&](float width, afterhours::Color color) {
      for (float x = 25.f * scale; x < width; x += 28.f * scale)
        afterhours::draw_rectangle(
            {r.x + x, r.y, std::min(3.f * scale, width - x), r.height}, color);
    };
    afterhours::draw_rectangle(r, bar_empty);
    separators(r.width, bar_empty_sep);
    const float filled = r.width * std::clamp(value, 0.f, 1.f);
    afterhours::draw_rectangle({r.x, r.y, filled, r.height}, bar_fill);
    separators(filled, bar_fill_sep);
  }

  static void draw_portrait_detail(RectangleType r, size_t index) {
    const float s = r.width / 230;
    const auto point = [&](float x, float y) { return Vector2Type{r.x + x * s, r.y + y * s}; };
    const auto line = [&](float x1, float y1, float x2, float y2, float width) {
      afterhours::draw_line_ex(point(x1, y1), point(x2, y2), width * s, portrait_dark);
    };
    const auto dot = [&](float x, float y, float radius, afterhours::Color color) {
      const auto p = point(x, y);
      afterhours::draw_circle(static_cast<int>(p.x), static_cast<int>(p.y), radius * s, color);
    };
    if (index == 0 || index == 5) {
      for (float x : {102.f, 114.f, 126.f}) dot(x, 157, index == 0 ? 6.f : 8.f, portrait_dark);
      return;
    }
    if (index == 1 || index == 7) {
      for (float x : {91.f, 136.f}) {
        const auto p = point(x, 120);
        afterhours::draw_circle_lines(static_cast<int>(p.x), static_cast<int>(p.y), 18 * s, portrait_dark);
      }
      line(109, 120, 118, 120, 3);
      if (index == 7) line(67, 101, 156, 101, 5);
      return;
    }
    if (index == 2) {
      for (float x : {77.f, 85.f, 143.f, 151.f}) dot(x, 143, 2.5f, portrait_freckle);
      return;
    }
    if (index == 3) {
      line(76, 99, 105, 104, 5);
      line(124, 104, 153, 99, 5);
      return;
    }
    if (index == 4) {
      line(58, 198, 83, 214, 7);
      line(58, 210, 78, 226, 7);
      return;
    }
    line(153, 39, 142, 58, 5);
    line(142, 58, 157, 55, 5);
    line(157, 55, 144, 77, 5);
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    UIStylingDefaults::get().default_font_name = "ArchivoMockBold";
    UIStylingDefaults::get().set_grid_snapping(false);
    const float scale = std::min(context.screen_width / 1280.f, context.screen_height / 720.f);
    // CSS letter-spacing, given that the renderer already adds a pixel of
    // its own between glyphs. Passing the CSS number straight through
    // tracks every label a pixel per character too wide.
    const auto tracking = [scale](float css_px) {
      return css_px * scale - 1.f;
    };
    // A label's width in design pixels, measured the way the renderer
    // will draw it. The footer prompts sit against their words whatever
    // the faces actually measure.
    const auto measured = [scale](const char *font, const std::string &value,
                                  float size) {
      return measure_text_line(value, font, size * scale, 1.f).x / scale;
    };
    Theme theme;
    theme.font = white;
    theme.darkfont = navy;
    theme.background = deep_blue;
    theme.surface = deep_blue;
    theme.primary = yellow;
    theme.secondary = bright_blue;
    theme.accent = yellow;
    theme.roundness = 0.f;
    theme.corner_radius = 0.f;
    theme.segments = 16;
    context.set_theme(theme);
    context.scaling_mode = ScalingMode::Proportional;

    if (!loaded) {
      loaded = true;
      const auto load = [](const std::string &path) {
        auto texture = afterhours::load_texture(
            afterhours::files::get_resource_path("images", path)
                .string()
                .c_str());
        afterhours::set_texture_filter(texture,
                                       raylib::TEXTURE_FILTER_BILINEAR);
        return texture;
      };
      portraits_texture = load("kart_select/portraits.png");
      // menu/header/footer/platform are the mock's own background,
      // header plate, footer band and platform at 2x, and kart_0..7 is
      // its kart() SVG at 3x in all eight driver colours. Marlo's driver
      // phase already uses them, so this screen doesn't redraw any of it.
      menu_texture = load("marlo_kart/menu.png");
      header_texture = load("marlo_kart/header.png");
      footer_texture = load("marlo_kart/footer.png");
      platform_texture = load("marlo_kart/platform.png");
      for (size_t i = 0; i < kart_textures.size(); ++i)
        kart_textures[i] = load("marlo_kart/kart_" + std::to_string(i) + ".png");
    }

    if (context.pressed(InputAction::WidgetRight)) {
      selected_character = (selected_character + 1) % characters.size();
      ready = false;
      status = "Selected " + characters[selected_character].name;
    }
    if (context.pressed(InputAction::WidgetLeft)) {
      selected_character =
          (selected_character + characters.size() - 1) % characters.size();
      ready = false;
      status = "Selected " + characters[selected_character].name;
    }
    if (context.pressed(InputAction::WidgetDown)) {
      selected_kart = (selected_kart + 1) % kart_names.size();
      ready = false;
      status = "Selected " + kart_names[selected_kart];
    }
    if (context.pressed(InputAction::WidgetUp)) {
      selected_kart =
          (selected_kart + kart_names.size() - 1) % kart_names.size();
      ready = false;
      status = "Selected " + kart_names[selected_kart];
    }

    auto background = div(context, mk(entity), ComponentConfig{}
        .with_size({pixels(context.screen_width), pixels(context.screen_height)})
        .with_custom_background(deep_blue).with_corner_radius(0).with_debug_name("kart_root"));
    auto root =
        div(context, mk(background.ent()),
            box(scale, 0.f, 0.f, 1280.f, 720.f)
                .with_absolute_position((context.screen_width - 1280 * scale) / 2,
                                        (context.screen_height - 720 * scale) / 2)
                .with_debug_name("kart_content"));

    // Font sizes below run about 1.25x the mock's CSS, the multiplier
    // Marlo's label() and the shop screen already use, which is what
    // makes the rendered text the same size rather than the nominal one.
    // Text boxes are the CSS line boxes, since a single line centres in
    // its box.
    auto text = [&](int id, const std::string &label, float x, float y,
                    float width, float height, float size,
                    afterhours::Color color,
                    TextAlignment alignment = TextAlignment::Left,
                    const std::string &font = "ArchivoMockBold",
                    const std::string &debug_name = "",
                    float spacing = 0.f, bool shadow = false) {
      auto config = box(scale, x, y, width, height)
                        .with_label(label)
                        .with_font(font, pixels(size * scale))
                        .with_letter_spacing(spacing)
                        .with_custom_text_color(color)
                        .with_alignment(alignment)
                        .with_text_inset(0.f, 0.f)
                        .with_ignore_pointer_events()
                        .with_debug_name(debug_name);
      if (shadow) config.with_text_shadow(name_shadow, 0.f, 3.f * scale);
      return div(context, mk(root.ent(), id), config);
    };
    const auto picture = [&](int id, raylib::Texture2D texture, float x,
                             float y, float width, float height,
                             const std::string &debug_name = "") {
      return sprite(context, mk(root.ent(), id), texture,
                    box(scale, x, y, width, height)
                        .with_ignore_pointer_events()
                        .with_debug_name(debug_name));
    };

    // The radial blue centred up and to the right, under its 52px
    // checker. The brightest part was at the right edge before.
    picture(10, menu_texture, 0, 0, 1280, 720);
    picture(11, header_texture, 0, 0, 1280, 88);
    picture(12, footer_texture, 0, 654, 1280, 66);

    // One flex row in the mock: the italic title on the white plate, then
    // margin-left:auto pushes the cup line into the blue, and the P1 chip
    // ends at the 42px right padding with 24px between them. Stacking the
    // cup line under the title left most of the blue empty. The chip's
    // yellow is part of header.png, so only its letters draw here.
    text(1, "SELECT YOUR RACER", 42, 17, 600, 50, 46, navy,
         TextAlignment::Left, "ArchivoMockBoldItalic", "kart_title",
         tracking(-1.f));
    text(2, "Grand Prix · Mushroom Cup", 768, 29, 400, 27, 25, white,
         TextAlignment::Right, "ArchivoMock", "kart_subtitle");
    text(3, "P1", 1192, 21, 46, 43, 26, chip_ink, TextAlignment::Center,
         "ArchivoMockBold", "kart_player");

    auto portrait = [&](int id, size_t index, float x, float y) {
      const float source_x = static_cast<float>(index % 4) * 230.f;
      const float source_y = static_cast<float>(index / 4) * 250.f;
      sprite(context, mk(root.ent(), id), portraits_texture,
             {source_x, source_y, 230.f, 250.f},
             box(scale, x, y, 115, 125)
                 .with_ignore_pointer_events()
                 .with_on_draw_fg([index](RectangleType r) {
                   draw_portrait_detail(r, index);
                 }));
    };

    for (size_t i = 0; i < characters.size(); ++i) {
      const float x = 40.f + static_cast<float>(i % 4) * 148.f;
      const float base_y = 117.f + static_cast<float>(i / 4) * 164.f;
      const bool selected = selected_character == i;
      // The lift moves the widget itself rather than just its paint, the
      // way the mock's translateY does. The hit rectangle and the focus
      // ring travel with the visible card, and the rest of the grid stays
      // exactly where it was.
      const float y = base_y - (selected ? 2.f : 0.f);
      auto card =
          button(context, mk(root.ent(), 20 + static_cast<int>(i)),
                 box(scale, x, y, 139.f, 155.f)
                     .with_corner_radius(4.f * scale)
                     .with_custom_hover_bg(hover_wash)
                     .with_click_activation(ClickActivationMode::Release)
                     .with_on_draw_bg([selected, scale](RectangleType r) {
                       draw_driver_card(r, selected, scale);
                     })
                     .with_accessible_name(characters[i].name)
                     .with_accessible_value(selected ? "Selected" : "")
                     .with_debug_name("kart_driver_" + std::to_string(i)));
      // The sheet's 230x250 cell is the mock's 115x125 portrait box at
      // 2x, transparent margins included, so the bust runs edge to edge
      // and the name strip crops it.
      portrait(40 + static_cast<int>(i), i, x + 12, y + 3);
      const float border = selected ? 5.f : 3.f;
      div(context, mk(root.ent(), 60 + static_cast<int>(i)),
          box(scale, x + border, y + 128, 139 - 2 * border, 24)
              .with_custom_background(name_strip)
              .with_ignore_pointer_events());
      text(80 + static_cast<int>(i), characters[i].name, x + border, y + 128,
           139 - 2 * border, 24, 20, card_ink, TextAlignment::Center);
      if (selected)
        div(context, mk(root.ent(), 100 + static_cast<int>(i)),
            box(scale, x - 8, y - 14, 32, 32)
                .with_label("P1")
                .with_font("ArchivoMockBold", pixels(20.f * scale))
                .with_custom_background(active_yellow)
                .with_border(white, 2.f * scale)
                .with_custom_text_color(badge_ink)
                .with_alignment(TextAlignment::Center)
                .with_text_inset(0.f, 0.f)
                .with_ignore_pointer_events()
                .with_debug_name("kart_selected_badge"));
      if (card) {
        selected_character = i;
        ready = false;
        status = selected ? "" : "Selected " + characters[i].name;
      }
    }

    // The mock's margins around the label, 22px above and 10px below its
    // line box, put the 110px vehicle cards at 489 rather than stretching
    // them to fill the column.
    text(120, "CHOOSE YOUR VEHICLE", 40, 457, 400, 22, 20, white,
         TextAlignment::Left, "ArchivoMock", "kart_vehicle_label",
         tracking(2.f));
    for (size_t i = 0; i < kart_names.size(); ++i) {
      const float x = 40.f + static_cast<float>(i) * 148.f;
      const bool selected = selected_kart == i;
      auto card =
          button(context, mk(root.ent(), 130 + static_cast<int>(i)),
                 box(scale, x, 489, 139, 110)
                     .with_corner_radius(3.f * scale)
                     .with_custom_hover_bg(hover_wash)
                     .with_click_activation(ClickActivationMode::Release)
                     .with_on_draw_bg([selected, scale](RectangleType r) {
                       draw_vehicle_card(r, selected, scale);
                     })
                     .with_accessible_name(kart_names[i])
                     .with_accessible_value(selected ? "Selected" : "")
                     .with_debug_name("kart_vehicle_" + std::to_string(i)));
      // The mock's own kart, driver seated in it, in the first four
      // colours. It takes the CSS 120x75 box whole; the sprite fits the
      // height and centres the rest, which is what the browser does with
      // the viewBox. There's no pasted-on portrait and no SELECTED chip,
      // since the fill, the ring and the bold name already say it.
      picture(140 + static_cast<int>(i), kart_textures[i], x + 10, 496, 120, 75,
              "kart_vehicle_art_" + std::to_string(i));
      text(150 + static_cast<int>(i), kart_names[i], x + 3, 571, 133, 20, 19,
           vehicle_ink, TextAlignment::Center,
           selected ? "ArchivoMockBold" : "ArchivoMock");
      if (card) {
        selected_kart = i;
        ready = false;
        status = selected ? "" : "Selected " + kart_names[i];
      }
    }

    // The platform first, at the mock's 552px ellipse plus the shadows
    // that give it thickness, then the kart over it. The kart is the
    // whole 430x300 art in the driver's colour, rotated -4deg in the
    // 291px box the CSS gives it: the driver comes seated in it, so
    // nothing gets pasted on and changing vehicle doesn't recolour it,
    // exactly as driverMarkup behaves. The tinted copy 10px lower is the
    // drop shadow, without the blur.
    picture(170, platform_texture, 648, 366, 592, 112, "kart_platform");
    auto kart_shadow_sprite = sprite(
        context, mk(root.ent(), 173), kart_textures[selected_character],
        box(scale, 648, 126, 592, 291)
            .with_image_tint(kart_shadow)
            .with_ignore_pointer_events());
    kart_shadow_sprite.ent().addComponentIfMissing<HasUIModifiers>().rotation =
        -4.f;
    auto preview = sprite(
        context, mk(root.ent(), 171), kart_textures[selected_character],
        box(scale, 648, 116, 592, 291)
            .with_ignore_pointer_events()
            .with_accessible_name(characters[selected_character].name +
                                  " in a kart")
            .with_debug_name("kart_preview"));
    preview.ent().addComponentIfMissing<HasUIModifiers>().rotation = -4.f;
    // Fredoka has no italic face in resources/fonts/, so the name keeps
    // the mock's size and hard shadow and loses the slant.
    text(172, characters[selected_character].name, 648, 424, 592, 53, 49,
         white, TextAlignment::Center, "FredokaMockBold",
         "kart_preview_identity", 0.f, true);

    // 62px margins inside the preview, 15/24 padding, and a translucent
    // fill between two cyan rules. No header, no "/10" column and no
    // footnote about mass; the values live on the bars themselves, where
    // a screen reader can reach them.
    div(context, mk(root.ent(), 180), box(scale, 710, 489, 468, 147)
        .with_custom_background(stats_fill)
        .with_border_top(stats_border, pixels(2.f * scale))
        .with_border_bottom(stats_border, pixels(2.f * scale))
        .with_ignore_pointer_events()
        .with_debug_name("kart_stats"));
    const auto &racer = characters[selected_character];
    const std::array<std::string, 4> stat_names{"Speed", "Acceleration", "Handling", "Weight"};
    const std::array<float, 4> stat_values{racer.speed, racer.acceleration, racer.handling, racer.weight};
    for (size_t i = 0; i < stat_names.size(); ++i) {
      const float y = 506 + static_cast<float>(i) * 30.6f;
      text(190 + static_cast<int>(i), stat_names[i], 734, y, 94, 22, 20,
           white, TextAlignment::Left, "ArchivoMock");
      div(context, mk(root.ent(), 200 + static_cast<int>(i)),
          box(scale, 828, y + 5, 326, 12)
              .with_on_draw_bg([value = stat_values[i], scale](RectangleType r) {
                draw_stat_bar(r, value, scale);
              })
              .with_ignore_pointer_events()
              .with_accessible(AccessibleRole::ProgressBar, stat_names[i])
              .with_accessible_value(
                  std::to_string(std::lround(stat_values[i] * 10)) + " of 10")
              .with_debug_name("kart_stat_" + std::to_string(i)));
    }

    // One footer line with 26px gaps, not two lines of hints plus a
    // caption for the yellow button. The buttons keep fixed rectangles,
    // sized from the mock's padding around its labels, and their words
    // and chevrons centre inside from a measurement; READY! becoming
    // CONFIRMED just spends some of its own padding, so nothing moves.
    const auto button_label = [&](int text_id, int chevron_id,
                                  const std::string &label, float x, float y,
                                  float width, float height, float size,
                                  afterhours::Color color, const char *font,
                                  bool points_left) {
      const float word = measured(font, label, size);
      const float start = x + (width - word - 18) / 2;
      div(context, mk(root.ent(), chevron_id),
          box(scale, points_left ? start : start + word + 8,
              y + (height - 14) / 2, 10, 14)
              .with_on_draw_fg([points_left, color](RectangleType r) {
                draw_chevron(r, points_left, color);
              })
              .with_ignore_pointer_events());
      text(text_id, label, points_left ? start + 18 : start, y, word + 6,
           height, size, color, TextAlignment::Left, font);
    };

    auto back =
        button(context, mk(root.ent(), 230), box(scale, 40, 666, 96, 47)
                   .with_custom_hover_bg(hover_wash)
                   .with_on_draw_bg([scale](RectangleType r) {
                     draw_skew_plate(r, 7.f * scale, back_blue);
                   })
                   .with_accessible_name("Back")
                   .with_debug_name("kart_back"));
    button_label(231, 238, "Back", 40, 666, 96, 47, 25, white, "ArchivoMock",
                 true);
    if (back || context.pressed(InputAction::MenuBack)) {
      ready = false;
      status = "Back selected";
    }

    // The circled letters aren't in the atlas either, so each prompt is a
    // drawn ring with the letter centred in the same box 12px after the
    // words before it, which is near enough the mock's non-breaking
    // spaces. Arrows, Enter and Esc still do what they did.
    float hint_x = 162;
    const auto hint_text = [&](int id, const char *label,
                               const std::string &debug_name) {
      const float word = measured("ArchivoMock", label, 20);
      text(id, label, hint_x, 678, word + 6, 22, 20, footer_ink,
           TextAlignment::Left, "ArchivoMock", debug_name);
      hint_x += word;
    };
    const auto prompt = [&](int id, const char *letter) {
      hint_x += 12;
      div(context, mk(root.ent(), id),
          box(scale, hint_x, 679, 20, 20)
              .with_label(letter)
              .with_on_draw_bg([](RectangleType r) {
                afterhours::draw_ring(r.x + r.width * .5f, r.y + r.height * .5f,
                                      r.width * .40f, r.width * .48f, 32,
                                      footer_ink);
              })
              .with_font("ArchivoMockBold", pixels(13.f * scale))
              .with_custom_text_color(footer_ink)
              .with_alignment(TextAlignment::Center)
              .with_text_inset(0.f, 0.f)
              .with_ignore_pointer_events());
      hint_x += 26;
    };
    hint_text(232, "Arrows to choose", "kart_hint_arrows");
    prompt(233, "A");
    hint_text(234, "Confirm", "kart_hint_confirm");
    prompt(235, "b");
    hint_text(236, "Back", "kart_hint_back");

    auto ready_button =
        button(context, mk(root.ent(), 240), box(scale, 1082, 663, 158, 53)
                   .with_custom_hover_bg(hover_wash)
                   .with_on_draw_bg([scale](RectangleType r) {
                     draw_skew_plate(
                         {r.x, r.y + 3.f * scale, r.width, r.height},
                         7.f * scale, ready_shadow);
                     draw_skew_plate(r, 7.f * scale, ready_yellow);
                   })
                   .with_accessible_name(ready ? "Confirmed" : "Ready")
                   .with_debug_name("kart_ready"));
    button_label(241, 242, ready ? "CONFIRMED" : "READY!", 1082, 663, 158, 53,
                 29, ready_ink, "ArchivoMockBold", false);
    if (ready_button) {
      ready = true;
      status = "Ready to race: " + characters[selected_character].name +
               " + " + kart_names[selected_kart];
    }

    // Transient feedback under the vehicles, empty until something
    // changes, so the resting screen is the mock's.
    if (!status.empty())
      text(250, status, 40, 612, 583, 28, 20, white, TextAlignment::Left,
           "ArchivoMock", "kart_status");
  }
};

REGISTER_EXAMPLE_SCREEN(kart_select, "Game Mockups",
                        "Racing game character and kart selection",
                        KartSelectScreen)
