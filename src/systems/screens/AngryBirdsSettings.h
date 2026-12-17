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

struct AngryBirdsSettingsScreen : ScreenSystem<UIContext<InputAction>> {
  enum struct AudioIcon { Music, Sound, Vibration };
  enum struct DetailPanel { None, Progress, Language, Credits, Support, Terms };

  size_t active_tab = 0;
  bool music_on = true;
  bool sound_on = true;
  bool vibration_on = false;
  bool notifications_off = true;
  bool settings_open = true;
  DetailPanel detail_panel = DetailPanel::None;
  int current_level = 12;
  int saved_level = 9;
  size_t language = 0, saved_language = 0;
  float layout_scale = 1.f;

  bool saved_music_on = true;
  bool saved_sound_on = true;
  bool saved_vibration_on = false;
  bool saved_notifications_off = true;
  std::string status_message;

  const afterhours::Color cream{255, 248, 225, 255};
  const afterhours::Color brown{111, 65, 44, 255};
  const afterhours::Color brown_muted{132, 78, 53, 255};
  const afterhours::Color green{75, 213, 6, 255};
  const afterhours::Color blue{34, 161, 215, 255};
  const afterhours::Color gray{148, 157, 139, 255};

  enum ArtIndex : size_t {
    Forest,
    Board,
    PillBlue,
    PillGreen,
    PillFooterBlue,
    PillFooterGreen,
    PillTabBlue,
    PillTabGreen,
    MusicOn,
    MusicOff,
    SoundOn,
    SoundOff,
    VibrationOn,
    VibrationOff,
    Close,
    Wifi,
    ArtCount,
  };

  std::array<raylib::Texture2D, ArtCount> art{};
  bool art_loaded = false;

  void load_art() {
    if (art_loaded)
      return;
    constexpr std::array<const char *, ArtCount> names{
        "forest",
        "board",
        "pill_blue",
        "pill_green",
        "pill_footer_blue",
        "pill_footer_green",
        "pill_tab_blue",
        "pill_tab_green",
        "music_on",
        "music_off",
        "sound_on",
        "sound_off",
        "vibration_on",
        "vibration_off",
        "close",
        "wifi",
    };
    for (size_t i = 0; i < names.size(); ++i) {
      const std::string path =
          afterhours::files::get_resource_path(
              "images", std::string(i <= Board || i >= MusicOn
                                        ? "mobile_settings/" : "angry_settings/") + names[i] + ".png")
              .string();
      art[i] = afterhours::load_texture(path.c_str());
      afterhours::set_texture_filter(art[i], raylib::TEXTURE_FILTER_BILINEAR);
    }
    art_loaded = true;
  }

  static void paint(raylib::Texture2D texture, RectangleType destination) {
    afterhours::draw_texture_pro(texture,
                           {0.f, 0.f, static_cast<float>(texture.width),
                            static_cast<float>(texture.height)},
                           destination, {0.f, 0.f}, 0.f, raylib::WHITE);
  }

  static void paint_plate(raylib::Texture2D texture, RectangleType r,
                          float base_width, float base_height) {
    const float sx = r.width / base_width;
    const float sy = r.height / base_height;
    paint(texture, {r.x - 8.f * sx, r.y - 8.f * sy,
                    static_cast<float>(texture.width) * 0.5f * sx,
                    static_cast<float>(texture.height) * 0.5f * sy});
  }

