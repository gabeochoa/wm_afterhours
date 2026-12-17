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

struct PowerWashSettingsScreen : ScreenSystem<UIContext<InputAction>> {
  size_t active_tab = 2;
  size_t selected_row = 4;
  bool settings_open = true;
  // The reference shot has the Anti-Aliasing dropdown open with 4x
  // highlighted while 2x carries the check (options run 8x/4x/2x/Off).
  bool dropdown_open = true;
  size_t dropdown_highlight = 1;
  std::string status;
  float design_left = 0;
  float design_top = 0;

  struct SettingRow {
    std::string label;
    std::vector<std::string> options;
    size_t option_idx;
  };

  std::array<std::string, 5> tabs = {"GENERAL", "GAMEPLAY", "VIDEO", "AUDIO", "CONTROLS"};

  std::vector<SettingRow> video_settings = {
      {"Screen Resolution", {"1920 × 1080", "2560 × 1440", "3840 × 2160"}, 1},
      {"Window Mode", {"Fullscreen", "Borderless Windowed", "Windowed"}, 1},
      {"Target Framerate", {"30", "60", "120", "Unlimited"}, 3},
      {"Vsync", {"Off", "On"}, 1},
      {"Anti-Aliasing", {"Off", "2x", "4x", "8x"}, 1},
      {"SSAO", {"Off", "2x", "4x"}, 1},
      {"Render Scale", {"Off", "75%", "100%", "125%"}, 0},
      {"Model Quality", {"Low", "Medium", "High", "Ultra"}, 2},
      {"Texture Quality", {"Low", "Medium", "High", "Highest"}, 3},
  };
  std::vector<SettingRow> general_settings = {
      {"Language", {"English", "Spanish", "French", "German"}, 0},
      {"Subtitles", {"Off", "On"}, 1},
      {"Colorblind Mode", {"Off", "Deuteranopia", "Protanopia", "Tritanopia"}, 0},
  };
  std::vector<SettingRow> gameplay_settings = {
      {"Difficulty", {"Easy", "Normal", "Hard"}, 1},
      {"Camera Sensitivity", {"Low", "Medium", "High"}, 1},
      {"Invert Y Axis", {"Off", "On"}, 0},
  };
  std::vector<SettingRow> audio_settings = {
      {"Master Volume", {"0%", "25%", "50%", "75%", "100%"}, 4},
      {"Music Volume", {"0%", "25%", "50%", "75%", "100%"}, 3},
      {"SFX Volume", {"0%", "25%", "50%", "75%", "100%"}, 4},
      {"Voice Volume", {"0%", "25%", "50%", "75%", "100%"}, 4},
  };
  std::vector<SettingRow> controls_settings = {
      {"Controller Vibration", {"Off", "On"}, 1},
      {"Button Layout", {"Default", "Alternate A", "Alternate B"}, 0},
  };

  const std::vector<SettingRow> default_video_settings = video_settings;
  const std::vector<SettingRow> default_general_settings = general_settings;
  const std::vector<SettingRow> default_gameplay_settings = gameplay_settings;
  const std::vector<SettingRow> default_audio_settings = audio_settings;
  const std::vector<SettingRow> default_controls_settings = controls_settings;

  const afterhours::Color navy{16, 57, 117, 255};
  const afterhours::Color deep{8, 38, 84, 255};
  const afterhours::Color row_blue{49, 116, 210, 255};
  const afterhours::Color value_blue{20, 74, 145, 255};
  const afterhours::Color selected{226, 233, 241, 255};
  const afterhours::Color white{237, 247, 255, 255};
  const afterhours::Color muted{140, 173, 210, 255};
  const afterhours::Color row_text{193, 215, 244, 255};
  const afterhours::Color selected_text{82, 113, 150, 255};
  const afterhours::Color text_dark{32, 72, 118, 255};

  ComponentConfig box(float scale, float x, float y, float w, float h) const {
    return ComponentConfig{}
        .with_size({pixels(w * scale), pixels(h * scale)})
        .with_absolute_position((design_left + x) * scale, (design_top + y) * scale)
        .with_background(Theme::Usage::None)
        .with_corner_radius(0.f)
        .disable_rounded_corners();
  }

