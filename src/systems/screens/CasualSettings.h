#pragma once

#include "../../external.h"
#include "../../input_mapping.h"
#include "../ExampleScreenRegistry.h"
#include <afterhours/ah.h>
#include <afterhours/src/plugins/files.h>
#include <afterhours/src/plugins/modal.h>
#include <algorithm>
#include <array>
#include <string>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

struct CasualSettingsScreen : ScreenSystem<UIContext<InputAction>> {
  enum class Dialog { About, Language, Credits, Support, Terms, Progress };
  struct Progress { int level; int coins; };
  bool music_on = true, sound_on = true, vibrate_on = false;
  bool notifications_on = false, settings_open = true, dialog_open = false;
  bool focus_dialog = false;
  Dialog dialog = Dialog::About;
  size_t language = 0, pending_language = 0;
  int help_topic = 0;
  Progress progress{12, 1000}, saved_progress{8, 650};
  std::string status, shown_status;
  float status_time = 0;
  std::array<raylib::Texture2D, 11> art{};
  bool loaded = false;
  static constexpr std::array<const char *, 3> languages{"English", "Spanish", "French"};
  const afterhours::Color cream{255, 248, 230, 255};
  const afterhours::Color brown{137, 85, 62, 255};
  const afterhours::Color muted{163, 104, 77, 255};

  void load() {
    if (loaded) return;
    constexpr std::array<const char *, 11> names{
        "forest", "board", "pill_blue", "music_on", "music_off",
        "sound_on", "sound_off", "vibration_on", "vibration_off", "close",
        "wifi"};
    for (size_t i = 0; i < names.size(); ++i) {
      art[i] = afterhours::load_texture(afterhours::files::get_resource_path(
          "images", std::string(i == 2 ? "casual_settings/" : "mobile_settings/") + names[i] + ".png").string().c_str());
      afterhours::set_texture_filter(art[i], raylib::TEXTURE_FILTER_BILINEAR);
    }
    loaded = true;
  }

  void open(Dialog next) {
    dialog = next;
    dialog_open = true;
    focus_dialog = true;
    pending_language = language;
    help_topic = 0;
    status.clear();
  }

  static void paint(raylib::Texture2D texture, RectangleType r) {
    afterhours::draw_texture_pro(texture,
        {0, 0, static_cast<float>(texture.width), static_cast<float>(texture.height)},
        r, {0, 0}, 0, raylib::WHITE);
  }