  ElementResult pill_button(UIContext<InputAction> &context,
                            afterhours::Entity &parent, int id,
                            const std::string &label, float x, float y, float w,
                            float h, bool selected, const std::string &name,
                            float font_size = 24.f, bool disabled = false) {
    const bool footer_plate = h == 55.f;
    const bool tab_plate = h == 57.f;
    const auto texture =
        art[footer_plate ? (selected ? PillFooterGreen : PillFooterBlue)
            : tab_plate  ? (selected ? PillTabGreen : PillTabBlue)
                         : (selected ? PillGreen : PillBlue)];
    const float plate_width = footer_plate ? 144.f : tab_plate ? 262.f : 400.f;
    const float plate_height = (footer_plate || tab_plate) ? 55.f : 77.f;
    return button(context, mk(parent, id),
                  ComponentConfig{}
                      .with_label(label)
                      .with_size(ComponentSize{pixels(w * layout_scale),
                                               pixels(h * layout_scale)})
                      .with_absolute_position(pixels(x * layout_scale),
                                              pixels(y * layout_scale))
                      .with_background(Theme::Usage::None)
                      .with_corner_radius(h * layout_scale / 2.f)
                      .with_custom_text_color(name == "ab_cancel" || disabled ? brown : cream)
                      .with_font("FredokaMockBold",
                                 pixels(font_size * layout_scale * 1.2f))
                      .with_alignment(TextAlignment::Center)
                      .with_text_stroke(afterhours::Color{119, 82, 46, 255},
                                        name == "ab_cancel" || disabled ? 0.f : 0.6f * layout_scale)
                      .with_text_shadow(afterhours::Color{112, 78, 49, 120},
                                        0.f, name == "ab_cancel" || disabled ? 0.f : layout_scale)
                      .with_click_activation(ClickActivationMode::Release)
                      .with_disabled(disabled)
                      .with_on_draw_bg([texture, plate_width, plate_height, disabled,
                                        quiet = name == "ab_cancel", scale = layout_scale](RectangleType r) {
                        if (!quiet && !disabled) {
                          paint_plate(texture, r, plate_width, plate_height);
                          return;
                        }
                        afterhours::draw_rectangle_rounded(r, 1.f, 24,
                            disabled ? afterhours::Color{226, 207, 178, 255} : afterhours::Color{255, 233, 195, 255},
                            RoundedCorners().all_round());
                        afterhours::draw_rectangle_rounded_lines_ex(r, 1.f, 24, 2.f * scale,
                            afterhours::Color{164, 127, 89, 255});
                      })
                      .with_debug_name(name));
  }

  ElementResult audio_button(UIContext<InputAction> &context,
                             afterhours::Entity &parent, int id, AudioIcon icon,
                             bool enabled, float x, const std::string &name,
                             float y = 125.f, float w = 126.f, float h = 72.f) {
    const size_t texture_index =
        icon == AudioIcon::Music   ? (enabled ? MusicOn : MusicOff)
        : icon == AudioIcon::Sound ? (enabled ? SoundOn : SoundOff)
                                   : (enabled ? VibrationOn : VibrationOff);
    const auto texture = art[texture_index];
    return button(context, mk(parent, id),
                  ComponentConfig{}
                      .with_size(ComponentSize{pixels(w * layout_scale),
                                               pixels(h * layout_scale)})
                      .with_absolute_position(pixels(x * layout_scale),
                                              pixels(y * layout_scale))
                      .with_background(Theme::Usage::None)
                      .with_corner_radius(36.f * layout_scale)
                      .with_click_activation(ClickActivationMode::Release)
                      .with_accessible_name(icon == AudioIcon::Music ? "Music"
                                            : icon == AudioIcon::Sound ? "Sound"
                                                                       : "Vibration")
                      .with_accessible_value(enabled ? "On" : "Off")
                      .with_on_draw_bg([texture](RectangleType r) {
                        paint_plate(texture, r, 119.f, 82.f);
                      })
                      .with_debug_name(name));
  }

  void action_label(UIContext<InputAction> &context,
                    afterhours::Entity &board) {
    div(context, mk(board),
        ComponentConfig{}
            .with_label(std::string(has_changes() ? "Unsaved changes" : "All changes saved") +
                        (status_message.empty() ? "" : "\n" + status_message))
            .with_size(ComponentSize{pixels(300.f * layout_scale),
                                     pixels(55.f * layout_scale)})
            .with_absolute_position(pixels(58.f * layout_scale),
                                    pixels(480.f * layout_scale))
            .with_background(Theme::Usage::None)
            .with_custom_text_color(brown_muted)
            .with_font("FredokaMockBold", pixels(20.f * layout_scale))
            .with_alignment(TextAlignment::Left)
            .with_debug_name("ab_status"));
  }

  bool has_changes() const {
    return music_on != saved_music_on || sound_on != saved_sound_on ||
           vibration_on != saved_vibration_on || notifications_off != saved_notifications_off ||
           language != saved_language;
  }

  void save_settings(const std::string &message) {
    saved_music_on = music_on;
    saved_sound_on = sound_on;
    saved_vibration_on = vibration_on;
    saved_notifications_off = notifications_off;
    saved_language = language;
    status_message = message;
  }

