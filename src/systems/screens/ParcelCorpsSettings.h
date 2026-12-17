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
#include <vector>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

struct ParcelCorpsSettingsScreen : ScreenSystem<UIContext<InputAction>> {
  int language_idx = 0;
  bool subtitles = true;
  bool fullscreen = true;
  bool motion_blur = true;
  bool vsync = true;
  float audio_volume = 0.85f;
  float music_volume = 0.75f;
  size_t msaa_idx = 1;
  size_t texture_idx = 2;
  bool settings_open = true;
  bool texture_loaded = false;
  raylib::Texture2D town_texture{};

  std::array<std::string, 4> languages = {"King's English", "English US",
                                          "Deutsch", "Francais"};
  std::array<std::string, 4> msaa_options = {"Off", "2x", "4x", "8x"};
  std::array<std::string, 4> texture_options = {"Low", "Medium", "High",
                                                "Ultra"};

  const afterhours::Color phone_black{6, 7, 8, 255};
  const afterhours::Color screen_dark{34, 39, 34, 255};
  const afterhours::Color row_dark{39, 43, 37, 255};
  const afterhours::Color separator{86, 91, 81, 255};
  const afterhours::Color white{250, 252, 248, 255};
  const afterhours::Color muted{176, 182, 166, 255};
  const afterhours::Color green{34, 150, 20, 255};
  const afterhours::Color blue{59, 159, 245, 255};
  const afterhours::Color red{222, 47, 42, 255};
  const afterhours::Color orange{244, 165, 46, 255};
  const afterhours::Color cyan{77, 188, 198, 255};

  std::vector<std::pair<std::string, std::string>> chat_messages = {
      {"reveredsoup", "you did it :)"},
      {"untrackedjackstay", "Cool :)"},
      {"NimbleGrimble", "YES :)"},
      {"untrackedjackstay", "ZZZzzzz"},
      {"sniprit09", "Zzzz"},
  };

  void load_texture_if_needed() {
    if (texture_loaded)
      return;
    texture_loaded = true;
    town_texture =
        afterhours::load_texture(afterhours::files::get_resource_path(
                                "images", "parcel_corps_settings/town.png")
                                .string()
                                .c_str());
  }

  static void paint(raylib::Texture2D texture, RectangleType r) {
    if (texture.id == 0)
      return;
    afterhours::draw_texture_pro(texture,
                           {0, 0, static_cast<float>(texture.width),
                            static_cast<float>(texture.height)},
                           r, {0, 0}, 0, raylib::WHITE);
  }

  ComponentConfig box(float scale, float x, float y, float w, float h) const {
    return ComponentConfig{}
        .with_size({pixels(w * scale), pixels(h * scale)})
        .with_absolute_position(x * scale, y * scale)
        .with_background(Theme::Usage::None).with_corner_radius(0);
  }

