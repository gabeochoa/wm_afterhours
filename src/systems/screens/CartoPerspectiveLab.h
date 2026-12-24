#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <array>
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

struct CartoPerspectiveLab : ScreenSystem<UIContext<InputAction>> {
  int pose = 1;
  int opens = 0;
  bool bookmark = true;

  static constexpr float COVER_X = 220, COVER_Y = 185, COVER_W = 340,
                         COVER_H = 420;

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(context, entity, theme_presets::cozy_kraft(),
                              ScreenOptions{
                                  .bg_name = "carto_persp_bg",
                                  .centered_stage = true,
                                  .stage_width = 1280,
                                  .lab_defaults = true,
                              });
    const float s = frame.s;
    lab::header(frame, "Field journal",
                "The cover is one imm subtree, hinged at the spine. Its "
                "button clicks where it looks.",
                {.title_name = "carto_persp_title", .x = 68});

    struct Pose {
      const char *label;
      const char *name;
      const char *status;
      float rot_y;
    };
    constexpr std::array<Pose, 3> POSES{{
        {"Flat", "carto_persp_pose_flat", "Pose: flat", 0},
        {"Swinging", "carto_persp_pose_swing", "Pose: swinging", -38.f},
        {"Nearly shut", "carto_persp_pose_shut", "Pose: nearly shut", -64.f},
    }};
    auto fill = [&](afterhours::Entity &parent, int key, float x, float y,
                    float w, float h, auto color, float radius = 0,
                    const char *name = "") {
      div(context, mk(parent, key),
          frame.layout(x, y, w, h)
              .with_custom_background(color)
              .with_corner_radius(radius * s)
              .with_ignore_pointer_events()
              .with_debug_name(name));
    };
    fill(frame.root.ent(), ScreenFrame::identity("carto_persp_desk", {}), 68,
         140, 760, 520, frame.theme.primary, 12, "carto_persp_desk");
    div(context,
        mk(frame.root.ent(), ScreenFrame::identity("carto_persp_pages", {})),
        frame.layout(COVER_X + 18, COVER_Y + 10, COVER_W, COVER_H)
            .with_custom_background(frame.theme.surface)
            .with_border(frame.theme.control_border(), 1)
            .with_corner_radius(6 * s)
            .with_ignore_pointer_events()
            .with_debug_name("carto_persp_pages"));
    for (int i = 0; i < 7; ++i)
      fill(frame.root.ent(), 9100 + i, COVER_X + 70,
           COVER_Y + 70 + static_cast<float>(i) * 42, 250, 3,
           frame.theme.border_muted.value_or(frame.theme.font_muted));

    auto cover_config = frame.layout(COVER_X, COVER_Y, COVER_W, COVER_H)
                            .with_custom_background(frame.theme.secondary)
                            .with_border(frame.theme.primary, 3)
                            .with_corner_radius(10 * s)
                            .with_debug_name("carto_persp_cover");
    if (pose)
      cover_config.with_origin(0.f, 0.5f).with_perspective(
          6.f, POSES[pose].rot_y, 1100 * s);
    auto cover = div(context, mk(frame.root.ent(), 9201), cover_config);
    auto &panel = cover.ent();

    div(context, mk(panel, 0),
        frame.layout(22, 22, COVER_W - 44, COVER_H - 44)
            .with_background(Theme::Usage::None)
            .with_border(frame.theme.primary, 2)
            .with_corner_radius(6 * s)
            .with_ignore_pointer_events());
    fill(panel, 1, 0, 0, 18, COVER_H, frame.theme.primary);
    frame.text(panel, "FIELD NOTES", 44, 52, 260, 44, 34,
               {.name = "carto_persp_cover_title", .bold = true});
    frame.text(panel, "a survey of the valley", 44, 102, 260, 28, 18,
               {.name = "carto_persp_cover_note", .muted = true});
    fill(panel, 2, 44, 150, 252, 132, frame.theme.surface, 6,
         "carto_persp_chart");
    fill(panel, 3, 176, 168, 96, 48, frame.theme.secondary, 24);
    for (int i = 0; i < 3; ++i) {
      const float inset = static_cast<float>(i) * 18;
      div(context, mk(panel, 10 + i),
          frame
              .layout(62 + inset, 206 + inset * 0.4f, 150 - 2 * inset,
                      62 - inset * 0.8f)
              .with_background(Theme::Usage::None)
              .with_border(frame.theme.font_muted, 1)
              .with_corner_radius(30 * s)
              .with_ignore_pointer_events());
    }
    for (int i = 0; i < 5; ++i)
      fill(panel, 20 + i, 66 + static_cast<float>(i) * 46,
           252 - static_cast<float>(i) * 14, 9, 9, frame.theme.error, 5);
    if (bookmark)
      fill(panel, 30, 282, 0, 22, 150, frame.theme.error, 0,
           "carto_persp_bookmark");
    if (button(context, mk(panel, 40),
               frame.layout(85, 322, 170, 48)
                   .with_label("Open journal")
                   .with_font("AtkinsonMock", pixels(18 * s))
                   .with_custom_background(frame.theme.error)
                   .with_custom_text_color(frame.theme.surface)
                   .with_corner_radius(8 * s)
                   .with_debug_name("carto_persp_open")))
      ++opens;

    frame.panel(852, 140, 360, 520, "carto_persp_side");
    frame.text("Cover", 880, 166, 300, 32, 24,
               {.name = "carto_persp_side_title", .bold = true});
    for (int i = 0; i < 3; ++i) {
      if (button(context, mk(frame.root.ent(), 9300 + i),
                 frame.layout(880, 220 + static_cast<float>(i) * 60, 304, 46)
                     .with_label(POSES[i].label)
                     .with_font("AtkinsonMock", pixels(18 * s))
                     .with_custom_background(pose == i ? frame.theme.primary
                                                       : frame.theme.surface)
                     .with_custom_text_color(pose == i ? frame.theme.surface
                                                       : frame.theme.font)
                     .with_border(frame.theme.control_border(), 1)
                     .with_corner_radius(8 * s)
                     .with_debug_name(POSES[i].name)))
        pose = i;
    }
    toggle_switch(context, mk(frame.root.ent(), 9401), bookmark,
                  frame.layout(880, 420, 304, 48)
                      .with_label("Ribbon bookmark")
                      .with_font("AtkinsonMock", pixels(17 * s))
                      .with_debug_name("carto_persp_ribbon"));
    frame.text(std::format("Journal opened {} times", opens), 880, 500, 304, 28,
               18, {.name = "carto_persp_opens"});
    frame.text(POSES[pose].status, 880, 536, 304, 28, 18,
               {.name = "carto_persp_pose", .muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(carto_perspective_lab, "System Demos",
                        "a journal cover tilted in 3D, its imm button "
                        "included",
                        CartoPerspectiveLab)