  std::vector<SettingRow> &get_current_settings() {
    switch (active_tab) {
    case 0:
      return general_settings;
    case 1:
      return gameplay_settings;
    case 2:
      return video_settings;
    case 3:
      return audio_settings;
    case 4:
      return controls_settings;
    default:
      return video_settings;
    }
  }

  static void draw_scene(RectangleType r) {
    const auto point = [r](float x, float y) { return raylib::Vector2{r.x + x * r.width / 1280, r.y + y * r.height / 720}; };
    const auto triangle = [&](float x1, float y1, float x2, float y2, float x3, float y3, afterhours::Color color) {
      afterhours::draw_triangle(point(x1, y1), point(x2, y2), point(x3, y3), color);
    };
    const auto polygon = [&](const float (*pts)[2], size_t count, afterhours::Color color) {
      for (size_t i = 1; i + 1 < count; ++i)
        triangle(pts[0][0], pts[0][1], pts[i][0], pts[i][1], pts[i + 1][0], pts[i + 1][1], color);
    };
    const float scale = std::min(r.width / 1280, r.height / 720);
    afterhours::draw_rectangle_gradient_v(r, {245, 194, 151, 255}, {248, 220, 149, 255});
    // The mock's scene paths: brick under a cream roof band, ground, then
    // the pressure washer in the corner.
    // Fan origin is the concave corner, so the triangulation stays inside.
    static const float brick[][2] = {{250, 60}, {1190, 10}, {1280, 150}, {1280, 620}, {0, 695}, {0, 15}};
    polygon(brick, sizeof(brick) / sizeof(brick[0]), {183, 138, 115, 255});
    for (int i = 0; i <= 18; ++i) {
      const float t = static_cast<float>(i) / 18;
      afterhours::draw_line_ex(point(0, 15 + t * 680), point(480, 111 + t * 509), 2 * scale, {216, 173, 139, 190});
      afterhours::draw_line_ex(point(480, 111 + t * 509), point(1280, 10 + t * 610), 2 * scale, {216, 173, 139, 190});
    }
    for (int i = 1; i < 7; ++i) {
      const float t = static_cast<float>(i) / 7;
      afterhours::draw_line_ex(point(t * 480, 15 + t * 96), point(t * 480, 695 - t * 75), 2 * scale, {216, 173, 139, 190});
      afterhours::draw_line_ex(point(480 + t * 800, 111 - t * 101), point(480 + t * 800, 620), 2 * scale, {216, 173, 139, 190});
    }
    static const float roof[][2] = {{480, 126}, {1280, 35}, {1280, 95}, {467, 173}, {0, 93}, {0, 31}};
    polygon(roof, sizeof(roof) / sizeof(roof[0]), {237, 211, 163, 255});
    static const float ground[][2] = {{0, 648}, {1280, 553}, {1280, 720}, {0, 720}};
    polygon(ground, sizeof(ground) / sizeof(ground[0]), {198, 149, 96, 255});
    static const float washer[][2] = {{1155, 720}, {1040, 546}, {1100, 489}, {1273, 643}, {1280, 720}};
    polygon(washer, sizeof(washer) / sizeof(washer[0]), {36, 153, 193, 255});
    for (size_t i = 0; i < sizeof(washer) / sizeof(washer[0]); ++i) {
      const size_t j = (i + 1) % (sizeof(washer) / sizeof(washer[0]));
      afterhours::draw_line_ex(point(washer[i][0], washer[i][1]), point(washer[j][0], washer[j][1]),
                               10 * scale, {23, 63, 86, 255});
    }
    static const float washer_dark[][2] = {{1099, 543}, {1064, 510}, {1089, 487}, {1133, 525}};
    polygon(washer_dark, sizeof(washer_dark) / sizeof(washer_dark[0]), {59, 75, 83, 255});
  }

  static void draw_tablet(RectangleType r) {
    afterhours::draw_rectangle(r, afterhours::Color{16, 58, 118, 255});
    afterhours::draw_rectangle_lines_ex(r, 7.f * r.width / 1168.f, afterhours::Color{7, 44, 99, 255});
    afterhours::draw_rectangle({r.x, r.y + r.height - 11.f * r.width / 1168.f, r.width, 11.f * r.width / 1168.f},
                               afterhours::Color{8, 45, 99, 255});
  }