  static void draw_scene(RectangleType r) {
    afterhours::draw_rectangle(r, afterhours::Color{153, 218, 221, 255});
    afterhours::draw_rectangle(
        {r.x, r.y + r.height * .20f, r.width, r.height * .80f},
        afterhours::Color{208, 126, 100, 255});
    afterhours::draw_triangle({r.x, r.y + r.height * .21f},
                              {r.x + r.width * .53f, r.y + r.height * .02f},
                              {r.x + r.width * .34f, r.y + r.height * .48f},
                              afterhours::Color{122, 173, 76, 255});
    afterhours::draw_triangle({r.x + r.width * .34f, r.y + r.height * .29f},
                              {r.x + r.width * .62f, r.y + r.height * .08f},
                              {r.x + r.width, r.y + r.height * .42f},
                              afterhours::Color{172, 174, 151, 255});
    afterhours::draw_rectangle(
        {r.x + r.width * .78f, r.y, r.width * .22f, r.height * .33f},
        afterhours::Color{164, 96, 73, 255});
    for (int x = 0; x < 1280; x += 62) {
      const float sx = r.x + static_cast<float>(x) * r.width / 1280.f;
      afterhours::draw_line_ex({sx, r.y + r.height * .2f},
                               {sx + 160.f, r.y + r.height}, 1.f,
                               afterhours::Color{149, 85, 76, 125});
    }
    for (int y = 180; y < 720; y += 36) {
      const float sy = r.y + static_cast<float>(y) * r.height / 720.f;
      afterhours::draw_line_ex({r.x, sy}, {r.x + r.width, sy + 38.f}, 1.5f,
                               afterhours::Color{151, 84, 75, 105});
    }
    afterhours::draw_rectangle(
        {r.x + r.width * .82f, r.y + 6.f, r.width * .14f, r.height * .20f},
        afterhours::Color{47, 73, 75, 230});
    afterhours::draw_rectangle({r.x + r.width * .57f, r.y + r.height * .24f,
                                r.width * .29f, r.height * .15f},
                               afterhours::Color{195, 196, 166, 155});
    for (int i = 0; i < 16; ++i) {
      float x = r.x + r.width * (.58f + i * .018f);
      afterhours::draw_line_ex({x, r.y + r.height * .24f},
                               {x, r.y + r.height * .39f}, 4.f,
                               afterhours::Color{220, 216, 176, 140});
    }
    // Silver crowd barriers for the no-art fallback scene.
    for (int b = 0; b < 3; ++b) {
      const float bx = r.x + r.width * (.62f + static_cast<float>(b) * .13f);
      const float by = r.y + r.height * .30f;
      const float bw = r.width * .115f;
      const float bh = r.height * .13f;
      afterhours::draw_rectangle({bx, by, bw, bh},
                                 afterhours::Color{196, 198, 202, 200});
      for (int v = 0; v < 6; ++v) {
        afterhours::draw_line_ex({bx + v * bw / 5.f, by},
                                 {bx + v * bw / 5.f, by + bh}, 2.f,
                                 afterhours::Color{120, 122, 126, 200});
      }
      afterhours::draw_line_ex({bx, by + bh * .45f}, {bx + bw, by + bh * .45f},
                               2.f, afterhours::Color{120, 122, 126, 200});
    }
    afterhours::draw_rectangle_gradient_v(r, afterhours::Color{0, 0, 0, 0},
                                          afterhours::Color{28, 21, 18, 40});
  }

  // The batched renderer shifts a custom draw's rect to where the rotated
  // phone puts it, but it doesn't turn the drawing itself. Rotating about
  // the rect's own centre completes the same transform, so icons and
  // sliders sit square in their rows.
  template <typename Fn> static void in_phone(RectangleType r, Fn &&fn) {
    afterhours::push_rotation(r.x + r.width / 2, r.y + r.height / 2, -4.f);
    fn();
    afterhours::pop_rotation();
  }

  enum class Icon { Text, Display, Audio };
  static void draw_icon(RectangleType r, Icon icon) {
    in_phone(r, [&] {
      const float s = r.width / 21;
      const afterhours::Color white{255, 255, 255, 255};
      if (icon == Icon::Display) {
        // The rainbow aperture every display row shares in the reference.
        const Vector2Type c{r.x + r.width / 2, r.y + r.height / 2};
        constexpr std::array<std::array<float, 2>, 6> spans{{
            {-90, -40}, {-40, 15}, {15, 68}, {68, 118}, {118, 168}, {168, 223}}};
        const std::array<afterhours::Color, 6> colors{{
            {248, 206, 55, 255}, {124, 179, 76, 255}, {82, 187, 180, 255},
            {79, 110, 187, 255}, {167, 77, 142, 255}, {223, 90, 65, 255}}};
        afterhours::draw_circle(static_cast<int>(c.x), static_cast<int>(c.y),
                                10.5f * s, white);
        for (size_t i = 0; i < spans.size(); ++i)
          afterhours::draw_circle_sector(c, 8.5f * s, spans[i][0], spans[i][1],
                                         10, colors[i]);
        afterhours::draw_circle(static_cast<int>(c.x), static_cast<int>(c.y),
                                4.5f * s, white);
        return;
      }
      if (icon == Icon::Text) {
        // White speech bubble on the green plate the div already painted.
        afterhours::draw_rectangle_rounded(
            {r.x + 3 * s, r.y + 4 * s, 15 * s, 11 * s}, .25f, 8, white,
            RoundedCorners().all_round());
        afterhours::draw_triangle({r.x + 6 * s, r.y + 14 * s},
                                  {r.x + 11 * s, r.y + 14 * s},
                                  {r.x + 6 * s, r.y + 19 * s}, white);
        return;
      }
      // Speaker glyph on the red audio plate.
      afterhours::draw_rectangle({r.x + 3 * s, r.y + 8 * s, 4 * s, 7 * s}, white);
      afterhours::draw_triangle({r.x + 7 * s, r.y + 8 * s},
                                {r.x + 7 * s, r.y + 15 * s},
                                {r.x + 13 * s, r.y + 19 * s}, white);
      afterhours::draw_triangle({r.x + 7 * s, r.y + 8 * s},
                                {r.x + 13 * s, r.y + 4 * s},
                                {r.x + 13 * s, r.y + 19 * s}, white);
      afterhours::draw_line_ex({r.x + 15 * s, r.y + 7 * s},
                               {r.x + 18 * s, r.y + 11.5f * s}, 1.8f * s, white);
      afterhours::draw_line_ex({r.x + 18 * s, r.y + 11.5f * s},
                               {r.x + 15 * s, r.y + 16 * s}, 1.8f * s, white);
    });
  }

