#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <array>
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// The field journal caught mid-swing. Everything on the cover is ordinary
// imm content -- a title, a chart, a button -- and the whole subtree tilts
// together, so nothing here fades the contents out the way the game has to
// today. The button is the real check: it takes clicks where the projection
// puts it, not where layout left it.
struct CartoPerspectiveLab : ScreenSystem<UIContext<InputAction>> {
  int pose = 1; // 0 flat, 1 swinging, 2 nearly shut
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

    div(context,
        mk(frame.root.ent(), ScreenFrame::identity("carto_persp_desk", {})),
        frame.layout(68, 140, 760, 520)
            .with_custom_background(frame.theme.primary)
            .with_corner_radius(12 * s)
            .with_ignore_pointer_events()
            .with_debug_name("carto_persp_desk"));
    // The page block the cover is leaving behind.
    div(context,
        mk(frame.root.ent(), ScreenFrame::identity("carto_persp_pages", {})),
        frame.layout(COVER_X + 18, COVER_Y + 10, COVER_W, COVER_H)
            .with_custom_background(frame.theme.surface)
            .with_border(frame.theme.control_border(), 1)
            .with_corner_radius(6 * s)
            .with_ignore_pointer_events()
            .with_debug_name("carto_persp_pages"));
    for (int i = 0; i < 7; ++i)
      div(context, mk(frame.root.ent(), 9100 + i),
          frame
              .layout(COVER_X + 70, COVER_Y + 70 + static_cast<float>(i) * 42,
                      250, 3)
              .with_custom_background(
                  frame.theme.border_muted.value_or(frame.theme.font_muted))
              .with_ignore_pointer_events());

    auto cover_config = frame.layout(COVER_X, COVER_Y, COVER_W, COVER_H)
                            .with_custom_background(frame.theme.secondary)
                            .with_border(frame.theme.primary, 3)
                            .with_corner_radius(10 * s)
                            .with_debug_name("carto_persp_cover");
    if (pose == 1)
      cover_config.with_origin(0.f, 0.5f).with_perspective(6.f, -38.f,
                                                           1100 * s);
    else if (pose == 2)
      cover_config.with_origin(0.f, 0.5f).with_perspective(6.f, -64.f,
                                                           1100 * s);
    auto cover = div(context, mk(frame.root.ent(), 9201), cover_config);
    auto &panel = cover.ent();

    div(context, mk(panel, 0),
        frame.layout(22, 22, COVER_W - 44, COVER_H - 44)
            .with_background(Theme::Usage::None)
            .with_border(frame.theme.primary, 2)
            .with_corner_radius(6 * s)
            .with_ignore_pointer_events());
    div(context, mk(panel, 1),
        frame.layout(0, 0, 18, COVER_H)
            .with_custom_background(frame.theme.primary)
            .with_ignore_pointer_events());
    frame.text(panel, "FIELD NOTES", 44, 52, 260, 44, 34,
               {.name = "carto_persp_cover_title", .bold = true});
    frame.text(panel, "a survey of the valley", 44, 102, 260, 28, 18,
               {.name = "carto_persp_cover_note", .muted = true});
    // A little chart pasted to the cover, so the tilt has detail to carry.
    div(context, mk(panel, 2),
        frame.layout(44, 150, 252, 132)
            .with_custom_background(frame.theme.surface)
            .with_corner_radius(6 * s)
            .with_ignore_pointer_events()
            .with_debug_name("carto_persp_chart"));
    div(context, mk(panel, 3),
        frame.layout(176, 168, 96, 48)
            .with_custom_background(frame.theme.secondary)
            .with_corner_radius(24 * s)
            .with_ignore_pointer_events());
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
      div(context, mk(panel, 20 + i),
          frame
              .layout(66 + static_cast<float>(i) * 46,
                      252 - static_cast<float>(i) * 14, 9, 9)
              .with_custom_background(frame.theme.error)
              .with_corner_radius(5 * s)
              .with_ignore_pointer_events());
    if (bookmark)
      div(context, mk(panel, 30),
          frame.layout(282, 0, 22, 150)
              .with_custom_background(frame.theme.error)
              .with_ignore_pointer_events()
              .with_debug_name("carto_persp_bookmark"));
    if (button(context, mk(panel, 40),
               frame.layout(85, 322, 170, 48)
                   .with_label("Open journal")
                   .with_font("AtkinsonMock", pixels(18 * s))
                   .with_custom_background(frame.theme.error)
                   .with_custom_text_color(frame.theme.surface)
                   .with_corner_radius(8 * s)
                   .with_debug_name("carto_persp_open")))
      ++opens;

    // Flat controls beside the desk.
    frame.panel(852, 140, 360, 520, "carto_persp_side");
    frame.text("Cover", 880, 166, 300, 32, 24,
               {.name = "carto_persp_side_title", .bold = true});
    struct Pose {
      const char *label;
      const char *name;
    };
    constexpr std::array<Pose, 3> POSES{{
        {"Flat", "carto_persp_pose_flat"},
        {"Swinging", "carto_persp_pose_swing"},
        {"Nearly shut", "carto_persp_pose_shut"},
    }};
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
    frame.text(pose == 0   ? "Pose: flat"
               : pose == 1 ? "Pose: swinging"
                           : "Pose: nearly shut",
               880, 536, 304, 28, 18,
               {.name = "carto_persp_pose", .muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(carto_perspective_lab, "System Demos",
                        "a journal cover tilted in 3D, its imm button "
                        "included",
                        CartoPerspectiveLab)
