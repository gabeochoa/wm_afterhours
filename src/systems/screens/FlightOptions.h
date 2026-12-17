#pragma once

#include "../../external.h"
#include "../../input_mapping.h"
#include "../ExampleScreenRegistry.h"
#include <afterhours/ah.h>
#include <afterhours/src/plugins/files.h>
#include <array>
#include <string>
#include <vector>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

struct FlightOptionsScreen : ScreenSystem<UIContext<InputAction>> {
  struct Option {
    std::string name;
    std::vector<std::string> values;
    std::string help;
    size_t value = 0;
    size_t saved = 0;
    bool unavailable = false;
  };
  struct Category { std::string name; std::vector<Option> options; };
  std::array<Category, 9> categories{{
      {"FLIGHT SYSTEM", {
          {"Control Type", {"Standard", "Expert"}, "Choose between standard or expert control schemes."},
          {"High-G Turn Settings", {"Standard", "Hold", "Toggle"}, "Choose how the high-G turn command is activated."},
          {"Reduced Collision Damage", {"Off", "On"}, "Reduce damage from collisions with terrain and aircraft."},
          {"Vibration", {"Unavailable"}, "Vibration requires a compatible controller.", 0, 0, true}}},
      {"CONTROLS", {
          {"Controller Preset", {"Type A", "Type B", "Type C"}, "Choose the controller button layout."},
          {"Button Assignment", {"Default", "Southpaw"}, "Swap the movement and camera stick assignments."},
          {"Vibration", {"Unavailable"}, "Vibration requires a compatible controller.", 0, 0, true}}},
      {"KEYBOARD", {
          {"Keyboard Bindings", {"WASD", "Arrow keys"}, "Choose the keys used for pitch and roll."},
          {"Restore Defaults", {}, "Restore the default keyboard bindings."}}},
      {"MOUSE", {
          {"Sensitivity", {"Low", "Medium", "High"}, "Adjust how quickly mouse movement changes the view.", 1, 1},
          {"Invert Y-Axis", {"Off", "On"}, "Reverse the vertical mouse axis."}}},
      {"FLIGHT STICK", {
          {"Axis Assignment", {"Standard", "Reversed"}, "Choose the preferred pitch axis for a flight stick."},
          {"Dead Zone", {"5%", "10%", "15%"}, "Ignore small movements around the center of the stick.", 1, 1}}},
      {"DISPLAY", {
          {"HUD Display", {"On", "Off"}, "Show or hide flight instruments and targeting information."},
          {"Brightness", {"40%", "50%", "60%", "70%"}, "Set the preferred display brightness.", 1, 1}}},
      {"GRAPHICS", {
          {"Resolution", {"1280 x 720", "1920 x 1080", "2560 x 1440"}, "Choose the preferred game rendering resolution.", 1, 1},
          {"Texture Quality", {"Low", "Medium", "High"}, "Choose texture detail. Higher quality uses more memory.", 2, 2},
          {"Frame Rate", {"30 FPS", "60 FPS", "120 FPS", "Unlimited"}, "Choose the preferred frame rate limit.", 1, 1}}},
      {"SOUND", {
          {"Master Volume", {"0%", "25%", "50%", "75%", "100%"}, "Set the overall audio level.", 4, 4},
          {"Music", {"0%", "25%", "50%", "75%", "100%"}, "Set the background music level.", 3, 3},
          {"Voice", {"0%", "25%", "50%", "75%", "100%"}, "Set the radio and dialogue level.", 4, 4}}},
      {"LANGUAGE", {
          {"Voice Language", {"English", "Japanese"}, "Choose the preferred voice language."},
          {"Text Language", {"English", "Spanish", "French"}, "Choose the preferred text language."}}},
  }};
  size_t active_tab = 0, selected_option = 0;
  bool editing = false, options_open = true, loaded = false;
  int focus_category = -1, focus_option = -1;
  std::string status;
  raylib::Texture2D airspace{};
  const afterhours::Color cyan{155, 223, 255, 255};
  const afterhours::Color bright{228, 249, 255, 255};
  const afterhours::Color gold{255, 244, 192, 255};
  const afterhours::Color muted{154, 184, 205, 255};
  // No blurred text shadow in afterhours, so the original's bloom is a
  // translucent cyan text stroke (#3d9ced in the mock).
  const afterhours::Color bloom{61, 156, 237, 60};

