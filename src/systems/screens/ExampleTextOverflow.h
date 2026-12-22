#pragma once

#include "../../plugins/screen_kit/screen_scaffold.h"
#include <array>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

struct ExampleTextOverflow : ScreenSystem<UIContext<InputAction>> {
  bool comparison = false;

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    const afterhours::Color ink{237, 243, 252, 255}, muted{183, 198, 219, 255};
    const afterhours::Color surface{35, 46, 63, 255}, edge{121, 141, 167, 255};
    const afterhours::Color green{130, 226, 171, 255}, orange{255, 199, 117, 255};
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{.background = {{19, 28, 43, 255}},
                      .ink = ink,
                      .muted = muted,
                      .bg_name = "bg",
                      .centered_stage = true,
                      .stage_width = 1144,
                      .text_overflow = TextOverflow::Wrap,
                      .skip_grid_snap = false});
    const float scale = frame.s;
    frame.text("Text overflow", 0, 24, 825, 45, 35);
    frame.text("Native text rendering / gray specimen frames / observed renderer limits are labeled.", 0, 78, 1144, 32, 22, {.muted = true});
    if (button(context, mk(frame.root.ent()), frame.layout(838, 27, 306, 44)
        .with_label(comparison ? "Show original specimens" : "Compare overflow modes")
        .with_font("AtkinsonMock", pixels(21 * scale)).with_custom_text_color(ink)
        .with_custom_background(surface).with_border({74, 92, 118, 255}, scale)
        .with_corner_radius(6 * scale).with_debug_name("overflow_compare"))) comparison = !comparison;
#ifdef AFTERHOURS_DEBUG_TEXT_OVERFLOW
    frame.text("Debug flag: ON", 0, 119, 264, 28, 21, {.color = green});
#else
    frame.text("Debug flag: OFF", 0, 119, 264, 28, 21, {.color = orange});