  void restore_settings() {
    music_on = saved_music_on;
    sound_on = saved_sound_on;
    vibration_on = saved_vibration_on;
    notifications_off = saved_notifications_off;
    language = saved_language;
    status_message = "Changes restored";
  }

  // The mock's tabbed variant, on the shared 940x627 board: 57px tabs
  // over a 286px page, with the footer below. Casual keeps the faithful
  // single board, so the two screens stop being copies of each other.
  // Pill sizes pass through a 1.2 multiplier, so they read a little
  // smaller here than they render.
  void render_tabs(UIContext<InputAction> &context, afterhours::Entity &board) {
    constexpr std::array<const char *, 3> labels{"AUDIO", "GENERAL", "INFO"};
    constexpr std::array<const char *, 3> names{
        "ab_tab_audio", "ab_tab_general", "ab_tab_info"};
    constexpr std::array<float, 3> xs{58.f, 337.f, 617.f};
    constexpr std::array<float, 3> ws{265.f, 266.f, 265.f};
    for (int i = 0; i < 3; i++) {
      if (pill_button(context, board, 10 + i, labels[(size_t)i], xs[(size_t)i],
                      116.f, ws[(size_t)i], 57.f,
                      active_tab == static_cast<size_t>(i), names[(size_t)i], 20.f)) {
        active_tab = static_cast<size_t>(i);
        detail_panel = DetailPanel::None;
        status_message.clear();
      }
    }
  }

  void render_audio(UIContext<InputAction> &context,
                    afterhours::Entity &board) {
    div(context, mk(board),
        ComponentConfig{}
            .with_label("A little more music. A little more mayhem.")
            .with_size(ComponentSize{pixels(824.f * layout_scale),
                                     pixels(26.f * layout_scale)})
            .with_absolute_position(pixels(58.f * layout_scale),
                                    pixels(203.f * layout_scale))
            .with_background(Theme::Usage::None)
            .with_custom_text_color(afterhours::Color{153, 97, 75, 255})
            .with_font("Fredoka", pixels(20.f * layout_scale))
            .with_alignment(TextAlignment::Center)
            .with_ignore_pointer_events()
            .with_debug_name("ab_audio_hint"));

    const std::array<float, 3> xs{179.f, 396.f, 613.f};
    const std::array<const char *, 3> labels{"MUSIC", "SOUND", "VIBRATION"};
    const std::array<const char *, 3> names{"ab_music", "ab_sound",
                                            "ab_vibration"};
    const std::array<AudioIcon, 3> icons{AudioIcon::Music, AudioIcon::Sound,
                                         AudioIcon::Vibration};
    std::array<bool *, 3> values{&music_on, &sound_on, &vibration_on};

    for (int i = 0; i < 3; i++) {
      const bool enabled = *values[(size_t)i];
      if (audio_button(context, board, 30 + i, icons[(size_t)i], enabled,
                       xs[(size_t)i], names[(size_t)i], 249.f, 148.f, 107.f)) {
        *values[(size_t)i] = !enabled;
        const char *display = i == 0 ? "Music" : i == 1 ? "Sound" : "Vibration";
        status_message = std::string(display) + (!enabled ? " enabled" : " disabled");
      }
      div(context, mk(board, 40 + i),
          ComponentConfig{}
              .with_label(labels[(size_t)i])
              .with_size(ComponentSize{pixels(200.f * layout_scale),
                                       pixels(30.f * layout_scale)})
              .with_absolute_position(pixels((xs[(size_t)i] - 26.f) * layout_scale),
                                      pixels(369.f * layout_scale))
              .with_background(Theme::Usage::None)
              .with_custom_text_color(afterhours::Color{137, 85, 62, 255})
              .with_font("FredokaMockBold", pixels(24.f * layout_scale))
              .with_alignment(TextAlignment::Center)
              .with_ignore_pointer_events());
      div(context, mk(board, 50 + i),
          ComponentConfig{}
              .with_label(enabled ? "ON" : "OFF")
              .with_size(ComponentSize{pixels(148.f * layout_scale),
                                       pixels(20.f * layout_scale)})
              .with_absolute_position(pixels(xs[(size_t)i] * layout_scale),
                                      pixels(401.f * layout_scale))
              .with_background(Theme::Usage::None)
              .with_custom_text_color(afterhours::Color{161, 115, 88, 255})
              .with_font("FredokaMockBold", pixels(15.f * layout_scale))
              .with_alignment(TextAlignment::Center)
              .with_ignore_pointer_events()
              .with_debug_name(std::string(names[(size_t)i]) + "_state"));
    }
  }

