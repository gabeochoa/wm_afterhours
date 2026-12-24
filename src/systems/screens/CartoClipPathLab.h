#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <array>
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// The straits being surveyed, pencil underneath and the finished chart
// sweeping across it on a diagonal front. Both maps come from the same
// function, so the sweep is the only difference between them, and the
// polygon runs past the box's edges the way a travelling front has to.
// The signpost below is the concave case: its notch stays desk.
struct CartoClipPathLab : ScreenSystem<UIContext<InputAction>> {
  int stage = 1; // 0 pencil, 1 half surveyed, 2 finished
  int flags = 0;
  int opens = 0;

  static constexpr float MAP_X = 68, MAP_Y = 140, MAP_W = 840, MAP_H = 430;

  void draw_map(ScreenFrame &frame, afterhours::Entity &parent, bool surveyed,
                const std::string &prefix) {
    const float s = frame.s;
    const auto ink = surveyed ? frame.theme.primary : frame.theme.font_muted;
    const auto land = surveyed ? frame.theme.secondary : frame.theme.surface;
    const auto water = surveyed
                           ? afterhours::colors::mix(frame.theme.secondary,
                                                     frame.theme.primary, 0.45f)
                           : frame.theme.raised_surface();
    auto &context = *frame.context;

    div(context, mk(parent, 0),
        frame.layout(0, 0, MAP_W, MAP_H)
            .with_custom_background(land)
            .with_ignore_pointer_events());
    // Fields on the finished chart, blank paper on the sketch.
    if (surveyed)
      for (int i = 0; i < 6; ++i)
        div(context, mk(parent, 5 + i),
            frame
                .layout(30 + static_cast<float>(i % 3) * 150,
                        250 + static_cast<float>(i / 3) * 84, 132, 68)
                .with_custom_background(afterhours::colors::mix(
                    frame.theme.secondary,
                    i % 2 ? frame.theme.accent : frame.theme.surface, 0.35f))
                .with_corner_radius(8 * s)
                .with_ignore_pointer_events());
    // The strait itself, then the lake it feeds.
    for (int i = 0; i < 8; ++i)
      div(context, mk(parent, 20 + i),
          frame
              .layout(120 + static_cast<float>(i) * 78,
                      64 + static_cast<float>(i) * 22, 120, 40)
              .with_custom_background(water)
              .with_corner_radius(20 * s)
              .with_ignore_pointer_events());
    div(context, mk(parent, 30),
        frame.layout(610, 210, 190, 104)
            .with_custom_background(water)
            .with_corner_radius(52 * s)
            .with_ignore_pointer_events());
    for (int i = 0; i < 4; ++i) {
      const float inset = static_cast<float>(i) * 30;
      div(context, mk(parent, 40 + i),
          frame
              .layout(70 + inset, 150 + inset * 0.45f, 320 - 2 * inset,
                      150 - inset * 0.9f)
              .with_background(Theme::Usage::None)
              .with_border(ink, 1)
              .with_corner_radius(70 * s)
              .with_ignore_pointer_events());
    }
    for (int i = 0; i < 7; ++i)
      div(context, mk(parent, 50 + i),
          frame
              .layout(90 + static_cast<float>(i) * 104,
                      340 - static_cast<float>(i) * 26, 11, 11)
              .with_custom_background(surveyed ? frame.theme.error : ink)
              .with_corner_radius(6 * s)
              .with_ignore_pointer_events());
    frame.text(parent, surveyed ? "the straits, surveyed" : "the straits", 32,
               24, 360, 32, 24,
               {.name = prefix + "_label",
                .bold = surveyed,
                .color = surveyed ? frame.theme.font : frame.theme.font_muted});
    frame.text(
        parent, "Lake Imogen", 646, 246, 160, 26, 17,
        {.name = prefix + "_lake",
         .color = surveyed ? frame.theme.surface : frame.theme.font_muted});
    frame.text(parent, "N", 788, 20, 30, 28, 20,
               {.name = prefix + "_north", .bold = true, .color = ink});
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(context, entity, theme_presets::cozy_kraft(),
                              ScreenOptions{
                                  .bg_name = "carto_clip_bg",
                                  .centered_stage = true,
                                  .stage_width = 1280,
                                  .lab_defaults = true,
                              });
    const float s = frame.s;
    lab::header(frame, "Surveying the straits",
                "The finished chart sweeps across the pencil sketch on a "
                "diagonal front.",
                {.title_name = "carto_clip_title", .x = 68});

    auto sketch = div(context, mk(frame.root.ent(), 9501),
                      frame.layout(MAP_X, MAP_Y, MAP_W, MAP_H)
                          .with_border(frame.theme.control_border(), 2)
                          .with_corner_radius(8 * s)
                          .with_debug_name("carto_clip_sketch"));
    draw_map(frame, sketch.ent(), false, "carto_clip_sketch");

    // The front travels past both edges, which is why the points are
    // allowed outside the box.
    const float front = stage == 0 ? 0.20f : stage == 1 ? 0.72f : 1.26f;
    auto chart = div(
        context, mk(frame.root.ent(), 9601),
        frame.layout(MAP_X, MAP_Y, MAP_W, MAP_H)
            .with_corner_radius(8 * s)
            .with_clip_path({{0, 0}, {front, 0}, {front - 0.24f, 1}, {0, 1}})
            .with_debug_name("carto_clip_chart"));
    draw_map(frame, chart.ent(), true, "carto_clip_chart");
    if (button(context, mk(chart.ent(), 70),
               frame.layout(32, 360, 170, 48)
                   .with_label("Plant a flag")
                   .with_font("AtkinsonMock", pixels(18 * s))
                   .with_custom_background(frame.theme.error)
                   .with_custom_text_color(frame.theme.surface)
                   .with_corner_radius(8 * s)
                   .with_debug_name("carto_clip_flag")))
      ++flags;
    // Under the pencil until the front reaches it.
    if (button(context, mk(chart.ent(), 71),
               frame.layout(638, 360, 170, 48)
                   .with_label("Open journal")
                   .with_font("AtkinsonMock", pixels(18 * s))
                   .with_custom_background(frame.theme.primary)
                   .with_custom_text_color(frame.theme.surface)
                   .with_corner_radius(8 * s)
                   .with_debug_name("carto_clip_journal")))
      ++opens;

    // A concave signpost. Ear clipping keeps the notch; a fan would fill it.
    auto sign = div(context, mk(frame.root.ent(), 9701),
                    frame.layout(68, 592, 360, 82)
                        .with_custom_background(frame.theme.accent)
                        .with_clip_path({{0, 0},
                                         {0.64f, 0},
                                         {1, 0.5f},
                                         {0.64f, 1},
                                         {0, 1},
                                         {0.28f, 0.5f}})
                        .with_debug_name("carto_clip_sign"));
    frame.text(sign.ent(), "next valley", 140, 26, 180, 30, 20,
               {.name = "carto_clip_sign_label", .bold = true});

    frame.panel(932, 140, 280, 534, "carto_clip_side");
    frame.text("Survey", 958, 166, 220, 32, 24,
               {.name = "carto_clip_side_title", .bold = true});
    struct Stage {
      const char *label;
      const char *name;
    };
    constexpr std::array<Stage, 3> STAGES{{
        {"Pencil", "carto_clip_stage_pencil"},
        {"Half surveyed", "carto_clip_stage_half"},
        {"Finished", "carto_clip_stage_done"},
    }};
    for (int i = 0; i < 3; ++i) {
      if (button(context, mk(frame.root.ent(), 9800 + i),
                 frame.layout(958, 220 + static_cast<float>(i) * 60, 228, 46)
                     .with_label(STAGES[i].label)
                     .with_font("AtkinsonMock", pixels(18 * s))
                     .with_custom_background(stage == i ? frame.theme.primary
                                                        : frame.theme.surface)
                     .with_custom_text_color(stage == i ? frame.theme.surface
                                                        : frame.theme.font)
                     .with_border(frame.theme.control_border(), 1)
                     .with_corner_radius(8 * s)
                     .with_debug_name(STAGES[i].name)))
        stage = i;
    }
    frame.text(std::format("Flags planted: {}", flags), 958, 430, 228, 28, 18,
               {.name = "carto_clip_flags"});
    frame.text(std::format("Journal opened {} times", opens), 958, 466, 240, 28,
               18, {.name = "carto_clip_opens"});
    frame.text(stage == 0   ? "Stage: pencil"
               : stage == 1 ? "Stage: half surveyed"
                            : "Stage: finished",
               958, 502, 240, 28, 18,
               {.name = "carto_clip_stage", .muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(carto_clip_path_lab, "System Demos",
                        "a chart clipped to a diagonal sweep over its pencil "
                        "sketch",
                        CartoClipPathLab)
