#pragma once

#include "../../plugins/screen_kit/screen_scaffold.h"
#include <array>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

struct ExampleTextStroke : ScreenSystem<UIContext<InputAction>> {
  int detail = 0;

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    const afterhours::Color white{255, 255, 255, 255}, muted{181, 197, 218, 255};
    const afterhours::Color panel{37, 47, 64, 255};
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{.background = {{19, 28, 43, 255}},
                      .ink = white,
                      .muted = muted,
                      .bg_name = "bg",
                      .centered_stage = true,
                      .stage_width = 1144,
                      .text_overflow = TextOverflow::Wrap,
                      .skip_grid_snap = false});
    const float scale = frame.s;
    const auto sample = [&](int id, float x, float y, float w, float h, const std::string &text, float size,
                            afterhours::Color color, afterhours::Color outline, float thickness, const std::string &name) {
      return div(context, mk(frame.root.ent(), id), frame.layout(x, y, w, h).with_label(text)
          .with_font("AtkinsonMock", pixels(size * scale)).with_custom_text_color(color)
          .with_text_stroke(outline, thickness * scale).with_alignment(TextAlignment::Left).with_debug_name(name));
    };
    frame.text("Text stroke / outline", 0, 24, 884, 45, 35);
    frame.text("Atkinson / continuous rounded outlines / cached glyph coverage", 0, 79, 1144, 31, 22, {.muted = true});
    const std::array<const char *, 3> detail_labels{"Glyph detail: Off", "Glyph detail: 5px", "Glyph detail: 10px"};
    if (button(context, mk(frame.root.ent()), frame.layout(754, 29, 234, 43).with_label(detail_labels[static_cast<size_t>(detail)])
        .with_font("AtkinsonMock", pixels(21 * scale)).with_custom_background(panel).with_custom_text_color(white)
        .with_corner_radius(6 * scale).with_debug_name("stroke_detail_toggle"))) detail = (detail + 1) % 3;
    const auto backing = [&](int id, float y, float h) {
      div(context, mk(frame.root.ent(), id), frame.layout(0, y, 680, h).with_custom_background(panel).with_corner_radius(8 * scale));
    };
    backing(10, 137, 98);
    sample(11, 20, 146, 306, 55, "STROKE", 36, {255, 220, 80, 255}, {20, 15, 0, 255}, 0, "stroke_none");
    sample(12, 356, 146, 304, 55, "STROKE", 36, {255, 220, 80, 255}, {20, 15, 0, 255}, 5, "stroke_comparison");
    frame.text("T1 / No stroke / 36px at 1×", 20, 201, 306, 28, 19, {.muted = true});
    frame.text(fmt::format("T2 / {:.1f}px stroke / 13.9% of font", 5 * scale), 356, 201, 304, 28, 18, {.muted = true});
    backing(20, 249, 140);
    sample(21, 20, 258, 306, 91, "BOLD", 72, {255, 50, 150, 255}, {40, 0, 60, 255}, 8, "stroke_bold");
    sample(22, 326, 270, 334, 78, "CONTRAST", 56, {255, 244, 210, 255}, {158, 27, 50, 255}, 8, "stroke_contrast");
    frame.text(fmt::format("T3 / {:.1f}px font, {:.1f}px stroke\nOutline is 11.1% of font size", 72 * scale, 8 * scale), 20, 348, 306, 36, 18, {.muted = true});
    frame.text(fmt::format("T4 / #FFF4D2 + #9E1B32\nFont {:.1f}px / stroke {:.1f}px", 56 * scale, 8 * scale), 356, 348, 304, 36, 18, {.muted = true});
    backing(30, 403, 112);
    sample(31, 20, 414, 306, 77, "GLOW", 56, {20, 20, 40, 255}, {80, 220, 255, 255}, 8, "stroke_bright");
    frame.text(fmt::format("T5 / Bright outline\n#141428 + #50DCFF\nFont {:.1f}px / stroke {:.1f}px", 56 * scale, 8 * scale), 356, 419, 304, 84, 21, {.muted = true});
    div(context, mk(frame.root.ent()), frame.layout(0, 529, 680, 111).with_custom_background({220, 225, 235, 255}).with_corner_radius(8 * scale).with_debug_name("light_bg"));
    sample(41, 20, 535, 306, 58, "WHITE", 40, white, {0, 0, 0, 255}, 0, "stroke_white_none");
    sample(42, 356, 535, 304, 58, "WHITE", 40, white, {0, 0, 0, 255}, 4, "stroke_white");
    frame.text("T6 / Low contrast / no stroke", 20, 603, 306, 27, 20, {.color = {{40, 52, 71, 255}}});
    frame.text(fmt::format("T7 / Outlined / {:.1f}px black", 4 * scale), 356, 603, 304, 27, 20, {.color = {{40, 52, 71, 255}}});
    div(context, mk(frame.root.ent()), frame.layout(704, 137, 440, 503).with_custom_background(panel).with_corner_radius(8 * scale));
    if (detail == 0) {
      frame.text("Thickness ladder / 40px font at 1×", 724, 146, 400, 33, 23);
      const std::array<float, 6> thicknesses{0, 2, 4, 6, 8, 10};
      for (size_t i = 0; i < thicknesses.size(); ++i) {
        const float y = 185 + static_cast<float>(i) * 70;
        sample(60 + static_cast<int>(i), 724, y, 247, 62, "STROKE", 40, {255, 180, 60, 255}, {80, 40, 0, 255}, thicknesses[i],
               i == 0 ? "stroke_zero" : "thickness_" + std::to_string(i - 1));
        div(context, mk(frame.root.ent(), 70 + static_cast<int>(i)), frame.layout(987, y + 6, 137, 49)
            .with_label(fmt::format("{:.1f} px\n{:.0f}% of font", thicknesses[i] * scale, thicknesses[i] / 40 * 100))
            .with_font("AtkinsonMock", pixels(20 * scale)).with_custom_text_color(muted)
            .with_text_overflow(TextOverflow::Wrap).with_alignment(TextAlignment::Right)
            .with_ignore_pointer_events());
      }
      frame.text("10px at 1× is an extreme specimen.", 724, 611, 400, 23, 18, {.muted = true});
    }
    if (detail != 0) {
      const float font = detail == 1 ? 180.f : 200.f;
      const float width = detail == 1 ? 25.f : 50.f;
      frame.text(detail == 1 ? "T2 glyph detail / 5× redraw" : "Extreme glyph detail / 5× redraw", 724, 149, 400, 58, 26);
      auto glyph = sample(82, 744, 216, 360, 300, "A", font, detail == 1 ? afterhours::Color{255, 220, 80, 255} : afterhours::Color{255, 180, 60, 255},
                          detail == 1 ? afterhours::Color{20, 15, 0, 255} : afterhours::Color{80, 40, 0, 255}, width, "stroke_glyph_detail");
      glyph.ent().get<HasLabel>().alignment = TextAlignment::Center;
      frame.text(fmt::format("Native glyph redrawn at {:.0f}px\nOutline {:.0f}px / {:.1f}% of font\nContinuous outline, then foreground.", font * scale, width * scale, width / font * 100), 724, 530, 400, 89, 22, {.muted = true});
    }
    frame.text("Outlines follow the glyph silhouette. Wider strokes fill continuously around thin stems and diagonal edges.", 0, 650, 1144, 31, 20, {.muted = true});
    frame.text(fmt::format("{:.0f} × {:.0f} / UI scale {:.2f}× / Labels show rendered stroke pixels. Compare stroke size with its font size.", context.screen_width, context.screen_height, scale), 0, 686, 1144, 26, 19, {.muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(text_stroke, "System Demos",
                        "Demonstrates native text stroke/outline rendering",
                        ExampleTextStroke)
