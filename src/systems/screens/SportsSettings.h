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

struct SportsSettingsScreen : ScreenSystem<UIContext<InputAction>> {
  struct SettingRow {
    std::string label;
    bool is_slider;
    int slider_value;
    std::vector<std::string> options;
    size_t option_idx;
  };

  const std::array<std::vector<SettingRow>, 4> defaults() const {
    return {gameplay_settings, video_settings, audio_settings,
            controls_settings};
  }
  raylib::Texture2D scene{};
  bool scene_loaded = false;
  bool settings_open = true;
  size_t active_tab = 1;
  size_t selected_row = 4;
  std::string status = "Applied locally";

  std::array<std::string, 4> tabs = {"GAMEPLAY", "VIDEO", "AUDIO", "CONTROLS"};
  std::vector<SettingRow> video_settings = {
      {"Window mode",
       false,
       0,
       {"Fullscreen", "Borderless window", "Windowed"},
       1},
      {"Resolution",
       false,
       0,
       {"1,920×1,080", "2,560×1,440", "3,840×2,160"},
       1},
      {"Screen percentage", true, 100, {}, 0},
      {"V Sync", false, 0, {"Disabled", "Enabled"}, 1},
      {"Max FPS", true, 50, {}, 0},
      {"Gamma", true, 32, {}, 0},
      {"Anti-Aliasing method",
       false,
       0,
       {"Off", "FXAA", "TAA", "TSR", "DLSS"},
       3},
      {"Dynamic resolution", false, 0, {"Disabled", "Enabled"}, 1},
      {"Framerate target", true, 25, {}, 0},
      {"Motion blur", true, 50, {}, 0},
      {"Graphics quality", false, 0, {"Low", "Medium", "High", "Ultra"}, 3},
      {"Texture quality", false, 0, {"Low", "Medium", "High", "Ultra"}, 3},
  };
  std::vector<SettingRow> gameplay_settings = {
      {"Difficulty", false, 0, {"Amateur", "Professional", "World Class"}, 1},
      {"Game speed", false, 0, {"Slow", "Normal", "Fast"}, 1},
      {"Match length", false, 0, {"4 min", "8 min", "15 min"}, 1},
      {"Camera height", true, 50, {}, 0},
      {"Camera zoom", true, 50, {}, 0},
  };
  std::vector<SettingRow> audio_settings = {
      {"Master volume", true, 80, {}, 0},     {"Music volume", true, 70, {}, 0},
      {"Commentary volume", true, 90, {}, 0}, {"Crowd volume", true, 85, {}, 0},
      {"SFX volume", true, 75, {}, 0},
  };
  std::vector<SettingRow> controls_settings = {
      {"Vibration", false, 0, {"Off", "On"}, 1},
      {"Vibration strength", true, 70, {}, 0},
      {"Pass assistance", false, 0, {"Manual", "Semi", "Assisted"}, 2},
      {"Shot assistance", false, 0, {"Manual", "Semi", "Assisted"}, 1},
  };

  const std::array<std::vector<SettingRow>, 4> initial_settings = defaults();

  const afterhours::Color white{217, 233, 241, 255};
  const afterhours::Color dark{25, 44, 56, 230};
  const afterhours::Color darker{26, 41, 49, 239};
  const afterhours::Color green{94, 247, 164, 255};
  const afterhours::Color green_dark{18, 54, 42, 255};
  const afterhours::Color muted{156, 177, 189, 255};

  ComponentConfig box(float scale, float x, float y, float w, float h) const {
    return ComponentConfig{}
        .with_size({pixels(w * scale), pixels(h * scale)})
        .with_absolute_position(x * scale, y * scale)
        .with_background(Theme::Usage::None)
        .with_corner_radius(0)
        .with_letter_spacing(-.3f * scale);
  }

  std::vector<SettingRow> &rows() {
    if (active_tab == 0)
      return gameplay_settings;
    if (active_tab == 2)
      return audio_settings;
    if (active_tab == 3)
      return controls_settings;
    return video_settings;
  }

