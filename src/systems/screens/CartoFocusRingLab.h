#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <array>
#include <cmath>
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// The surveyor's desk, where the focused object needs more than a form
// control's outline. The theme carries the halo, lift and 0.16s transition;
// the compass overrides just its halo spread, and the rest still comes from
// the theme. Only one object owns the ring at a time, which is the real
// shape of the feature, so Tab moves it rather than the screen drawing
// four states side by side.
struct CartoFocusRingLab : ScreenSystem<UIContext<InputAction>> {
  bool seeded_focus = false;
  std::string opened = "Nothing opened yet";

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    const float s =
        std::min(context.screen_width / 1280.f, context.screen_height / 720.f);
    auto theme = theme_presets::cozy_kraft();
    theme.focus = theme.error;
    theme.focus_ring_style = {
        .halo_spread = 13 * s,
        .halo_color = afterhours::colors::opacity_pct(theme.error, 0.45f),
        .hover_offset = -12 * s,
        .brightness = 0.16f,
        .transition_seconds = 0.16f};
    auto frame = begin_screen(context, entity, theme,
                              ScreenOptions{
                                  .bg_name = "carto_ring_bg",
                                  .centered_stage = true,
                                  .stage_width = 1280,
                                  .lab_defaults = true,
                              });
    lab::header(frame, "The surveyor's desk",
                "Tab moves the ring. Hover the focused object and the ring "
                "opens outward.",
                {.title_name = "carto_ring_title", .x = 68});

    frame.panel(68, 140, 1144, 484, "carto_ring_desk");
    div(context, mk(frame.root.ent(), ScreenFrame::identity("carto_desk", {})),
        frame.layout(68, 140, 1144, 484)
            .with_custom_background(frame.theme.primary)
            .with_corner_radius(12 * s)
            .with_ignore_pointer_events()
            .with_debug_name("carto_desk"));

    struct Object {
      const char *name;
      const char *label;
      float x, y, w, h, radius, halo;
    };
    constexpr std::array<Object, 3> OBJECTS{{
        {"carto_ring_chart", "chart", 124, 182, 396, 360, 8, 13},
        {"carto_ring_journal", "journal", 580, 182, 252, 360, 10, 13},
        {"carto_ring_compass", "compass", 892, 214, 240, 240, 120, 6},
    }};

    std::array<afterhours::Entity *, 3> ents{};
    // The chart, with the straits drawn from ordinary imm children.
    auto chart_config = frame.layout(124, 182, 396, 360)
                            .with_custom_background(frame.theme.surface)
                            .with_border(frame.theme.control_border(), 1)
                            .with_corner_radius(8 * s)
                            .with_focus_ring_offset(-5 * s)
                            .with_debug_name("carto_ring_chart");
    auto chart = button(context, mk(frame.root.ent(), 8101), chart_config);
    if (chart)
      opened = "Opened: chart of the straits";
    ents[0] = &chart.ent();
    div(context, mk(chart.ent(), 0),
        frame.layout(180, 54, 190, 92)
            .with_custom_background(frame.theme.secondary)
            .with_corner_radius(46 * s)
            .with_ignore_pointer_events());
    for (int i = 0; i < 3; ++i) {
      const float inset = static_cast<float>(i) * 26;
      div(context, mk(chart.ent(), 10 + i),
          frame
              .layout(34 + inset, 158 + inset * 0.5f, 230 - 2 * inset,
                      110 - inset)
              .with_background(Theme::Usage::None)
              .with_border(frame.theme.font_muted, 1)
              .with_corner_radius(50 * s)
              .with_ignore_pointer_events());
    }
    for (int i = 0; i < 6; ++i)
      div(context, mk(chart.ent(), 20 + i),
          frame
              .layout(48 + static_cast<float>(i) * 58,
                      250 - static_cast<float>(i) * 18, 10, 10)
              .with_custom_background(frame.theme.error)
              .with_corner_radius(5 * s)
              .with_ignore_pointer_events());
    frame.text(chart.ent(), "Chart of the straits", 28, 312, 340, 30, 21,
               {.name = "carto_ring_chart_label", .bold = true});