  ComponentConfig box(float scale, float x, float y, float w, float h) const {
    return ComponentConfig{}.with_size({pixels(w * scale), pixels(h * scale)})
        .with_absolute_position(x * scale, y * scale).with_corner_radius(0)
        .with_background(Theme::Usage::None);
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float dt) override {
    load();
    const float scale = std::min(context.screen_height / 720.f, context.screen_width / 1280.f);
    Theme theme;
    theme.font = brown;
    theme.darkfont = cream;
    theme.font_muted = muted;
    theme.background = {46, 102, 76, 255};
    theme.surface = {250, 222, 178, 255};
    theme.primary = {34, 161, 215, 255};
    theme.accent = {75, 213, 6, 255};
    theme.corner_radius = 18;
    theme.roundness = 0;
    context.set_theme(theme);
    context.scaling_mode = ScalingMode::Proportional;
    UIStylingDefaults::get().set_default_font("FredokaMockBold", pixels(23 * scale));

    if (!dialog_open && context.pressed(InputAction::MenuBack))
      settings_open = !settings_open;

    if (status != shown_status) { shown_status = status; status_time = 2.f; }
    status_time = std::max(0.f, status_time - dt);
    auto canvas = div(context, mk(entity, 0), ComponentConfig{}
        .with_size({pixels(context.screen_width), pixels(context.screen_height)})
        .with_corner_radius(0).with_debug_name("casual_canvas")
        .with_on_draw_bg([texture = art[0]](RectangleType r) { paint(texture, r); }));
    auto root = div(context, mk(canvas.ent()), box(scale, 0, 0, 1280, 720)
        .with_absolute_position((context.screen_width - 1280 * scale) / 2,
                                (context.screen_height - 720 * scale) / 2)
        .with_debug_name("casual_root"));
    auto label = [&](afterhours::Entity &parent, int id, float x, float y,
                     float w, float h, const std::string &text, float size,
                     afterhours::Color color, const std::string &name = "", bool shadow = false,
                     TextAlignment align = TextAlignment::Center) {
      return div(context, mk(parent, id), box(scale, x, y, w, h).with_label(text)
          .with_font("FredokaMockBold", pixels(size * 1.25f * scale))
          .with_custom_text_color(color).with_alignment(align)
          .with_text_shadow(shadow ? brown : afterhours::Color{0, 0, 0, 0},
                            0, 1.5f * scale)
          .with_text_stroke(shadow ? brown : afterhours::Color{0, 0, 0, 0},
                            shadow ? scale : 0.f)
          .with_ignore_pointer_events().with_debug_name(name));
    };
    auto action = [&](afterhours::Entity &parent, int id, const std::string &text,
                      float x, float y, float w, float h, const std::string &name,
                      float size = 23.2f, int texture_index = 2,
                      const std::string &accessible = "", const std::string &state = "") {
      const auto texture = art[static_cast<size_t>(texture_index)];
      const float base_w = texture_index == 2 ? 400.f : texture_index == 9 ? 74.f : 119.f;
      const float base_h = texture_index == 2 ? 77.f : texture_index == 9 ? 74.f : 82.f;
      const float image_w = texture.width / 2.f, image_h = texture.height / 2.f;
      auto config = box(scale, x, y, w, h)
          .with_label(text).with_font("FredokaMockBold", pixels(size * 1.25f * scale))
          .with_custom_text_color(cream).with_alignment(TextAlignment::Center)
          .with_text_inset(4 * scale, 2 * scale).with_corner_radius(35 * scale)
          .with_text_shadow({67, 128, 144, 255}, 0, 1.5f * scale)
          .with_click_activation(ClickActivationMode::Release)
          .with_on_draw_bg([texture, base_w, base_h, image_w, image_h](RectangleType r) {
            const float sx = r.width / base_w, sy = r.height / base_h;
            paint(texture, {r.x - 8 * sx, r.y - 8 * sy, image_w * sx, image_h * sy});
          }).with_debug_name(name);
      if (!accessible.empty()) {
        // Icon-only controls carry their name and state here, since the
        // reference doesn't caption them.
        config.with_accessible_name(accessible)
            .with_accessible_value(state)
            .with_tooltip(state.empty() ? accessible : accessible + ": " + state, .8f);
      }
      return button(context, mk(parent, id), config);
    };

    // Behind-board status pills. While settings are open they sit under
    // the shade at 30% opacity, as the mock has them; closed, they read
    // at full strength over the forest.
    const auto behind_status = [&](bool dimmed) {
      auto hud = div(context, mk(root.ent()), box(scale, 0, 0, 1280, 720)
          .with_opacity(dimmed ? .3f : 1.f).with_ignore_pointer_events());
      const unsigned char alpha = dimmed ? 77 : 255;
      div(context, mk(hud.ent()), box(scale, 872, 32, 204, 52)
          .with_custom_background({255, 240, 207, 255}).with_corner_radius(26 * scale)
          .with_ignore_pointer_events()
          .with_on_draw_fg([scale, alpha](RectangleType r) {
            const float s = scale, cx = r.x + 34 * s, cy = r.y + r.height / 2;
            const afterhours::Color heart{230, 60, 80, alpha};
            afterhours::draw_circle_v({cx - 7 * s, cy - 4 * s}, 8 * s, heart);
            afterhours::draw_circle_v({cx + 7 * s, cy - 4 * s}, 8 * s, heart);
            afterhours::draw_triangle({cx - 14 * s, cy - 1 * s},
                                      {cx + 14 * s, cy - 1 * s},
                                      {cx, cy + 15 * s}, heart);
          }));
      label(hud.ent(), 3, 924, 36, 144, 44, "Unlimited", 23.2f, brown);
      div(context, mk(hud.ent()), box(scale, 1100, 32, 146, 52)
          .with_custom_background({255, 240, 207, 255}).with_corner_radius(26 * scale)
          .with_ignore_pointer_events()
          .with_on_draw_fg([scale, alpha](RectangleType r) {
            const raylib::Vector2 center{r.x + 27 * scale, r.y + r.height / 2};
            afterhours::draw_circle_v(center, 14 * scale, {244, 187, 50, alpha});
            afterhours::draw_circle_lines_v(center, 11 * scale, {165, 108, 31, alpha});
            afterhours::draw_line_ex({center.x, center.y - 7 * scale},
                                     {center.x, center.y + 7 * scale},
                                     3 * scale, {255, 231, 132, alpha});
          }));
      label(hud.ent(), 2, 1144, 36, 98, 44, std::to_string(progress.coins) + " +",
            23.2f, brown, "casual_coins");
    };
    if (settings_open) {
      behind_status(true);
      div(context, mk(root.ent()), box(scale, 0, 0, 1280, 720)
          .with_custom_background({6, 22, 12, 194}).with_ignore_pointer_events());
      auto board = div(context, mk(root.ent()), box(scale, 170, 46, 940, 627)
          .with_debug_name("casual_board")
          .with_on_draw_bg([texture = art[1], scale](RectangleType r) {
            paint(texture, {r.x - scale, r.y - scale, 942 * scale, 640 * scale});
          }));
      // Label and action sizes pass through a 1.25 multiplier, so the
      // values below are the mock's sizes divided by it.
      label(board.ent(), 1, 0, 13, 940, 80, "SETTINGS", 44, cream, "casual_title", true);
      // The mock's grid: 400px columns, 77px pills, rows at 176/284/387/490
      // on screen. The cream below the last row stays empty.
      const std::array<bool *, 3> values{&music_on, &sound_on, &vibrate_on};
      constexpr std::array<const char *, 3> names{"Music", "Sound", "Vibration"};
      constexpr std::array<const char *, 3> ids{"casual_music", "casual_sound", "casual_vibration"};
      for (size_t i = 0; i < values.size(); ++i) {
        if (action(board.ent(), 10 + static_cast<int>(i), "", 56 + 138.f * i, 130,
                   119, 82, ids[i], 20,
                   3 + static_cast<int>(i) * 2 + (*values[i] ? 0 : 1),
                   names[i], *values[i] ? "On" : "Off")) {
          *values[i] = !*values[i];
          status = std::string(names[i]) + (*values[i] ? " on" : " off");
        }
      }
      if (action(board.ent(), 20, "", 484, 132.5f, 400, 77, "casual_progress", 23.2f, 2,
                 "Save/Load Progress")) open(Dialog::Progress);
      label(board.ent(), 40, 548, 139, 196, 64, "SAVE/LOAD\nPROGRESS", 23.2f, cream);
      div(context, mk(board.ent(), 41), box(scale, 771, 146, 51, 51)
          .with_ignore_pointer_events().with_debug_name("casual_progress_badge")
          .with_on_draw_bg([texture = art[10]](RectangleType r) {
            paint(texture, {r.x - 8 * r.width / 51, r.y - 8 * r.height / 51,
                            r.width * 67 / 51, r.height * 75 / 51});
          }));
      if (action(board.ent(), 21,
                 notifications_on ? "NOTIFICATIONS: ON" : "NOTIFICATIONS: OFF",
                 56, 238, 400, 77, "casual_notifications", 20.8f)) {
        notifications_on = !notifications_on;
        status = notifications_on ? "Notifications enabled" : "Notifications disabled";
      }
      if (action(board.ent(), 22, "CREDITS", 484, 238, 400, 77, "casual_credits"))
        open(Dialog::Credits);
      if (action(board.ent(), 23, "LANGUAGE", 56, 341, 400, 77, "casual_language"))
        open(Dialog::Language);
      if (action(board.ent(), 24, "SUPPORT", 484, 341, 400, 77, "casual_support"))
        open(Dialog::Support);
      if (button(context, mk(board.ent()), box(scale, 56, 444, 400, 77)
          .with_custom_hover_bg({255, 237, 199, 70}).with_corner_radius(12 * scale)
          .with_click_activation(ClickActivationMode::Release)
          .with_accessible_name("About this build")
          .with_debug_name("casual_about"))) open(Dialog::About);
      constexpr std::array<const char *, 3> metadata{
          "15555-1-114203-20-10200-01", "Version 1.11.0.12346",
          "Player ID: 281676956389"};
      for (int i = 0; i < 3; ++i)
        label(board.ent(), 70 + i, 56, 445 + i * 25.f, 400, 25, metadata[i],
              14.4f, muted, "casual_metadata_" + std::to_string(i));
      if (action(board.ent(), 25, "TERMS AND PRIVACY", 484, 444, 400, 77, "casual_terms"))
        open(Dialog::Terms);
      // Feedback appears in the empty cream for a couple of seconds
      // instead of living on the board permanently.
      if (!status.empty() && status_time > 0)
        label(board.ent(), 30, 170, 548, 600, 30, status, 16, brown, "casual_status");
      if (action(root.ent(), 50, "", 1051, 105, 74, 74, "casual_close", 20, 9,
                 "Close settings")) settings_open = false;
    } else {
      label(root.ent(), 60, 340, 230, 600, 70, "Ready for another adventure?", 36, cream);
      label(root.ent(), 61, 340, 315, 600, 50,
            "Level " + std::to_string(progress.level) + "  /  " + std::to_string(progress.coins) + " coins",
            28, cream, "casual_progress_summary");
      if (action(root.ent(), 62, "SETTINGS", 440, 414, 400, 77, "casual_reopen"))
        settings_open = true;
      behind_status(false);
    }
    div(context, mk(root.ent()), box(scale, 210, 698, 860, 4)
        .with_custom_background({255, 255, 255, 161}).with_corner_radius(2 * scale)
        .with_ignore_pointer_events().with_debug_name("casual_home_indicator"));

    constexpr std::array<const char *, 6> titles{
        "About", "Language", "Credits", "Support", "Terms and privacy", "Save / load progress"};
    auto modal = afterhours::modal(context, mk(entity), dialog_open,
        afterhours::ModalConfig{}.with_size(pixels(650 * scale), pixels(440 * scale))
            .with_show_close_button(false).with_closed_by(afterhours::ClosedBy::CloseRequest));
    if (!modal) return;
    modal.cmp().set_desired_padding(pixels(0), Axis::X)
        .set_desired_padding(pixels(0), Axis::Y);
    auto &panel = modal.ent();
    label(panel, 10, 25, 17, 600, 55, titles[static_cast<size_t>(dialog)], 30, brown, "casual_dialog_title");
    auto body = [&](int id, const std::string &text, float y, float height) {
      div(context, mk(panel, id), box(scale, 34, y, 582, height).with_label(text)
          .with_font("Fredoka", pixels(23 * scale)).with_custom_text_color(brown)
          .with_text_overflow(TextOverflow::Wrap).with_alignment(TextAlignment::Center)
          .with_ignore_pointer_events().with_debug_name("casual_dialog_body_" + std::to_string(id)));
    };
    auto modal_action = [&](int id, const std::string &text, float x, float y,
                            float w, const std::string &name) {
      auto result = action(panel, id, text, x, y, w, 52, name, 20);
      if (focus_dialog) { context.set_focus(result.ent().id); focus_dialog = false; }
      return static_cast<bool>(result);
    };
    if (dialog == Dialog::Language) {
      body(11, "Choose your preferred language.", 81, 40);
      for (size_t i = 0; i < languages.size(); ++i)
        if (modal_action(20 + static_cast<int>(i), std::string(pending_language == i ? "> " : "") + languages[i],
                         35 + i * 198.f, 144, 185, "casual_language_" + std::to_string(i)))
          pending_language = i;
      body(12, std::string("Selected: ") + languages[pending_language], 218, 40);
      if (modal_action(30, "APPLY", 335, 348, 280, "casual_language_apply")) {
        language = pending_language;
        status = std::string("Language: ") + languages[language];
        dialog_open = false;
      }
      if (modal_action(31, "CANCEL", 35, 348, 280, "casual_dialog_close")) dialog_open = false;
    } else if (dialog == Dialog::Progress) {
      body(11, "Current progress: level " + std::to_string(progress.level) + " / " +
                   std::to_string(progress.coins) + " coins\nSaved progress: level " +
                   std::to_string(saved_progress.level) + " / " + std::to_string(saved_progress.coins) + " coins",
           83, 100);
      if (modal_action(20, "SAVE PROGRESS", 35, 204, 280, "casual_save")) {
        saved_progress = progress;
        status = "Progress saved: level " + std::to_string(progress.level);
      }
      if (modal_action(21, "LOAD PROGRESS", 335, 204, 280, "casual_load")) {
        progress = saved_progress;
        status = "Progress loaded: level " + std::to_string(progress.level);
      }
      body(12, status, 273, 36);
      if (modal_action(31, "DONE", 185, 348, 280, "casual_dialog_close")) dialog_open = false;
    } else if (dialog == Dialog::Support) {
      constexpr std::array<const char *, 3> help{
          "How can we help? Choose a topic below.",
          "Audio: open Settings and choose the music or speaker button. Green means on; gray means off. Hover a button to see its name and state.",
          "Progress: Save Progress stores your current level and coins. Load Progress restores the last saved slot."};
      body(11, help[static_cast<size_t>(help_topic)], 83, 132);
      if (modal_action(20, "AUDIO HELP", 35, 234, 280, "casual_help_audio")) help_topic = 1;
      if (modal_action(21, "SAVE HELP", 335, 234, 280, "casual_help_save")) help_topic = 2;
      if (modal_action(31, "CLOSE", 185, 348, 280, "casual_dialog_close")) dialog_open = false;
    } else {
      const std::string content = dialog == Dialog::About
          ? "Build: 15555-1-114203-20-10200-01\nVersion: 1.11.0.12346\nPlayer ID: 281676956389\nLanguage: " + std::string(languages[language])
          : dialog == Dialog::Credits
          ? "Made with afterhours\nInterface and artwork: wm_afterhours\nFredoka typeface: The Fredoka Project Authors\nThank you for playing!"
          : "Your privacy\nYour preferences and progress last for this demo session. No account, advertising or cloud sync is used.\nUse Save / Load Progress to manage your saved game.";
      body(11, content, 86, 225);
      if (modal_action(31, "CLOSE", 185, 348, 280, "casual_dialog_close")) dialog_open = false;
    }
  }
};

REGISTER_EXAMPLE_SCREEN(casual_settings, "Game Mockups",
                        "Casual mobile settings with local progress and preferences",
                        CasualSettingsScreen)
