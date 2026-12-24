#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <algorithm>
#include <format>
#include <map>
#include <set>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// AH #851 (ElementResult in a container) and #813 (with_order). One loop
// builds the chips into an array and a map, a stored result outlives the
// guest chip it came from, and the two composers below are built in exactly
// the same source order -- only the second says with_order.
struct StoredResultsLab : ScreenSystem<UIContext<InputAction>> {
  int selected = 2;
  bool guest_present = true;
  ElementResult guest; // kept across frames on purpose
  ElementResult never_built;
  std::string last_clicked = "nothing yet";

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(context, entity, theme_presets::neon_dark(),
                              ScreenOptions{.bg_name = "stored_results_bg",
                                            .centered_stage = true,
                                            .stage_width = 1144,
                                            .lab_defaults = true});
    const float s = frame.s;
    lab::header(frame, "Stored results and child order",
                "Chips in an array, a result that outlives its widget, and "
                "rows that move without the source moving.",
                {.title_name = "stored_results_title"});

    lab::section(frame, {0, 140, 700, 252}, "Six chips, one loop, one array",
                 {.name = "stored_chips_panel"});
    auto row = div(context, mk(frame.root.ent(), 100),
                   frame.layout(30, 196, 640, 120)
                       .with_flex_direction(FlexDirection::Row)
                       .with_wrap()
                       .with_gap(pixels(12 * s))
                       .with_debug_name("stored_chip_row"));
    const std::array<const char *, 6> names{"Design", "Music", "Games",
                                            "Cooking", "Travel", "Code"};
    std::array<ElementResult, 6> chips;
    for (size_t i = 0; i < chips.size(); ++i) {
      chips[i] = button(
          context, mk(row.ent(), static_cast<int>(i)),
          ComponentConfig{}
              .with_size(ComponentSize{pixels(196 * s), pixels(50 * s)})
              .with_label(names[i])
              .with_font("AtkinsonMock", pixels(19 * s))
              .with_custom_background(
                  static_cast<int>(i) == selected
                      ? frame.theme.primary
                      : frame.theme.raised_surface())
              .with_corner_radius(25 * s)
              .with_margin(Margin{.bottom = pixels(12 * s)})
              .with_skip_grid_snap()
              .with_debug_name(std::format("stored_chip_{}", i)));
      if (chips[i])
        selected = static_cast<int>(i);
    }
    // The containers a reference ruled out, asked real questions.
    std::vector<ElementResult> grown;
    grown.resize(chips.size());
    std::map<std::string, ElementResult> by_name;
    std::set<afterhours::EntityID> ids;
    int live_count = 0;
    for (size_t i = 0; i < chips.size(); ++i) {
      grown[i] = chips[i];
      by_name[names[i]] = chips[i];
      ids.insert(chips[i].id());
      live_count += chips[i].live() ? 1 : 0;
    }
    frame.text(std::format("{} chips, {} live, {} distinct ids. The map's "
                           "Games is chip 2: {}.",
                           chips.size(), live_count, ids.size(),
                           by_name["Games"].id() == grown[2].id() ? "yes" : "no"),
               30, 330, 640, 26, 17, {.name = "stored_readout"});
    frame.text(std::format("Selected: {}", names[static_cast<size_t>(selected)]),
               30, 358, 640, 24, 16,
               {.name = "stored_selected", .muted = true});

    lab::section(frame, {724, 140, 420, 252}, "A result kept too long",
                 {.name = "stored_guest_panel"});
    if (guest_present) {
      guest = button(context, mk(frame.root.ent(), 200),
                     frame.layout(754, 200, 200, 50)
                         .with_label("Guest chip")
                         .with_font("AtkinsonMock", pixels(19 * s))
                         .with_background(Theme::Usage::Secondary)
                         .with_corner_radius(25 * s)
                         .with_debug_name("stored_guest"));
    } else {
      frame.text("The guest chip isn't built any more.", 754, 212, 360, 26,
                 17, {.muted = true});
    }
    if (frame.button(guest_present ? "Remove the guest" : "Bring it back",
                     754, 268, 220,
                     {.name = "stored_guest_toggle", .height = 40}))
      guest_present = !guest_present;
    frame.text(std::format("Stored guest result: {}",
                           guest.live() ? "live" : "not live"),
               754, 326, 360, 26, 18, {.name = "stored_guest_readout"});
    frame.text(std::format("A result nothing built: {}",
                           never_built.live() ? "live" : "not live"),
               754, 356, 360, 24, 16, {.muted = true});

    lab::section(frame, {0, 408, 1144, 292},
                 "Same source order in both composers: input, meter, chips",
                 {.name = "child_order_panel"});
    for (int panel = 0; panel < 2; ++panel) {
      const float x = panel == 0 ? 30.f : 594.f;
      const std::string prefix = panel == 0 ? "plain" : "ordered";
      frame.text(panel == 0 ? "Default order" : "Meter and chips say with_order(-1)",
                 x, 462, 520, 26, 18,
                 {.name = std::format("{}_heading", prefix),
                  .key = 310 + panel});
      auto shell = frame.column(frame.root.ent(), x, 494, 520, 168, 10,
                                std::format("{}_composer", prefix),
                                frame.theme.raised_surface());
      auto column = frame.column(shell.ent(), 18, 14, 484, 154, 10);
      const int lifted = panel == 0 ? 0 : -1;
      const auto row_config = [&](float h, const char *label,
                                  afterhours::Color bg, const std::string &name,
                                  int order) {
        return ComponentConfig{}
            .with_size(ComponentSize{pixels(484 * s), pixels(h * s)})
            .with_label(label)
            .with_font("AtkinsonMock", pixels(18 * s))
            .with_custom_background(bg)
            .with_corner_radius(10 * s)
            .with_order(order)
            .with_skip_grid_snap()
            .with_debug_name(name);
      };
      // Built first, both times.
      if (button(context, mk(column.ent(), 0),
                 row_config(56, "Input", frame.theme.background,
                            std::format("{}_input", prefix), 0)))
        last_clicked = std::format("{} input", prefix);
      // Built second, and the one a composer wants above the input.
      if (button(context, mk(column.ent(), 1),
                 row_config(38, "Meter", frame.theme.primary,
                            std::format("{}_meter", prefix), lifted)))
        last_clicked = std::format("{} meter", prefix);
      // Built third, tied with the meter, so it stays behind it.
      if (button(context, mk(column.ent(), 2),
                 row_config(38, "Chips", frame.theme.secondary,
                            std::format("{}_chips", prefix), lifted)))
        last_clicked = std::format("{} chips", prefix);
    }
    frame.text(std::format("Tab order and clicks follow the screen, not the "
                           "source. Last clicked: {}.",
                           last_clicked),
               30, 668, 1000, 26, 17,
               {.name = "child_order_readout", .muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(stored_results_lab, "Component Galleries",
                        "chips stored in an array and a map, a retired "
                        "result reporting not live, and children reordered "
                        "without moving their source",
                        StoredResultsLab)
