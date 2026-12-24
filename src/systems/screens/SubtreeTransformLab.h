#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/plugins/ui_motion.h>
#include <format>

namespace um = afterhours::ui_motion;
using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// One matrix for a panel and everything in it (afterhours #913, #914).
// RotatedSubtreeShowcase already turns a container, and TransitionsLab
// hand-drives its tilt with a shader, so this lab is about the doors that
// didn't exist before: scale that glyphs and borders follow, a lean, a
// perspective flip, a feathered clip, and glyphs that lean on their own.
// The buttons matter as much as the poses. Hit-testing maps the pointer
// back into layout space, so the e2e clicks the race button where the flip
// painted it and the clipped button only where the clip left it.
struct SubtreeTransformLab : ScreenSystem<UIContext<InputAction>> {
  bool swept = false;
  float volume = 0.6f;
  int saves = 0;
  int races = 0;
  int continues = 0;

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    namespace motion = afterhours::motion;
    auto frame = begin_screen(context, entity, theme_presets::neon_dark(),
                              ScreenOptions{.bg_name = "transform_bg",
                                            .centered_stage = true,
                                            .stage_width = 1144,
                                            .lab_defaults = true});
    const float s = frame.s;
    const Theme &theme = frame.theme;
    const auto sweep = motion::ease(1.2f, motion::ease_in_out_strong());

    auto button_in = [&](afterhours::Entity &parent, int key,
                         const std::string &label, float x, float y, float w,
                         float h, float size, afterhours::Color bg,
                         const std::string &name) {
      return button(context, mk(parent, key),
                    frame.layout(x, y, w, h)
                        .with_label(label)
                        .with_font(frame.font, pixels(size * s))
                        .with_custom_background(bg)
                        .with_custom_text_color(theme.font)
                        .with_corner_radius(8 * s)
                        .with_debug_name(name));
    };

    const auto action = lab::header(
        frame, "Subtree transforms",
        "One matrix for a panel and everything in it. Sweep runs every "
        "pose to its other end.",
        {.title_name = "transform_title", .action_w = 190});
    if (frame.button(swept ? "Sweep back" : "Sweep", action.x, action.y,
                     action.w,
                     {.name = "transform_sweep",
                      .primary = true,
                      .height = action.h}))
      swept = !swept;

    // ------------------------------------------------------------- #913
    lab::section(frame, {0, 136, 620, 324}, "Scale a subtree  ·  #913",
                 {.name = "transform_scale_section"});
    frame.text("Plain", 20, 184, 176, 24, 16, {.muted = true});

    // The same panel twice. Nothing inside knows about the scale: the
    // label carries an explicit size, the border is 3px, and the amber
    // square is a 12px custom draw. Those are exactly the pieces that
    // used to stay at 1x inside a bigger box.
    auto audio_panel = [&](int key, float x, const std::string &name,
                           bool scaled) {
      auto config = frame.layout(x, 212, 176, 120)
                        .with_custom_background(theme.raised_surface())
                        .with_border(theme.font_muted, 3.f * s)
                        .with_corner_radius(10 * s)
                        .with_debug_name(name);
      if (scaled)
        config.with_origin(0.f, 0.f)
            .with(um::on_state(swept,
                               {.scale_x = {1.6f, 1.0f},
                                .scale_y = {1.6f, 1.0f}},
                               sweep));
      auto panel = div(context, mk(frame.root.ent(), key), config);
      frame.text(panel.ent(), "Audio", 14, 10, 120, 26, 19,
                 {.bold = true, .key = 1});
      const afterhours::Color amber = theme.warning;
      div(context, mk(panel.ent(), 2),
          frame.layout(146, 12, 12, 12)
              .with_on_draw_fg([amber](RenderPrimitive::DrawContext d) {
                afterhours::draw_rectangle(d.rect, amber);
              })
              .with_ignore_pointer_events()
              .with_debug_name(name + "_probe"));
      slider(context, mk(panel.ent(), 3), volume,
             frame.layout(14, 44, 148, 26)
                 .with_corner_radius(8 * s)
                 .with_debug_name(name + "_volume"));
      if (button_in(panel.ent(), 4, "Save", 14, 78, 88, 32, 17, theme.accent,
                    name + "_save"))
        ++saves;
      return panel;
    };
    audio_panel(10, 20, "transform_plain", false);
    auto scaled = audio_panel(11, 224, "transform_scaled", true);
    // Read back from the library rather than restating the arithmetic.
    const auto bounds = transformed_bounds(scaled.ent());
    frame.text(std::format("Scaled: text, border and slider follow  ·  "
                           "bounds {:.0f} x {:.0f}",
                           bounds.width / s, bounds.height / s),
               224, 184, 380, 24, 16,
               {.name = "transform_scaled_bounds", .muted = true});

    // Axes apart, statically: a 150 x 56 box at 2.4 x 0.6.
    auto squash = div(context, mk(frame.root.ent(), 12),
                      frame.layout(20, 416, 150, 56)
                          .with_scale_xy(2.4f, 0.6f)
                          .with_origin(0.f, 0.f)
                          .with_custom_background(theme.secondary)
                          .with_corner_radius(10 * s)
                          .with_debug_name("transform_squash"));
    frame.text(squash.ent(), "SQUASH", 0, 10, 150, 36, 26,
               {.bold = true, .alignment = TextAlignment::Center, .key = 1});
    frame.text("2.4 x 0.6", 396, 420, 120, 24, 16, {.muted = true});

