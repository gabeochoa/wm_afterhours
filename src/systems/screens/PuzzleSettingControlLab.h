#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <array>
#include <cmath>
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// The settings screen that used to hand-build every row. Difficulty is a
// readout and three chips the app builds itself, sitting in the same row
// chrome as the toggle, slider and display rows underneath it.
struct PuzzleSettingControlLab : ScreenSystem<UIContext<InputAction>> {
  int difficulty = 1;
  int tournament = 1;
  int difficulty_changes = 0;
  bool music = true;
  float volume = .65f;

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{
            .bg_name = "puzzle_setting_bg",
            .centered_stage = true,
            .stage_width = 1144,
            .lab_defaults = true,
        });
    const float s = frame.s;
    lab::header(frame, "Custom setting control",
                "The app builds the difficulty chips. The row still owns "
                "the height, disabled and tabbing.",
                {.title_name = "puzzle_setting_title"});

    auto panel = div(context, mk(frame.root.ent(), 0),
                     frame.layout(132, 140, 880, 440)
                         .with_custom_background(frame.theme.surface)
                         .with_corner_radius(12 * s)
                         .with_debug_name("puzzle_setting_panel"));
    const auto row_box = [&](int index, const std::string &name) {
      return frame
          .layout(24, 24 + static_cast<float>(index) * 80, 832, 68)
          .with_custom_background(frame.theme.raised_surface())
          .with_corner_radius(8 * s)
          .with_font(frame.font, pixels(21 * s))
          .with_padding(Padding{.left = pixels(16 * s),
                                .right = pixels(16 * s)})
          .with_debug_name(name);
    };
    const auto row_style = [&] {
      SettingRowConfig config;
      config.row_spacing = 0;
      config.slider_width = 320 * s;
      config.slider_height = 40 * s;
      return config;
    };

    static constexpr std::array<const char *, 3> LEVELS{"Easy", "Normal",
                                                        "Hard"};
    // Changed means the value moved. Clicking the chip that's already
    // selected returns false, and only the app can know that.
    const auto chips = [&](int &level, const std::string &prefix) {
      return [&, prefix](auto &ctx, afterhours::Entity &slot,
                         const SettingRowControl &ctl) {
        bool changed = false;
        div(ctx, mk(slot, 9),
            ComponentConfig(ctl.config)
                .with_size({pixels(112 * s), ctl.config.size.y_axis})
                .with_label(LEVELS[static_cast<size_t>(level)])
                .with_custom_background(frame.theme.background)
                .with_custom_text_color(frame.theme.font)
                .with_border(frame.theme.control_border(), 1.f)
                .with_font(frame.font, pixels(19 * s))
                .with_margin(Margin{.right = pixels(12 * s)})
                .with_ignore_pointer_events()
                .with_debug_name(prefix + "_readout"));
        for (int i = 0; i < 3; ++i) {
          const bool on = level == i;
          if (button(ctx, mk(slot, i),
                     ComponentConfig(ctl.config)
                         .with_size({pixels(100 * s), ctl.config.size.y_axis})
                         .with_label(LEVELS[static_cast<size_t>(i)])
                         .with_custom_background(
                             on ? frame.theme.primary : frame.theme.surface)
                         .with_custom_text_color(frame.theme.font)
                         .with_border(frame.theme.subtle_border(), 1.f)
                         .with_font(frame.font, pixels(19 * s))
                         .with_margin(Margin{.right = pixels(i < 2 ? 8 * s : 0)})
                         .with_debug_name(
                             std::format("{}_chip_{}", prefix, i))) &&
              level != i) {
            level = i;
            changed = true;
          }
        }
        return changed;
      };
    };

    if (setting_row_custom(context, mk(panel.ent(), 0), "Difficulty",
                           chips(difficulty, "puzzle_setting"), "",
                           frame.theme.primary,
                           row_box(0, "puzzle_setting_difficulty_row"),
                           row_style()))
      ++difficulty_changes;
    // The same control in a disabled row. The row governs what the
    // callback built, so these chips take neither a click nor Tab.
    setting_row_custom(context, mk(panel.ent(), 1), "Tournament difficulty",
                       chips(tournament, "puzzle_setting_tournament"), "",
                       frame.theme.primary,
                       row_box(1, "puzzle_setting_tournament_row")
                           .with_disabled(true),
                       row_style());
    setting_row_toggle(context, mk(panel.ent(), 2), "Music", music, "",
                       frame.theme.primary,
                       row_box(2, "puzzle_setting_music_row"), row_style());
    auto slider_style = row_style();
    slider_style.with_control_config(ComponentConfig{}.with_slider_style(
        SliderStyle{.track = frame.theme.subtle_border(),
                    .fill = frame.theme.primary,
                    .handle = frame.theme.font,
                    .handle_size = pixels(22 * s),
                    .track_thickness = pixels(8 * s)}));
    setting_row_slider(context, mk(panel.ent(), 3), "Volume", volume, "",
                       frame.theme.primary,
                       row_box(3, "puzzle_setting_volume_row"), slider_style);
    setting_row_display(context, mk(panel.ent(), 4), "Best time", "4:12", "",
                        frame.theme.primary,
                        row_box(4, "puzzle_setting_best_row"), row_style());

    frame.text(
        std::format("Difficulty: {}   ·   Changes: {}   ·   Tournament: "
                    "{}   ·   Music {}   ·   Volume {}%",
                    LEVELS[static_cast<size_t>(difficulty)],
                    difficulty_changes,
                    LEVELS[static_cast<size_t>(tournament)],
                    music ? "on" : "off", std::lround(volume * 100)),
        132, 604, 880, 32, 21, {.name = "puzzle_setting_summary"});
    lab::status(frame,
                "Clicking the selected chip again doesn't count as a "
                "change, because the callback says so.",
                132, 648, 880, "puzzle_setting_status", 18);
  }
};

REGISTER_EXAMPLE_SCREEN(puzzle_setting_control_lab, "System Demos",
                        "a caller-built difficulty control in a setting row, "
                        "beside the built-in rows",
                        PuzzleSettingControlLab)
