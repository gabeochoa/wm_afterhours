#pragma once

#include "../../external.h"
#include "../../input_mapping.h"
#include "../../settings.h"
#include "../../theme_presets.h"
#include "../ExampleScreenRegistry.h"
#include <afterhours/ah.h>
#include <array>
#include <optional>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// Font families, not aliases. The rows ask Archivo for every weight; the
// panel asks for faces the files do not have, where the nearest real face
// and resolved_face()'s account of it are the point.
struct FontWeightShowcase : ScreenSystem<UIContext<InputAction>> {
  bool show_guides = false;

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    UIStylingDefaults::get().default_font_name = "Archivo";
    context.theme = afterhours::ui::theme_presets::neon_dark();
    context.scaling_mode = ScalingMode::Proportional;
    const float scale = std::min(context.screen_width / 1280.f, context.screen_height / 720.f);
    const float left = (context.screen_width / scale - 1144) / 2;
    const float top = (context.screen_height / scale - 720) / 2;
    const afterhours::Color white{235, 240, 250, 255};
    const afterhours::Color muted{174, 190, 215, 255};
    const afterhours::Color accent{142, 199, 251, 255};
    const auto box = [scale, top, left](float x, float y, float w, float h) {
      return ComponentConfig{}.with_size({pixels(w * scale), pixels(h * scale)})
          .with_absolute_position((left + x) * scale, (top + y) * scale)
          .with_background(Theme::Usage::None).with_corner_radius(0);
    };
    auto root = div(context, mk(entity), ComponentConfig{}
        .with_size({pixels(context.screen_width), pixels(context.screen_height)})
        .with_custom_background({18, 25, 37, 255}).with_corner_radius(0).with_debug_name("fw_root"));
    const auto label = [&](int id, const std::string &text, float x, float y, float w, float h,
                           float size, afterhours::Color color, const std::string &name = "") {
      div(context, mk(root.ent(), id), box(x, y, w, h).with_label(text)
          .with_font("Archivo", pixels(size * scale)).with_custom_text_color(color)
          .with_alignment(TextAlignment::Left).with_ignore_pointer_events().with_debug_name(name));
    };
    div(context, mk(root.ent()), box(0, 24, 1144, 98)
        .with_custom_background({32, 44, 62, 255}).with_corner_radius(12 * scale));
    label(2, "Font families", 20, 34, 800, 44, 34, white, "fw_title");
    label(3, "Archivo Narrow and DG One / nearest real face, said out loud", 20, 82, 1104, 30, 21, muted);
    if (button(context, mk(root.ent()), box(946, 42, 178, 40)
        .with_label(show_guides ? "Bounds: on" : "Bounds: off").with_font("Archivo", pixels(22 * scale))
        .with_custom_text_color(white).with_custom_background({46, 68, 100, 255})
        .with_corner_radius(4 * scale).with_debug_name("fw_guides"))) show_guides = !show_guides;
    label(5, "Requested weight", 36, 138, 158, 30, 20, muted);
    label(6, "Rendered weight", 218, 138, 156, 30, 20, muted);
    label(7, "Rendered sample / 22px", 384, 138, 440, 30, 20, muted);