  void load() {
    if (loaded) return;
    airspace = afterhours::load_texture(afterhours::files::get_resource_path(
        "images", "flight_options/airspace.png").string().c_str());
    afterhours::set_texture_filter(airspace, raylib::TEXTURE_FILTER_BILINEAR);
    loaded = true;
  }
  static void paint(raylib::Texture2D texture, RectangleType r) {
    afterhours::draw_texture_pro(texture, {0, 0, static_cast<float>(texture.width),
        static_cast<float>(texture.height)}, r, {0, 0}, 0, raylib::WHITE);
  }
  void save() {
    for (auto &category : categories)
      for (auto &option : category.options) option.saved = option.value;
    status = "Settings applied";
  }
  void restore() {
    for (auto &category : categories)
      for (auto &option : category.options) option.value = option.saved;
    status = "Unapplied changes discarded";
  }
  void choose_category(size_t i) {
    active_tab = i;
    selected_option = 0;
    editing = false;
    status.clear();
  }
  void step(int direction) {
    auto &option = categories[active_tab].options[selected_option];
    if (option.unavailable || option.values.empty()) return;
    option.value = (option.value + option.values.size() + direction) % option.values.size();
    status = "Changes pending";
  }
  ComponentConfig box(float scale, float x, float y, float w, float h) const {
    return ComponentConfig{}.with_size({pixels(w * scale), pixels(h * scale)})
        .with_absolute_position(x * scale, y * scale)
        .with_background(Theme::Usage::None).with_corner_radius(0);
  }