  void render_general(UIContext<InputAction> &context,
                      afterhours::Entity &board) {
    if (pill_button(context, board, 20, "", 58.f, 235.f, 824.f, 75.f, false,
                    "ab_save_progress", 20.f)) {
      detail_panel = DetailPanel::Progress;
      status_message.clear();
    }
    div(context, mk(board, 26),
        ComponentConfig{}
            .with_label("SAVE/LOAD PROGRESS")
            .with_size(ComponentSize{pixels(360.f * layout_scale),
                                     pixels(75.f * layout_scale)})
            .with_absolute_position(pixels(258.f * layout_scale),
                                    pixels(235.f * layout_scale))
            .with_background(Theme::Usage::None)
            .with_custom_text_color(cream)
            .with_font("FredokaMockBold", pixels(24.f * layout_scale))
            .with_text_shadow(afterhours::Color{67, 128, 144, 255}, 0.f,
                              1.5f * layout_scale)
            .with_alignment(TextAlignment::Center)
            .with_ignore_pointer_events());
    const auto wifi = art[Wifi];
    div(context, mk(board, 27),
        ComponentConfig{}
            .with_size(ComponentSize{pixels(51.f * layout_scale),
                                     pixels(51.f * layout_scale)})
            .with_absolute_position(pixels(645.f * layout_scale),
                                    pixels(247.f * layout_scale))
            .with_background(Theme::Usage::None)
            .with_ignore_pointer_events()
            .with_debug_name("ab_progress_badge")
            .with_on_draw_bg([wifi](RectangleType r) {
              paint(wifi, {r.x - 8.f * r.width / 51.f, r.y - 8.f * r.height / 51.f,
                           r.width * 67.f / 51.f, r.height * 75.f / 51.f});
            }));
    if (pill_button(context, board, 21,
                    notifications_off ? "NOTIFICATIONS: OFF" : "NOTIFICATIONS: ON",
                    58.f, 328.f, 403.f, 65.f, false, "ab_notifications", 20.f)) {
      notifications_off = !notifications_off;
      status_message = notifications_off ? "Notifications disabled"
                                         : "Notifications enabled";
    }
    if (pill_button(context, board, 22, "LANGUAGE", 479.f, 328.f, 403.f, 65.f,
                    false, "ab_language", 20.f)) {
      detail_panel = DetailPanel::Language;
      status_message.clear();
    }
  }

  void render_info(UIContext<InputAction> &context, afterhours::Entity &board) {
    constexpr std::array<const char *, 3> labels{"CREDITS", "SUPPORT",
                                                 "TERMS & PRIVACY"};
    constexpr std::array<const char *, 3> names{"ab_credits", "ab_support",
                                                "ab_terms"};
    constexpr std::array<DetailPanel, 3> panels{
        DetailPanel::Credits, DetailPanel::Support, DetailPanel::Terms};
    for (int i = 0; i < 3; i++) {
      if (pill_button(context, board, 20 + i, labels[(size_t)i],
                      58.f + static_cast<float>(i) * 279.f, 211.f, 266.f, 77.f,
                      false, names[(size_t)i], 19.2f)) {
        detail_panel = panels[(size_t)i];
        status_message.clear();
      }
    }
    div(context, mk(board, 30),
        ComponentConfig{}
            .with_label("Version 1.11.0.12346\nBuild 15555.1.114203\nPlayer "
                        "#281-676-956")
            .with_size(ComponentSize{pixels(440.f * layout_scale),
                                     pixels(76.f * layout_scale)})
            .with_absolute_position(pixels(250.f * layout_scale),
                                    pixels(320.f * layout_scale))
            .with_background(Theme::Usage::None)
            .with_custom_text_color(afterhours::Color{163, 104, 77, 255})
            .with_font("FredokaMockBold", pixels(18.f * layout_scale))
            .with_alignment(TextAlignment::Center)
            .with_ignore_pointer_events()
            .with_debug_name("ab_build_info"));
  }

