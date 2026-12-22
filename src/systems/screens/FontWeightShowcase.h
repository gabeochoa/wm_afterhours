#pragma once

#include "../../plugins/screen_kit/screen_scaffold.h"
#include "../../settings.h"
#include <array>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// with_font_weight across the whole enum. floatinghotel wanted semi-bold diff
// headers; this is the screen that says whether the weights are distinguishable
// with the fonts actually loaded, which is the part a unit test cannot answer.
struct FontWeightShowcase : ScreenSystem<UIContext<InputAction>> {
  bool show_guides = false;

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    UIStylingDefaults::get().default_font_name = "Archivo";
    const afterhours::Color white{235, 240, 250, 255};
    const afterhours::Color muted{174, 190, 215, 255};
    const afterhours::Color accent{142, 199, 251, 255};
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{.background = {{18, 25, 37, 255}},
                      .ink = white,
                      .muted = muted,
                      .bg_name = "fw_root",
                      .centered_stage = true,
                      .stage_width = 1144,
                      .font = "Archivo",
                      .text_overflow = TextOverflow::Clip,
                      .skip_grid_snap = false});
    const float scale = frame.s;
    div(context, mk(frame.root.ent()), frame.layout(0, 24, 1144, 98)
        .with_custom_background({32, 44, 62, 255}).with_corner_radius(12 * scale));
    frame.text("Font weight", 20, 34, 800, 44, 34, {.name = "fw_title"});
    frame.text("Archivo Narrow / identical text at 22px / native loaded faces", 20, 82, 1104, 30, 21, {.muted = true});
    if (button(context, mk(frame.root.ent()), frame.layout(946, 42, 178, 40)
        .with_label(show_guides ? "Bounds: on" : "Bounds: off").with_font("Archivo", pixels(22 * scale))
        .with_custom_text_color(white).with_custom_background({46, 68, 100, 255})
        .with_corner_radius(4 * scale).with_debug_name("fw_guides"))) show_guides = !show_guides;
    frame.text("Requested weight", 36, 138, 158, 30, 20, {.muted = true});
    frame.text("Rendered weight", 218, 138, 156, 30, 20, {.muted = true});
    frame.text("Rendered sample / 22px", 384, 138, 440, 30, 20, {.muted = true});

    struct Row {
      const char *name;
      int number;
      afterhours::colors::FontWeight weight;
    };
    // Archivo Narrow ships no Light face, so Light resolves to Regular and
    // warns. Said out loud here, or the row reads as the feature not working.
    const std::array<Row, 5> rows{{
        {"Light", 300, afterhours::colors::FontWeight::Light},
        {"Regular", 400, afterhours::colors::FontWeight::Regular},
        {"Medium", 500, afterhours::colors::FontWeight::Medium},
        {"Semibold", 600, afterhours::colors::FontWeight::SemiBold},
        {"Bold", 700, afterhours::colors::FontWeight::Bold},
    }};
    auto *fonts = afterhours::EntityHelper::get_singleton_cmp<FontManager>();
    const auto guide = [scale](RectangleType r) {
      afterhours::draw_line_ex({r.x, r.y + r.height}, {r.x + r.width, r.y + r.height},
                               scale, {68, 95, 128, 255});
    };
    for (size_t i = 0; i < rows.size(); ++i) {
      const auto &row = rows[i];
      const float y = 178 + static_cast<float>(i) * 64;
      const auto face = fonts ? fonts->resolve_weighted("Archivo", row.weight) : std::string("Archivo");
      const bool fallback = row.number != 400 && face == "Archivo";
      div(context, mk(frame.root.ent(), 20 + static_cast<int>(i)), frame.layout(16, y, 822, 58)
          .with_custom_background(i % 2 == 0 ? afterhours::Color{28, 38, 54, 255} : afterhours::Color{23, 32, 47, 255})
          .with_corner_radius(8 * scale));
      frame.text(std::to_string(row.number) + " " + row.name, 36, y + 5, 158, 28, 22, {.name = "fw_name_" + std::to_string(row.number), .key = 30 + static_cast<int>(i)});
      frame.text(fallback ? "400 / fallback" : std::to_string(row.number), 218, y + 5, 156, 28, 21, {.name = "fw_rendered_" + std::to_string(row.number), .color = fallback ? accent : muted, .key = 40 + static_cast<int>(i)});
      auto sample = div(context, mk(frame.root.ent(), 50 + static_cast<int>(i)), frame.layout(384, y + 3, 440, 28)
          .with_label("Sphinx of black quartz, judge my vow 0123")
          .with_alignment(TextAlignment::Left).with_custom_text_color(white)
          .with_font("Archivo", pixels(22 * scale)).with_font_weight(row.weight)
          .with_debug_name("fw_sample_" + std::to_string(row.number)));
      if (show_guides) sample.ent().addComponentIfMissing<HasOnDraw>().fg = guide;
      auto numbers = div(context, mk(frame.root.ent(), 60 + static_cast<int>(i)), frame.layout(384, y + 31, 440, 24)
          .with_label("0123456789   ! ? : ; , . ( ) [ ]")
          .with_alignment(TextAlignment::Left).with_custom_text_color(muted)
          .with_font("Archivo", pixels(22 * scale)).with_font_weight(row.weight)
          .with_debug_name("fw_numbers_" + std::to_string(row.number)));
      if (show_guides) numbers.ent().addComponentIfMissing<HasOnDraw>().fg = guide;
    }
    div(context, mk(frame.root.ent()), frame.layout(8, 186, 16, 294)
        .with_ignore_pointer_events().with_on_draw_fg([scale, accent](RectangleType r) {
          const float x = r.x + 6 * scale;
          afterhours::draw_line_ex({x, r.y}, {x, r.y + 256 * scale}, scale, accent);
          for (int i = 0; i < 5; ++i)
            afterhours::draw_line_ex({x - 3 * scale, r.y + i * 64 * scale},
                                     {x + 3 * scale, r.y + i * 64 * scale}, scale, accent);
        }));
    div(context, mk(frame.root.ent()), frame.layout(198, 190, 12, 90)
        .with_ignore_pointer_events().with_on_draw_fg([scale, accent](RectangleType r) {
          afterhours::draw_line_ex({r.x + r.width, r.y}, {r.x, r.y}, scale, accent);
          afterhours::draw_line_ex({r.x, r.y}, {r.x, r.y + r.height}, scale, accent);
          afterhours::draw_line_ex({r.x, r.y + r.height}, {r.x + r.width, r.y + r.height}, scale, accent);
        }));
    div(context, mk(frame.root.ent()), frame.layout(858, 138, 286, 356)
        .with_custom_background({29, 42, 61, 255}).with_corner_radius(12 * scale).with_debug_name("fw_closeup"));
    frame.text("500 / 600 close-up", 874, 151, 254, 32, 24);
    for (int i = 0; i < 2; ++i) {
      const auto weight = i == 0 ? afterhours::colors::FontWeight::Medium : afterhours::colors::FontWeight::SemiBold;
      const float y = 206 + i * 112.f;
      frame.text(i == 0 ? "Medium 500 / 36px" : "Semibold 600 / 36px", 874, y, 254, 27, 20, {.muted = true, .key = 74 + i});
      auto sample = div(context, mk(frame.root.ent(), 76 + i), frame.layout(874, y + 32, 254, 54)
          .with_label("Aa Bb 0123").with_font("Archivo", pixels(36 * scale)).with_font_weight(weight)
          .with_custom_text_color(white).with_alignment(TextAlignment::Left)
          .with_debug_name(i == 0 ? "fw_closeup_500" : "fw_closeup_600"));
      if (show_guides) sample.ent().addComponentIfMissing<HasOnDraw>().fg = guide;
    }
    frame.text("Same family / two weights", 874, 452, 254, 30, 17, {.muted = true});

    // The case that motivated the request: a heavier run has to sit next to a
    // regular one on the same row and still line up.
    div(context, mk(frame.root.ent()), frame.layout(0, 522, 1144, 150)
        .with_custom_background({27, 38, 55, 255}).with_corner_radius(12 * scale));
    frame.text("Mixed weights on one baseline", 20, 536, 1104, 34, 26);
    auto mixed = div(context, mk(frame.root.ent()), frame.layout(20, 578, 1104, 32)
        .with_flex_direction(FlexDirection::Row).with_transparent_bg().with_debug_name("fw_mixed"));
    div(context, mk(mixed.ent()), ComponentConfig{}
        .with_size({pixels(68 * scale), percent(1.f)}).with_label("theme.h")
        .with_font("Archivo", pixels(18 * scale)).with_font_weight(afterhours::colors::FontWeight::SemiBold)
        .with_custom_text_color(white).with_background(Theme::Usage::None).with_alignment(TextAlignment::Left)
        .with_debug_name("fw_mixed_bold"));
    div(context, mk(mixed.ent()), ComponentConfig{}
        .with_size({expand(), percent(1.f)}).with_label("src/ui")
        .with_font("Archivo", pixels(18 * scale)).with_custom_text_color(muted)
        .with_background(Theme::Usage::None).with_alignment(TextAlignment::Left).with_debug_name("fw_mixed_regular"));
    if (show_guides) mixed.ent().addComponentIfMissing<HasOnDraw>().fg = guide;
    frame.text("18px semibold filename + regular path / guides mark the specimen boxes.", 20, 626, 1104, 28, 21, {.muted = true});
    std::string loaded_faces = "Loaded: ";
    for (const auto &name : {"Archivo", "Archivo@medium", "Archivo@semibold", "Archivo@bold"}) {
      if (!fonts || !fonts->fonts.contains(name)) continue;
      if (loaded_faces != "Loaded: ") loaded_faces += ", ";
      loaded_faces += name;
    }
    loaded_faces += " / sizes scale with viewport";
    frame.text(loaded_faces, 20, 682, 1104, 24, 18, {.name = "fw_faces", .muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(font_weight, "Component Galleries",
                        "Every FontWeight, plus mixed weights on one row",
                        FontWeightShowcase)
