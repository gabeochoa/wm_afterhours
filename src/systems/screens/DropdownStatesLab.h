#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <fmt/format.h>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

struct DropdownStatesLab : ScreenSystem<UIContext<InputAction>> {
  size_t language = 0;
  size_t quality = 2;
  size_t resolution = 0;
  size_t device = 0;
  bool displays_found = false;
  int selections = 0;
  std::string last_selection = "none yet";

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    context.show_initial_focus = false;
    context.grab_initial_focus = true;
    auto theme = theme_presets::neon_dark();
    theme.highlight_mode = HighlightMode::FollowsMostRecentInput; // the bug's mode
    auto frame = begin_screen(
        context, entity, theme,
        ScreenOptions{
            .bg_name = "dropdown_states_bg",
            .centered_stage = true,
            .stage_width = 1144,
            .lab_defaults = true,
        });
    lab::header(frame, "Dropdowns, empty and open",
                "Open Language and move the mouse back over its trigger. "
                "The tray stays up.",
                {.title_name = "dropdown_states_title"});

    const std::vector<std::string> languages{"English", "Deutsch",
                                             "Italiano", "Nederlands"};
    const std::vector<std::string> qualities{"Low", "Medium", "High",
                                             "Ultra"};
    const std::vector<std::string> resolutions =
        displays_found
            ? std::vector<std::string>{"1920 x 1080", "1600 x 900",
                                       "1280 x 720"}
            : std::vector<std::string>{};
    const std::vector<std::string> devices;

    auto field = [&](afterhours::Entity &panel, int id, const char *label,
                     float y, const std::vector<std::string> &options,
                     size_t &index, const char *placeholder,
                     const char *name) {
      frame.text(panel, label, 24, y, 512, 26, 19,
                 {.name = fmt::format("{}_label", name), .muted = true});
      auto config = frame.layout(24, y + 32, 512, 48)
                        .with_corner_radius(8 * frame.s)
                        .with_debug_name(name);
      if (placeholder)
        config.with_placeholder(placeholder);
      if (dropdown(context, mk(panel, id), options, index, config)) {
        ++selections;
        last_selection =
            fmt::format("{} is {}", label,
                        options.empty() ? std::string("-") : options.at(index));
      }
    };

    auto titled = [&](float x, const char *name, const char *title,
                      const char *title_name) {
      auto panel = frame.panel(x, 140, 560, 424, name);
      frame.text(panel.ent(), title, 24, 16, 512, 32, 25, {.name = title_name});
      return panel;
    };
    auto populated = titled(0, "dropdown_populated", "Lists with options",
                            "dropdown_populated_title");
    field(populated.ent(), 10, "Language", 68, languages, language, nullptr,
          "dropdown_language");
    field(populated.ent(), 11, "Quality", 184, qualities, quality, nullptr,
          "dropdown_quality");
    frame.text(populated.ent(),
               "Focus loss means outside the dropdown now. The trigger is "
               "inside it, and focus dropped to nowhere is reclaimed by "
               "the tray.",
               24, 300, 512, 76, 16,
               {.name = "dropdown_populated_note", .muted = true});

    auto empty = titled(584, "dropdown_empty", "Lists without",
                        "dropdown_empty_title");
    field(empty.ent(), 10, "Resolution", 68, resolutions, resolution, "Auto",
          "dropdown_resolution");
    field(empty.ent(), 11, "Input device", 184, devices, device, nullptr,
          "dropdown_device");
    if (frame.button(empty.ent(),
                     displays_found ? "Forget displays" : "Detect displays",
                     24, 300, 230,
                     {.name = "dropdown_detect", .height = 42}))
      displays_found = !displays_found;
    frame.text(empty.ent(),
               "Same row, same size, disabled. Detecting displays turns "
               "Resolution into a real dropdown in place.",
               24, 358, 512, 44, 16,
               {.name = "dropdown_empty_note", .muted = true});

    lab::section(frame, {0, 580, 1144, 112}, "",
                 {.name = "dropdown_readouts"});
    auto column =
        [&](float x, float w, float label_w, const char *prefix,
            std::initializer_list<std::pair<std::string, std::string>> rows,
            std::source_location loc = std::source_location::current()) {
          // Caller location: readout keys restart at 0 in every column.
          lab::readouts(frame, x, 600, w, std::vector(rows),
                        {.row_h = 26, .label_w = label_w, .name_prefix = prefix},
                        loc);
        };
    column(20, 360, 100, "dropdown_a",
           {{"Language", fmt::format("{} (index {})", languages.at(language),
                                     language)},
            {"Quality",
             fmt::format("{} (index {})", qualities.at(quality), quality)}});
    column(400, 400, 120, "dropdown_b",
           {{"Resolution",
             resolutions.empty()
                 ? fmt::format("Auto, {} options, index {}", resolutions.size(),
                               resolution)
                 : fmt::format("{}, {} options", resolutions.at(resolution),
                               resolutions.size())},
            {"Input device",
             fmt::format("No options, {} options, index {}", devices.size(),
                         device)}});
    column(820, 304, 100, "dropdown_c",
           {{"Selections", std::to_string(selections)},
            {"Last", last_selection}});
    lab::status(frame,
                "Tab or a click on another widget still closes an open "
                "list. Only the dropdown's own trigger stopped counting "
                "as leaving.",
                20, 658, 1104, "dropdown_status");
  }
};

REGISTER_EXAMPLE_SCREEN(dropdown_states_lab, "System Demos",
                        "empty dropdowns at full size, and an open tray "
                        "that survives its own trigger",
                        DropdownStatesLab)