  void detail_text(UIContext<InputAction> &context, afterhours::Entity &board,
                   int id, const std::string &label, float x, float y, float w,
                   float h, float font_size, const std::string &name,
                   afterhours::Color color) {
    div(context, mk(board, id),
        ComponentConfig{}
            .with_label(label)
            .with_size(ComponentSize{pixels(w * layout_scale),
                                     pixels(h * layout_scale)})
            .with_absolute_position(pixels(x * layout_scale),
                                    pixels(y * layout_scale))
            .with_background(Theme::Usage::None)
            .with_custom_text_color(color)
            .with_font("FredokaMockBold",
                       pixels(font_size * layout_scale * 1.2f))
            .with_text_overflow(TextOverflow::Wrap)
            .with_alignment(TextAlignment::Center)
            .with_debug_name(name));
  }


  void render_detail(UIContext<InputAction> &context,
                     afterhours::Entity &board) {
    div(context, mk(board),
        ComponentConfig{}
            .with_size(ComponentSize{pixels(824.f * layout_scale),
                                     pixels(262.f * layout_scale)})
            .with_absolute_position(pixels(58.f * layout_scale),
                                    pixels(187.f * layout_scale))
            .with_background(Theme::Usage::None)
            .with_on_draw_bg([scale = layout_scale](RectangleType r) {
              afterhours::draw_rectangle_rounded(
                  {r.x, r.y + 5.f * scale, r.width, r.height}, 0.16f, 20,
                  afterhours::Color{139, 89, 70, 120},
                  RoundedCorners().all_round());
              afterhours::draw_rectangle_rounded(
                  r, 0.16f, 20, afterhours::Color{255, 232, 190, 255},
                  RoundedCorners().all_round());
              afterhours::draw_rectangle_rounded_lines_ex(
                  r, 0.16f, 20, 3.f * scale,
                  afterhours::Color{193, 137, 101, 255});
            })
            .with_debug_name("ab_detail_panel"));

    std::string title;
    std::string body;
    switch (detail_panel) {
    case DetailPanel::Progress:
      title = "SAVE / LOAD PROGRESS";
      body = "CURRENT CAMPAIGN: LEVEL " + std::to_string(current_level) +
             " / 30\nSAVED SLOT: LEVEL " + std::to_string(saved_level) +
             " / 30";
      break;
    case DetailPanel::Language:
      title = "SELECT LANGUAGE";
      body = "CURRENT LANGUAGE: " + std::string(language == 0   ? "ENGLISH"
                                                : language == 1 ? "ESPAÑOL"
                                                                : "DEUTSCH");
      break;
    case DetailPanel::Credits:
      title = "CREDITS";
      body = "ROVIO ENTERTAINMENT\nGAME DESIGN • ART • ENGINEERING\n"
             "Thank you for playing!";
      break;
    case DetailPanel::Support:
      title = "HELP & SUPPORT";
      body = "OFFLINE HELP CENTER\nPlayer #281-676-956\n"
             "Progress and settings are stored on this device.";
      break;
    case DetailPanel::Terms:
      title = "TERMS & PRIVACY";
      body = "Your settings stay on this device. This demo does not connect "
             "to a network or collect personal data.";
      break;
    case DetailPanel::None:
      return;
    }

    detail_text(context, board, 101, title, 120.f, 200.f, 700.f, 42.f, 26.f,
                "ab_detail_title", brown);

    if (detail_panel == DetailPanel::Progress) {
      detail_text(context, board, 102, body, 145.f, 250.f, 650.f, 58.f, 18.f,
                  "ab_progress_state", brown_muted);
      if (pill_button(context, board, 103, "PLAY NEXT", 112.f, 322.f, 218.f,
                      56.f, false, "ab_progress_next", 20.f)) {
        current_level = current_level == 30 ? 1 : current_level + 1;
        status_message = "Current campaign advanced";
      }
      if (pill_button(context, board, 104, "SAVE CURRENT", 361.f, 322.f, 218.f,
                      56.f, true, "ab_progress_save", 20.f)) {
        saved_level = current_level;
        status_message = "Progress saved to local slot";
      }
      if (pill_button(context, board, 105, "LOAD SAVED", 610.f, 322.f, 218.f,
                      56.f, false, "ab_progress_load", 20.f)) {
        current_level = saved_level;
        status_message = "Saved progress loaded";
      }
    } else if (detail_panel == DetailPanel::Language) {
      detail_text(context, board, 102, body, 145.f, 256.f, 650.f, 35.f, 18.f,
                  "ab_language_state", brown_muted);
      constexpr std::array<const char *, 3> labels{"ENGLISH", "ESPAÑOL",
                                                   "DEUTSCH"};
      constexpr std::array<const char *, 3> names{
          "ab_language_english", "ab_language_spanish", "ab_language_german"};
      for (int i = 0; i < 3; i++) {
        if (pill_button(context, board, 103 + i, labels[(size_t)i],
                        112.f + static_cast<float>(i) * 249.f, 322.f, 218.f,
                        56.f, language == static_cast<size_t>(i),
                        names[(size_t)i], 20.f)) {
          language = static_cast<size_t>(i);
          status_message =
              "Language set to " + std::string(i == 0   ? "English"
                                               : i == 1 ? "Spanish"
                                                        : "German");
        }
      }
    } else {
      detail_text(context, board, 102, body, 145.f, 258.f, 650.f, 110.f, 18.f,
                  "ab_detail_body", brown_muted);
    }

    // Status lives in the footer, so the panel only needs its back pill.
    if (pill_button(context, board, 108, "BACK", 335.f, 398.f, 270.f, 44.f,
                    false, "ab_detail_back", 19.f)) {
      detail_panel = DetailPanel::None;
      status_message.clear();
    }
  }