  static void draw_header_icon(RectangleType r, int index, bool active) {
    const afterhours::Color color = active ? afterhours::Color{255, 255, 255, 255} : afterhours::Color{128, 166, 213, 255};
    const float scale = r.width / 43;
    const float cx = r.x + r.width / 2;
    const float cy = r.y + r.height / 2;
    const auto point = [cx, cy, scale](float x, float y) { return raylib::Vector2{cx + x * scale, cy + y * scale}; };
    if (index == 0) {
      afterhours::draw_rectangle_outline({cx - 11 * scale, cy - 11 * scale, 22 * scale, 22 * scale}, color, 2.5f * scale);
      afterhours::draw_rectangle({cx - 4 * scale, cy - 4 * scale, 8 * scale, 8 * scale}, color);
      return;
    }
    if (index == 1) {
      for (int i = 0; i < 5; ++i) {
        const float y = -11 + static_cast<float>(i) * 5.5f;
        afterhours::draw_line_ex(point(-13, y), point(13, y), 2 * scale, color);
      }
      return;
    }
    if (index == 2) {
      afterhours::draw_triangle(point(-10, -12), point(-10, 12), point(13, 0), color);
      return;
    }
    if (index == 3) {
      afterhours::draw_circle_lines_v(point(0, 0), 14 * scale, color);
      afterhours::draw_circle_lines_v(point(0, 0), 10 * scale, color);
      afterhours::draw_circle_v(point(0, 0), 3 * scale, color);
      return;
    }
    if (index == 4) {
      afterhours::draw_circle_v(point(0, -9), 6.5f * scale, color);
      afterhours::draw_circle_v(point(-9, 5), 6.5f * scale, color);
      afterhours::draw_circle_v(point(9, 5), 6.5f * scale, color);
      afterhours::draw_line_ex(point(0, 0), point(0, 15), 2.5f * scale, color);
      return;
    }
    // Gear: spokes first, then the ring and hub over their inner ends.
    for (int i = 0; i < 8; ++i) {
      const float angle = static_cast<float>(i) * .7853982f;
      afterhours::draw_line_ex(point(std::cos(angle) * 8, std::sin(angle) * 8),
          point(std::cos(angle) * 16, std::sin(angle) * 16), 4 * scale, color);
    }
    afterhours::draw_circle_v(point(0, 0), 12 * scale, color);
    afterhours::draw_circle_v(point(0, 0), 5 * scale, afterhours::Color{71, 124, 210, 255});
  }

  void reset_current_tab() {
    switch (active_tab) {
    case 0:
      general_settings = default_general_settings;
      break;
    case 1:
      gameplay_settings = default_gameplay_settings;
      break;
    case 2:
      video_settings = default_video_settings;
      break;
    case 3:
      audio_settings = default_audio_settings;
      break;
    case 4:
      controls_settings = default_controls_settings;
      break;
    default:
      video_settings = default_video_settings;
      active_tab = 2;
      break;
    }
    selected_row = 0;
    status = "Defaults restored";
  }

  void close_settings() {
    settings_open = false;
    status = "Settings closed";
  }