  std::string heading() const {
    if (active_tab == 0)
      return "GAMEPLAY";
    if (active_tab == 2)
      return "AUDIO";
    if (active_tab == 3)
      return "CONTROLS";
    return "GRAPHICS";
  }

  std::string value_for(const SettingRow &row) const {
    if (row.is_slider) {
      if (row.label == "Max FPS" || row.label == "Framerate target")
        return std::to_string(static_cast<int>(std::round(row.slider_value * 2.4f)));
      if (row.label == "Gamma") {
        std::string s = fmt::format("{:.2f}", 1.0f + row.slider_value * 0.0375f);
        while (!s.empty() && s.back() == '0') s.pop_back();
        if (!s.empty() && s.back() == '.') s.pop_back();
        return s;
      }
      if (row.label == "Motion blur")
        return std::to_string(row.slider_value / 50) + (row.slider_value % 50 ? "." + std::to_string((row.slider_value % 50) / 5) : "");
      if (row.label == "Screen percentage")
        return std::to_string(row.slider_value);
      return std::to_string(row.slider_value) + "%";
    }
    if (!row.options.empty())
      return row.options[row.option_idx];
    return "---";
  }

  std::string description_for(const SettingRow &row) const {
    if (row.label == "Max FPS")
      return "The maximum number of frames the game will try to display per second";
    if (row.label == "Framerate target")
      return "Dynamic resolution adjusts image quality to aim for this frame rate.";
    if (row.label == "Anti-Aliasing method") {
      const std::array<const char *, 5> help{
          "Off: no anti-aliasing.", "FXAA: Fast Approximate Anti-Aliasing.",
          "TAA: Temporal Anti-Aliasing combines information from previous frames.",
          "TSR: Temporal Super Resolution reconstructs a sharper image using previous frames.",
          "DLSS: Deep Learning Super Sampling."};
      return help[row.option_idx];
    }
    if (row.label == "Motion blur")
      return "Motion blur intensity.";
    if (row.label == "Texture quality" || row.label == "Graphics quality")
      return "Texture quality is an independent override; changing one does not change the other.";
    if (row.label == "Resolution") return "Set the resolution of the rendered image.";
    if (row.label == "Gamma") return "Adjust the brightness response.";
    return "Adjust " + row.label + ".";
  }

  std::string range_for(const SettingRow &row) const {
    if (!row.is_slider) return "Click to cycle / Left and Right to adjust.";
    if (row.label == "Max FPS" || row.label == "Framerate target") return "Range: 0–240 FPS / no unlimited option";
    if (row.label == "Gamma") return "Range: 1.0–4.75";
    if (row.label == "Motion blur") return "Range: 0–200% intensity";
    return "Range: 0–100%";
  }

  void reset_current() {
    rows() = initial_settings[active_tab];
    selected_row = 0;
    status = tabs[active_tab] + " defaults restored";
  }

