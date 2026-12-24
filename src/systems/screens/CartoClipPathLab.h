#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <array>
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

struct CartoClipPathLab : ScreenSystem<UIContext<InputAction>> {
  int stage = 1;
  int flags = 0;
  int opens = 0;

  static constexpr float MAP_X = 68, MAP_Y = 140, MAP_W = 840, MAP_H = 430;
  struct Stage {
    const char *label;
    const char *name;
    const char *status;
    float front;
  };
  static constexpr std::array<Stage, 3> STAGES{{
      {"Pencil", "carto_clip_stage_pencil", "Stage: pencil", 0.20f},
      {"Half surveyed", "carto_clip_stage_half", "Stage: half surveyed",
       0.72f},
      {"Finished", "carto_clip_stage_done", "Stage: finished", 1.26f},
  }};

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
    auto fill = [&](int key, float x, float y, float w, float h, auto color,
                    float radius = 0) {
      div(context, mk(parent, key),
          frame.layout(x, y, w, h)
              .with_custom_background(color)
              .with_corner_radius(radius * s)
              .with_ignore_pointer_events());
    };
    fill(0, 0, 0, MAP_W, MAP_H, land);
    if (surveyed)
      for (int i = 0; i < 6; ++i)
        fill(5 + i, 30 + static_cast<float>(i % 3) * 150,
             250 + static_cast<float>(i / 3) * 84, 132, 68,
             afterhours::colors::mix(frame.theme.secondary,
                                     i % 2 ? frame.theme.accent
                                           : frame.theme.surface,
                                     0.35f),
             8);
    for (int i = 0; i < 8; ++i)
      fill(20 + i, 120 + static_cast<float>(i) * 78,
           64 + static_cast<float>(i) * 22, 120, 40, water, 20);
    fill(30, 610, 210, 190, 104, water, 52);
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
      fill(50 + i, 90 + static_cast<float>(i) * 104,
           340 - static_cast<float>(i) * 26, 11, 11,
           surveyed ? frame.theme.error : ink, 6);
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

    // Front points run past the edges; a travelling front has to.
    const float front = STAGES[stage].front;
    auto chart = div(
        context, mk(frame.root.ent(), 9601),
        frame.layout(MAP_X, MAP_Y, MAP_W, MAP_H)
            .with_corner_radius(8 * s)
            .with_clip_path({{0, 0}, {front, 0}, {front - 0.24f, 1}, {0, 1}})
            .with_debug_name("carto_clip_chart"));
    draw_map(frame, chart.ent(), true, "carto_clip_chart");
    auto chart_button = [&](int key, float x, const char *label, auto bg,
                            const char *name) {
      return button(context, mk(chart.ent(), key),
                    frame.layout(x, 360, 170, 48)
                        .with_label(label)
                        .with_font("AtkinsonMock", pixels(18 * s))
                        .with_custom_background(bg)
                        .with_custom_text_color(frame.theme.surface)
                        .with_corner_radius(8 * s)
                        .with_debug_name(name));
    };
    if (chart_button(70, 32, "Plant a flag", frame.theme.error,
                     "carto_clip_flag"))
      ++flags;
    if (chart_button(71, 638, "Open journal", frame.theme.primary,
                     "carto_clip_journal"))
      ++opens;

    // Concave: ear clipping keeps the notch, a fan would fill it.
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
    frame.text(STAGES[stage].status, 958, 502, 240, 28, 18,
               {.name = "carto_clip_stage", .muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(carto_clip_path_lab, "System Demos",
                        "a chart clipped to a diagonal sweep over its pencil "
                        "sketch",
                        CartoClipPathLab)