    auto journal = button(context, mk(frame.root.ent(), 8201),
                          frame.layout(580, 182, 252, 360)
                              .with_custom_background(frame.theme.accent)
                              .with_border(frame.theme.control_border(), 1)
                              .with_corner_radius(10 * s)
                              .with_focus_ring_offset(-5 * s)
                              .with_debug_name("carto_ring_journal"));
    if (journal)
      opened = "Opened: field journal";
    ents[1] = &journal.ent();
    div(context, mk(journal.ent(), 0),
        frame.layout(0, 0, 26, 360)
            .with_custom_background(frame.theme.primary)
            .with_ignore_pointer_events());
    frame.text(journal.ent(), "Field journal", 48, 44, 180, 32, 23,
               {.name = "carto_ring_journal_label", .bold = true});
    frame.text(journal.ent(), "the valley, day nine", 48, 82, 180, 26, 16,
               {.name = "carto_ring_journal_note", .muted = true});
    for (int i = 0; i < 5; ++i)
      div(context, mk(journal.ent(), 10 + i),
          frame.layout(48, 150 + static_cast<float>(i) * 34, 158, 3)
              .with_custom_background(frame.theme.font_muted)
              .with_ignore_pointer_events());

    // Only the spread is the compass's own. Hover offset, lift and the
    // transition resolve from the theme, field by field.
    auto compass = button(context, mk(frame.root.ent(), 8301),
                          frame.layout(892, 214, 240, 240)
                              .with_custom_background(frame.theme.surface)
                              .with_border(frame.theme.primary, 4)
                              .with_corner_radius(120 * s)
                              .with_focus_ring_offset(-5 * s)
                              .with_focus_ring_style({.halo_spread = 6 * s})
                              .with_debug_name("carto_ring_compass"));
    if (compass)
      opened = "Opened: brass compass";
    ents[2] = &compass.ent();
    div(context, mk(compass.ent(), 0),
        frame.layout(116, 28, 8, 184)
            .with_custom_background(frame.theme.font_muted)
            .with_ignore_pointer_events());
    div(context, mk(compass.ent(), 1),
        frame.layout(28, 116, 184, 8)
            .with_custom_background(frame.theme.font_muted)
            .with_ignore_pointer_events());
    div(context, mk(compass.ent(), 2),
        frame.layout(112, 36, 16, 84)
            .with_custom_background(frame.theme.error)
            .with_corner_radius(8 * s)
            .with_ignore_pointer_events());
    frame.text(compass.ent(), "N", 106, 6, 28, 26, 19,
               {.name = "carto_ring_compass_n", .bold = true});
    frame.text(
        "Brass compass", 892, 478, 240, 28, 18,
        {.name = "carto_ring_compass_label", .color = frame.theme.surface});

    if (!seeded_focus) {
      context.set_focus(chart.ent().id);
      seeded_focus = true;
    }

    // The readout reads the transition the renderer advanced last frame.
    // Resolving focus_ring_for here instead looks like the honest thing
    // and isn't: hot_id isn't known until after the build, and the
    // frame-index guard then stops the renderer stepping the transition
    // again, so hover never happens at all.
    std::string readout = "Ring: none";
    for (int i = 0; i < 3; ++i) {
      if (context.visual_focus_id != ents[i]->id)
        continue;
      const auto &transition = context.focus_ring_transition;
      const bool mine = transition.entity == ents[i]->id;
      const float hover = mine ? transition.hover : 0.f;
      const float arrived = mine ? transition.appearance : 0.f;
      readout = std::format(
          "Ring: {}  ·  {}px out  ·  halo {}  ·  hover {}%  ·  arrived {}%",
          OBJECTS[i].label, std::lround((5 + 7 * hover) * s),
          std::lround(OBJECTS[i].halo * s), std::lround(hover * 100),
          std::lround(arrived * 100));
    }
    frame.text(readout, 68, 644, 760, 28, 18, {.name = "carto_ring_readout"});
    frame.text(opened, 852, 644, 360, 28, 18,
               {.name = "carto_ring_opened", .muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(carto_focus_ring_lab, "System Demos",
                        "focus ring halo, hover offset and transition on a "
                        "desk",
                        CartoFocusRingLab)