    auto *fonts = afterhours::EntityHelper::get_singleton_cmp<FontManager>();
    if (fonts && !fonts->has_family("Archivo")) {
      fonts->register_family_font("Archivo", 400, false, fonts->get_font("Archivo"));
      fonts->register_family_font("Archivo", 500, false, fonts->get_font("Archivo@medium"));
      fonts->register_family_font("Archivo", 600, false, fonts->get_font("Archivo@semibold"));
      fonts->register_family_font("Archivo", 700, false, fonts->get_font("Archivo@bold"));
      fonts->register_family_font("Archivo", 700, true, fonts->get_font("ArchivoMockBoldItalic"));
    }
    if (fonts && !fonts->has_family("DGOne")) {
      fonts->register_family_font("DGOne", 400, false, fonts->get_font("DGOne"));
      fonts->register_family_font("DGOne", 700, false, fonts->get_font("DGOne@bold"));
    }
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
    // Archivo Narrow ships no Light face. resolved_face() says what the row
    // actually got, rather than this screen inferring it from an alias.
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
      div(context, mk(root.ent(), 20 + static_cast<int>(i)), box(16, y, 822, 58)
          .with_custom_background(i % 2 == 0 ? afterhours::Color{28, 38, 54, 255} : afterhours::Color{23, 32, 47, 255})
          .with_corner_radius(8 * scale));
      label(30 + static_cast<int>(i), std::to_string(row.number) + " " + row.name,
            36, y + 5, 158, 28, 22, white, "fw_name_" + std::to_string(row.number));
      label(40 + static_cast<int>(i),
            face ? fmt::format("{}{}", face->weight, fallback ? " / fallback" : "") : "no family",
            218, y + 5, 156, 28, 21, fallback ? accent : muted, "fw_rendered_" + std::to_string(row.number));
      auto sample = div(context, mk(root.ent(), 50 + static_cast<int>(i)), box(384, y + 3, 440, 28)
          .with_label("Sphinx of black quartz, judge my vow 0123")
          .with_alignment(TextAlignment::Left).with_custom_text_color(white)
          .with_font("Archivo", pixels(22 * scale)).with_font_weight(row.weight)
          .with_debug_name("fw_sample_" + std::to_string(row.number)));
      if (show_guides) sample.ent().addComponentIfMissing<HasOnDraw>().fg = guide;
      auto numbers = div(context, mk(root.ent(), 60 + static_cast<int>(i)), box(384, y + 31, 440, 24)
          .with_label("0123456789   ! ? : ; , . ( ) [ ]")
          .with_alignment(TextAlignment::Left).with_custom_text_color(muted)
          .with_font("Archivo", pixels(22 * scale)).with_font_weight(row.weight)
          .with_debug_name("fw_numbers_" + std::to_string(row.number)));
      if (show_guides) numbers.ent().addComponentIfMissing<HasOnDraw>().fg = guide;
    }
    div(context, mk(root.ent()), box(8, 186, 16, 294)
        .with_ignore_pointer_events().with_on_draw_fg([scale, accent](RectangleType r) {
          const float x = r.x + 6 * scale;
          afterhours::draw_line_ex({x, r.y}, {x, r.y + 256 * scale}, scale, accent);
          for (int i = 0; i < 5; ++i)
            afterhours::draw_line_ex({x - 3 * scale, r.y + i * 64 * scale},
                                     {x + 3 * scale, r.y + i * 64 * scale}, scale, accent);
        }));
    div(context, mk(root.ent()), box(198, 190, 12, 90)
        .with_ignore_pointer_events().with_on_draw_fg([scale, accent](RectangleType r) {
          afterhours::draw_line_ex({r.x + r.width, r.y}, {r.x, r.y}, scale, accent);
          afterhours::draw_line_ex({r.x, r.y}, {r.x, r.y + r.height}, scale, accent);
          afterhours::draw_line_ex({r.x, r.y + r.height}, {r.x + r.width, r.y + r.height}, scale, accent);
        }));
    div(context, mk(root.ent()), box(858, 138, 286, 356)
        .with_custom_background({29, 42, 61, 255}).with_corner_radius(12 * scale).with_debug_name("fw_closeup"));
    label(73, "Nearest face", 874, 151, 254, 32, 24, white);
    label(74, "DG One / 600 upright", 874, 196, 254, 27, 19, muted);
    div(context, mk(root.ent(), 75), box(874, 224, 254, 38)
        .with_label("composer").with_font("DGOne", pixels(24 * scale))
        .with_font_weight(afterhours::colors::FontWeight::SemiBold)
        .with_custom_text_color(white).with_alignment(TextAlignment::Left)
        .with_ignore_pointer_events().with_debug_name("fw_mono_semibold"));
    label(76, resolved_line("DGOne", 600, false), 874, 264, 254, 24, 18, accent, "fw_mono_resolved");
    label(77, "Archivo / 400 italic", 874, 304, 254, 27, 19, muted);
    TextSpan leaning{"keep it quiet", white};
    leaning.italic = true;
    div(context, mk(root.ent(), 78), box(874, 332, 254, 38)
        .with_styled_label({leaning}).with_font("Archivo", pixels(30 * scale))
        .with_custom_text_color(white).with_alignment(TextAlignment::Left)
        .with_ignore_pointer_events().with_debug_name("fw_italic"));
    label(79, resolved_line("Archivo", 400, true), 874, 372, 254, 24, 18, accent, "fw_italic_resolved");
    label(85, "DG One / 400 italic", 874, 412, 254, 27, 19, muted);
    TextSpan unslanted{"no slant", white};
    unslanted.face = "DGOne";
    unslanted.italic = true;
    div(context, mk(root.ent(), 86), box(874, 438, 254, 34)
        .with_styled_label({unslanted}).with_font("Archivo", pixels(22 * scale))
        .with_custom_text_color(white).with_alignment(TextAlignment::Left)
        .with_ignore_pointer_events().with_debug_name("fw_no_italic"));
    label(87, resolved_line("DGOne", 400, true), 874, 470, 254, 24, 18, accent, "fw_no_italic_resolved");

    // Emphasis and code in one sentence, measured in their own faces.
    div(context, mk(root.ent()), box(0, 522, 1144, 150)
        .with_custom_background({27, 38, 55, 255}).with_corner_radius(12 * scale));
    label(81, "One sentence, three faces", 20, 536, 1104, 34, 26, white);
    TextSpan quoted{"keep the hint quiet", white};
    quoted.italic = true;
    TextSpan code{"send()", accent,
                  afterhours::colors::FontWeight::SemiBold};
    code.face = "DGOne";
    auto mixed = div(context, mk(root.ent()), box(20, 584, 1104, 40)
        .with_styled_label({TextSpan{"The editor said ", white}, quoted,
                            TextSpan{", then ran ", white}, code,
                            TextSpan{" before lunch.", white}})
        .with_font("Archivo", pixels(28 * scale))
        .with_alignment(TextAlignment::Left).with_custom_text_color(white)
        .with_ignore_pointer_events().with_debug_name("fw_mixed"));
    if (show_guides) mixed.ent().addComponentIfMissing<HasOnDraw>().fg = guide;
    label(83, "Archivo / Archivo italic / DG One at 600", 20, 634, 1104, 28, 19, muted);
    label(84, fonts ? fmt::format("Archivo {} faces / DG One {} faces / sizes scale with viewport",
                                  fonts->family_faces("Archivo").size(),
                                  fonts->family_faces("DGOne").size())
                    : "No font manager",
          20, 682, 1104, 24, 18, muted, "fw_faces");
  }
};

REGISTER_EXAMPLE_SCREEN(font_weight, "Component Galleries",
                        "Registered font families, nearest faces and mixed runs",
                        FontWeightShowcase)