  void render_footer(UIContext<InputAction> &context,
                     afterhours::Entity &board) {
    div(context, mk(board, 80),
        ComponentConfig{}
            .with_size(ComponentSize{pixels(824.f * layout_scale),
                                     pixels(2.f * layout_scale)})
            .with_absolute_position(pixels(58.f * layout_scale),
                                    pixels(459.f * layout_scale))
            .with_custom_background(afterhours::Color{168, 112, 73, 210})
            .with_debug_name("ab_footer_rule"));

    if (pill_button(context, board, 81, "SAVE & CLOSE", 704.f, 480.f, 178.f, 55.f, true,
                    "ab_ok", 18.f)) {
      save_settings("Settings saved");
      settings_open = false;
    }
    if (pill_button(context, board, 82, "CANCEL", 382.f, 480.f, 144.f, 55.f,
                    false, "ab_cancel", 19.2f)) {
      restore_settings();
    }
    if (pill_button(context, board, 83, "APPLY", 543.f, 480.f, 144.f, 55.f,
                    false, "ab_apply", 19.2f, !has_changes())) {
      save_settings("Settings applied");
    }
    action_label(context, board);
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    load_art();
    const float s = std::min(context.screen_width / 1280.f, context.screen_height / 720.f);
    layout_scale = s;
    UIStylingDefaults::get().set_default_font("FredokaMockBold",
                                              pixels(22.f * s));
    Theme theme;
    theme.font = cream;
    theme.darkfont = brown;
    theme.font_muted = brown_muted;
    theme.background = afterhours::Color{12, 43, 28, 255};
    theme.surface = afterhours::Color{247, 216, 176, 255};
    theme.primary = green;
    theme.secondary = blue;
    theme.accent = green;
    theme.error = afterhours::Color{239, 48, 66, 255};
    theme.roundness = 0.75f;
    theme.segments = 20;
    context.set_theme(theme);
    context.scaling_mode = ScalingMode::Proportional;
    UIStylingDefaults::get().set_grid_snapping(false);

    if (context.pressed(InputAction::MenuBack)) {
      if (detail_panel != DetailPanel::None) {
        detail_panel = DetailPanel::None;
        status_message.clear();
      } else if (settings_open) {
        settings_open = false;
      }
    }

    const auto forest_texture = art[Forest];
    auto root =
        vstack(context, mk(entity),
               ComponentConfig{}
                   .with_size(ComponentSize{screen_pct(1.f), screen_pct(1.f)})
                   .with_background(Theme::Usage::None)
                   .with_corner_radius(0.f)
                   .with_align_items(AlignItems::Center)
                   .with_justify_content(JustifyContent::Center)
                   .with_no_wrap()
                   .with_on_draw_bg([forest_texture](RectangleType r) {
                     paint(forest_texture, r);
                   })
                   .with_debug_name("ab_root"));

    auto stage = div(context, mk(root.ent()),
        ComponentConfig{}.with_size({pixels(1280.f*s),pixels(720.f*s)})
            .with_absolute_position((context.screen_width - 1280.f*s)/2,
                                    (context.screen_height - 720.f*s)/2)
            .with_background(Theme::Usage::None).with_corner_radius(0.f)
            .with_debug_name("ab_stage"));
    // Behind-board status pills, dimmed under the shade while settings
    // are open. The crude bird, trophy, level and gear badges are gone.
    const auto behind_status = [&](bool dimmed) {
      auto hud = div(context, mk(stage.ent()),
          ComponentConfig{}.with_size({pixels(1280.f*s),pixels(720.f*s)})
              .with_absolute_position(pixels(0.f),pixels(0.f))
              .with_opacity(dimmed ? .3f : 1.f).with_ignore_pointer_events());
      const unsigned char alpha = dimmed ? 77 : 255;
      div(context, mk(hud.ent()), ComponentConfig{}.with_size({pixels(204.f*s),pixels(52.f*s)}).with_absolute_position(pixels(872.f*s),pixels(32.f*s)).with_custom_background(afterhours::Color{255,240,207,255}).with_corner_radius(26.f*s).with_ignore_pointer_events().with_debug_name("ab_lives_badge").with_on_draw_fg([s,alpha](RectangleType r){ const float cx=r.x+34.f*s, cy=r.y+r.height/2; const afterhours::Color heart{230,60,80,alpha}; afterhours::draw_circle_v({cx-7.f*s,cy-4.f*s},8.f*s,heart); afterhours::draw_circle_v({cx+7.f*s,cy-4.f*s},8.f*s,heart); afterhours::draw_triangle({cx-14.f*s,cy-1.f*s},{cx+14.f*s,cy-1.f*s},{cx,cy+15.f*s},heart); }));
      div(context, mk(hud.ent()), ComponentConfig{}.with_size({pixels(144.f*s),pixels(44.f*s)}).with_absolute_position(pixels(924.f*s),pixels(36.f*s)).with_background(Theme::Usage::None).with_label("Unlimited").with_font("FredokaMockBold", pixels(29.f*s)).with_custom_text_color(brown).with_alignment(TextAlignment::Center).with_ignore_pointer_events());
      div(context, mk(hud.ent()), ComponentConfig{}.with_size({pixels(146.f*s),pixels(52.f*s)}).with_absolute_position(pixels(1100.f*s),pixels(32.f*s)).with_custom_background(afterhours::Color{255,240,207,255}).with_corner_radius(26.f*s).with_ignore_pointer_events().with_debug_name("ab_coins_badge").with_on_draw_fg([s,alpha](RectangleType r){ const raylib::Vector2 c{r.x+27.f*s,r.y+r.height/2}; afterhours::draw_circle_v(c,14.f*s,{244,187,50,alpha}); afterhours::draw_circle_lines_v(c,11.f*s,{165,108,31,alpha}); afterhours::draw_line_ex({c.x,c.y-7.f*s},{c.x,c.y+7.f*s},3.f*s,{255,231,132,alpha}); }));
      div(context, mk(hud.ent()), ComponentConfig{}.with_size({pixels(98.f*s),pixels(44.f*s)}).with_absolute_position(pixels(1144.f*s),pixels(36.f*s)).with_background(Theme::Usage::None).with_label("1000 +").with_font("FredokaMockBold", pixels(29.f*s)).with_custom_text_color(brown).with_alignment(TextAlignment::Center).with_ignore_pointer_events());
    };

    if (!settings_open) {
      div(context, mk(stage.ent()),
          ComponentConfig{}
              .with_label("SETTINGS CLOSED")
              .with_size(ComponentSize{pixels(440.f * s), pixels(55.f * s)})
              .with_absolute_position(pixels(420.f * s), pixels(255.f * s))
              .with_background(Theme::Usage::None)
              .with_custom_text_color(cream)
              .with_font("FredokaMockBold", pixels(38.f * s))
              .with_alignment(TextAlignment::Center)
              .with_text_stroke(afterhours::Color{61, 71, 54, 255}, 2.f * s)
              .with_debug_name("ab_closed_state"));
      if (pill_button(context, stage.ent(), 21, "OPEN SETTINGS", 474.f, 326.f,
                      332.f, 68.f, true, "ab_reopen", 20.f)) {
        settings_open = true;
        status_message.clear();
      }
      behind_status(false);
      div(context, mk(stage.ent()), ComponentConfig{}.with_size({pixels(860.f*s),pixels(4.f*s)}).with_absolute_position(pixels(210.f*s),pixels(698.f*s)).with_custom_background(afterhours::Color{255,255,255,161}).with_corner_radius(2.f*s).with_ignore_pointer_events().with_debug_name("ab_home_indicator"));
      return;
    }

    behind_status(true);
    div(context, mk(stage.ent()),
        ComponentConfig{}
            .with_size(ComponentSize{pixels(1280.f*s), pixels(720.f*s)})
            .with_absolute_position(pixels(0.f), pixels(0.f))
            .with_custom_background(afterhours::Color{6, 22, 12, 194})
            .with_ignore_pointer_events()
            .with_debug_name("ab_shade"));

    const auto board_texture = art[Board];
    auto board = div(
        context, mk(stage.ent()),
        ComponentConfig{}
            .with_size(ComponentSize{pixels(940.f * s), pixels(627.f * s)})
            .with_absolute_position(pixels(170.f * s), pixels(46.f * s))
            .with_background(Theme::Usage::None)
            .with_on_draw_bg([board_texture, s](RectangleType r) {
              paint(board_texture, {r.x - s, r.y - s, 942.f * s, 640.f * s});
            })
            .with_debug_name("ab_board"));

    div(context, mk(board.ent()),
        ComponentConfig{}
            .with_label("SETTINGS")
            .with_size(ComponentSize{pixels(940.f * s), pixels(80.f * s)})
            .with_absolute_position(pixels(0.f), pixels(13.f * s))
            .with_background(Theme::Usage::None)
            .with_custom_text_color(cream)
            .with_font("FredokaMockBold", pixels(55.f * s))
            .with_alignment(TextAlignment::Center)
            .with_letter_spacing(2.f * s)
            .with_text_stroke(afterhours::Color{133, 86, 54, 255}, 2.f * s)
            .with_text_shadow(afterhours::Color{166, 103, 59, 255}, 0.f,
                              3.f * s)
            .with_ignore_pointer_events()
            .with_debug_name("ab_title"));

    render_tabs(context, board.ent());
    if (detail_panel != DetailPanel::None) {
      render_detail(context, board.ent());
    } else if (active_tab == 0) {
      render_audio(context, board.ent());
    } else if (active_tab == 1) {
      render_general(context, board.ent());
    } else {
      render_info(context, board.ent());
    }
    render_footer(context, board.ent());

    const auto close_texture = art[Close];
    if (button(
            context, mk(stage.ent()),
            ComponentConfig{}
                .with_size(ComponentSize{pixels(74.f * s), pixels(74.f * s)})
                .with_absolute_position(pixels(1051.f * s), pixels(105.f * s))
                .with_overlay(2).with_roundness(1.f)
                .with_background(Theme::Usage::None)
                .with_click_activation(ClickActivationMode::Release)
                .with_accessible_name("Close settings")
                .with_on_draw_bg([close_texture](RectangleType r) {
                  paint_plate(close_texture, r, 74.f, 74.f);
                })
                .with_debug_name("ab_close"))) {
      settings_open = false;
      detail_panel = DetailPanel::None;
      status_message.clear();
    }
    div(context, mk(stage.ent()), ComponentConfig{}.with_size({pixels(860.f*s),pixels(4.f*s)}).with_absolute_position(pixels(210.f*s),pixels(698.f*s)).with_custom_background(afterhours::Color{255,255,255,161}).with_corner_radius(2.f*s).with_ignore_pointer_events().with_debug_name("ab_home_indicator"));
  }
};

REGISTER_EXAMPLE_SCREEN(angry_birds_settings, "Game Mockups",
                        "Mobile game settings (Angry Birds style)",
                        AngryBirdsSettingsScreen)
