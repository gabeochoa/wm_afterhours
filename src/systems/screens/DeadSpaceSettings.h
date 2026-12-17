#pragma once

#include "../../external.h"
#include "../../input_mapping.h"
#include "../ExampleScreenRegistry.h"
#include <afterhours/ah.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

struct DeadSpaceSettingsScreen : ScreenSystem<UIContext<InputAction>> {
  size_t selected_initial = 7;
  size_t active_tab = 1;
  bool detail_open = false;
  bool settings_open = true;
  std::array<std::array<size_t, 4>, 8> selected_values{};

  const afterhours::Color black{0, 0, 0, 255};
  const afterhours::Color panel{22, 38, 45, 224};
  const afterhours::Color panel_dark{13, 28, 34, 236};
  const afterhours::Color panel_line{105, 163, 177, 155};
  const afterhours::Color glow{110, 225, 235, 165};
  const afterhours::Color text{217, 245, 246, 255};
  const afterhours::Color muted{135, 183, 188, 255};
  const afterhours::Color active_bg{92, 143, 151, 245};

  std::array<std::string, 8> initial_settings = {"Continue",
                                                 "Menu Narration",
                                                 "Voice Language",
                                                 "Subtitles",
                                                 "Select Difficulty",
                                                 "Inverted Camera (Y-Axis)",
                                                 "Show Content Warning",
                                                 "More Settings"};

  std::array<std::string, 8> categories = {"Controls",
                                           "Gameplay",
                                           "Display and Graphics",
                                           "Audio",
                                           "Language and Subtitles",
                                           "Accessibility",
                                           "Policies and Licenses",
                                           "Credits"};

  struct DetailRow {
    const char *label;
    std::vector<const char *> values;
  };

  std::vector<std::vector<DetailRow>> detail_rows = {
      {{"Aim sensitivity", {"4", "5", "6", "7"}},
       {"Aim assist", {"On", "Off"}},
       {"Vibration", {"On", "Off"}},
       {"Hold to sprint", {"Off", "On"}}},
      {{"Difficulty", {"Hard", "Medium", "Easy", "Impossible"}},
       {"Auto save", {"Every 5 min", "Off", "Manual"}},
       {"Objective marker", {"On", "Off"}},
       {"Hints", {"Contextual", "Off"}}},
      {{"Brightness", {"62", "70", "80"}},
       {"Field of view", {"85", "90", "100"}},
       {"Motion blur", {"Off", "On"}},
       {"Film grain", {"Low", "Off", "High"}}},
      {{"Master volume", {"80", "90", "100"}},
       {"Effects", {"75", "85", "100"}},
       {"Music", {"40", "50", "60"}},
       {"Dynamic range", {"Night", "Full"}}},
      {{"Voice language", {"English", "French", "German"}},
       {"Text language", {"English", "Spanish", "French"}},
       {"Subtitles", {"On", "Off"}},
       {"Subtitle size", {"Large", "Medium", "Small"}}},
      {{"High contrast", {"Off", "On"}},
       {"Colourblind mode", {"Off", "Deuteranopia", "Protanopia"}},
       {"Screen shake", {"Reduced", "Full", "Off"}},
       {"Text to speech", {"Off", "On"}}},
      {{"Privacy policy", {"View"}},
       {"Terms of service", {"View"}},
       {"Open source notices", {"View"}},
       {"Data collection", {"Minimal", "Off"}}},
      {{"Studio", {"Harbour"}},
       {"Engine", {"afterhours"}},
       {"Build", {"2.4.1"}},
       {"Special thanks", {"View"}}},
  };

  ComponentConfig box(float scale, float x, float y, float w, float h) const {
    return ComponentConfig{}
        .with_size({pixels(w * scale), pixels(h * scale)})
        .with_absolute_position(x * scale, y * scale)
        .with_background(Theme::Usage::None)
        .with_corner_radius(0);
  }

  static afterhours::Color fade(afterhours::Color color, float alpha) {
    color.a = static_cast<unsigned char>(static_cast<float>(color.a) * alpha);
    return color;
  }