  void for_each_with(afterhours::Entity &entity, UIContext<InputAction> &context, float) override {
    const float scale = std::min(context.screen_width / 1280.f, context.screen_height / 720.f);
    Theme theme;
    theme.font = white;
    theme.darkfont = phone_black;
    theme.background = phone_black;
    theme.surface = row_dark;
    theme.primary = green;
    theme.secondary = blue;
    theme.accent = orange;
    theme.corner_radius = 0;
    theme.roundness = 0;
    context.set_theme(theme);
    context.scaling_mode = ScalingMode::Proportional;
    UIStylingDefaults::get().set_grid_snapping(false);
    UIStylingDefaults::get().set_default_font("ArchivoMockBold", pixels(20 * scale));
    load_texture_if_needed();
    if (context.pressed(InputAction::MenuBack)) settings_open = false;
    div(context, mk(entity), ComponentConfig{}
        .with_size({pixels(context.screen_width), pixels(context.screen_height)})
        .with_custom_background({39, 49, 46, 255}).with_corner_radius(0)
        .with_debug_name("parcel_canvas"));
    auto root = div(context, mk(entity), box(scale, 0, 0, 1280, 720)
        .with_absolute_position((context.screen_width - 1280 * scale) / 2,
                                (context.screen_height - 720 * scale) / 2)
        .with_on_draw_bg([texture = town_texture](RectangleType r) {
          // town.png already carries the rider, barriers and building, so
          // it paints alone; the drawn scene is only the no-art fallback.
          if (texture.id != 0) paint(texture, r);
          else draw_scene(r);
        }).with_debug_name("parcel_root"));
    const auto hud_text = [&](int id, const std::string &label, float x, float y,
                              float w, float h, float size, afterhours::Color color,
                              const std::string &font = "ArchivoMockBold",
                              TextAlignment align = TextAlignment::Left,
                              bool wrap = false, bool shadow = false) {
      auto config = box(scale, x, y, w, h).with_label(label)
          .with_font(font, pixels(size * scale)).with_custom_text_color(color)
          .with_letter_spacing(-.4f * scale).with_alignment(align)
          .with_ignore_pointer_events().with_render_layer(1);
      if (wrap) config.with_text_overflow(TextOverflow::Wrap);
      if (shadow) config.with_text_shadow({23, 47, 56, 255}, scale, scale);
      div(context, mk(root.ent(), id), config);
    };
    // Quest card at the mock's size, with the clipboard, its level badge,
    // and the first job checked and struck through.
    div(context, mk(root.ent()), box(scale, 479, 36, 326, 82)
        .with_custom_background(blue).with_corner_radius(17 * scale)
        .with_render_layer(1).with_debug_name("parcel_quest")
        .with_on_draw_fg([scale](RectangleType r) {
          const float s = scale;
          const afterhours::Color pale{214, 240, 250, 255};
          afterhours::draw_rectangle_rounded({r.x + 13 * s, r.y + 9 * s, 34 * s, 62 * s},
                                             .14f, 8, pale, RoundedCorners().all_round());
          afterhours::draw_rectangle_rounded({r.x + 22 * s, r.y + 5 * s, 16 * s, 10 * s},
                                             .4f, 8, {160, 175, 180, 255},
                                             RoundedCorners().all_round());
          for (int i = 0; i < 4; ++i)
            afterhours::draw_rectangle({r.x + 18 * s, r.y + (22 + i * 11) * s,
                                        (i % 2 ? 17 : 24) * s, 3 * s},
                                       {120, 165, 190, 255});
          afterhours::draw_rectangle_rounded({r.x + 32 * s, r.y + 62 * s, 30 * s, 17 * s},
                                             .25f, 8, {10, 12, 12, 255},
                                             RoundedCorners().all_round());
          // Checkboxes beside the two jobs.
          for (float cy : {10.f, 46.f})
            afterhours::draw_rectangle_lines_ex({r.x + 57 * s, r.y + cy * s, 11 * s, 11 * s},
                                                1.6f * s, {240, 255, 255, 255});
          afterhours::draw_line_ex({r.x + 58 * s, r.y + 16 * s},
                                   {r.x + 62 * s, r.y + 20 * s}, 2 * s, {240, 255, 255, 255});
          afterhours::draw_line_ex({r.x + 62 * s, r.y + 20 * s},
                                   {r.x + 69 * s, r.y + 9 * s}, 2 * s, {240, 255, 255, 255});
        }));
    hud_text(1200, "Lv0", 512, 98, 30, 17, 12, {197, 255, 46, 255},
             "ArchivoMockBold", TextAlignment::Center);
    hud_text(1201, "SIGN UP A BUSINESS TO YOUR DELIVERY APP", 552, 43, 244, 32, 14,
             {184, 230, 235, 255}, "ArchivoMockBold", TextAlignment::Left, true);
    hud_text(1202, "SIGN UP 4 BUSINESSES TO YOUR DELIVERY APP", 552, 79, 244, 32, 14,
             {240, 255, 255, 255}, "ArchivoMockBold", TextAlignment::Left, true);
    div(context, mk(root.ent()), box(scale, 479, 36, 326, 82)
        .with_ignore_pointer_events().with_render_layer(1)
        .with_on_draw_fg([scale](RectangleType r) {
          // Strike through the finished job's two wrapped lines, over the text.
          const float s = scale;
          afterhours::draw_line_ex({r.x + 73 * s, r.y + 15 * s},
                                   {r.x + 258 * s, r.y + 15 * s}, 1.6f * s, {184, 230, 235, 255});
          afterhours::draw_line_ex({r.x + 73 * s, r.y + 31 * s},
                                   {r.x + 160 * s, r.y + 31 * s}, 1.6f * s, {184, 230, 235, 255});
        }));
    // The chat is plain HUD text over the street: no panel, a red LIVE pill,
    // and the mock's colored names.
    div(context, mk(root.ent()), box(scale, 1004, 17, 247, 104)
        .with_ignore_pointer_events().with_render_layer(1).with_debug_name("parcel_chat"));
    div(context, mk(root.ent()), box(scale, 1004, 17, 58, 24)
        .with_custom_background({230, 20, 20, 255}).with_corner_radius(8 * scale)
        .with_ignore_pointer_events().with_render_layer(1));
    hud_text(1301, "LIVE", 1004, 17, 58, 24, 16, white, "ArchivoMockBold",
             TextAlignment::Center);
    hud_text(1302, "8", 1072, 20, 24, 18, 12, white, "ArchivoMockBold",
             TextAlignment::Left, false, true);
    hud_text(1303, "10", 1104, 20, 28, 18, 12, white, "ArchivoMockBold",
             TextAlignment::Left, false, true);
    hud_text(1304, "EDDCOATES", 1168, 20, 83, 18, 12, white, "ArchivoMockBold",
             TextAlignment::Right, false, true);
    div(context, mk(root.ent()), box(scale, 1066, 17, 62, 24)
        .with_ignore_pointer_events().with_render_layer(1)
        .with_on_draw_fg([scale](RectangleType r) {
          const float s = scale;
          // Eye beside the viewer count, person beside the message count.
          afterhours::draw_ellipse(static_cast<int>(r.x + 2 * s),
                                   static_cast<int>(r.y + 12 * s), 6 * s, 3.5f * s,
                                   {255, 255, 255, 255});
          afterhours::draw_circle(static_cast<int>(r.x + 2 * s),
                                  static_cast<int>(r.y + 12 * s), 2 * s, {30, 40, 45, 255});
          afterhours::draw_circle(static_cast<int>(r.x + 34 * s),
                                  static_cast<int>(r.y + 8 * s), 3.5f * s, {255, 255, 255, 255});
          afterhours::draw_ellipse(static_cast<int>(r.x + 34 * s),
                                   static_cast<int>(r.y + 17 * s), 5.5f * s, 4 * s,
                                   {255, 255, 255, 255});
        }));
    const std::array<afterhours::Color, 5> name_colors{{
        {92, 207, 255, 255}, {245, 37, 211, 255}, {143, 229, 34, 255},
        {245, 37, 211, 255}, {146, 89, 255, 255}}};
    for (size_t i = 0; i < chat_messages.size(); ++i) {
      const float y = 45 + static_cast<float>(i) * 15;
      hud_text(1310 + static_cast<int>(i) * 2, chat_messages[i].first,
               1068, y, 108, 15, 11, name_colors[i], "ArchivoMockBold",
               TextAlignment::Left, false, true);
      // Messages trail the name; a shared column keeps the longest name clear.
      hud_text(1311 + static_cast<int>(i) * 2, chat_messages[i].second,
               1172, y, 79, 15, 11, white, "ArchivoMockBold",
               TextAlignment::Left, false, true);
    }
    // Speedometer tilted like the mock's, reading 009.
    auto speed = div(context, mk(root.ent(), 1400), box(scale, 1125, 593, 108, 91)
        .with_custom_background({20, 15, 10, 255}).with_corner_radius(20 * scale)
        .with_rotation(3.f).with_render_layer(1).with_debug_name("parcel_speed"));
    const auto speed_text = [&](int id, const std::string &label, float x, float y,
                                float w, float h, float size, afterhours::Color color,
                                const std::string &font = "ArchivoMockBold") {
      div(context, mk(speed.ent(), id), box(scale, x, y, w, h).with_label(label)
          .with_font(font, pixels(size * scale)).with_custom_text_color(color)
          .with_alignment(TextAlignment::Center).with_ignore_pointer_events()
          .with_render_layer(1));
    };
    speed_text(1401, "009", 4, 12, 100, 42, 30, {186, 132, 115, 255}, "DGOneMock");
    speed_text(1402, "M/h", 78, 58, 26, 13, 9, {186, 132, 115, 255});
    speed_text(1403, "G A M O N", 14, 72, 80, 14, 10, {128, 117, 99, 255});
    if (!settings_open) {
      if (button(context, mk(root.ent()), box(scale, 48, 48, 224, 48)
          .with_label("Open settings").with_font("ArchivoMockBold", pixels(23 * scale))
          .with_custom_background(phone_black).with_custom_text_color(white)
          .with_render_layer(10).with_debug_name("parcel_reopen"))) settings_open = true;
      return;
    }
    auto phone_layer = div(context, mk(root.ent()), box(scale, 0, 0, 1280, 720)
        .with_render_layer(10).with_debug_name("parcel_phone_layer"));
    // The mock's compromise: a small rounded rectangle, 349x615 at 61,49,
    // turned -4 degrees with every control inside the same subtree. The
    // bezel and rules are painted as fills rather than borders, because
    // the batched renderer doesn't turn border commands yet.
    auto phone = div(context, mk(phone_layer.ent()), box(scale, 61, 49, 349, 615)
        .with_rotation(-4.f).with_render_layer(10).with_debug_name("parcel_phone"));
    const auto plate = [&](int id, float x, float y, float w, float h,
                           afterhours::Color color, float radius = 0,
                           const std::string &debug = "") {
      return div(context, mk(phone.ent(), id), box(scale, x, y, w, h)
          .with_custom_background(color).with_corner_radius(radius * scale)
          .with_ignore_pointer_events().with_debug_name(debug));
    };
    plate(1, 7, 12, 349, 615, {30, 25, 30, 105}, 49);
    plate(2, 0, 0, 349, 615, {37, 44, 40, 255}, 49);
    plate(3, 7, 7, 335, 601, phone_black, 43);
    const auto text = [&](int id, const std::string &label, float x, float y,
                          float w, float h, float size, afterhours::Color color,
                          const std::string &debug = "", TextAlignment alignment = TextAlignment::Left) {
      return div(context, mk(phone.ent(), id), box(scale, x, y, w, h).with_label(label)
          .with_font("ArchivoMockBold", pixels(size * scale)).with_custom_text_color(color)
          .with_letter_spacing(-.5f * scale).with_ignore_pointer_events().with_alignment(alignment)
          .with_debug_name(debug));
    };
    plate(4, 120, 12, 83, 10, {37, 45, 43, 255}, 5);
    plate(5, 123, 15, 77, 4, {7, 9, 9, 255}, 2);
    plate(6, 215, 10, 14, 14, {48, 51, 41, 255}, 7);
    plate(7, 218, 13, 8, 8, {9, 15, 17, 255}, 4);
    text(11, "23:45", 29, 29, 70, 20, 14, white);
    div(context, mk(phone.ent()), box(scale, 262, 30, 62, 14)
        .with_ignore_pointer_events()
        .with_debug_name("parcel_signal_battery").with_on_draw_fg([scale](RectangleType r) {
          in_phone(r, [&] {
            for (int i = 0; i < 4; ++i) {
              const float h = 4 + static_cast<float>(i) * 3;
              afterhours::draw_rectangle({r.x + static_cast<float>(i) * 5 * scale,
                                          r.y + (13 - h) * scale, 3 * scale, h * scale},
                                         {255, 255, 255, 255});
            }
            afterhours::draw_rectangle({r.x + 28 * scale, r.y + 2 * scale, 26 * scale, 11 * scale},
                                       {255, 255, 255, 255});
            afterhours::draw_rectangle({r.x + 30 * scale, r.y + 4 * scale, 20 * scale, 7 * scale},
                                       {97, 209, 54, 255});
            afterhours::draw_rectangle({r.x + 55 * scale, r.y + 5 * scale, 3 * scale, 5 * scale},
                                       {255, 255, 255, 255});
          });
        }));
    // Plain glyphs, visible without hover so the controls stay discoverable.
    const auto chevron = [&](int id, float x, float y, bool right,
                             const std::string &debug, const std::string &accessible,
                             float w = 26, float h = 32) {
      return button(context, mk(phone.ent(), id), box(scale, x, y, w, h)
          .with_transparent_bg().with_custom_hover_bg({62, 70, 62, 255})
          .with_corner_radius(4 * scale)
          .with_on_draw_fg([scale, right](RectangleType r) {
            in_phone(r, [&] {
              const float cx = r.x + r.width / 2, cy = r.y + r.height / 2;
              const float d = right ? 1.f : -1.f;
              afterhours::draw_line_ex({cx - d * 4 * scale, cy - 8 * scale},
                                       {cx + d * 5 * scale, cy}, 2.4f * scale,
                                       {255, 255, 255, 255});
              afterhours::draw_line_ex({cx + d * 5 * scale, cy},
                                       {cx - d * 4 * scale, cy + 8 * scale}, 2.4f * scale,
                                       {255, 255, 255, 255});
            });
          }).with_accessible_name(accessible).with_debug_name(debug));
    };
    if (chevron(13, 8, 80, false, "parcel_back", "Back", 28, 36)) settings_open = false;
    text(14, "Settings", 38, 79, 280, 42, 34, white, "parcel_title");
    // Three groups of 40px rows with 15px between them, and nothing else:
    // no headings, percentages, or status line.
    int rule_id = 200;
    const auto section = [&](float y, float h) {
      plate(rule_id++, 12, y - 3, 325, 3, {131, 134, 121, 255});
      plate(rule_id++, 12, y + h, 325, 2, {98, 103, 91, 255});
    };
    section(146, 80);
    section(241, 240);
    section(496, 80);
    const auto row = [&](int id, float y, const std::string &label, Icon symbol,
                         const std::string &debug, bool divider = true) {
      div(context, mk(phone.ent(), id), box(scale, 12, y, 325, 40)
          .with_custom_background(row_dark).with_ignore_pointer_events()
          .with_debug_name(debug));
      if (divider) plate(id + 8, 12, y + 38, 325, 2, {86, 91, 81, 255});
      div(context, mk(phone.ent(), id + 1),
          box(scale, 24, y + (symbol == Icon::Display ? 9.5f : 8.5f), 21,
              symbol == Icon::Display ? 21 : 23)
              .with_custom_background(symbol == Icon::Text ? afterhours::Color{89, 198, 76, 255}
                                      : symbol == Icon::Audio ? afterhours::Color{217, 25, 21, 255}
                                                              : afterhours::Color{0, 0, 0, 0})
              .with_corner_radius(5 * scale).with_ignore_pointer_events()
              .with_on_draw_fg([symbol](RectangleType r) { draw_icon(r, symbol); }));
      text(id + 2, label, 51, y + 6, 132, 28, 16, white);
    };
    const auto toggle = [&](int id, float y, bool &value, const std::string &debug,
                            const std::string &label) {
      if (button(context, mk(phone.ent(), id), box(scale, 275, y + 9, 41, 22)
          .with_custom_background(value ? green : afterhours::Color{83, 96, 68, 255})
          .with_custom_hover_bg(value ? afterhours::Color{44, 170, 28, 255}
                                      : afterhours::Color{98, 112, 80, 255})
          .with_corner_radius(11 * scale).with_accessible_name(label)
          .with_accessible_value(value ? "On" : "Off")
          .with_debug_name(debug))) value = !value;
      plate(id + 1, 276 + (value ? 19 : 0), y + 10, 20, 20, white, 10);
    };
    const auto cycle = [&](int id, float y, const std::string &label, size_t &index,
                           const std::array<std::string, 4> &values,
                           const std::string &debug) {
      if (chevron(id + 4, 197, y + 4, false, debug + "_prev", "Previous " + label))
        index = (index + values.size() - 1) % values.size();
      if (chevron(id + 5, 299, y + 4, true, debug + "_next", "Next " + label))
        index = (index + 1) % values.size();
      text(id + 3, values[index], 223, y + 6, 76, 28, 16, white, debug + "_value",
           TextAlignment::Center);
    };
    row(1000, 146, "Text Language", Icon::Text, "parcel_language_row");
    {
      size_t index = static_cast<size_t>(language_idx);
      if (chevron(1004, 153, 150, false, "parcel_language_prev", "Previous Text Language"))
        index = (index + languages.size() - 1) % languages.size();
      if (chevron(1005, 299, 150, true, "parcel_language_next", "Next Text Language"))
        index = (index + 1) % languages.size();
      language_idx = static_cast<int>(index);
    }
    if (language_idx == 0)
      div(context, mk(phone.ent()), box(scale, 184, 159, 20, 14)
          .with_ignore_pointer_events().with_debug_name("parcel_language_flag")
          .with_on_draw_fg([scale](RectangleType r) {
            in_phone(r, [&] {
              const float s = scale;
              afterhours::draw_rectangle(r, {48, 72, 150, 255});
              afterhours::draw_rectangle({r.x + 7.5f * s, r.y, 5 * s, r.height},
                                         {240, 240, 240, 255});
              afterhours::draw_rectangle({r.x, r.y + 4.5f * s, r.width, 5 * s},
                                         {240, 240, 240, 255});
              afterhours::draw_rectangle({r.x + 8.5f * s, r.y, 3 * s, r.height},
                                         {200, 40, 60, 255});
              afterhours::draw_rectangle({r.x, r.y + 5.5f * s, r.width, 3 * s},
                                         {200, 40, 60, 255});
            });
          }));
    // The 163px cycle reserves real room for the value, so nothing clips.
    text(1003, languages[static_cast<size_t>(language_idx)],
         language_idx == 0 ? 208.f : 186.f, 152, 112, 28, 15, white,
         "parcel_language_value",
         language_idx == 0 ? TextAlignment::Left : TextAlignment::Center);
    row(1010, 186, "Subtitles", Icon::Text, "parcel_subtitles_row", false);
    toggle(1014, 186, subtitles, "parcel_subtitles_toggle", "Subtitles");
    row(1020, 241, "Resolution", Icon::Display, "parcel_resolution_row");
    text(1023, "2560 x 1440", 199, 247, 126, 28, 16, white,
         "parcel_resolution_value", TextAlignment::Center);
    row(1030, 281, "Full Screen", Icon::Display, "parcel_fullscreen_row");
    toggle(1034, 281, fullscreen, "parcel_fullscreen_toggle", "Full Screen");
    row(1040, 321, "MSAA", Icon::Display, "parcel_msaa_row");
    cycle(1040, 321, "MSAA", msaa_idx, msaa_options, "parcel_msaa");
    row(1050, 361, "Texture Quality", Icon::Display, "parcel_texture_row");
    cycle(1050, 361, "Texture Quality", texture_idx, texture_options, "parcel_texture");
    row(1060, 401, "Motion Blur", Icon::Display, "parcel_motion_row");
    toggle(1064, 401, motion_blur, "parcel_motion_toggle", "Motion Blur");
    row(1070, 441, "VSync", Icon::Display, "parcel_vsync_row", false);
    toggle(1074, 441, vsync, "parcel_vsync_toggle", "VSync");
    const auto volume = [&](int id, float y, const std::string &label, float &value,
                            const std::string &debug, bool divider) {
      row(id, y, label, Icon::Audio, debug + "_row", divider);
      const float drawn_value = value;
      auto input = slider(context, mk(phone.ent(), id + 4), value,
          box(scale, 199, y + 4, 126, 32).with_custom_background({0, 0, 0, 0})
              .with_accessible_name(label)
              .with_debug_name(debug + "_slider").with_on_draw_fg([drawn_value, scale](RectangleType r) {
                in_phone(r, [&] {
                  // 126px track, 13 tall, white border and bright green fill.
                  const float s = scale, cy = r.y + r.height / 2;
                  const float handle_w = r.width * .25f;
                  const float cx = r.x + handle_w / 2 + (r.width - handle_w) * drawn_value;
                  afterhours::draw_rectangle_rounded({r.x, cy - 6.5f * s, r.width, 13 * s},
                                                     1.f, 16, {255, 255, 255, 255},
                                                     RoundedCorners().all_round());
                  afterhours::draw_rectangle_rounded({r.x + 2 * s, cy - 4.5f * s,
                                                      r.width - 4 * s, 9 * s},
                                                     1.f, 16, {55, 67, 50, 255},
                                                     RoundedCorners().all_round());
                  if (cx > r.x + 3 * s)
                    afterhours::draw_rectangle_rounded({r.x + 2 * s, cy - 4.5f * s,
                                                        cx - r.x - 2 * s, 9 * s},
                                                       1.f, 16, {37, 236, 20, 255},
                                                       RoundedCorners().all_round());
                  afterhours::draw_circle(static_cast<int>(cx), static_cast<int>(cy),
                                          9.5f * s, {255, 255, 255, 255});
                });
              }));
      // The library slider maps raw mouse x against its unrotated rect, so
      // a drag inside the turned phone would land about 15% off. Unturn
      // the pointer about the phone's centre first; keyboard steps keep
      // the existing repeat-aware handler.
      const float pivot_x = (context.screen_width - 1280 * scale) / 2 + 235.5f * scale;
      const float pivot_y = (context.screen_height - 720 * scale) / 2 + 356.5f * scale;
      for (const auto child_id : input.cmp().children) {
        auto &child = UICollectionHolder::getEntityForIDEnforce(child_id);
        if (!child.has<HasSliderState>()) continue;
        if (child.has<HasDragListener>())
          child.get<HasDragListener>().cb = [ctx = &context, pivot_x, pivot_y](afterhours::Entity &target) {
            const RectangleType rect = target.get<UIComponent>().rect();
            const float handle_w = rect.width * .25f;
            const float travel = rect.width - handle_w;
            if (travel <= 0.f) return;
            constexpr float c = 0.99756405f, s = 0.06975647f;  // +4 degrees
            const float dx = ctx->mouse.pos.x - pivot_x;
            const float dy = ctx->mouse.pos.y - pivot_y;
            const float mouse_x = pivot_x + dx * c - dy * s;
            auto &state = target.get<HasSliderState>();
            if (ctx->mouse.just_pressed) {
              const float handle_left = rect.x + state.value * travel;
              const bool on_handle = mouse_x >= handle_left &&
                                     mouse_x <= handle_left + handle_w;
              state.grab_offset = on_handle ? mouse_x - handle_left : handle_w * .5f;
            }
            const float next = std::clamp((mouse_x - rect.x - state.grab_offset) / travel,
                                          0.f, 1.f);
            if (next == state.value) return;
            state.value = next;
            state.changed_since = true;
          };
        if (!child.has<HasLeftRightListener>()) continue;
        child.get<HasLeftRightListener>().cb = [ctx = &context](afterhours::Entity &target, int direction) {
          const auto action = direction < 0 ? InputAction::WidgetLeft : InputAction::WidgetRight;
          if (!ctx->pressed_or_repeat(action)) return;
          auto &state = target.get<HasSliderState>();
          const float next = std::clamp(state.value + (direction < 0 ? -.01f : .01f), 0.f, 1.f);
          if (next == state.value) return;
          state.value = next;
          state.changed_since = true;
        };
      }
      (void)input;
    };
    volume(1080, 496, "Audio Volume", audio_volume, "parcel_audio", true);
    volume(1090, 536, "Music Volume", music_volume, "parcel_music", false);
  }
};

REGISTER_EXAMPLE_SCREEN(parcel_corps_settings, "Game Mockups",
                        "Parcel delivery game phone settings", ParcelCorpsSettingsScreen)
