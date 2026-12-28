#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/plugins/ui/form_screen.h>
#include <fmt/format.h>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

struct FormScreenLab : ScreenSystem<UIContext<InputAction>> {
  struct Data {
    float master = 0.65f;
    float music = 0.40f;
    bool fullscreen = true;
    bool vsync = false;
    size_t language = 2;
    size_t quality = 2;
    int players = 4;
    std::string bar = "The Salty Fox";
  };

  Data data;
  bool short_languages = false;
  int changed_frames = 0;
  int on_change_calls = 0;
  std::string last_on_change = "none yet";
  int saves = 0;
  int resets = 0;
  int backs = 0;

  std::vector<std::string> languages() const { // can shrink under a valid index
    return short_languages
               ? std::vector<std::string>{"English", "Deutsch"}
               : std::vector<std::string>{"English", "Deutsch", "Italiano",
                                          "Nederlands"};
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    context.show_initial_focus = false;
    context.grab_initial_focus = true;
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{
            .bg_name = "form_screen_lab_bg",
            .centered_stage = true,
            .stage_width = 1144,
            .lab_defaults = true,
        });
    const float s = frame.s;
    const auto action = lab::header(
        frame, "Settings from a table",
        "One form::Field table becomes the screen. Edit a row and the "
        "struct on the right moves with it.",
        {.title_name = "form_screen_lab_title", .action_w = 220});
    if (frame.button(short_languages ? "All languages" : "Shrink languages",
                     action.x, action.y, action.w,
                     {.name = "form_screen_shrink", .height = action.h}))
      short_languages = !short_languages;

    const std::vector<std::string> quality{"Low", "Medium", "High", "Ultra"};
    std::vector<form::Field> table{
        form::field_section("Audio"),
        form::field_slider("Master volume", data.master),
        form::field_slider("Music", data.music),
        form::field_section("Display"),
        form::field_toggle("Fullscreen", data.fullscreen),
        form::field_checkbox("VSync", data.vsync),
        form::field_dropdown("Language", languages(), data.language),
        form::field_stepper("Quality", quality, data.quality),
        form::field_integer("Players", data.players, 1, 8),
        form::field_section("Bar"),
        form::field_text("Bar name", data.bar),
        form::field_display("Version", "1.4.2"),
    };
    for (auto &f : table) // sections/display never change, so never fire
      f.with_on_change([this, label = f.label] {
        ++on_change_calls;
        last_on_change = label;
      });

    auto panel = frame.layout(0, 140, 744, 552)
                     .with_custom_background(frame.theme.surface)
                     .with_corner_radius(12 * s);
    const auto result = form::settings_screen(
        context, mk(frame.root.ent(), 100),
        {.title = "Settings",
         .back_label = "Back",
         .reset_label = "Reset",
         .save_label = "Save",
         .panel = panel},
        table);
    if (result.changed)
      ++changed_frames;
    if (result.save)
      ++saves;
    if (result.back)
      ++backs;
    if (result.reset) { // external write: no change event should fire
      ++resets;
      short_languages = false;
      data = Data{};
    }

    lab::section(frame, {768, 140, 376, 552}, "Bound data",
                 {.name = "form_screen_data"});
    const auto options = languages();
    const std::array<std::pair<std::string, std::string>, 8> rows{{
        {"Master", fmt::format("{:.0f}%", data.master * 100.f)},
        {"Music", fmt::format("{:.0f}%", data.music * 100.f)},
        {"Fullscreen", data.fullscreen ? "on" : "off"},
        {"VSync", data.vsync ? "on" : "off"},
        {"Language",
         fmt::format("{} (index {})", options.at(data.language),
                     data.language)},
        {"Quality", quality.at(data.quality)},
        {"Players", std::to_string(data.players)},
        {"Bar", data.bar},
    }};
    lab::readouts(frame, 788, 200, 336, rows,
                  {.row_h = 27, .label_w = 118, .name_prefix = "form_data"});

    frame.text("What the shell reported", 788, 438, 336, 30, 21,
               {.name = "form_screen_reported", .bold = true});
    const std::array<std::pair<std::string, std::string>, 4> events{{
        {"Changed frames", std::to_string(changed_frames)},
        {"on_change calls", std::to_string(on_change_calls)},
        {"Last field", last_on_change},
        {"Footer", fmt::format("{} save, {} reset, {} back", saves, resets,
                               backs)},
    }};
    lab::readouts(frame, 788, 474, 336, events,
                  {.row_h = 27, .label_w = 140, .name_prefix = "form_event"});
    frame.text("Change detection compares the bound data across the "
               "render. Shrinking the language list clamps Italiano to "
               "Deutsch here, and that clamp is itself a change.",
               788, 590, 336, 76, 16,
               {.name = "form_screen_note", .muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(form_screen_lab, "System Demos",
                        "a field table becomes a settings screen with a "
                        "scrolling body and a fixed footer",
                        FormScreenLab)