#endif
    div(context, mk(frame.root.ent()), frame.layout(289, 120, 26, 26).with_ignore_pointer_events()
        .with_custom_background({255, 50, 50, 60}).with_border(afterhours::Color{255, 50, 50, 200}, 2));
    frame.text("Debug border key / the batched renderer currently omits this overlay.", 326, 119, 818, 28, 19, {.muted = true});
    auto &fonts = *afterhours::EntityHelper::get_singleton_cmp<FontManager>();
    const auto specimen = [&](int id, float x, float y, float w, float h, const std::string &text, float size,
                               TextOverflow mode, const std::string &name, const char *font = "AtkinsonMock") {
      return div(context, mk(frame.root.ent(), id), frame.layout(x, y, w, h).with_label(text)
          .with_font(font, pixels(size * scale)).with_custom_background(surface)
          .with_custom_text_color(ink).with_alignment(TextAlignment::Left).with_text_overflow(mode)
          .with_border(edge, 1).with_debug_name(name));
    };
    const auto measurements = [&](const std::string &text, float w, float h, float size, const char *font = "AtkinsonMock") {
      const auto measured = afterhours::measure_text(fonts.get_font(font), text.c_str(), size * scale, 1.f);
      const auto inset = resolve_text_inset(context.theme);
      return fmt::format("Text {:.0f} × {:.0f}px / usable {:.0f} × {:.0f}px / font {:.1f}px", measured.x, measured.y,
                         w * scale - inset.x * 2, h * scale - inset.y * 2, size * scale);
    };
    if (!comparison) {
      frame.text("Pass specimens / content fits", 0, 166, 552, 34, 26, {.color = green});
      frame.text("Constrained specimens / ellipsis enabled", 592, 166, 552, 34, 25, {.color = orange});
      div(context, mk(frame.root.ent()), frame.layout(0, 210, 380, 100).with_custom_background(surface).with_border(edge, 1).with_debug_name("card_ok_1"));
      specimen(13, 10, 220, 360, 80, "This text fits perfectly", 22, TextOverflow::Ellipsis, "fit_large", "Gaegu-Bold");
      frame.text("F1 / Expected: fits\n" + measurements("This text fits perfectly", 360, 80, 22, "Gaegu-Bold"), 0, 318, 552, 54, 19, {.muted = true});
      div(context, mk(frame.root.ent()), frame.layout(0, 383, 380, 60).with_custom_background(surface).with_border(edge, 1).with_debug_name("card_ok_2"));
      specimen(16, 10, 388, 360, 50, "Short text", 20, TextOverflow::Ellipsis, "fit_short");
      frame.text("F2 / Expected: fits\n" + measurements("Short text", 360, 50, 20), 0, 451, 552, 54, 19, {.muted = true});
      div(context, mk(frame.root.ent()), frame.layout(0, 522, 52, 52).with_custom_background(surface).with_border(edge, 1).with_debug_name("card_ok_3"));
      specimen(19, 4, 526, 44, 44, "OK", 16, TextOverflow::Ellipsis, "fit_ok");
      frame.text("F3 / OK / 52 × 52px outer box at 1×\n" + measurements("OK", 44, 44, 16), 70, 526, 482, 56, 19, {.muted = true});
      const std::array<std::string, 4> texts{"This is way too much text for this tiny container!", "Height is too small!", "No way this fits", "Long text in narrow space"};
      const std::array<float, 4> widths{140, 360, 36, 90}, heights{20, 40, 36, 34}, sizes{16, 20, 16, 14};
      const std::array<float, 4> outer_w{150, 380, 44, 100}, outer_h{30, 50, 44, 44};
      for (size_t i = 0; i < texts.size(); ++i) {
        const float y = 209 + static_cast<float>(i) * 96;
        const auto measured = afterhours::measure_text(fonts.get_font("AtkinsonMock"), texts[i].c_str(), sizes[i] * scale, 1.f);
        const bool width_fits = measured.x <= widths[i] * scale - 2 * resolve_text_inset(context.theme).x;
        div(context, mk(frame.root.ent(), 30 + static_cast<int>(i)), frame.layout(592, y, outer_w[i], outer_h[i]).with_custom_background(surface)
            .with_border(edge, 1).with_debug_name("card_overflow_" + std::to_string(i + 1)));
        specimen(40 + static_cast<int>(i), 592 + (outer_w[i] - widths[i]) / 2, y + (outer_h[i] - heights[i]) / 2,
                 widths[i], heights[i], texts[i], sizes[i], TextOverflow::Ellipsis, "limit_" + std::to_string(i));
        frame.text(i == 1 ? "C2 / Expected: fits / " + measurements(texts[i], widths[i], heights[i], sizes[i])
                     : fmt::format("C{} / {} / box {:.0f} × {:.0f}px, font {:.1f}px", i + 1, width_fits ? "Fits" : "Source exceeds width; ellipsis", outer_w[i] * scale, outer_h[i] * scale, sizes[i] * scale), 592, y + 53, 552, 39, 18, {.muted = true, .key = 50 + static_cast<int>(i)});
      }
      frame.text("C2 retains its original source phrase, but the text fits this height. Compare modes isolates clipping and ellipsis at matching dimensions.", 0, 603, 1144, 61, 21, {.muted = true});
    }
    if (comparison) {
      const std::string long_text = "This is way too much text for this tiny container!";
      frame.text("M1 / Same source, 150 × 40px label boxes at 1×, Atkinson 16px", 0, 165, 1144, 30, 23);
      frame.text("Source: " + long_text, 0, 199, 1144, 29, 21, {.muted = true});
      specimen(72, 0, 242, 150, 40, long_text, 16, TextOverflow::Clip, "mode_clip");
      specimen(73, 340, 242, 150, 40, long_text, 16, TextOverflow::Ellipsis, "card_ellipsis_1");
      frame.text("Clip / expected: containment\nObserved: text escapes its box.", 0, 292, 326, 52, 20, {.color = orange});
      frame.text("Ellipsis / truncated\nWarning still emitted.", 340, 292, 248, 52, 20, {.color = green});
      frame.text(measurements(long_text, 150, 40, 16) + "\nWrapping is preferable when all text must remain visible.", 592, 242, 552, 92, 21, {.muted = true});
      frame.text("M2 / Source: Long text in narrow space gets truncated nicely", 0, 360, 1144, 30, 22);
      specimen(78, 0, 400, 90, 34, "Long text in narrow space gets truncated nicely", 14, TextOverflow::Clip, "narrow_clip");
      specimen(79, 340, 400, 90, 34, "Long text in narrow space gets truncated nicely", 14, TextOverflow::Ellipsis, "card_ellipsis_2");
      frame.text("Clip / observed: no clipping", 0, 443, 326, 28, 20, {.color = orange});
      frame.text("Ellipsis / 90 × 34px at 1×", 340, 443, 248, 28, 20, {.color = green});
      frame.text(measurements("Long text in narrow space gets truncated nicely", 90, 34, 14), 592, 390, 552, 70, 21, {.muted = true});
      const std::array<float, 5> widths{70, 55, 44, 44, 44}, sizes{16, 14, 12, 12, 12};
      frame.text("A1–A5 / ABC sequence / both dimensions and requested font size change", 0, 487, 1144, 30, 22, {.color = green});
      for (size_t i = 0; i < widths.size(); ++i) {
        const float x = static_cast<float>(i) * 230;
        div(context, mk(frame.root.ent(), 90 + static_cast<int>(i)), frame.layout(x, 531, widths[i], widths[i])
            .with_custom_background(surface).with_border(edge, 1).with_debug_name("shrink_box_" + std::to_string(i)));
        specimen(100 + static_cast<int>(i), x + 4, 535, widths[i] - 8, widths[i] - 8, "ABC", sizes[i], TextOverflow::Ellipsis,
                 "shrink_text_" + std::to_string(i));
        const float inner = (widths[i] - 8) * scale;
        const auto inset = resolve_text_inset(context.theme);
        const auto text = afterhours::measure_text(fonts.get_font("AtkinsonMock"), "ABC", sizes[i] * scale, 1.f);
        const bool fits = text.x <= inner - 2 * inset.x && text.y <= inner - 2 * inset.y;
        frame.text(fmt::format("A{} / {:.0f} × {:.0f}px\nFont {:.1f}px / {}", i + 1, widths[i] * scale, widths[i] * scale, sizes[i] * scale, fits ? "Fits" : "Ellipsis expected"), x, 609, 220, 51, 19, {.muted = true, .key = 110 + static_cast<int>(i)});
      }
    }
    frame.text(fmt::format("{:.0f} × {:.0f} / UI scale {:.2f}× / Native font measurement uses rendered pixels. Touch target guidance is separate.", context.screen_width, context.screen_height, scale), 0, 679, 1144, 28, 19, {.muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(text_overflow, "Tools",
                        "Demonstrates text overflow debug indicators",
                        ExampleTextOverflow)