    // ------------------------------------------------- #914, perspective
    lab::section(frame, {636, 136, 508, 324},
                 "Flip in perspective  ·  #914",
                 {.name = "transform_flip_section"});
    frame.text("rotate_y, eye at 620px. The near edge paints taller.", 656,
               184, 470, 24, 16, {.muted = true});
    auto card = div(
        context, mk(frame.root.ent(), 20),
        frame.layout(720, 232, 340, 180)
            .with_perspective(620 * s)
            .with(um::on_state(swept, {.rotate_y = {38.f, -38.f}}, sweep))
            .with_custom_background(theme.secondary)
            .with_border(theme.control_border(), 1.f * s)
            .with_corner_radius(14 * s)
            .with_debug_name("transform_race_card"));
    frame.text(card.ent(), "TRACK 04", 22, 18, 160, 22, 15, {.key = 1});
    frame.text(card.ent(), "Wyrm Pass", 22, 42, 190, 40, 32,
               {.bold = true, .key = 2});
    frame.text(card.ent(), "12 turns, rain", 22, 88, 170, 24, 18,
               {.key = 3});
    const afterhours::Color sun = theme.warning;
    const afterhours::Color ridge = theme.surface;
    div(context, mk(card.ent(), 4),
        frame.layout(204, 18, 114, 84)
            .with_custom_background(theme.primary)
            .with_corner_radius(8 * s)
            .with_on_draw_fg([sun, ridge](RenderPrimitive::DrawContext d) {
              const float w = d.rect.width, h = d.rect.height;
              afterhours::draw_circle_v({d.rect.x + w * 0.72f,
                                         d.rect.y + h * 0.32f},
                                        h * 0.16f, sun);
              afterhours::draw_triangle({d.rect.x, d.rect.y + h},
                                        {d.rect.x + w * 0.45f, d.rect.y + h * 0.35f},
                                        {d.rect.x + w * 0.8f, d.rect.y + h}, ridge);
              afterhours::draw_triangle({d.rect.x + w * 0.55f, d.rect.y + h},
                                        {d.rect.x + w * 0.85f, d.rect.y + h * 0.5f},
                                        {d.rect.x + w, d.rect.y + h}, ridge);
            })
            .with_ignore_pointer_events()
            .with_debug_name("transform_race_art"));
    if (button_in(card.ent(), 5, "Join race", 22, 124, 150, 40, 19,
                  theme.accent, "transform_join"))
      ++races;

    // ---------------------------------------------- #914, lean and glyphs
    lab::section(frame, {0, 474, 620, 196},
                 "Lean the box, or just the glyphs  ·  #914",
                 {.name = "transform_lean_section"});
    auto leaning = div(
        context, mk(frame.root.ent(), 30),
        frame.layout(36, 536, 250, 82)
            .with(um::on_state(swept, {.skew_x = {-14.f, 14.f}}, sweep))
            .with_custom_background(theme.accent)
            .with_corner_radius(10 * s)
            .with_debug_name("transform_leaning"));
    frame.text(leaning.ent(), "Boost ready", 20, 14, 200, 28, 21,
               {.bold = true, .key = 1});
    frame.text(leaning.ent(), "The contents lean too.", 20, 46, 210, 22, 16,
               {.key = 2});
    frame.text("with_skew_x: the box leans", 36, 630, 270, 22, 16,
               {.muted = true});

    div(context, mk(frame.root.ent(), 31),
        frame.layout(330, 536, 270, 82)
            .with_custom_background(theme.raised_surface())
            .with_border(theme.control_border(), 1.f * s)
            .with_corner_radius(10 * s)
            .with_label("VELOCITY")
            .with_font(frame.font, pixels(40 * s))
            .with_font_weight(afterhours::colors::FontWeight::Bold)
            .with_custom_text_color(theme.font)
            .with_alignment(TextAlignment::Center)
            .with_label_skew(-18.f)
            .with_ignore_pointer_events()
            .with_debug_name("transform_velocity"));
    TextEffects lean;
    lean.skew_x = -18.f;
    const auto ink = lean.transformed_bounds({0, 0, 270 * s, 82 * s});
    frame.text(std::format("with_label_skew: ink {:.0f}px, box 270px",
                           ink.width / s),
               330, 630, 290, 22, 16,
               {.name = "transform_ink_bounds", .muted = true});

    // ------------------------------------------------ #914, feathered clip
    lab::section(frame, {636, 474, 508, 196}, "Feathered clip  ·  #914",
                 {.name = "transform_clip_section"});
    // The feather is static and the wipe rides a motion inset, which adds.
    auto clipped = div(
        context, mk(frame.root.ent(), 40),
        frame.layout(656, 536, 468, 82)
            .with_clip_inset(ClipInset{.feather = 20 * s})
            .with(um::on_state(
                swept,
                {.clip_inset = {.right = {160 * s, 0.f}}}, sweep))
            .with_gradient(theme.primary, theme.accent, true)
            .with_corner_radius(10 * s)
            .with_debug_name("transform_clipped"));
    frame.text(clipped.ent(), "Sunset finals", 20, 26, 180, 30, 22,
               {.bold = true, .key = 1});
    if (button_in(clipped.ent(), 2, "Continue", 210, 22, 150, 38, 18,
                  theme.secondary, "transform_continue"))
      ++continues;
    frame.text("The clipped part of the button doesn't click either.", 656,
               630, 470, 22, 16, {.muted = true});

    lab::status(frame,
                std::format("Save {}  ·  Join race {}  ·  Continue {}  ·  "
                            "volume {}%",
                            saves, races, continues,
                            static_cast<int>(volume * 100.f)),
                0, 682, 1144, "transform_status");
  }
};

REGISTER_EXAMPLE_SCREEN(subtree_transform_lab, "Animations",
                        "subtree scale, perspective flip, skew, feathered "
                        "clip and label skew, with buttons inside them",
                        SubtreeTransformLab)
