#pragma once

#include "../../plugins/screen_kit/screen_scaffold.h"
#include "../../settings.h"
#include <array>
#include <optional>
#include <tuple>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// Registered families and the nearest real face for each request.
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
    frame.text("Font families", 20, 34, 800, 44, 34, {.name = "fw_title"});
    frame.text("Archivo Narrow and DG One / nearest real face, said out loud", 20, 82, 1104, 30, 21, {.muted = true});
    if (button(context, mk(frame.root.ent()), frame.layout(946, 42, 178, 40)
        .with_label(show_guides ? "Bounds: on" : "Bounds: off").with_font("Archivo", pixels(22 * scale))
        .with_custom_text_color(white).with_custom_background({46, 68, 100, 255})
        .with_corner_radius(4 * scale).with_debug_name("fw_guides"))) show_guides = !show_guides;
    frame.text("Requested weight", 36, 138, 158, 30, 20, {.muted = true});
    frame.text("Rendered weight", 218, 138, 156, 30, 20, {.muted = true});
    frame.text("Rendered sample / 22px", 384, 138, 440, 30, 20, {.muted = true});

    auto *fonts = afterhours::EntityHelper::get_singleton_cmp<FontManager>();
    const auto family = [fonts](const char *name, auto faces) {
      if (fonts && !fonts->has_family(name))
        for (const auto &[weight, italic, font] : faces)
          fonts->register_family_font(name, weight, italic, fonts->get_font(font));
    };
    using Face = std::tuple<int, bool, const char *>;
    family("Archivo", std::array<Face, 5>{{{400, false, "Archivo"}, {500, false, "Archivo@medium"},
        {600, false, "Archivo@semibold"}, {700, false, "Archivo@bold"},
        {700, true, "ArchivoMockBoldItalic"}}});
    family("DGOne", std::array<Face, 2>{{{400, false, "DGOne"}, {700, false, "DGOne@bold"}}});
    const auto resolved_line = [fonts](const char *family, int weight, bool italic) {
      if (!fonts) return std::string("no font manager");
      const auto face = fonts->resolved_face(family, weight, italic);
      if (!face) return std::string("no family");
      return fmt::format("{} {} / {}", face->weight,
                         face->italic ? "italic" : "upright",
                         face->exact() ? "exact" : "fallback");
    };

    struct Row {
      const char *name;
      int number;
      afterhours::colors::FontWeight weight;
    };
    const std::array<Row, 5> rows{{
        {"Light", 300, afterhours::colors::FontWeight::Light},
        {"Regular", 400, afterhours::colors::FontWeight::Regular},
        {"Medium", 500, afterhours::colors::FontWeight::Medium},
        {"Semibold", 600, afterhours::colors::FontWeight::SemiBold},
        {"Bold", 700, afterhours::colors::FontWeight::Bold},
    }};
    const auto guide = [scale](RectangleType r) {
      afterhours::draw_line_ex({r.x, r.y + r.height}, {r.x + r.width, r.y + r.height},
                               scale, {68, 95, 128, 255});
    };
    for (size_t i = 0; i < rows.size(); ++i) {
      const auto &row = rows[i];
      const float y = 178 + static_cast<float>(i) * 64;
      const auto face = fonts ? fonts->resolved_face("Archivo", row.weight, false) : std::nullopt;
      const bool fallback = face && !face->exact();
      div(context, mk(frame.root.ent(), 20 + static_cast<int>(i)), frame.layout(16, y, 822, 58)
          .with_custom_background(i % 2 == 0 ? afterhours::Color{28, 38, 54, 255} : afterhours::Color{23, 32, 47, 255})
          .with_corner_radius(8 * scale));
      frame.text(std::to_string(row.number) + " " + row.name, 36, y + 5, 158, 28, 22, {.name = "fw_name_" + std::to_string(row.number), .key = 30 + static_cast<int>(i)});
      frame.text(face ? fmt::format("{}{}", face->weight, fallback ? " / fallback" : "") : "no family", 218, y + 5, 156, 28, 21, {.name = "fw_rendered_" + std::to_string(row.number), .color = fallback ? accent : muted, .key = 40 + static_cast<int>(i)});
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
    frame.text("Nearest face", 874, 151, 254, 32, 24);
    frame.text("DG One / 600 upright", 874, 196, 254, 27, 19, {.muted = true});
    div(context, mk(frame.root.ent(), 75), frame.layout(874, 224, 254, 38)
        .with_label("composer").with_font("DGOne", pixels(24 * scale))
        .with_font_weight(afterhours::colors::FontWeight::SemiBold)
        .with_custom_text_color(white).with_alignment(TextAlignment::Left)
        .with_ignore_pointer_events().with_debug_name("fw_mono_semibold"));
    frame.text(resolved_line("DGOne", 600, false), 874, 264, 254, 24, 18, {.name = "fw_mono_resolved", .color = accent});
    frame.text("Archivo / 400 italic", 874, 304, 254, 27, 19, {.muted = true});
    TextSpan leaning{"keep it quiet", white};
    leaning.italic = true;
    div(context, mk(frame.root.ent(), 78), frame.layout(874, 332, 254, 38)
        .with_styled_label({leaning}).with_font("Archivo", pixels(30 * scale))
        .with_custom_text_color(white).with_alignment(TextAlignment::Left)
        .with_ignore_pointer_events().with_debug_name("fw_italic"));
    frame.text(resolved_line("Archivo", 400, true), 874, 372, 254, 24, 18, {.name = "fw_italic_resolved", .color = accent});
    frame.text("DG One / 400 italic", 874, 412, 254, 27, 19, {.muted = true});
    TextSpan unslanted{"no slant", white};
    unslanted.face = "DGOne";
    unslanted.italic = true;
    div(context, mk(frame.root.ent(), 86), frame.layout(874, 438, 254, 34)
        .with_styled_label({unslanted}).with_font("Archivo", pixels(22 * scale))
        .with_custom_text_color(white).with_alignment(TextAlignment::Left)
        .with_ignore_pointer_events().with_debug_name("fw_no_italic"));
    frame.text(resolved_line("DGOne", 400, true), 874, 470, 254, 24, 18, {.name = "fw_no_italic_resolved", .color = accent});

    div(context, mk(frame.root.ent()), frame.layout(0, 522, 1144, 150)
        .with_custom_background({27, 38, 55, 255}).with_corner_radius(12 * scale));
    frame.text("One sentence, three faces", 20, 536, 1104, 34, 26);
    TextSpan quoted{"keep the hint quiet", white};
    quoted.italic = true;
    TextSpan code{"send()", accent,
                  afterhours::colors::FontWeight::SemiBold};
    code.face = "DGOne";
    auto mixed = div(context, mk(frame.root.ent()), frame.layout(20, 584, 1104, 40)
        .with_styled_label({TextSpan{"The editor said ", white}, quoted,
                            TextSpan{", then ran ", white}, code,
                            TextSpan{" before lunch.", white}})
        .with_font("Archivo", pixels(28 * scale))
        .with_alignment(TextAlignment::Left).with_custom_text_color(white)
        .with_ignore_pointer_events().with_debug_name("fw_mixed"));
    if (show_guides) mixed.ent().addComponentIfMissing<HasOnDraw>().fg = guide;
    frame.text("Archivo / Archivo italic / DG One at 600", 20, 634, 1104, 28, 19, {.muted = true});
    frame.text(fonts ? fmt::format("Archivo {} faces / DG One {} faces / sizes scale with viewport",
                                   fonts->family_faces("Archivo").size(),
                                   fonts->family_faces("DGOne").size())
                     : "No font manager",
               20, 682, 1104, 24, 18, {.name = "fw_faces", .muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(font_weight, "Component Galleries",
                        "Registered font families, nearest faces and mixed runs",
                        FontWeightShowcase)