  // Chamfered hologram plates. The batched renderer doesn't rotate custom
  // draw callbacks, only the rect they're given, so the plate rotates its
  // own vertices by the layer lean and shears them slightly: that's the
  // honest stand-in for the mock's rotateY, and the hit target stays the
  // button rect the library hit-tests. Gradients are bands clipped to the
  // chamfer shape.
  static void draw_holo_plate(RectangleType r, int shape,
                              afterhours::Color fill_a,
                              afterhours::Color fill_b, afterhours::Color line,
                              bool bright, float lean_deg, bool gradient_down,
                              float scale) {
    static const float option[][2] = {{.02f, 0}, {.98f, 0}, {1, .20f}, {1, 1},
                                       {.98f, .84f}, {.02f, .88f}, {0, 1}, {0, .18f}};
    static const float header[][2] = {{.03f, 0}, {.97f, 0}, {1, .20f}, {1, 1},
                                       {.76f, .90f}, {0, 1}, {0, .19f}};
    static const float footer[][2] = {{0, .10f}, {.98f, 0}, {1, .20f},
                                       {1, .82f}, {.03f, 1}, {0, .81f}};
    static const float back_row[][2] = {{.02f, 0}, {1, 0}, {1, .90f},
                                         {.03f, .89f}, {0, 1}, {0, .25f}};
    const float (*points)[2] = shape == 1 ? header : shape == 2 ? footer
                               : shape == 3 ? back_row : option;
    const size_t count = shape == 1 ? 7 : shape == 0 ? 8 : 6;
    const float cx = r.x + r.width / 2;
    const float cy = r.y + r.height / 2;
    const float rad = lean_deg * 3.14159265f / 180.f;
    const float cosine = std::cos(rad), sine = std::sin(rad);
    const auto place = [&](Vector2Type p) {
      // Perspective fake: the far edge of the plate loses a little height.
      const float across = r.width > 0 ? (p.x - r.x) / r.width : 0;
      p.y = cy + (p.y - cy) * (1.f + .05f * (.5f - across));
      const float dx = p.x - cx, dy = p.y - cy;
      return Vector2Type{cx + dx * cosine - dy * sine,
                         cy + dx * sine + dy * cosine};
    };
    std::vector<Vector2Type> polygon;
    for (size_t i = 0; i < count; ++i)
      polygon.push_back({r.x + points[i][0] * r.width,
                         r.y + points[i][1] * r.height});
    const auto clip = [](std::vector<Vector2Type> poly, bool vertical,
                         float bound, bool keep_below) {
      std::vector<Vector2Type> out;
      if (poly.empty()) return out;
      const auto value = [&](Vector2Type p) { return vertical ? p.y : p.x; };
      const auto inside = [&](Vector2Type p) {
        return keep_below ? value(p) <= bound : value(p) >= bound;
      };
      for (size_t i = 0; i < poly.size(); ++i) {
        const Vector2Type current = poly[i];
        const Vector2Type previous = poly[(i + poly.size() - 1) % poly.size()];
        if (inside(current) != inside(previous)) {
          const float t = (bound - value(previous)) /
                          (value(current) - value(previous));
          out.push_back({previous.x + (current.x - previous.x) * t,
                         previous.y + (current.y - previous.y) * t});
        }
        if (inside(current)) out.push_back(current);
      }
      return out;
    };
    const auto paint = [&](const std::vector<Vector2Type> &poly,
                           afterhours::Color color) {
      if (poly.size() < 3) return;
      for (size_t i = 1; i + 1 < poly.size(); ++i)
        afterhours::draw_triangle(place(poly[0]), place(poly[i]),
                                  place(poly[i + 1]), color);
    };
    if (bright)
      for (size_t i = 0; i < polygon.size(); ++i)
        afterhours::draw_line_ex(place(polygon[i]),
                                 place(polygon[(i + 1) % polygon.size()]),
                                 6.f * scale, fade(line, .22f));
    constexpr int bands = 16;
    const float start = gradient_down ? r.y : r.x;
    const float length = gradient_down ? r.height : r.width;
    for (int i = 0; i < bands; ++i) {
      auto band = clip(polygon, gradient_down,
                       start + length * static_cast<float>(i) / bands, false);
      band = clip(band, gradient_down,
                  start + length * static_cast<float>(i + 1) / bands, true);
      const float t = (static_cast<float>(i) + .5f) / bands;
      const auto mix = [t](unsigned char a, unsigned char b) {
        return static_cast<unsigned char>(static_cast<float>(a) +
                                          (static_cast<float>(b) - a) * t);
      };
      paint(band, afterhours::Color{mix(fill_a.r, fill_b.r), mix(fill_a.g, fill_b.g),
                                    mix(fill_a.b, fill_b.b), mix(fill_a.a, fill_b.a)});
    }
    for (size_t i = 0; i < polygon.size(); ++i)
      afterhours::draw_line_ex(place(polygon[i]),
                               place(polygon[(i + 1) % polygon.size()]),
                               std::max(1.f, (bright ? 1.5f : 1.f) * scale), line);
  }

