#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <array>
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// Containers that answer pointer questions from the same hit walk that
// picks click targets (afterhours #773), plus a popover that owns its
// anchor (#801). The cards stay plain divs, so they never become Tab
// stops, and the readouts say who each press actually landed on.
struct PointerDoorsLab : ScreenSystem<UIContext<InputAction>> {
  int selected = -1;
  int card_clicks = 0;
  int open_clicks = 0;
  int cover_clicks = 0;
  int under_clicks = 0;
  int through_clicks = 0;
  bool branch_open = false;
  int branch = 0;

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{.bg_name = "pointer_doors_bg",
                      .centered_stage = true,
                      .stage_width = 1144,
                      .lab_defaults = true});
    const float s = frame.s;
    lab::header(frame, "Pointer doors",
                "Plain cards answer the real hit walk. The popover owns "
                "its anchor, so clicking it again closes the panel.",
                {.title_name = "pointer_doors_title"});

    const auto pressable = [&](int id, float x, float y, float w, float h,
                               afterhours::Color fill,
                               const std::string &name, bool chosen = false) {
      auto config = frame.layout(x, y, w, h)
                        .with_custom_background(fill)
                        .with_corner_radius(10 * s)
                        .with_debug_name(name);
      if (chosen)
        config.with_border(
            afterhours::colors::lighten(frame.theme.accent, 0.45f), 3 * s);
      return div(context, mk(frame.root.ent(), id), config);
    };

    lab::section(frame, {0, 138, 700, 312}, "Project cards (plain divs)",
                 {.name = "pointer_cards_panel"});
    lab::section(frame, {724, 138, 420, 312}, "Who is on top",
                 {.name = "pointer_stack_panel"});

    // Two cards nobody gave a click listener. Asking clicked() is what
    // puts one in the hit walk for that frame.
    constexpr std::array<const char *, 2> NAMES{"Atlas", "Beacon"};
    constexpr std::array<const char *, 2> NOTES{
        "Click the card to select it. The button still wins its own area.",
        "Div only. It takes presses, but Tab never lands here."};
    std::string held = "none";
    for (int i = 0; i < 2; ++i) {
      const float x = 20 + static_cast<float>(i) * 340;
      auto card = pressable(10 + i, x, 190, 320, 148,
                            frame.theme.raised_surface(),
                            std::format("pointer_card_{}", i), selected == i);
      if (card.clicked()) {
        selected = i;
        ++card_clicks;
      }
      if (card.pressed_inside())
        held = NAMES[i];
      frame.text(NAMES[i], x + 18, 206, 284, 30, 23,
                 {.bold = true, .key = 20 + i * 2});
      frame.text(NOTES[i], x + 18, 242, 280, 48, 16,
                 {.muted = true, .key = 21 + i * 2});
      if (i == 0 &&
          frame.button(card.ent(), "Open Atlas", 18, 100, 136,
                       {.name = "pointer_open_atlas",
                        .primary = true,
                        .height = 36}))
        ++open_clicks;
    }
    frame.text(std::format("Selected: {}    Held: {}",
                           selected < 0 ? "none" : NAMES[selected], held),
               20, 356, 660, 26, 18, {.name = "pointer_card_state"});
    frame.text(std::format("Card clicks: {}    Open Atlas clicks: {}",
                           card_clicks, open_clicks),
               20, 386, 660, 26, 17,
               {.name = "pointer_card_counts", .muted = true});

    // A queried cover really is on top, so it takes the overlap while
    // the exposed part of the button still fires.
    if (button(context, mk(frame.root.ent(), 30),
               frame.layout(744, 214, 280, 58)
                   .with_background(Theme::Usage::Primary)
                   .with_corner_radius(8 * s)
                   .with_debug_name("pointer_under")))
      ++under_clicks;
    frame.text("Button under", 758, 232, 126, 24, 17, {.key = 31});
    auto cover = pressable(32, 890, 188, 234, 112, frame.theme.secondary,
                           "pointer_cover");
    if (cover.clicked())
      ++cover_clicks;
    frame.text("Queried cover", 908, 204, 200, 28, 20,
               {.bold = true, .key = 33});
    frame.text("Takes presses in the overlap.", 908, 238, 198, 46, 16,
               {.muted = true, .key = 34});

    // The veil gets only the inspector question. It can be named as the
    // topmost thing under the pointer without eating the click meant
    // for the button behind it.
    if (button(context, mk(frame.root.ent(), 40),
               frame.layout(744, 326, 380, 50)
                   .with_label("Click through")
                   .with_font(frame.font, pixels(18 * s))
                   .with_alignment(TextAlignment::Left)
                   .with_background(Theme::Usage::Primary)
                   .with_corner_radius(8 * s)
                   .with_debug_name("pointer_through")))
      ++through_clicks;
    auto veil = div(
        context, mk(frame.root.ent(), 41),
        frame.layout(856, 314, 268, 74)
            .with_custom_background(
                afterhours::colors::opacity_pct(frame.theme.accent, 0.72f))
            .with_corner_radius(10 * s)
            .with_debug_name("pointer_veil"));
    const bool inspecting_veil = veil.pointer_inside_non_consuming();
    frame.text("Inspector veil", 874, 326, 220, 26, 19,
               {.bold = true, .key = 42});
    frame.text("Named on top, eats nothing.", 874, 354, 232, 24, 16,
               {.key = 43});
    frame.text(std::format("Cover: {}   Under: {}   Through: {}",
                           cover_clicks, under_clicks, through_clicks),
               744, 398, 380, 24, 17, {.name = "pointer_stack_counts"});
    frame.text(std::format("Inspector: {}",
                           inspecting_veil ? "veil" : "none"),
               744, 422, 380, 22, 16,
               {.name = "pointer_inspector", .muted = true});

    lab::section(frame, {0, 466, 1144, 230}, "Branch popover",
                 {.name = "pointer_popover_panel"});
    constexpr std::array<const char *, 3> BRANCHES{"main", "release/2.4",
                                                    "fix/tab-focus"};
    // Don't flip branch_open for this click. The anchor spelling owns
    // the toggle, which is the whole point of #801.
    auto anchor = button(
        context, mk(frame.root.ent(), 50),
        frame.layout(20, 514, 240, 44)
            .with_label(std::format("Branch: {}", BRANCHES[branch]))
            .with_font(frame.font, pixels(18 * s))
            .with_background(Theme::Usage::Primary)
            .with_corner_radius(8 * s)
            .with_debug_name("pointer_branch_anchor"));
    if (auto pop = popover(
            context, mk(frame.root.ent(), 51), anchor, branch_open,
            overlay::Placement::Below,
            ComponentConfig{}
                .with_size({pixels(340 * s), pixels(128 * s)})
                .with_border(frame.theme.control_border(), 1 * s)
                .with_corner_radius(10 * s)
                .with_skip_grid_snap()
                .with_debug_name("pointer_branch_popover"))) {
      auto body = vstack(
          context, mk(pop.ent(), 0),
          ComponentConfig{}
              .with_size({percent(1.f), percent(1.f)})
              .with_padding(Padding::all(pixels(10 * s)))
              .with_gap(pixels(4 * s))
              .with_background(Theme::Usage::None)
              .with_debug_name("pointer_branch_body"));
      for (int i = 0; i < 3; ++i) {
        if (button(context, mk(body.ent(), i),
                   ComponentConfig{}
                       .with_size({percent(1.f), pixels(34 * s)})
                       .with_label(BRANCHES[i])
                       .with_alignment(TextAlignment::Left)
                       .with_font(frame.font, pixels(17 * s))
                       .with_background(i == branch ? Theme::Usage::Primary
                                                    : Theme::Usage::Secondary)
                       .with_corner_radius(6 * s)
                       .with_skip_grid_snap()
                       .with_debug_name(std::format("pointer_branch_{}", i)))) {
          branch = i;
          branch_open = false;
        }
      }
    }
    frame.text(std::format("Panel: {}", branch_open ? "open" : "closed"), 284,
               522, 170, 28, 18, {.name = "pointer_panel_state"});
    frame.text("Click Branch, then click Branch again. Dismissal happens "
               "on the press and the click lands later, but the popover "
               "remembers that press, so the panel stays closed instead "
               "of reopening.",
               500, 514, 624, 76, 17, {.muted = true, .key = 60});
    frame.text(std::format("Current branch: {}", BRANCHES[branch]), 500, 606,
               400, 26, 17, {.name = "pointer_current_branch"});
  }
};

REGISTER_EXAMPLE_SCREEN(pointer_doors_lab, "System Demos",
                        "plain cards answering clicked() from the hit "
                        "walk, and a popover that owns its anchor",
                        PointerDoorsLab)
