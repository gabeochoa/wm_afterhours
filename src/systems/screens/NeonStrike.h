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

struct NeonStrikeScreen : ScreenSystem<UIContext<InputAction>> {
  int ammo_clip = 35;
  int ammo_reserve = 210;
  int selected_ability = -1;
  int selected_equipment = 0;
  std::string status;
  bool loaded = false;
  std::array<raylib::Texture2D, 17> textures{};
  const std::array<const char *, 4> abilities{"UAV", "Recon", "Shield",
                                              "Strike"};

  void reload() {
    int rounds = std::min(40 - ammo_clip, ammo_reserve);
    ammo_clip += rounds;
    ammo_reserve -= rounds;
    status = rounds ? "Weapon reloaded" : "Magazine full";
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    // Square stage: the square ref (1024x1024) fits a centered 720x720
    // stage; the dark playfield shows in the side margins on wide windows.
    const float sy = std::min(context.screen_width / 720.f, context.screen_height / 720.f);
    const float sx = sy;
    const float left = (context.screen_width - 720 * sy) / 2;
    const float top = (context.screen_height - 720 * sy) / 2;
    Theme theme;
    theme.font = {183, 185, 170, 255};
    theme.background = {13, 16, 15, 255};
    theme.accent = {194, 155, 77, 255};
    theme.corner_radius = 0;
    context.set_theme(theme);
    UIStylingDefaults::get().set_default_font("ArchivoMock", pixels(18 * sy));
    static constexpr std::array<const char *, 17> names{
        "atmosphere", "compass", "shield", "mic",   "gear0",
        "uav",        "gear1",   "recon",  "gear2", "ability_shield",
        "gear3",      "strike",  "streak", "map",   "skull",
        "grenade",    "knife"};
    if (!loaded) {
      loaded = true;
      // Every icon loads now: the gears, strike, and streak marks were
      // being skipped while the code drew rougher stand-ins for them.
      for (size_t i = 0; i < names.size(); ++i) {
        textures[i] = afterhours::load_texture(
            afterhours::files::get_resource_path(
                "images", std::string("neon_strike/") + names[i] + ".png")
                .string()
                .c_str());
        afterhours::set_texture_filter(textures[i], raylib::TEXTURE_FILTER_BILINEAR);
      }
    }
    if (afterhours::input::is_key_pressed(raylib::KEY_R))
      reload();
    for (int i = 0; i < 4; ++i) {
      if (afterhours::input::is_key_pressed(raylib::KEY_ONE + i)) {
        selected_ability = i;
        status = std::string(abilities[i]) + " selected";
      }
    }
    if (afterhours::input::is_key_pressed(raylib::KEY_G)) {
      selected_equipment = 0;
      status = "Grenade selected";
    }
    if (afterhours::input::is_key_pressed(raylib::KEY_V)) {
      selected_equipment = 1;
      status = "Melee selected";
    }

    auto box = [&](float x, float y, float w, float h) {
      return ComponentConfig{}
          .with_size({pixels(w * sx), pixels(h * sy)})
          .with_absolute_position(left + x * sx, top + y * sy)
          .with_background(Theme::Usage::None)
          .with_corner_radius(0).with_skip_grid_snap(true);
    };
    auto text = [&](int id, std::string value, float x, float y, float w,
                    float h, float size, afterhours::Color color,
                    const char *debug = "", bool bold = true, TextAlignment alignment = TextAlignment::Left) {
      div(context, mk(entity, id),
          box(x, y, w, h)
              .with_label(value)
              .with_font(bold ? "ArchivoMockBold" : "ArchivoMock", pixels(size * sy))
              .with_custom_text_color(color)
              .with_alignment(id == 80 || id == 83 ? TextAlignment::Right : alignment)
              .with_letter_spacing(0)
              .with_ignore_pointer_events().with_debug_name(debug));
    };
    auto panel = [&](int id, float x, float y, float w, float h,
                     afterhours::Color fill, afterhours::Color edge) {
      div(context, mk(entity, id),
          box(x, y, w, h)
              .with_ignore_pointer_events().with_custom_background(fill)
              .with_on_draw_fg([edge, sy](RectangleType r) {
                afterhours::draw_rectangle_lines_ex(r, sy, edge);
              }));
    };
    auto picture = [&](int id, size_t index, float x, float y, float w,
                       float h) {
      auto t = textures[index];
      sprite(context, mk(entity, id), t,
             {0, 0, (float)t.width, (float)t.height},
             box(x, y, w, h).with_ignore_pointer_events());
    };
    const afterhours::Color ink{183, 185, 170, 255};
    const afterhours::Color muted{152, 164, 142, 255};
    const afterhours::Color edge{81, 92, 76, 255};
    const afterhours::Color gold{194, 155, 77, 255};
    const afterhours::Color ember_dim{139, 117, 71, 255};
    const afterhours::Color ember_bright{176, 139, 81, 255};
    const afterhours::Color pip_on{187, 194, 173, 255};
    const afterhours::Color pip_off{49, 56, 44, 255};
    div(context, mk(entity), ComponentConfig{}
        .with_size({pixels(context.screen_width), pixels(context.screen_height)})
        .with_custom_background({13, 16, 15, 255}).with_corner_radius(0));
    div(context, mk(entity), box(0, 0, 720, 720)
        .with_custom_background({13, 16, 15, 255}).with_debug_name("neon_root"));
    picture(1, 0, 0, 0, 720, 720);
    // No dimmer over the atmosphere anymore. The mock's own ember strokes
    // go on top instead, deterministic and faint enough that the HUD's
    // contrast doesn't move.
    div(context, mk(entity, 2), box(0, 0, 720, 720)
        .with_ignore_pointer_events()
        .with_on_draw_fg([sy, ember_dim, ember_bright](RectangleType r) {
          for (int i = 0; i < 650; ++i) {
            const unsigned h = static_cast<unsigned>(i) * 2654435761u;
            const float x = r.x + static_cast<float>(h % 720) * sy;
            const float y = r.y + static_cast<float>((h >> 10) % 720) * sy;
            afterhours::Color ember = i % 3 ? ember_dim : ember_bright;
            ember.a = static_cast<unsigned char>(60 + (i % 6) * 28);
            afterhours::draw_line_ex(
                {x, y},
                {x + (i % 2 ? -2.f : 3.f) * sy,
                 y - static_cast<float>(2 + i % 6) * sy},
                (i % 3 ? .7f : 1.1f) * sy, ember);
          }
        }));
    // A 320px bearing scale keeps the compass centred and leaves the score
    // its own corner, which the old 440px scale didn't.
    panel(3, 200, 34, 320, 1, {73, 76, 60, 110}, {73, 76, 60, 110});
    for (int i = 0; i <= 32; ++i)
      panel(10 + i, 200.f + 10.f * i, i % 8 == 0 ? 27 : 30, 1,
            i % 8 == 0 ? 7 : 4, {92, 100, 86, 150}, {92, 100, 86, 150});
    const std::array<const char *, 5> bearings{"300", "330", "N", "030", "060"};
    for (int i = 0; i < 5; ++i)
      text(60 + i, bearings[i], 178.f + i * 80.f, 10, 44, 16,
           i == 2 ? 14 : 11, i == 2 ? ink : muted, "", true,
           TextAlignment::Center);
    picture(70, 1, 314, 38, 92, 92);
    text(71, "N", 349, 38, 22, 18, 14, ink, "", true, TextAlignment::Center);
    text(72, "S", 349, 114, 22, 16, 12, muted, "", true, TextAlignment::Center);
    text(73, "W", 312, 76, 20, 16, 12, muted, "", true, TextAlignment::Center);
    text(74, "E", 388, 76, 20, 16, 12, muted, "", true, TextAlignment::Center);
    text(80, "SCORE 15,000", 500, 20, 176, 26, 19, ink, "neon_score");
    picture(81, 2, 682, 20, 26, 26);
    // Hairlines and chevrons, not a filled objective box.
    panel(82, 512, 56, 196, 1, {133, 115, 75, 110}, {133, 115, 75, 110});
    panel(84, 512, 84, 196, 1, {133, 115, 75, 110}, {133, 115, 75, 110});
    div(context, mk(entity, 85), box(512, 60, 20, 20)
        .with_ignore_pointer_events()
        .with_on_draw_fg([gold, sy](RectangleType r) {
          for (const float dx : {0.f, 8.f}) {
            afterhours::draw_line_ex({r.x + dx * sy, r.y + 3 * sy},
                                     {r.x + (dx + 7) * sy, r.y + 10 * sy},
                                     2.5f * sy, gold);
            afterhours::draw_line_ex({r.x + (dx + 7) * sy, r.y + 10 * sy},
                                     {r.x + dx * sy, r.y + 17 * sy},
                                     2.5f * sy, gold);
          }
        }));
    text(83, "SECURE OBJECTIVE B", 536, 59, 172, 24, 17, gold, "neon_objective");
    // Single neutral lines under the compass, as the mock writes them.
    const std::array<const char *, 3> feed{
        "Alpha_Six eliminated [Emepine] with M4",
        "[Tsha_Rio] eliminated [Emepine] with SCAR",
        "Alpha_Six - Under fire!"};
    for (int i = 0; i < 3; ++i) {
      panel(300 + i * 2, 210, 147.f + i * 20, 8, 8, {40, 46, 40, 255}, muted);
      text(301 + i * 2, feed[i], 226, 142.f + i * 20, 292, 18, 14, ink, "", false);
    }
    picture(351, 3, 510, 214, 20, 20);
    text(352, "Alpha_Six: Under fire!", 538, 212, 170, 22, 16, ink);
    // The label lives inside its button now. It used to sit below it, where
    // the next opaque button painted over all but a sliver.
    panel(105, 120, 168, 1, 268, {66, 75, 59, 160}, {66, 75, 59, 160});
    for (int i = 0; i < 4; ++i) {
      const float y = 168.f + i * 70.f;
      const bool selected = selected_ability == i;
      picture(120 + i, 4 + i * 2, 10, y + 20, 18, 18);
      if (button(context, mk(entity, 110 + i), box(36, y, 56, 58)
          .with_custom_background({19, 26, 21, 150}).with_debug_name("neon_ability_" + std::to_string(i))
          .with_on_draw_fg([selected, edge, gold, sy](RectangleType r) {
            afterhours::draw_rectangle_lines_ex(r, sy, selected ? gold : edge);
            if (selected) afterhours::draw_rectangle({r.x, r.y + r.height - 3 * sy, r.width, 3 * sy}, gold);
          }))) {
        selected_ability = i;
        status = std::string(abilities[i]) + " selected";
      }
      picture(130 + i, 5 + i * 2, 47.5f, y + 5, 33, 33);
      std::string name = abilities[i];
      std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) { return std::toupper(c); });
      text(140 + i, name, 36, y + 40, 56, 16, 12, selected ? gold : ink, "", true, TextAlignment::Center);
      text(410 + i, std::to_string(i + 1), 100, y + 21, 16, 16, 12, muted);
    }
    panel(160, 344, 359, 8, 1, {177, 192, 171, 118}, {177, 192, 171, 118});
    panel(161, 368, 359, 8, 1, {177, 192, 171, 118}, {177, 192, 171, 118});
    panel(162, 359, 344, 1, 8, {177, 192, 171, 118}, {177, 192, 171, 118});
    panel(163, 359, 368, 1, 8, {177, 192, 171, 118}, {177, 192, 171, 118});
    panel(164, 359, 359, 2, 2, {213, 217, 198, 118}, {213, 217, 198, 118});
    // The mock's map cluster proportions, and its exact miniMap data in
    // 210x180 coordinates below.
    panel(170, 16, 482, 212, 25, {20, 24, 19, 180}, edge);
    picture(171, 12, 22, 486, 17, 17);
    text(172, "KILLSTREAK", 44, 486, 110, 18, 13, ink);
    for (int i = 0; i < 3; ++i)
      panel(173 + i, 188.f + i * 13.f, 490, 10, 9,
            i == 0 ? pip_on : pip_off,
            muted);
    div(context, mk(entity), box(16, 513, 212, 177).with_ignore_pointer_events()
        .with_on_draw_fg([sy](RectangleType outer) {
          afterhours::draw_rectangle(outer, {14, 23, 21, 255});
          const RectangleType r{outer.x + 5 * sy, outer.y + 5 * sy,
                                outer.width - 10 * sy, outer.height - 10 * sy};
          const float x = r.width / 210.f, y = r.height / 180.f;
          const auto p = [&](float px, float py) {
            return Vector2Type{r.x + px * x, r.y + py * y};
          };
          const auto rect = [&](float px, float py, float w, float h, afterhours::Color color) {
            afterhours::draw_rectangle({r.x + px * x, r.y + py * y, w * x, h * y}, color);
          };
          const auto polygon = [&](std::initializer_list<Vector2Type> points,
                                   afterhours::Color color) {
            const std::vector<Vector2Type> q(points);
            for (size_t i = 1; i + 1 < q.size(); ++i) {
              Vector2Type a = q[0], b = q[i], c = q[i + 1];
              if ((b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x) > 0)
                std::swap(b, c);
              afterhours::draw_triangle(a, b, c, color);
            }
          };
          const afterhours::Color road{116, 130, 124, 255};
          const afterhours::Color block{70, 81, 75, 255};
          rect(0, 0, 210, 180, {37, 53, 49, 255});
          // The SVG road paths, decomposed into their rectangles.
          rect(82, 0, 24, 103, road);
          rect(0, 60, 113, 19, road);
          rect(0, 79, 21, 101, road);
          rect(113, 79, 22, 101, road);
          rect(106, 103, 104, 22, road);
          rect(141, 0, 18, 81, road);
          rect(141, 61, 69, 20, road);
          rect(30, 12, 39, 35, block);
          rect(29, 92, 64, 30, block);
          rect(34, 138, 56, 35, block);
          rect(113, 7, 15, 83, block);
          rect(163, 139, 42, 31, block);
          polygon({p(110, 0), p(210, 0), p(210, 64), p(152, 68), p(114, 32)},
                  {148, 100, 76, 189});
          const std::array<Vector2Type, 5> route{
              p(160, 0), p(160, 27), p(130, 27), p(130, 44), p(205, 44)};
          for (size_t i = 0; i + 1 < route.size(); ++i)
            afterhours::draw_line_ex(route[i], route[i + 1], 2 * sy,
                                     {194, 146, 93, 255});
          for (int i = 0; i <= 210; i += 20)
            afterhours::draw_line_ex(p(static_cast<float>(i), 0),
                                     p(static_cast<float>(i), 180), sy,
                                     {132, 148, 145, 51});
          for (int i = 0; i <= 180; i += 20)
            afterhours::draw_line_ex(p(0, static_cast<float>(i)),
                                     p(210, static_cast<float>(i)), sy,
                                     {132, 148, 145, 51});
          for (const auto &c : std::array<Vector2Type, 4>{
                   p(50, 51), p(83, 152), p(173, 70), p(184, 53)}) {
            afterhours::draw_circle_v(c, 5 * x, {40, 61, 57, 255});
            afterhours::draw_ring(c.x, c.y, 3.4f * x, 5.4f * x, 24,
                                  {107, 192, 193, 255});
          }
          afterhours::draw_circle_v(p(159, 29), 7 * x, {186, 140, 87, 255});
          polygon({p(104, 127), p(104, 96), p(121, 69), p(126, 93)},
                  {222, 180, 119, 102});
          polygon({p(108, 108), p(102, 123), p(114, 123)},
                  {228, 231, 215, 255});
          afterhours::draw_rectangle_lines_ex(outer, sy, {101, 112, 93, 255});
        }).with_debug_name("neon_map"));
    // B sits on the 7px marker at SVG (159,29); sector text stays inside
    // the map, where the SVG puts it.
    text(182, "B", 166, 537, 16, 16, 11, {37, 47, 41, 255}, "", true,
         TextAlignment::Center);
    text(183, "SECTOR 7B / GRID 042", 27, 672, 130, 14, 10,
         {165, 177, 167, 255}, "", false);
    // One vitals group: the ammo is the reload button, and the bars sit
    // beside the skull they belong to.
    if (button(context, mk(entity), box(240, 592, 118, 42)
        .with_custom_background({15, 23, 19, 70})
        .with_on_draw_fg([edge, sy](RectangleType r) {
          afterhours::draw_line_ex({r.x, r.y + r.height},
                                   {r.x + r.width, r.y + r.height}, sy, edge);
        })
        .with_debug_name("neon_reload"))) reload();
    text(191, std::to_string(ammo_clip) + "/" + std::to_string(ammo_reserve),
         244, 596, 110, 36, 30, ink, "neon_ammo");
    panel(430, 366, 603, 20, 20, {20, 26, 21, 200}, edge);
    text(431, "R", 366, 604, 20, 18, 13, ink, "", true, TextAlignment::Center);
    text(196, "Reload", 392, 605, 52, 18, 13, muted);
    panel(200, 240, 640, 46, 50, {20, 26, 19, 220}, edge);
    picture(201, 14, 245.5f, 647.5f, 35, 35);
    text(202, "80 HEALTH", 296, 640, 120, 17, 12, {120, 157, 160, 255});
    panel(203, 296, 660, 176, 9, {29, 38, 34, 255}, edge);
    panel(204, 297, 661, 139, 7, {115, 179, 183, 255}, {115, 179, 183, 255});
    panel(205, 296, 673, 148, 7, {29, 38, 34, 255}, edge);
    panel(206, 297, 674, 66, 5, {121, 167, 167, 255}, {121, 167, 167, 255});
    text(207, "45% ARMOR", 296, 683, 100, 14, 10, {103, 127, 116, 255});
    // The mock's 78x80 tiles. The grenade count sits outside to its left,
    // and nothing shares the tile's bottom edge with the icon.
    for (int i = 0; i < 2; ++i) {
      const float x = 534.f + i * 92.f;
      const bool selected = selected_equipment == i;
      if (button(context, mk(entity, 210 + i), box(x, 607, 78, 80)
          .with_custom_background({20, 25, 20, 170}).with_debug_name(i == 0 ? "neon_grenade" : "neon_melee")
          .with_on_draw_fg([selected, edge, gold, sy](RectangleType r) {
            afterhours::draw_rectangle_lines_ex(r, sy, selected ? gold : edge);
            if (selected)
              afterhours::draw_rectangle_lines_ex(
                  {r.x + 3 * sy, r.y + 3 * sy, r.width - 6 * sy,
                   r.height - 6 * sy},
                  sy, {123, 95, 45, 90});
          }))) {
        selected_equipment = i;
        status = i == 0 ? "Grenade selected" : "Melee selected";
      }
      div(context, mk(entity, 220 + i), box(x + 10.5f, 618, 57, 57).with_ignore_pointer_events()
          .with_on_draw_fg([i, ink](RectangleType r) {
            const float s = r.width / 40.f;
            const auto p = [&](float px, float py) {
              return Vector2Type{r.x + px * s, r.y + py * s};
            };
            const auto line = [&](float x1, float y1, float x2, float y2, float width = 2.f) {
              afterhours::draw_line_ex(p(x1, y1), p(x2, y2), width * s, ink);
            };
            if (i == 1) {
              const std::array<Vector2Type, 4> blade{p(13, 29), p(32, 5),
                                                     p(32, 18), p(21, 33)};
              for (size_t k = 1; k + 1 < blade.size(); ++k) {
                Vector2Type a = blade[0], b = blade[k], c = blade[k + 1];
                if ((b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x) > 0)
                  std::swap(b, c);
                afterhours::draw_triangle(a, b, c, {34, 42, 38, 255});
              }
              line(13, 29, 32, 5); line(32, 5, 32, 18); line(32, 18, 21, 33);
              line(21, 33, 13, 29); line(13, 29, 5, 39, 5); line(9, 25, 25, 37, 3);
              return;
            }
            afterhours::draw_ellipse(
                static_cast<int>(r.x + 20 * s), static_cast<int>(r.y + 23 * s),
                11 * s, 15 * s, {34, 42, 38, 255});
            for (int segment = 0; segment < 32; ++segment) {
              const float a = segment * 6.2831853f / 32.f, b = (segment + 1) * 6.2831853f / 32.f;
              line(20 + 11 * std::cos(a), 23 + 15 * std::sin(a), 20 + 11 * std::cos(b), 23 + 15 * std::sin(b));
            }
            line(14, 11, 14, 35); line(25, 11, 25, 35);
            line(10, 18, 30, 18); line(9, 27, 31, 27);
            line(13, 4, 26, 4); line(12, 8, 27, 8); line(26, 4, 33, 11);
          }));
      text(440 + i, i == 0 ? "G" : "V", x + 62, 611, 14, 14, 11, muted);
    }
    text(230, "x2", 496, 656, 34, 26, 21, ink, "neon_grenade_count");
    text(231, "x1", 672, 656, 30, 26, 21, ink, "neon_melee_count");
    if (!status.empty()) text(250, status, 240, 552, 280, 22, 16, gold, "neon_status");
  }
};
REGISTER_EXAMPLE_SCREEN(neon_strike, "Game Mockups",
                        "Tactical shooter HUD overlay", NeonStrikeScreen)
