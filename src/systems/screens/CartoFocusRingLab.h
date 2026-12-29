#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <array>
#include <cmath>
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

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
    auto object = [&](int i, auto bg, auto border, float bw, const char *msg) {
      const auto &o = OBJECTS[i];
      auto config = frame.layout(o.x, o.y, o.w, o.h)
                        .with_custom_background(bg)
                        .with_border(border, bw)
                        .with_corner_radius(o.radius * s)
                        .with_focus_ring_offset(-5 * s)
                        .with_debug_name(o.name);
      if (i == 2) // compass only: the rest resolves from the theme
        config.with_focus_ring_style({.halo_spread = 6 * s});
      auto result = button(context, mk(frame.root.ent(), 8101 + i * 100), config);
      if (result)
        opened = msg;
      ents[i] = &result.ent();
      return result;
    };
    auto fill = [&](afterhours::Entity &parent, int key, float x, float y,
                    float w, float h, auto color, float radius = 0) {
      div(context, mk(parent, key),
          frame.layout(x, y, w, h)
              .with_custom_background(color)
              .with_corner_radius(radius * s)
              .with_ignore_pointer_events());
    };
    auto chart = object(0, frame.theme.surface, frame.theme.control_border(),
                        1, "Opened: chart of the straits");
    fill(chart.ent(), 0, 180, 54, 190, 92, frame.theme.secondary, 46);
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
      fill(chart.ent(), 20 + i, 48 + static_cast<float>(i) * 58,
           250 - static_cast<float>(i) * 18, 10, 10, frame.theme.error, 5);
    frame.text(chart.ent(), "Chart of the straits", 28, 312, 340, 30, 21,
               {.name = "carto_ring_chart_label", .bold = true});

    auto journal = object(1, frame.theme.accent, frame.theme.control_border(),
                          1, "Opened: field journal");
    // Button children measure from the box now; keep the spine inside
    // the journal instead of blending into the desk at its edge.
    fill(journal.ent(), 0, 16, 0, 26, 360, frame.theme.primary);
    frame.text(journal.ent(), "Field journal", 48, 44, 180, 32, 23,
               {.name = "carto_ring_journal_label", .bold = true});
    frame.text(journal.ent(), "the valley, day nine", 48, 82, 180, 26, 16,
               {.name = "carto_ring_journal_note", .muted = true});
    for (int i = 0; i < 5; ++i)
      fill(journal.ent(), 10 + i, 48, 150 + static_cast<float>(i) * 34, 158,
           3, frame.theme.font_muted);

    auto compass = object(2, frame.theme.surface, frame.theme.primary, 4,
                          "Opened: brass compass");
    fill(compass.ent(), 0, 116, 28, 8, 184, frame.theme.font_muted);
    fill(compass.ent(), 1, 28, 116, 184, 8, frame.theme.font_muted);
    fill(compass.ent(), 2, 112, 36, 16, 84, frame.theme.error, 8);
    frame.text(compass.ent(), "N", 106, 6, 28, 26, 19,
               {.name = "carto_ring_compass_n", .bold = true});
    frame.text(
        "Brass compass", 892, 478, 240, 28, 18,
        {.name = "carto_ring_compass_label", .color = frame.theme.surface});

    if (!seeded_focus) {
      context.set_focus(chart.ent().id);
      seeded_focus = true;
    }

    // Read last frame's transition: resolving here blocks the renderer's step.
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