  // The mock's dark scanlines over a whole layer, rotated with it by hand
  // for the same reason the plates rotate their own vertices.
  static void draw_scanlines(RectangleType r, float lean_deg, float scale,
                             float alpha) {
    const float cx = r.x + r.width / 2;
    const float cy = r.y + r.height / 2;
    const float rad = lean_deg * 3.14159265f / 180.f;
    const float cosine = std::cos(rad), sine = std::sin(rad);
    const auto place = [&](float x, float y) {
      const float dx = x - cx, dy = y - cy;
      return Vector2Type{cx + dx * cosine - dy * sine,
                         cy + dx * sine + dy * cosine};
    };
    const auto color = fade(afterhours::Color{7, 19, 21, 68}, alpha);
    for (float y = 2 * scale; y < r.height; y += 3 * scale)
      afterhours::draw_line_ex(place(r.x, r.y + y),
                               place(r.x + r.width, r.y + y),
                               std::max(1.f, scale), color);
  }

  static void draw_signal_field(RectangleType r, float scale) {
    // Vertical stripes at alpha 22 inside the mock's radial mask at
    // 270,151 (720x440), in design pixels on the letterboxed content.
    for (float x = 277; x < 990; x += 13) {
      for (float y = 151; y < 591; y += 14) {
        const float dx = (x - 630.f) / 360.f;
        const float dy = (y + 7 - 371.f) / 220.f;
        const float distance = std::sqrt(dx * dx + dy * dy);
        const float fade_amount = std::clamp(1.f - distance / .95f, 0.f, 1.f);
        const auto alpha = static_cast<unsigned char>(22.f * fade_amount);
        if (alpha == 0) continue;
        afterhours::draw_line_ex(
            {r.x + x * scale, r.y + y * scale},
            {r.x + x * scale, r.y + (y + 14) * scale}, 1.f,
            afterhours::Color{91, 149, 162, alpha});
      }
    }
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    const float screen_w =
        context.screen_width > 0.f
            ? context.screen_width
            : static_cast<float>(Settings::get().get_screen_width());
    const float screen_h =
        context.screen_height > 0.f
            ? context.screen_height
            : static_cast<float>(Settings::get().get_screen_height());
    const float scale = std::min(screen_w / 1280.f, screen_h / 720.f);

    const bool detail_was_open = detail_open;
    auto &selection = settings_open ? active_tab : selected_initial;
    if (context.pressed(InputAction::WidgetDown))
      selection = (selection + 1) % categories.size();
    if (context.pressed(InputAction::WidgetUp))
      selection = (selection + categories.size() - 1) % categories.size();
    if (context.pressed(InputAction::WidgetPress)) {
      if (settings_open) detail_open = true;
      else if (selected_initial == 7) settings_open = true;
    }
    if (context.pressed(InputAction::MenuBack)) {
      if (detail_open) detail_open = false;
      else settings_open = false;
    }

    Theme theme;
    theme.font = text;
    theme.darkfont = black;
    theme.font_muted = muted;
    theme.background = black;
    theme.surface = panel_dark;
    theme.primary = active_bg;
    theme.secondary = panel_line;
    theme.accent = glow;
    theme.roundness = 0.f;
    theme.segments = 4;
    context.set_theme(theme);
    context.scaling_mode = ScalingMode::Proportional;

    auto root =
        div(context, mk(entity),
            ComponentConfig{}.with_size({pixels(screen_w), pixels(screen_h)}).with_corner_radius(0)
                .with_custom_background(black)
                .with_debug_name("ds_root"));
    auto content = div(context, mk(root.ent()), ComponentConfig{}
        .with_size({pixels(1280 * scale), pixels(720 * scale)})
        .with_absolute_position((screen_w - 1280 * scale) / 2, (screen_h - 720 * scale) / 2)
        .with_background(Theme::Usage::None).with_corner_radius(0)
        .with_on_draw_bg([scale](RectangleType r) { draw_signal_field(r, scale); }));

    // One cyan text shadow stands in for the mock's red/cyan chromatic
    // pair, which the library can't express.
    const auto shadow = TextShadow{afterhours::Color{86, 237, 241, 90}, scale, 0};
    const auto label = [&](afterhours::Entity &parent, int id, float x, float y,
                           float w, float h, const std::string &value, float size,
                           afterhours::Color color, const std::string &name = "",
                           TextAlignment alignment = TextAlignment::Left) {
      return div(context, mk(parent, id), box(scale, x, y, w, h).with_label(value)
          .with_font("ArchivoMock", pixels(size * scale))
          .with_custom_text_color(color).with_text_shadow(shadow)
          .with_alignment(alignment).with_text_inset(0, 0)
          .with_ignore_pointer_events().with_debug_name(name));
    };

    // Back layer: 35,237 at 395 wide when the front is open, so the front
    // covers its right third. Escape centres it at x442. Children are in
    // layer-local design pixels, and opacity is applied per colour because
    // custom draw callbacks don't see the layer's opacity.
    const float initial_x = settings_open ? 35.f : 442.f;
    const float back_alpha = settings_open ? .39f : 1.f;
    auto back = div(context, mk(content.ent(), 10),
                    box(scale, initial_x, 237, 395, 390)
                        .with_rotation(.6f)
                        .with_debug_name("ds_back_layer"));
    const auto plate = [&](afterhours::Entity &parent, int id, float x, float y,
                           float w, float h, int shape, afterhours::Color fill_a,
                           afterhours::Color fill_b, afterhours::Color line,
                           bool bright, float lean, bool gradient_down,
                           const std::string &name = "") {
      return div(context, mk(parent, id), box(scale, x, y, w, h)
          .with_on_draw_bg([shape, fill_a, fill_b, line, bright, lean,
                            gradient_down, scale](RectangleType r) {
            draw_holo_plate(r, shape, fill_a, fill_b, line, bright, lean,
                            gradient_down, scale);
          })
          .with_ignore_pointer_events().with_debug_name(name));
    };
    plate(back.ent(), 11, 0, 0, 395, 29, 1,
          fade(afterhours::Color{123, 165, 179, 84}, back_alpha),
          fade(afterhours::Color{69, 103, 117, 136}, back_alpha),
          fade(afterhours::Color{130, 173, 186, 136}, back_alpha), false, .6f,
          true);
    label(back.ent(), 12, 14, 0, 367, 29, "INITIAL SETTINGS", 19,
          fade(text, back_alpha), "ds_initial_title");
    for (size_t i = 0; i < initial_settings.size(); ++i) {
      const bool active = i == selected_initial;
      const float y = i == 0 ? 32.f : 81.f + static_cast<float>(i - 1) * 39.f;
      if (button(context, mk(back.ent(), 20 + static_cast<int>(i)),
                 box(scale, 0, y, 395, 35)
                     .with_label("")
                     .with_on_draw_bg([active, back_alpha, scale](RectangleType r) {
                       const auto fill = fade(
                           active ? afterhours::Color{73, 120, 131, 255}
                                  : afterhours::Color{21, 35, 44, 255},
                           back_alpha);
                       draw_holo_plate(
                           r, 3, fill, fill,
                           fade(afterhours::Color{102, 140, 154, 255}, back_alpha),
                           active, .6f, false, scale);
                     })
                     .with_debug_name("ds_initial_" + std::to_string(i)))) {
        selected_initial = i;
        if (i == 7) {
          detail_open = false;
          settings_open = true;
        }
      }
      label(back.ent(), 40 + static_cast<int>(i), 15, y, 365, 35,
            initial_settings[i], 19, fade(text, back_alpha));
    }
    plate(back.ent(), 60, 0, 362, 395, 28, 2,
          fade(afterhours::Color{59, 101, 121, 119}, back_alpha),
          fade(afterhours::Color{37, 66, 75, 168}, back_alpha),
          fade(afterhours::Color{102, 163, 177, 136}, back_alpha), false, .6f,
          true);
    div(context, mk(back.ent(), 61), box(scale, 282, 366, 38, 20)
        .with_label("Enter").with_font("ArchivoMock", pixels(13 * scale))
        .with_custom_background(fade(afterhours::Color{224, 249, 249, 255}, back_alpha))
        .with_custom_text_color(afterhours::Color{32, 52, 63, 255})
        .with_alignment(TextAlignment::Center).with_corner_radius(3 * scale)
        .with_ignore_pointer_events());
    label(back.ent(), 62, 324, 362, 62, 28, "SELECT", 17, fade(text, back_alpha));
    div(context, mk(back.ent(), 63), box(scale, 0, 0, 395, 390)
        .with_on_draw_bg([scale, back_alpha](RectangleType r) {
          draw_scanlines(r, .6f, scale, back_alpha);
        }).with_ignore_pointer_events());

    if (!settings_open) {
      div(context, mk(content.ent()), box(scale, 442, 645, 395, 24)
          .with_label("More Settings / Enter to return")
          .with_font("ArchivoMock", pixels(17 * scale))
          .with_custom_text_color(muted).with_alignment(TextAlignment::Center)
          .with_debug_name("ds_initial_hint"));
      return;
    }

    // Front layer at the mock's box: 294,135, 455 wide, leaning -0.8deg.
    // Pointer hits favour it where the layers overlap because it's the
    // later sibling, which is how ResolveHitTarget breaks render-layer ties.
    auto front = div(context, mk(content.ent(), 100),
                     box(scale, 294, 135, 455, 486)
                         .with_rotation(-.8f)
                         .with_debug_name("ds_front_layer"));
    label(front.ent(), 101, 0, -50, 455, 30, "MORE SETTINGS", 29,
          afterhours::Color{158, 211, 220, 255}, "ds_more_settings",
          TextAlignment::Center);
    plate(front.ent(), 102, 0, 0, 455, 44, 1,
          afterhours::Color{123, 165, 179, 84},
          afterhours::Color{69, 103, 117, 136},
          afterhours::Color{130, 173, 186, 136}, true, -.8f, true,
          "ds_front_header");
    label(front.ent(), 103, 19, 0, 417, 44, "// SETTINGS", 30, text);
    for (size_t i = 0; i < categories.size(); ++i) {
      const bool active = i == active_tab;
      const float y = 52.f + static_cast<float>(i) * 48.f;
      if (button(context, mk(front.ent(), 110 + static_cast<int>(i)),
                 box(scale, 0, y, 455, 44)
                     .with_label("")
                     .with_on_draw_bg([active, scale](RectangleType r) {
                       draw_holo_plate(
                           r, 0,
                           active ? afterhours::Color{100, 150, 159, 255}
                                  : afterhours::Color{40, 60, 68, 255},
                           active ? afterhours::Color{50, 101, 112, 255}
                                  : afterhours::Color{33, 50, 59, 255},
                           active ? afterhours::Color{237, 255, 254, 255}
                                  : afterhours::Color{136, 164, 177, 255},
                           active, -.8f, false, scale);
                     })
                     .with_debug_name("ds_category_" + std::to_string(i)))) {
        active_tab = i;
        detail_open = true;
      }
      label(front.ent(), 130 + static_cast<int>(i), 19, y, 417, 41,
            categories[i], 30, text);
    }
    plate(front.ent(), 150, 0, 440, 455, 46, 2,
          afterhours::Color{59, 101, 121, 119},
          afterhours::Color{37, 66, 75, 168},
          afterhours::Color{102, 163, 177, 136}, false, -.8f, true,
          "ds_front_footer");
    // Prompts justify to the right edge with 12px padding and a 13px gap.
    if (button(context, mk(front.ent(), 151),
               box(scale, 258, 449, 78, 28)
                   .with_label("SELECT")
                   .with_font("ArchivoMock", pixels(22.f * scale))
                   .with_custom_text_color(text).with_text_shadow(shadow)
                   .with_alignment(TextAlignment::Left).with_text_inset(0, 0)
                   .with_debug_name("ds_prompt_select"))) {
      detail_open = true;
    }
    if (button(context, mk(front.ent(), 152),
               box(scale, 391, 449, 56, 28)
                   .with_label("BACK")
                   .with_font("ArchivoMock", pixels(22.f * scale))
                   .with_custom_text_color(text).with_text_shadow(shadow)
                   .with_alignment(TextAlignment::Left).with_text_inset(0, 0)
                   .with_debug_name("ds_prompt_back"))) {
      if (detail_was_open) detail_open = false;
      else settings_open = false;
    }
    const auto keycap = [&](int id, float x, float w, const std::string &key,
                            const std::string &name) {
      div(context, mk(front.ent(), id), box(scale, x, 449, w, 28)
          .with_label(key).with_font("ArchivoMock", pixels(21 * scale))
          .with_custom_background(afterhours::Color{224, 249, 249, 255})
          .with_custom_text_color(afterhours::Color{32, 52, 63, 255})
          .with_alignment(TextAlignment::Center).with_corner_radius(3 * scale)
          .with_ignore_pointer_events().with_debug_name(name));
    };
    keycap(153, 199, 55, "Enter", "ds_key_enter");
    keycap(154, 346, 41, "Esc", "ds_key_esc");
    div(context, mk(front.ent(), 155), box(scale, 0, -50, 455, 536)
        .with_on_draw_bg([scale](RectangleType r) {
          draw_scanlines(r, -.8f, scale, 1.f);
        }).with_ignore_pointer_events());
    if (!detail_open) {
      return;
    }

    // Detail panel: hairlines between rows, no box per row.
    const auto &rows = detail_rows[active_tab];
    div(context, mk(content.ent(), 250),
        box(scale, 804, 189, 365, 332)
            .with_custom_background(afterhours::Color{16, 43, 52, 102})
            .with_on_draw_fg([scale](RectangleType r) {
              afterhours::draw_rectangle({r.x, r.y, r.width, std::max(1.f, scale)},
                                         afterhours::Color{94, 140, 148, 255});
            })
            .with_ignore_pointer_events()
            .with_debug_name("ds_detail_panel"));
    const afterhours::Color detail_text{188, 227, 229, 255};
    if (button(context, mk(content.ent(), 251),
               box(scale, 824, 209, 120, 20)
                   .with_label("‹ SETTINGS")
                   .with_font("ArchivoMock", pixels(13.f * scale))
                   .with_custom_text_color(muted)
                   .with_alignment(TextAlignment::Left).with_text_inset(0, 0)
                   .with_debug_name("ds_detail_back"))) {
      detail_open = false;
    }
    label(content.ent(), 252, 824, 235, 325, 32, categories[active_tab], 25,
          detail_text, "ds_detail_title");
    for (size_t i = 0; i < rows.size(); ++i) {
      const auto &row = rows[i];
      const size_t row_index = i < 4 ? i : 3;
      auto &value_index = selected_values[active_tab][row_index];
      if (value_index >= row.values.size())
        value_index = 0;
      const float y = 277.f + static_cast<float>(i) * 56.f;
      div(context, mk(content.ent(), 260 + static_cast<int>(i) * 10),
          box(scale, 824, y, 325, 56)
              .with_on_draw_fg([scale](RectangleType r) {
                afterhours::draw_rectangle(
                    {r.x, r.y + r.height - std::max(1.f, scale), r.width,
                     std::max(1.f, scale)},
                    afterhours::Color{55, 85, 94, 255});
              })
              .with_ignore_pointer_events()
              .with_debug_name("ds_detail_row_" + std::to_string(i)));
      label(content.ent(), 261 + static_cast<int>(i) * 10, 824, y, 162, 56,
            row.label, 18, detail_text);
      if (button(context, mk(content.ent(), 262 + static_cast<int>(i) * 10),
                 box(scale, 965, y + 13, 28, 30)
                     .with_label("<")
                     .with_font("ArchivoMock", pixels(25.f * scale))
                     .with_custom_text_color(detail_text)
                     .with_alignment(TextAlignment::Center)
                     .with_debug_name("ds_cycle_prev_" + std::to_string(i)))) {
        value_index = (value_index + row.values.size() - 1) % row.values.size();
      }
      div(context, mk(content.ent(), 263 + static_cast<int>(i) * 10),
          box(scale, 1005, y, 104, 56)
              .with_label(row.values[value_index])
              .with_font("ArchivoMock", pixels(18.f * scale))
              .with_custom_text_color(detail_text)
              .with_alignment(TextAlignment::Center)
              .with_ignore_pointer_events()
              .with_debug_name("ds_detail_value_" + std::to_string(i)));
      if (button(context, mk(content.ent(), 264 + static_cast<int>(i) * 10),
                 box(scale, 1121, y + 13, 28, 30)
                     .with_label(">")
                     .with_font("ArchivoMock", pixels(25.f * scale))
                     .with_custom_text_color(detail_text)
                     .with_alignment(TextAlignment::Center)
                     .with_debug_name("ds_cycle_next_" + std::to_string(i)))) {
        value_index = (value_index + 1) % row.values.size();
      }
    }
  }
};

REGISTER_EXAMPLE_SCREEN(deadspace_settings, "Game Mockups",
                        "Sci-fi horror settings menu (Dead Space style)",
                        DeadSpaceSettingsScreen)