  void for_each_with(afterhours::Entity &entity, UIContext<InputAction> &context, float) override {
    load();
    const float scale = std::min(context.screen_height / 720.f, context.screen_width / 1280.f);
    Theme theme;
    theme.font = cyan;
    theme.darkfont = bright;
    theme.font_muted = muted;
    theme.background = {2, 9, 19, 255};
    theme.surface = {10, 35, 73, 255};
    theme.primary = {25, 67, 106, 255};
    theme.accent = gold;
    theme.corner_radius = 0;
    theme.roundness = 0;
    context.set_theme(theme);
    context.scaling_mode = ScalingMode::Proportional;

    if (context.pressed(InputAction::MenuBack)) {
      if (!options_open) { options_open = true; status.clear(); }
      else if (editing) { editing = false; focus_category = static_cast<int>(active_tab); }
      else { restore(); options_open = false; }
    }
    if (options_open) {
      int direction = context.pressed(InputAction::WidgetDown) ? 1 :
                      context.pressed(InputAction::WidgetUp) ? -1 : 0;
      if (direction && !editing) {
        choose_category((active_tab + categories.size() + direction) % categories.size());
        focus_category = static_cast<int>(active_tab);
      } else if (direction && editing) {
        const auto &rows = categories[active_tab].options;
        do { selected_option = (selected_option + rows.size() + direction) % rows.size(); }
        while (rows[selected_option].unavailable || rows[selected_option].values.empty());
        focus_option = static_cast<int>(selected_option);
      }
      if (editing) {
        if (context.pressed(InputAction::WidgetRight)) step(1);
        if (context.pressed(InputAction::WidgetLeft)) step(-1);
      } else if (context.pressed(InputAction::WidgetRight)) {
        const auto &rows = categories[active_tab].options;
        if (rows[selected_option].unavailable || rows[selected_option].values.empty())
          selected_option = 0;
        editing = true;
        focus_option = static_cast<int>(selected_option);
      }
    }

    auto root = div(context, mk(entity, 0), ComponentConfig{}
        .with_size({pixels(context.screen_width), pixels(context.screen_height)}).with_corner_radius(0)
        .with_debug_name("flight_root")
        .with_on_draw_bg([texture = airspace, scale](RectangleType r) {
          paint(texture, r);
          afterhours::draw_rectangle(r, afterhours::Color{1, 5, 14, 40});
          const auto glow = [=](float cx, float cy, float radius, afterhours::Color inner) {
            afterhours::draw_circle_gradient(
                static_cast<int>(r.x + r.width * cx), static_cast<int>(r.y + r.height * cy),
                radius * scale, inner, afterhours::Color{inner.r, inner.g, inner.b, 0});
          };
          // The mock's two radial washes: #133966 at 4%/30%, #0a2349 at
          // 45%/70%, kept translucent so the airspace texture still reads.
          glow(.04f, .30f, 470, afterhours::Color{19, 57, 102, 150});
          glow(.45f, .70f, 400, afterhours::Color{10, 35, 73, 100});
          glow(.84f, .28f, 460, afterhours::Color{42, 82, 138, 30});
          glow(.72f, .12f, 280, afterhours::Color{52, 96, 146, 22});
          glow(.55f, .88f, 380, afterhours::Color{36, 74, 124, 22});
          glow(.66f, .52f, 90, afterhours::Color{90, 140, 190, 24});
          glow(.80f, .66f, 64, afterhours::Color{90, 140, 190, 19});
          glow(.58f, .18f, 70, afterhours::Color{90, 140, 190, 17});
          glow(.92f, .44f, 56, afterhours::Color{90, 140, 190, 17});
          const auto dark = afterhours::Color{0, 2, 8, 0};
          const auto shade = afterhours::Color{0, 2, 8, 70};
          afterhours::draw_rectangle_gradient_v({r.x, r.y, r.width, r.height * .16f}, shade, dark);
          afterhours::draw_rectangle_gradient_v({r.x, r.y + r.height * .84f, r.width, r.height * .16f}, dark, shade);
          afterhours::draw_rectangle_gradient_h({r.x + r.width * .86f, r.y, r.width * .14f, r.height}, dark, shade);
        }));
    auto content = div(context, mk(root.ent()), ComponentConfig{}
        .with_size({pixels(1280 * scale), pixels(720 * scale)})
        .with_absolute_position((context.screen_width - 1280 * scale) / 2,
                                (context.screen_height - 720 * scale) / 2)
        .with_background(Theme::Usage::None).with_corner_radius(0)
        .with_on_draw_bg([scale](RectangleType r) {
          // The mock's dot grid, faint 136px rules, and wire paths, in
          // design pixels so they stay aligned with the menu when the
          // content letterboxes. The paired nav verticals live on the
          // flight_navigation div instead.
          const auto point = [&](float x, float y) {
            return Vector2Type{r.x + x * scale, r.y + y * scale};
          };
          const afterhours::Color grid{66, 128, 160, 12};
          for (float x = 136; x < 1280; x += 136)
            afterhours::draw_line_ex(point(x, 0), point(x, 720), 1.f, grid);
          for (float y = 136; y < 720; y += 136)
            afterhours::draw_line_ex(point(0, y), point(1280, y), 1.f, grid);
          for (float x = 0; x <= 1280; x += 68)
            for (float y = 0; y <= 720; y += 68)
              afterhours::draw_circle_v(point(x, y), 1.f * scale,
                                        afterhours::Color{135, 198, 240, 30});
          const auto wires = [&](const float (*segments)[4], size_t count,
                                 afterhours::Color color) {
            for (size_t i = 0; i < count; ++i)
              afterhours::draw_line_ex(point(segments[i][0], segments[i][1]),
                                       point(segments[i][2], segments[i][3]),
                                       std::max(1.f, .7f * scale), color);
          };
          static const float strong[][4] = {
              {125, 0, 380, 181},   {0, 110, 333, 236},  {0, 162, 500, 162},
              {234, 94, 234, 625},  {234, 625, 90, 720}, {234, 200, 334, 245},
              {334, 245, 334, 288}, {334, 288, 382, 302}, {0, 612, 216, 525},
              {216, 525, 216, 202}, {270, 221, 270, 278}, {270, 278, 319, 291},
              {1280, 295, 835, 295}, {835, 295, 835, 428}, {835, 428, 937, 428}};
          static const float faint[][4] = {{233, 360, 748, 360},
                                           {102, 704, 300, 545}};
          wires(strong, sizeof(strong) / sizeof(strong[0]),
                afterhours::Color{127, 208, 250, 153});
          wires(faint, sizeof(faint) / sizeof(faint[0]),
                afterhours::Color{127, 208, 250, 61});
        }));
    const auto label = [&](int id, const std::string &text, float x, float y, float w, float h,
                           float size, afterhours::Color color, const std::string &name = "", bool bold = false) {
      return div(context, mk(content.ent(), id), box(scale, x, y, w, h).with_label(text)
          .with_font(bold ? "ArchivoMockBold" : "ArchivoMock", pixels(size * scale))
          .with_custom_text_color(color).with_text_stroke(bloom, 1.5f * scale)
          .with_alignment(TextAlignment::Left).with_text_inset(0, 0)
          .with_text_overflow(TextOverflow::Wrap).with_ignore_pointer_events().with_debug_name(name));
    };
    const auto action = [&](int id, const std::string &text, float x, float y, float w, float h,
                            float size, const std::string &name, bool disabled = false,
                            afterhours::Color color = afterhours::Color{155, 223, 255, 255}) {
      return button(context, mk(content.ent(), id), box(scale, x, y, w, h).with_label(text)
          .with_font("ArchivoMock", pixels(size * scale)).with_custom_text_color(color)
          .with_text_stroke(bloom, 1.5f * scale)
          .with_alignment(TextAlignment::Left).with_text_inset(0, 0)
          .with_disabled(disabled).with_click_activation(ClickActivationMode::Release).with_debug_name(name));
    };
    label(1, "OPTIONS", 135, 63, 380, 32, 27, cyan, "flight_title");
    if (!options_open) {
      label(2, "OPTIONS CLOSED", 153, 180, 590, 32, 24, bright);
      label(3, status, 153, 226, 590, 24, 18, cyan, "flight_status");
      if (action(4, "RETURN TO OPTIONS", 153, 272, 260, 30, 20, "flight_reopen")) {
        options_open = true;
        editing = false;
        status.clear();
      }
      return;
    }
    div(context, mk(content.ent()), box(scale, 125, 0, 6, 720)
        .with_on_draw_bg([scale](RectangleType r) {
          const afterhours::Color wire{127, 208, 250, 153};
          const float thickness = std::max(1.f, .7f * scale);
          afterhours::draw_rectangle({r.x, r.y, thickness, r.height}, wire);
          afterhours::draw_rectangle({r.x + 5 * scale, r.y, thickness, r.height}, wire);
        }).with_ignore_pointer_events()
        .with_debug_name("flight_navigation"));
    const auto category_y = [](size_t i) {
      return 143.f + static_cast<float>(i) * 27;
    };
    const float glow_y = category_y(active_tab);
    // Active state is only the mock's fading gradient and 4x13 marker:
    // #d7b77c55 through #c5a77018 to transparent across the 320px nav.
    div(context, mk(content.ent()), box(scale, 128, glow_y, 320, 27)
        .with_on_draw_bg([scale](RectangleType glow) {
          const afterhours::Color middle{197, 167, 112, 24};
          afterhours::draw_rectangle_gradient_h(
              {glow.x, glow.y, glow.width / 2, glow.height},
              afterhours::Color{215, 183, 124, 85}, middle);
          afterhours::draw_rectangle_gradient_h(
              {glow.x + glow.width / 2, glow.y, glow.width / 2, glow.height},
              middle, afterhours::Color{197, 167, 112, 0});
          afterhours::draw_circle_gradient(
              static_cast<int>(glow.x + 2 * scale),
              static_cast<int>(glow.y + glow.height * .5f), 14.f * scale,
              afterhours::Color{221, 179, 107, 153},
              afterhours::Color{221, 179, 107, 0});
        }).with_ignore_pointer_events());
    div(context, mk(content.ent()), box(scale, 128, glow_y + 7, 4, 13)
        .with_custom_background(afterhours::Color{255, 242, 185, 255})
        .with_ignore_pointer_events());
    for (size_t i = 0; i < categories.size(); ++i) {
      auto category = action(20 + static_cast<int>(i), categories[i].name,
          128, category_y(i), 192, 27, 20, "flight_category_" + std::to_string(i),
          false, active_tab == i ? bright : cyan);
      category.ent().get<HasLabel>().text_x_offset = 25 * scale;
      if (category) choose_category(i);
      if (focus_category == static_cast<int>(i)) {
        context.set_focus(category.ent().id);
        focus_category = -1;
      }
    }
    auto &rows = categories[active_tab].options;
    // Small labels in the nav's shadow, as in the mock. The 26px pitch
    // keeps a usable hit area around 13px text, and selection only turns
    // the label gold. The value column stays because the controls work.
    for (size_t i = 0; i < rows.size(); ++i) {
      const float y = 226 + static_cast<float>(i) * 26;
      const bool selected = selected_option == i;
      auto option = action(40 + static_cast<int>(i), "", 329, y, 264, 26, 13,
          "flight_option_" + std::to_string(i), rows[i].unavailable);
      if (rows[i].unavailable) option.ent().removeComponent<HasClickListener>();
      label(110 + static_cast<int>(i), rows[i].name,
            333, y, 164, 26, 13, rows[i].unavailable ? muted : selected ? gold : cyan);
      label(120 + static_cast<int>(i), rows[i].values.empty() ? "Restore" : rows[i].values[rows[i].value],
            500, y, 93, 26, 13, muted, "flight_row_value_" + std::to_string(i));
      if (option && !rows[i].unavailable) {
        selected_option = i;
        if (rows[i].values.empty()) {
          rows[0].value = 0;
          selected_option = 0;
          editing = false;
          status = "Keyboard bindings restored to WASD";
        } else { editing = true; status.clear(); }
      }
      if (focus_option == static_cast<int>(i)) {
        context.set_focus(option.ent().id);
        focus_option = -1;
      }
    }
    const auto &option = rows[selected_option];
    // Edit-only detail: the reference has no standing selection block, so
    // the initial state stays sparse and every control returns on edit.
    if (editing) {
      label(60, "EDIT PREFERENCE", 329, 360, 220, 20, 15, muted);
      label(70, option.name, 329, 384, 168, 22, 16, bright, "flight_edit_name");
      label(71, option.values.empty() ? "Restore" : option.values[option.value], 500, 384, 140, 22, 16, gold, "flight_value");
      label(76, option.values.empty() ? "" : "Saved: " + option.values[option.saved], 329, 408, 168, 20, 15, cyan, "flight_saved_value");
      label(77, option.value == option.saved ? "Matches saved preference" : "Unapplied change", 500, 408, 190, 20, 15,
            option.value == option.saved ? muted : gold, "flight_pending");
      if (active_tab <= 1)
        label(130, "Vibration requires a compatible controller.", 329, 432, 360, 20, 15, muted);
      if (action(72, "<", 329, 460, 32, 28, 16, "flight_previous")) step(-1);
      if (action(73, ">", 365, 460, 32, 28, 16, "flight_next")) step(1);
      if (action(74, "APPLY", 405, 460, 70, 28, 15, "flight_apply")) save();
      if (action(75, "CANCEL CHANGES", 483, 460, 140, 28, 15, "flight_cancel")) {
        restore();
        editing = false;
      }
    }
    std::string browsing_help = "Select the in-flight system.";
    if (active_tab != 0) {
      std::string name = categories[active_tab].name;
      for (char &c : name)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
      browsing_help = "Configure " + name + " settings.";
    }
    label(80, editing ? option.help : browsing_help, 153, 531, 560, 24, 18, cyan, "flight_help");
    if (!status.empty()) label(81, status, 153, 497, 560, 22, 16, gold, "flight_status");
    const auto keycap = [&](int id, const std::string &key, float x, float width) {
      div(context, mk(content.ent(), id), box(scale, x, 659, width, 26).with_label(key)
          .with_font("ArchivoMock", pixels(11 * scale)).with_custom_text_color(bright)
          .with_alignment(TextAlignment::Center).with_border({165, 206, 251, 255}, scale)
          .with_corner_radius(3 * scale).with_ignore_pointer_events());
    };
    keycap(90, "Enter", 149, 36);
    keycap(91, "Esc", 240, 26);
    if (button(context, mk(content.ent(), 94), box(scale, 191, 659, 34, 26).with_label("OK")
          .with_font("ArchivoMock", pixels(19 * scale)).with_custom_text_color(bright)
          .with_text_stroke(bloom, 1.5f * scale)
          .with_alignment(TextAlignment::Left).with_text_inset(0, 0)
          .with_click_activation(ClickActivationMode::Release)
          .with_debug_name("flight_ok"))) {
      save();
      editing = false;
      options_open = false;
    }
    if (button(context, mk(content.ent(), 95), box(scale, 272, 659, 56, 26).with_label("BACK")
          .with_font("ArchivoMock", pixels(19 * scale)).with_custom_text_color(bright)
          .with_text_stroke(bloom, 1.5f * scale)
          .with_alignment(TextAlignment::Left).with_text_inset(0, 0)
          .with_click_activation(ClickActivationMode::Release)
          .with_debug_name("flight_back"))) {
      if (editing) editing = false;
      else { restore(); options_open = false; }
    }

  }
};

REGISTER_EXAMPLE_SCREEN(flight_options, "Game Mockups",
                        "Ace Combat style options with editable local preferences",
                        FlightOptionsScreen)
