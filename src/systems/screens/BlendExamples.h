#pragma once

#include "../../plugins/screen_kit/screen_scaffold.h"
#include <array>
#include <cmath>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

struct BlendExamples : ScreenSystem<UIContext<InputAction>> {
  struct Card {
    const char *name;
    const char *formula;
    const char *result;
    afterhours::blend::Mode mode;
    bool premultiply_rgb;
  };

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto theme = theme_presets::neon_dark();
    namespace blend = afterhours::blend;

    static constexpr std::array<afterhours::Color, 3> inputs{{
        {230, 60, 60, 170}, {60, 205, 110, 170}, {70, 120, 240, 170}}};
    static constexpr std::array<Card, 4> cards{{
        {"Alpha", "S*a + D*(1-a)", "Top circle wins, softened.",
         blend::Mode::Alpha, false},
        {"Additive", "S*a + D", "Overlaps add light, run to white.",
         blend::Mode::Additive, false},
        {"Multiplied", "S*D + D*(1-a)", "Overlaps multiply, darken.",
         blend::Mode::Multiplied, false},
        {"AlphaPremultiply", "S + D*(1-a)", "Pre-scaled RGB, matches Alpha.",
         blend::Mode::AlphaPremultiply, true},
    }};

    const auto white = afterhours::Color{235, 240, 250, 255};
    const auto muted = afterhours::Color{178, 190, 211, 255};
    const auto border = afterhours::Color{70, 84, 106, 255};

    auto frame = begin_screen(
        context, entity, theme,
        ScreenOptions{.background = {{19, 23, 32, 255}},
                      .ink = white,
                      .muted = muted,
                      .bg_name = "blend_examples_root",
                      .centered_stage = true,
                      .stage_width = 1144,
                      .text_overflow = TextOverflow::Clip,
                      .skip_grid_snap = false});
    const float s = frame.s;
    int id = 0;

    frame.text("Blend mode examples", 0, 28, 700, 44, 34, {.name = "blend_examples_title", .key = id++});
    frame.text("Same three translucent circles in every card. Only the blend mode "
          "changes.", 0, 78, 1000, 28, 20, {.muted = true, .key = id++});

    static constexpr std::array<const char *, 3> input_names{
        {"1 red", "2 green", "3 blue"}};
    for (size_t i = 0; i < inputs.size(); ++i) {
      auto chip = inputs[i];
      chip.a = 255;
      div(context, mk(frame.root.ent(), id++),
          frame.layout(static_cast<float>(i) * 150.f, 122, 18, 18)
              .with_custom_background(chip)
              .with_ignore_pointer_events());
      frame.text(input_names[i], static_cast<float>(i) * 150.f + 26, 118, 120, 26, 19, {.key = id++});
    }
    frame.text("Alpha 170 / 255    Draw order: 1, then 2, then 3    Backing RGB "
          "160, 165, 175", 470, 118, 674, 26, 19, {.muted = true, .key = id++});

    for (size_t c = 0; c < cards.size(); ++c) {
      const auto &card = cards[c];
      const float x = static_cast<float>(c) * 290.f;
      div(context, mk(frame.root.ent(), id++),
          frame.layout(x, 168, 274, 330)
              .with_custom_background({32, 38, 51, 255})
              .with_border(border, s)
              .with_corner_radius(10 * s)
              .with_debug_name(fmt::format("blend_examples_card_{}", c)));
      frame.text(card.name, x + 14, 180, 246, 30, c == 3 ? 22.f : 24.f, {.name = fmt::format("blend_examples_mode_{}", c), .key = id++});
      frame.text(card.formula, x + 14, 213, 246, 24, 18, {.muted = true, .key = id++});

      const float stage_x = x + 12;
      const float stage_y = 248;
      div(context, mk(frame.root.ent(), id++),
          frame.layout(stage_x, stage_y, 250, 170)
              .with_custom_background({160, 165, 175, 255})
              .with_corner_radius(6 * s)
              .with_ignore_pointer_events()
              .with_debug_name(fmt::format("blend_examples_stage_{}", c)));

      static constexpr std::array<float, 3> dx{{18.f, 118.f, 68.f}};
      static constexpr std::array<float, 3> dy{{12.f, 12.f, 58.f}};
      for (size_t i = 0; i < inputs.size(); ++i) {
        auto color = inputs[i];
        if (card.premultiply_rgb) {
          const float a = color.a / 255.f;
          color.r = static_cast<unsigned char>(std::round(color.r * a));
          color.g = static_cast<unsigned char>(std::round(color.g * a));
          color.b = static_cast<unsigned char>(std::round(color.b * a));
        }
        div(context, mk(frame.root.ent(), id++),
            frame.layout(stage_x + dx[i], stage_y + dy[i], 96, 96)
                .with_custom_background(color)
                .with_corner_radius(48 * s)
                .with_blend_mode(card.mode)
                .with_ignore_pointer_events()
                .with_debug_name(
                    fmt::format("blend_examples_circle_{}_{}", c, i)));
      }
      frame.text(card.result, x + 14, 432, 246, 48, 18, {.key = id++});    }

    frame.text("AlphaPremultiply takes RGB already multiplied by alpha. Feeding it "
          "straight RGB double-counts the alpha.", 0, 524, 1144, 28, 19, {.name = "blend_examples_note", .muted = true, .key = id++});
    frame.text("Each circle is one div with with_blend_mode. No custom draw code.", 0, 556, 1144, 28, 19, {.muted = true, .key = id++});
  }
};

REGISTER_EXAMPLE_SCREEN(blend_examples, "System Demos",
                        "with_blend_mode on widgets: Alpha, Additive, "
                        "Multiplied, AlphaPremultiply",
                        BlendExamples)