  // The mock's diagonal repeating stripes (tab underline, scroll thumb),
  // painted as slanted bands clipped to the rect.
  static void draw_stripes(RectangleType r, bool vertical, float period,
                           float first, float slant, afterhours::Color a,
                           afterhours::Color b, float scale) {
    const auto clip = [](std::vector<Vector2Type> poly, bool is_y, float bound,
                         bool keep_below) {
      std::vector<Vector2Type> out;
      if (poly.empty()) return out;
      const auto value = [&](Vector2Type p) { return is_y ? p.y : p.x; };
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
    const float length = (vertical ? r.height : r.width) / scale;
    for (float at = -period; at < length + period; at += period) {
      const std::array<std::pair<float, afterhours::Color>, 2> bands{
          {{at, a}, {at + first, b}}};
      const std::array<float, 2> widths{first, period - first};
      for (size_t i = 0; i < 2; ++i) {
        const float from = bands[i].first * scale;
        const float to = from + widths[i] * scale;
        std::vector<Vector2Type> poly;
        if (vertical)
          poly = {{r.x, r.y + from + slant * scale}, {r.x + r.width, r.y + from},
                  {r.x + r.width, r.y + to}, {r.x, r.y + to + slant * scale}};
        else
          poly = {{r.x + from + slant * scale, r.y}, {r.x + to + slant * scale, r.y},
                  {r.x + to, r.y + r.height}, {r.x + from, r.y + r.height}};
        poly = clip(poly, false, r.x, false);
        poly = clip(poly, false, r.x + r.width, true);
        poly = clip(poly, true, r.y, false);
        poly = clip(poly, true, r.y + r.height, true);
        for (size_t j = 1; j + 1 < poly.size(); ++j)
          afterhours::draw_triangle(poly[0], poly[j], poly[j + 1], bands[i].second);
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
    auto &current = rows();
    if (selected_row >= current.size())
      selected_row = 0;

    if (settings_open && afterhours::input::is_key_pressed(raylib::KEY_Y)) reset_current();
    if (settings_open && afterhours::input::is_key_pressed(raylib::KEY_B)) settings_open = false;
    if (settings_open && context.pressed(InputAction::WidgetDown))
      selected_row = (selected_row + 1) % current.size();
    if (settings_open && context.pressed(InputAction::WidgetUp))
      selected_row = (selected_row + current.size() - 1) % current.size();
    auto focused = UICollectionHolder::getEntityForID(context.focus_id);
    const bool native_slider_focused = focused.valid() && focused.asE().has<HasSliderState>();
    if (settings_open && !native_slider_focused && context.pressed(InputAction::WidgetRight)) {
      auto &row = current[selected_row];
      status = "Applied locally";
      if (row.is_slider)
        row.slider_value = std::min(100, row.slider_value + 5);
      else
        row.option_idx = (row.option_idx + 1) % row.options.size();
    }
    if (settings_open && !native_slider_focused && context.pressed(InputAction::WidgetLeft)) {
      auto &row = current[selected_row];
      status = "Applied locally";
      if (row.is_slider)
        row.slider_value = std::max(0, row.slider_value - 5);
      else
        row.option_idx =
            (row.option_idx + row.options.size() - 1) % row.options.size();
    }

    Theme theme;
    theme.font = white;
    theme.darkfont = green_dark;
    theme.font_muted = muted;
    theme.background = dark;
    theme.surface = darker;
    theme.primary = green;
    theme.secondary = muted;
    theme.accent = green;
    theme.roundness = 0.f;
    theme.segments = 4;
    context.set_theme(theme);
    context.scaling_mode = ScalingMode::Proportional;
    UIStylingDefaults::get().set_grid_snapping(false);
    UIStylingDefaults::get().set_default_font("AtkinsonMock", pixels(17.f * scale));

    if (!scene_loaded) {
      scene_loaded = true;
      scene = afterhours::load_texture(afterhours::files::get_resource_path(
                                      "images", "sports_settings/scene.png")
                                      .string()
                                      .c_str());
      afterhours::set_texture_filter(scene, raylib::TEXTURE_FILTER_BILINEAR);
    }
    auto root =
        div(context, mk(entity),
            box(scale, 0, 0, 1280, 720)
                .with_absolute_position((screen_w - 1280 * scale) / 2, (screen_h - 720 * scale) / 2)
                .with_on_draw_bg([this](RectangleType r) {
                  if (scene.id)
                    afterhours::draw_texture_pro(
                        scene, {0, 0, (float)scene.width, (float)scene.height},
                        r, {0, 0}, 0, raylib::WHITE);
                  afterhours::draw_rectangle_gradient_h(
                      r, afterhours::Color{24, 44, 57, 220},
                      afterhours::Color{27, 53, 71, 185});
                })
                .with_debug_name("sports_root"));
    if (afterhours::input::is_key_pressed(raylib::KEY_ESCAPE))
      settings_open = !settings_open;
    if (!settings_open) {
      div(context, mk(root.ent()),
          box(scale, 390, 250, 500, 70)
              .with_label("Settings closed")
              .with_font("AtkinsonMock", pixels(24.f * scale))
              .with_custom_text_color(white)
              .with_alignment(TextAlignment::Center));
      if (button(context, mk(root.ent()),
                 box(scale, 490, 355, 300, 60)
                     .with_label("Return to settings")
                     .with_custom_background(green)
                     .with_custom_text_color(green_dark)
                     .with_font("AtkinsonMock", pixels(18.f * scale))
                     .with_alignment(TextAlignment::Center)
                     .with_debug_name("sports_reopen")))
        settings_open = true;
      return;
    }

    div(context, mk(root.ent()),
        box(scale, 0, 0, 1280, 50)
            .with_custom_background(darker)
            .with_debug_name("sports_tabs"));
    const auto bumper = [&](int id, float x, float w, const std::string &key) {
      div(context, mk(root.ent(), id), box(scale, x, 18, w, 14)
          .with_label(key)
          .with_custom_background(afterhours::Color{232, 241, 243, 255})
          .with_font("ArchivoMockBold", pixels(9.f * scale))
          .with_custom_text_color(afterhours::Color{33, 49, 59, 255})
          .with_alignment(TextAlignment::Center)
          .with_corner_radius(3 * scale).with_ignore_pointer_events());
    };
    bumper(10, 69, 19, "LB");
    bumper(11, 474, 20, "RB");
    // Text-hugging tabs with 25px gaps, measured from Archivo bold at 15px.
    const std::array<float, 4> tab_x{113, 219, 292, 367};
    const std::array<float, 4> tab_w{81, 48, 50, 82};
    for (size_t i = 0; i < tabs.size(); ++i) {
      const bool active = i == active_tab;
      if (button(context, mk(root.ent(), 20 + static_cast<int>(i)),
                 box(scale, tab_x[i], 0, tab_w[i], 50)
                     .with_label(tabs[i])
                     .with_custom_background(afterhours::Color{0, 0, 0, 0})
                     .with_font("ArchivoMockBold", pixels(15.f * scale))
                     .with_letter_spacing(0)
                     .with_custom_text_color(active ? afterhours::Color{95, 255, 162, 255} : muted)
                     .with_alignment(TextAlignment::Center)
                     .with_debug_name("sports_tab_" + std::to_string(i)))) {
        active_tab = i;
        selected_row = 0;
        status = tabs[i];
      }
      if (active) {
        div(context, mk(root.ent(), 30 + static_cast<int>(i)),
            box(scale, tab_x[i] - 5, 46, tab_w[i] + 10, 4)
                .with_on_draw_bg([scale](RectangleType r) {
                  draw_stripes(r, false, 23, 17, 3,
                               afterhours::Color{88, 239, 160, 255},
                               afterhours::Color{61, 162, 126, 255}, scale);
                })
                .with_ignore_pointer_events());
      }
    }

    div(context, mk(root.ent()),
        box(scale, 34, 128, 572, 510).with_debug_name("sports_settings"));
    div(context, mk(root.ent()),
        box(scale, 34, 128, 300, 20)
            .with_label(heading())
            .with_font("ArchivoMockBold", pixels(15.f * scale))
            .with_letter_spacing(0)
            .with_custom_text_color(white)
            .with_debug_name("sports_heading"));

    for (size_t i = 0; i < current.size(); ++i) {
      auto &row = current[i];
      const bool active = i == selected_row;
      const float y = 157.f + static_cast<float>(i) * 40.f;
      if (button(context, mk(root.ent(), 200 + static_cast<int>(i)),
                 box(scale, 34, y, 559, 39)
                     .with_label("")
                     .with_custom_background(
                         active ? afterhours::Color{88, 246, 160, 255} : afterhours::Color{0, 0, 0, 0})
                     .with_debug_name("sports_row_" + std::to_string(i)))) {
        selected_row = i;
        status = row.label;
      }
      if (active)
        div(context, mk(root.ent(), 250 + static_cast<int>(i)), box(scale, 34, y, 246, 39)
            .with_custom_background(afterhours::Color{73, 193, 129, 255}).with_ignore_pointer_events());
      div(context, mk(root.ent(), 300 + static_cast<int>(i)),
          box(scale, 46, y, 239, 39)
              .with_label(row.label)
              .with_font("AtkinsonMock", pixels(17.f * scale))
              .with_custom_text_color(active ? green_dark : white)
              .with_alignment(TextAlignment::Left)
              .with_ignore_pointer_events());
      if (row.is_slider) {
        div(context, mk(root.ent(), 400 + static_cast<int>(i)),
            box(scale, 285, y, 53, 39)
                .with_label(value_for(row))
                .with_font("AtkinsonMock", pixels(17.f * scale))
                .with_custom_text_color(active ? green_dark : green)
                .with_alignment(TextAlignment::Left)
                .with_debug_name("sports_numeric_" + std::to_string(i)));
        float position = row.slider_value / 100.f;
        auto control =
            slider(context,
                   mk(root.ent(), 500 + static_cast<int>(active_tab * 20 + i)),
                   position,
                   box(scale, 338, y + 8, 227, 22)
                       .with_custom_background(afterhours::Color{0, 0, 0, 0})
                       .with_debug_name("sports_slider_" + std::to_string(i)),
                   SliderHandleValueLabelPosition::None);
        if (control) {
          row.slider_value = static_cast<int>(std::round(position * 100));
          selected_row = i;
        } else {
          for (auto id : control.ent().get<UIComponent>().children) {
            auto &child = UICollectionHolder::getEntityForIDEnforce(id);
            if (child.has<HasSliderState>())
              child.get<HasSliderState>().value = row.slider_value / 100.f;
          }
        }
        position = row.slider_value / 100.f;
        div(context, mk(root.ent(), 600 + static_cast<int>(i)),
            box(scale, 338, y + 8, 227, 22)
                .with_ignore_pointer_events()
                .with_on_draw_fg(
                    [position, active, scale](RectangleType r) {
                      // Solid green track end to end, dark on the active row,
                      // with the mock's small diamond thumb and sheared ends.
                      const auto color = active ? afterhours::Color{19, 59, 45, 255}
                                                : afterhours::Color{96, 249, 166, 255};
                      const float cy = r.y + r.height * .5f;
                      const float half = 1.5f * scale;
                      const float slant = 1.4f * scale;
                      afterhours::draw_triangle({r.x + slant, cy - half}, {r.x + r.width + slant, cy - half},
                                                {r.x + r.width - slant, cy + half}, color);
                      afterhours::draw_triangle({r.x + slant, cy - half}, {r.x + r.width - slant, cy + half},
                                                {r.x - slant, cy + half}, color);
                      const float x = r.x + 7 * scale + position * (r.width - 14 * scale);
                      afterhours::draw_poly({x, cy}, 4, 7 * scale, 0, color);
                    }));
      } else {
        auto value = button(context, mk(root.ent(), 700 + static_cast<int>(i)),
            box(scale, 285, y + 2, 258, 35).with_label(row.options[row.option_idx])
                .with_font("AtkinsonMock", pixels(17 * scale)).with_custom_text_color(active ? green_dark : green)
                .with_alignment(TextAlignment::Center).with_text_inset(0, 0)
                .with_on_draw_fg([count = row.options.size(), idx = row.option_idx, active, this, scale](RectangleType r) {
                  const float cy = r.y + r.height - 4 * scale;
                  const float total = (static_cast<float>(count) - 1) * 11 * scale;
                  float x = r.x + r.width / 2 - total / 2;
                  for (size_t d = 0; d < count; ++d) {
                    const auto color = d == idx
                        ? (active ? afterhours::Color{19, 59, 45, 255} : green)
                        : afterhours::Color{189, 212, 234, 255};
                    afterhours::draw_poly({x, cy}, 4, 3 * scale, 0, color);
                    x += 11 * scale;
                  }
                }).with_debug_name("sports_value_" + std::to_string(i)));
        value.ent().get<HasLabel>().alignment = TextAlignment::Center;
        value.ent().get<HasLabel>().text_y_offset = -5 * scale;
        if (value) {
          selected_row = i;
          row.option_idx = (row.option_idx + 1) % row.options.size();
          status = row.label;
        }
      }
    }
    div(context, mk(root.ent()),
        box(scale, 600, 124, 6, 498)
            .with_custom_background(afterhours::Color{159, 174, 189, 96})
            .with_on_draw_fg([scale](RectangleType r) {
              draw_stripes({r.x, r.y, r.width, 265 * scale}, true, 19, 15, 6,
                           afterhours::Color{82, 239, 155, 255},
                           afterhours::Color{76, 156, 125, 255}, scale);
            })
            .with_ignore_pointer_events()
            .with_debug_name("sports_divider"));
    const auto &selected = current[selected_row];
    div(context, mk(root.ent()),
        box(scale, 684, 92, 530, 160).with_ignore_pointer_events()
            .with_debug_name("sports_help"));
    div(context, mk(root.ent()),
        box(scale, 684, 92, 530, 26)
            .with_label(selected.label)
            .with_font("AtkinsonMockBold", pixels(18.f * scale))
            .with_custom_text_color(white)
            .with_alignment(TextAlignment::Left)
            .with_ignore_pointer_events());
    const std::string description = description_for(selected);
    const float description_height =
        static_cast<float>(std::max<size_t>(
            afterhours::ui::wrap_text(description, 530 * scale, "AtkinsonMock",
                                      19 * scale).size(), 1)) * 27.55f;
    div(context, mk(root.ent()),
        box(scale, 684, 123, 530, description_height)
            .with_label(description)
            .with_font("AtkinsonMock", pixels(19.f * scale))
            .with_line_height(pixels(27.55f * scale))
            .with_custom_text_color(white)
            .with_text_overflow(TextOverflow::Wrap)
            .with_ignore_pointer_events());
    div(context, mk(root.ent()),
        box(scale, 684, 123 + description_height + 16, 530, 28)
            .with_label("Default value: " +
                        value_for(initial_settings[active_tab][selected_row]))
            .with_font("AtkinsonMock", pixels(19.f * scale))
            .with_custom_text_color(white)
            .with_ignore_pointer_events());

    div(context, mk(root.ent()),
        box(scale, 0, 673, 1280, 47)
            .with_custom_background(afterhours::Color{32, 45, 54, 255})
            .with_debug_name("sports_footer"));
    // Right-aligned prompts with circular key caps and 34px padding.
    const auto prompt = [&](int id, float x, float w, const std::string &key,
                            const std::string &caption, const std::string &name) {
      auto result = button(context, mk(root.ent(), id),
          box(scale, x, 682, w, 29).with_label(caption)
              .with_font("AtkinsonMock", pixels(18.f * scale))
              .with_custom_text_color(white)
              .with_alignment(TextAlignment::Left).with_text_inset(0, 0)
              .with_debug_name(name));
      result.ent().get<HasLabel>().text_x_offset = 22 * scale;
      div(context, mk(root.ent(), id + 10), box(scale, x, 688, 17, 17)
          .with_on_draw_bg([](RectangleType r) {
            afterhours::draw_circle_v({r.x + r.width / 2, r.y + r.height / 2},
                                      r.width / 2,
                                      afterhours::Color{242, 245, 246, 255});
          })
          .with_label(key)
          .with_font("ArchivoMockBold", pixels(12.f * scale))
          .with_custom_text_color(afterhours::Color{35, 49, 58, 255})
          .with_alignment(TextAlignment::Center).with_text_inset(0, 0)
          .with_ignore_pointer_events());
      return static_cast<bool>(result);
    };
    if (prompt(900, 1004, 162, "Y", "Reset to default", "sports_reset")) {
      reset_current();
    }
    if (prompt(901, 1183, 63, "B", "Back", "sports_back")) {
      status = "Back";
      settings_open = false;
    }

  }
};

REGISTER_EXAMPLE_SCREEN(sports_settings, "Game Mockups",
                        "Sports game settings (Rematch style)",
                        SportsSettingsScreen)
