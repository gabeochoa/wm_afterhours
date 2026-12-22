#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// The lab chrome itself: header band with an action, a section, a
// specimen grid that hands back rects, readouts and a status line. This
// screen is the template to copy for a new lab, so it uses the defaults
// wherever they're good enough and says so in its own readouts.
struct LabChromeLab : ScreenSystem<UIContext<InputAction>> {
  bool filled = true;
  int chosen = 1;

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{
            .bg_name = "lab_chrome_bg",
            .centered_stage = true,
            .stage_width = 1144,
            .lab_defaults = true,
        });
    const auto action = lab::header(
        frame, "Lab chrome",
        "The furniture a lab puts around its specimens, at its defaults.",
        {
            .title_name = "lab_chrome_title",
            .action_w = 200,
        });
    if (frame.button(filled ? "Outline only" : "Filled cards", action.x,
                     action.y, action.w,
                     {.name = "lab_chrome_toggle", .height = action.h}))
      filled = !filled;

    const auto body = lab::section(
        frame, {0, 140, 1144, 300}, "Specimens",
        {.name = "lab_chrome_specimens", .title_x = 20, .title_y = 16});
    constexpr std::array<const char *, 6> names{
        "First", "Second", "Third", "Fourth", "Fifth", "Sixth"};
    const auto cards = lab::grid(body.x + 20, body.y + 12, 3, 6, 356, 104,
                                 372, 120);
    for (int i = 0; i < 6; ++i) {
      const auto rect = lab::card(
          frame, cards[i], names[i],
          {.name = "lab_chrome_card_" + std::to_string(i),
           .background = filled ? frame.theme.raised_surface()
                                : frame.theme.surface,
           .key = i * 4});
      if (frame.button(i == chosen ? "Chosen" : "Choose", rect.x + 16,
                       rect.y + 52, 130,
                       {.name = "lab_chrome_choose_" + std::to_string(i),
                        .primary = i == chosen,
                        .key = i * 4 + 2}))
        chosen = i;
      frame.text(std::to_string(static_cast<int>(rect.w)) + " x " +
                     std::to_string(static_cast<int>(rect.h)) + " design px",
                 rect.x + 162, rect.y + 62, 180, 24, 16,
                 {.muted = true, .key = i * 4 + 3});
    }

    lab::section(frame, {0, 464, 1144, 168}, "What this screen didn't write",
                 {.name = "lab_chrome_readouts"});
    const std::array<std::pair<std::string, std::string>, 4> rows{{
        {"Chosen specimen", names[chosen]},
        {"Cards", filled ? "filled" : "outline only"},
        {"Grid", "3 columns, 372 pitch, rects handed back"},
        {"", "Captions stay at the call site; the kit owns placement only."},
    }};
    lab::readouts(frame, 20, 524, 1104, rows,
                  {.row_h = 26, .name_prefix = "lab_chrome_readout"});
    lab::status(frame,
                "Copy this screen for a new lab. Absolute labs keep their "
                "own geometry; GalleryPage flows the same furniture.",
                0, 652, 1144, "lab_chrome_status");
  }
};

REGISTER_EXAMPLE_SCREEN(lab_chrome_lab, "System Demos",
                        "lab header, sections, specimen grid, readouts and "
                        "status at their defaults",
                        LabChromeLab)