  void open_settings() {
    settings_open = true;
    status = "Settings open";
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    const float screen_w = context.screen_width > 0.f
                               ? context.screen_width
                               : static_cast<float>(Settings::get().get_screen_width());
    const float screen_h = context.screen_height > 0.f
                               ? context.screen_height
                               : static_cast<float>(Settings::get().get_screen_height());
    const float scale = std::min(screen_w / 1280.f, screen_h / 720.f);
    design_left = (screen_w / scale - 1280) / 2;
    design_top = (screen_h / scale - 720) / 2;
    if (settings_open && afterhours::input::is_key_pressed(raylib::KEY_A)) {
      active_tab = (active_tab + tabs.size() - 1) % tabs.size();
      selected_row = 0;
      status = tabs[active_tab];
    }
    if (settings_open && afterhours::input::is_key_pressed(raylib::KEY_D)) {
      active_tab = (active_tab + 1) % tabs.size();
      selected_row = 0;
      status = tabs[active_tab];
    }
    if (settings_open && afterhours::input::is_key_pressed(raylib::KEY_R)) reset_current_tab();

    if (context.pressed(InputAction::MenuBack)) {
      if (settings_open && dropdown_open && active_tab == 2 && selected_row == 4)
        dropdown_open = false;
      else if (settings_open)
        close_settings();
      else
        open_settings();
    }

    auto &settings = get_current_settings();
    if (selected_row >= settings.size())
      selected_row = 0;
    bool row_navigation = false;
    if (settings_open) {
      if (context.pressed(InputAction::WidgetDown)) {
        selected_row = (selected_row + 1) % settings.size();
        row_navigation = true;
      }
      if (context.pressed(InputAction::WidgetUp)) {
        selected_row = (selected_row + settings.size() - 1) % settings.size();
        row_navigation = true;
      }
      if (row_navigation && active_tab == 2 && selected_row == 4)
        dropdown_open = true;
      if (context.pressed(InputAction::WidgetRight)) {
        auto &row = settings[selected_row];
        row.option_idx = (row.option_idx + 1) % row.options.size();
        status = row.label + ": " + row.options[row.option_idx];
      }
      if (context.pressed(InputAction::WidgetLeft)) {
        auto &row = settings[selected_row];
        row.option_idx = (row.option_idx + row.options.size() - 1) % row.options.size();
        status = row.label + ": " + row.options[row.option_idx];
      }
    }

    Theme theme;
    theme.font = white;
    theme.darkfont = text_dark;
    theme.font_muted = muted;
    theme.background = navy;
    theme.surface = row_blue;
    theme.primary = value_blue;
    theme.secondary = muted;
    theme.accent = selected;
    theme.roundness = 0.f;
    theme.corner_radius = 0.f;
    theme.segments = 4;
    context.theme = theme;
    context.scaling_mode = ScalingMode::Proportional;

    auto root = div(context, mk(entity),
                    ComponentConfig{}.with_size({pixels(screen_w), pixels(screen_h)}).with_corner_radius(0)
                        .with_on_draw_bg([](RectangleType r) { draw_scene(r); })
                        .with_debug_name("pw_root"));

    div(context, mk(root.ent()), box(scale, 44, 56, 1192, 604).with_ignore_pointer_events()
        .with_on_draw_bg([](RectangleType r) {
          for (int i = 0; i < 7; ++i) {
            const float inset = static_cast<float>(i) * r.width / 596;
            afterhours::draw_rectangle({r.x + inset, r.y + inset, r.width - 2 * inset, r.height - 2 * inset}, {10, 30, 48, 12});
          }
        }));
    div(context, mk(root.ent()),
        box(scale, 56, 62, 1168, 576)
            .with_on_draw_bg([](RectangleType r) { draw_tablet(r); })
            .with_debug_name("pw_tablet"));
    div(context, mk(root.ent()),
        box(scale, 63, 69, 1154, 42)
            .with_custom_background(deep)
            .with_on_draw_fg([scale](RectangleType r) {
              afterhours::draw_rectangle({r.x, r.y + r.height - 2 * scale, r.width, 2 * scale},
                                         afterhours::Color{39, 83, 135, 255});
            })
            .with_debug_name("pw_header"));
    if (button(context, mk(root.ent()),
               box(scale, 63, 70.5f, 38, 37)
                   .with_on_draw_fg([this, scale](RectangleType r) {
                     const float x = r.x + r.width / 2;
                     const float y = r.y + r.height / 2;
                     afterhours::draw_line_ex({x - 8 * scale, y - 8 * scale}, {x + 8 * scale, y + 8 * scale}, 2.f * scale, white);
                     afterhours::draw_line_ex({x + 8 * scale, y - 8 * scale}, {x - 8 * scale, y + 8 * scale}, 2.f * scale, white);
                   })
                   .with_custom_background(afterhours::Color{44, 97, 161, 255})
                   .with_font("ArchivoMockBold", pixels(26.f * scale))
                   .with_custom_text_color(white)
                   .with_alignment(TextAlignment::Center)
                   .with_debug_name("pw_close"))) {
      close_settings();
    }
    div(context, mk(root.ent()),
        box(scale, 108, 69, 160, 40)
            .with_label("SETTINGS")
            .with_font("ArchivoMock", pixels(17.f * scale))
            .with_custom_text_color(white)
            .with_alignment(TextAlignment::Left));

    const auto label = [&](int id, float x, float y, float w, float h, const std::string &value,
                           float size, afterhours::Color color, bool bold = false, const std::string &name = "",
                           float line_height = 0) {
      auto config = box(scale, x, y, w, h).with_label(value)
          .with_font(bold ? "ArchivoMockBold" : "ArchivoMock", pixels(size * scale))
          .with_custom_text_color(color).with_alignment(TextAlignment::Left)
          .with_text_overflow(TextOverflow::Wrap).with_ignore_pointer_events().with_debug_name(name);
      if (line_height > 0) config.with_line_height(pixels(line_height * scale));
      return div(context, mk(root.ent(), id), config);
    };

    if (!settings_open) {
      div(context, mk(root.ent()),
          box(scale, 444, 274, 392, 132)
              .with_custom_background(afterhours::Color{9, 47, 103, 245})
              .with_border(afterhours::Color{108, 155, 239, 255}, 2.f)
              .with_debug_name("pw_closed_panel"));
      div(context, mk(root.ent()),
          box(scale, 486, 298, 308, 36)
              .with_label("Settings closed")
              .with_font("ArchivoMock", pixels(22.f * scale))
              .with_custom_text_color(white)
              .with_alignment(TextAlignment::Center));
      if (button(context, mk(root.ent()),
                 box(scale, 535, 348, 210, 38)
                     .with_label("Reopen settings")
                     .with_custom_background(afterhours::Color{53, 107, 193, 255})
                     .with_border(afterhours::Color{151, 181, 214, 255}, 1.f)
                     .with_font("ArchivoMock", pixels(17.f * scale))
                     .with_custom_text_color(white)
                     .with_alignment(TextAlignment::Center)
                     .with_debug_name("pw_reopen"))) {
        open_settings();
      }
      return;
    }

    for (int i = 0; i < 6; ++i) {
      const bool active = i == 5;
      div(context, mk(root.ent(), 20 + i), box(scale, 472.f + static_cast<float>(i) * 49.f, 69.5f, 43, 39)
          .with_custom_background(active ? afterhours::Color{71, 124, 210, 255} : afterhours::Color{0, 0, 0, 0})
          .with_on_draw_fg([i, active](RectangleType r) { draw_header_icon(r, i, active); })
          .with_ignore_pointer_events());
    }
    const std::array<std::string, 3> counters{"10.00", "200", "1"};
    const std::array<float, 3> counter_x{1046, 1117, 1176};
    for (int i = 0; i < 3; ++i) {
      const float x = counter_x[static_cast<size_t>(i)];
      div(context, mk(root.ent(), 30 + i), box(scale, x, 81, 17, 17).with_ignore_pointer_events()
          .with_on_draw_fg([i, this, scale](RectangleType r) {
            const raylib::Vector2 c{r.x + r.width / 2, r.y + r.height / 2};
            if (i == 2) {
              afterhours::draw_rectangle_outline(r, white, 2 * scale);
              afterhours::draw_line_ex({c.x, r.y}, {c.x, r.y + r.height}, scale, white);
              return;
            }
            afterhours::draw_circle_lines_v(c, r.width * .45f, white);
            if (i == 0) { afterhours::draw_circle_lines_v(c, r.width * .28f, white); return; }
            afterhours::draw_line_ex(c, {c.x, c.y - 6 * scale}, 2 * scale, white);
            afterhours::draw_line_ex(c, {c.x + 5 * scale, c.y}, 2 * scale, white);
          }));
      label(33 + i, x + 21, 79, 40, 20, counters[i], 14, white);
    }

    for (size_t i = 0; i < settings.size(); ++i) {
      const bool active = i == selected_row;
      const float y = 128.f + static_cast<float>(i) * 46.f;
      if (button(context, mk(root.ent(), 100 + static_cast<int>(i)),
                 box(scale, 75, y, 611, 37)
                     .with_label("")
                     .with_custom_background(active ? selected : row_blue)
                     .with_debug_name("pw_row_" + std::to_string(i)))) {
        selected_row = i;
        if (active_tab == 2 && i == 4) dropdown_open = true;
      }
      div(context, mk(root.ent(), 200 + static_cast<int>(i)),
          box(scale, 87, y, 335, 37)
              .with_label(settings[i].label)
              .with_font("ArchivoMock", pixels(17.f * scale))
              .with_custom_text_color(active ? selected_text : row_text)
              .with_alignment(TextAlignment::Left)
              .with_ignore_pointer_events());
      auto value = button(context, mk(root.ent(), 300 + static_cast<int>(i)),
                 box(scale, 434, y + 1.5f, 252, 34)
                     .with_label(settings[i].options[settings[i].option_idx])
                     .with_custom_background(value_blue)
                     .with_border(afterhours::Color{98, 149, 212, 255}, 1.f)
                     .with_font("ArchivoMock", pixels(16.f * scale))
                     .with_custom_text_color(white)
                     .with_alignment(TextAlignment::Left)
                     .with_text_inset(0)
                     .disable_rounded_corners()
                     .with_debug_name("pw_value_" + std::to_string(i)));
      value.ent().get<HasLabel>().text_x_offset = 13 * scale;
      if (row_navigation && selected_row == i) context.set_focus(value.ent().id);
      if (value) {
        selected_row = i;
        if (active_tab == 2 && i == 4) dropdown_open = true;
        settings[i].option_idx = (settings[i].option_idx + 1) % settings[i].options.size();
        status = settings[i].label + ": " + settings[i].options[settings[i].option_idx];
      }
      div(context, mk(root.ent(), 360 + static_cast<int>(i)), box(scale, 663, y + 14, 11, 9)
          .with_on_draw_fg([this](RectangleType r) {
            afterhours::draw_triangle({r.x, r.y}, {r.x + r.width, r.y},
                                      {r.x + r.width / 2, r.y + r.height}, white);
          }).with_ignore_pointer_events());
      if (active) div(context, mk(root.ent(), 380 + static_cast<int>(i)), box(scale, 75, y, 611, 37)
          .with_ignore_pointer_events().with_on_draw_fg([this, scale](RectangleType r) {
            afterhours::draw_rectangle_outline(r, white, 2 * scale);
          }));
    }
    // The reference shot has the Anti-Aliasing dropdown open: four 25px
    // options from y349, ending at y449 just above Model Quality. The
    // white row follows hover or focus, while the current value carries
    // a drawn check on the right.
    if (dropdown_open && active_tab == 2 && selected_row == 4 && settings_open && settings.size() > 4) {
      auto &aa = settings[4];
      const auto order = std::vector<size_t>{3, 2, 1, 0};
      div(context, mk(root.ent(), 499), box(scale, 434, 349, 252, 100)
          .with_on_draw_bg([scale](RectangleType r) {
            for (int i = 3; i >= 1; --i) {
              const float spread = static_cast<float>(i) * 2 * scale;
              afterhours::draw_rectangle(
                  {r.x - spread / 2 + 3 * scale, r.y - spread / 2 + 5 * scale,
                   r.width + spread, r.height + spread},
                  afterhours::Color{4, 16, 36, 46});
            }
          }).with_ignore_pointer_events());
      for (size_t k = 0; k < order.size(); ++k) {
        const size_t opt = order[k];
        const bool current = opt == aa.option_idx;
        const bool highlighted = k == dropdown_highlight;
        auto choice = button(context, mk(root.ent(), 500 + static_cast<int>(k)),
                   box(scale, 434, 349 + static_cast<float>(k) * 25, 252, 25)
                       .with_label(aa.options[opt])
                       .with_custom_background(highlighted ? selected : value_blue)
                       .with_border(afterhours::Color{98, 149, 212, 255}, 1.f)
                       .with_on_draw_fg([this, scale, current, highlighted](RectangleType r) {
                         if (!current) return;
                         const afterhours::Color check = highlighted ? selected_text : white;
                         const float x = r.x + r.width - 26 * scale;
                         const float y = r.y + r.height / 2;
                         afterhours::draw_line_ex({x, y}, {x + 5 * scale, y + 5 * scale}, 2 * scale, check);
                         afterhours::draw_line_ex({x + 5 * scale, y + 5 * scale}, {x + 14 * scale, y - 6 * scale}, 2 * scale, check);
                       })
                       .with_font("ArchivoMock", pixels(16.f * scale))
                       .with_custom_text_color(highlighted ? selected_text : white)
                       .with_alignment(TextAlignment::Left)
                       .with_text_inset(0)
                       .disable_rounded_corners()
                       .with_debug_name("pw_aa_option_" + std::to_string(k)));
        choice.ent().get<HasLabel>().text_x_offset = 13 * scale;
        if (context.was_hot(choice.ent().id) || context.has_focus(choice.ent().id))
          dropdown_highlight = k;
        if (choice) {
          aa.option_idx = opt;
          status = aa.label + ": " + aa.options[opt];
          dropdown_open = false;
        }
      }
    }
    div(context, mk(root.ent(), 390),
        box(scale, 699, 128, 4, 437)
            .with_custom_background(afterhours::Color{94, 134, 190, 255})
            .with_on_draw_fg([scale](RectangleType r) {
              afterhours::draw_rectangle({r.x, r.y, r.width, 286 * scale},
                                         afterhours::Color{177, 203, 240, 255});
            })
            .with_ignore_pointer_events()
            .with_debug_name("pw_scroll"));

    const auto &selected_setting = settings[selected_row];
    std::string help = "Change " + selected_setting.label + " for this settings preview.";
    std::string detail = "Click the value to cycle forward. Left and Right move through its options. This mock keeps changes while you switch categories.";
    if (selected_setting.label == "Anti-Aliasing") {
      help = "Turn MSAA on or off and choose from different anti-aliasing amounts.";
      detail = "Multisample Anti-Aliasing smooths the image, reducing jagged lines and edges. Higher amounts use more samples for a better image. Turning this setting off will reduce FPS load.";
    }
    if (selected_setting.label == "Vsync") {
      help = "Vertical synchronization matches frame presentation to the display refresh cycle.";
      detail = "It can reduce screen tearing. The best choice depends on your display and rendering setup.";
    }
    if (selected_setting.label == "SSAO") {
      help = "SSAO means screen-space ambient occlusion. It adds contact shading where surfaces meet.";
      detail = "Higher settings increase the occlusion sampling level in the mock's options.";
    }
    if (selected_setting.label == "Render Scale") {
      help = "Off uses the selected resolution without scaling. 75% reduces it; 125% increases it.";
      detail = "These choices describe render scale. They do not resize this application's window.";
    }
    // Aside at the mock's type scale. Paragraph heights come from the
    // library's own wrapping, so the 15px gaps hold for every row and
    // the status only appears after something changes.
    const afterhours::Color aside_text{210, 228, 253, 255};
    const auto paragraph_height = [&](const std::string &text) {
      const auto lines = afterhours::ui::wrap_text(text, 474 * scale, "ArchivoMock", 17 * scale);
      return static_cast<float>(std::max<size_t>(lines.size(), 1)) * 22.95f;
    };
    label(400, 727, 128, 474, 24.3f, selected_setting.label, 18, aside_text, false, "pw_help_title");
    const float help_height = paragraph_height(help);
    label(401, 727, 162.3f, 474, help_height, help, 17, aside_text, false, "", 22.95f);
    const float detail_y = 162.3f + help_height + 15;
    const float detail_height = paragraph_height(detail);
    label(402, 727, detail_y, 474, detail_height, detail, 17, aside_text, false, "", 22.95f);
    label(405, 727, detail_y + detail_height + 15, 474, 23, status, 17, muted, false, "pw_status");
    auto watermark = label(403, 727, 562, 477, 14, "FUTURLAB / POWERWASH SIMULATOR", 10,
                           afterhours::Color{89, 129, 173, 136});
    watermark.ent().get<HasLabel>().alignment = TextAlignment::Right;

    div(context, mk(root.ent()),
        box(scale, 63, 577, 1154, 47)
            .with_custom_background(afterhours::Color{9, 47, 103, 255})
            .with_debug_name("pw_tabs"));
    div(context, mk(root.ent()),
        box(scale, 73, 592.5f, 17, 20)
            .with_label("A")
            .with_custom_background(white)
            .with_font("ArchivoMock", pixels(13.f * scale))
            .with_corner_radius(2 * scale)
            .with_custom_text_color(text_dark)
            .with_alignment(TextAlignment::Center));
    div(context, mk(root.ent()),
        box(scale, 1190, 592.5f, 17, 20)
            .with_label("D")
            .with_custom_background(white)
            .with_font("ArchivoMock", pixels(13.f * scale))
            .with_corner_radius(2 * scale)
            .with_custom_text_color(text_dark)
            .with_alignment(TextAlignment::Center));
    for (size_t i = 0; i < tabs.size(); ++i) {
      const bool active = i == active_tab;
      if (button(context, mk(root.ent(), 510 + static_cast<int>(i)),
                 box(scale, 110.f + static_cast<float>(i) * 216.f, 582.5f, 196, 36)
                     .with_label(tabs[i])
                     .with_custom_background(active ? afterhours::Color{53, 107, 193, 255}
                                                    : afterhours::Color{0, 0, 0, 0})
                     .with_on_draw_fg([active, scale](RectangleType r) {
                       if (!active) return;
                       afterhours::draw_rectangle({r.x, r.y + r.height - 3 * scale, r.width, 3 * scale}, {108, 155, 239, 255});
                     })
                     .with_font("ArchivoMock", pixels(15.f * scale))
                     .with_custom_text_color(active ? white : muted)
                     .with_alignment(TextAlignment::Center)
                     .with_debug_name("pw_tab_" + std::to_string(i)))) {
        active_tab = i;
        selected_row = 0;
        status = tabs[i];
      }
    }

    // The mock floats the footer over the scene, so the pressure washer
    // stays visible. The Enter cap carries a drawn return arrow because
    // Archivo has no glyph for it.
    const auto action = [&](int id, float x, float w, const std::string &key, const std::string &caption, const std::string &name) {
      const float key_width = key == "Esc" ? 28.f : key == "R" ? 16.f : 18.f;
      auto result = button(context, mk(root.ent(), id), box(scale, x, 670, w, 24).with_debug_name(name));
      div(context, mk(root.ent(), id + 1), box(scale, x, 672, key_width, 20)
          .with_custom_background(white).with_label(key == "Enter" ? "" : key).with_custom_text_color(text_dark)
          .with_font("ArchivoMock", pixels(13 * scale)).with_alignment(TextAlignment::Center)
          .with_corner_radius(2 * scale)
          .with_on_draw_fg([this, scale, key](RectangleType r) {
            if (key != "Enter") return;
            const float x0 = r.x + r.width / 2;
            const float y0 = r.y + r.height / 2;
            afterhours::draw_line_ex({x0 + 4 * scale, y0 - 5 * scale}, {x0 + 4 * scale, y0 + 2 * scale}, 1.5f * scale, text_dark);
            afterhours::draw_line_ex({x0 + 4 * scale, y0 + 2 * scale}, {x0 - 4 * scale, y0 + 2 * scale}, 1.5f * scale, text_dark);
            afterhours::draw_triangle({x0 - 7 * scale, y0 + 2 * scale}, {x0 - 2 * scale, y0 - 1 * scale},
                                      {x0 - 2 * scale, y0 + 5 * scale}, text_dark);
          })
          .with_ignore_pointer_events());
      auto caption_label = label(id + 2, x + key_width + 5, 670, w - key_width - 5, 24, caption, 16, white);
      caption_label.ent().get<HasLabel>().text_shadow =
          TextShadow{afterhours::Color{25, 68, 117, 255}, scale, scale};
      return static_cast<bool>(result);
    };
    if (action(600, 72, 71, "Esc", "Close", "pw_footer_close")) close_settings();
    if (action(610, 165, 60, "R", "Reset", "pw_footer_reset")) reset_current_tab();
    if (action(620, 247, 65, "Enter", "Select", "pw_footer_select")) {
      auto &row = get_current_settings()[selected_row];
      row.option_idx = (row.option_idx + 1) % row.options.size();
      status = row.label + ": " + row.options[row.option_idx];
    }

  }
};

REGISTER_EXAMPLE_SCREEN(powerwash_settings, "Game Mockups",
                        "Simulation game settings (PowerWash style)",
                        PowerWashSettingsScreen)
