#pragma once

#include "../../external.h"
#include "../../input_mapping.h"
#include "../../theme_presets.h"
#include "../ExampleScreenRegistry.h"
#include <afterhours/ah.h>
#include <afterhours/src/plugins/ui/text_input/text_input.h>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// text_area parity with text_input: a placeholder in the empty field, a
// caller background (or transparent) instead of the hardcoded fill, the
// 2px accent border while focused, word motion that collapses a
// selection to its near edge, and auto-grow that resolves its line
// height and padding at the current resolution.
struct TextAreaLab : ScreenSystem<UIContext<InputAction>> {
  std::string draft;
  std::string custom_text = "Custom background, kept";
  std::string ghost_text = "Transparent over the panel";
  std::string origin_input = "iiiiiiiiiiii north gate";
  std::string origin_area = "iiiiiiiiiiii\nnorth gate market";
  bool origin_seeded = false;
  std::string geometry_text =
      "Meet by the north gate at nine.\nBring the map and a warm jacket.";
  bool geometry_seeded = false;
  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto theme = afterhours::ui::theme_presets::neon_dark();
    theme.accent = {149, 169, 192, 255};
    context.theme = theme;
    context.scaling_mode = ScalingMode::Proportional;
    UIStylingDefaults::get().set_grid_snapping(false);
    const float scale = std::min(context.screen_width / 1280.f, context.screen_height / 720.f);
    UIStylingDefaults::get().set_default_font("AtkinsonMock", pixels(20 * scale));
    auto root = div(context, mk(entity), ComponentConfig{}
        .with_size({screen_pct(1), screen_pct(1)}).with_background(Theme::Usage::Background)
        .with_corner_radius(0).with_padding(Padding::all(w1280(16))).with_debug_name("tal_root"));
    auto text = [&](int id, const std::string &label, float x, float y, float w, float h,
                    float size) {
      return div(context, mk(root.ent(), id), ComponentConfig{}
          .with_size({pixels(w * scale), pixels(h * scale)})
          .with_absolute_position(x * scale, y * scale).with_label(label)
          .with_font("AtkinsonMock", pixels(size * scale)).with_custom_text_color(theme.font)
          .with_text_overflow(TextOverflow::Wrap).with_ignore_pointer_events());
    };
    text(0, "Text area lab", 16, 0, 700, 44, 30);
    text(1, "Click or Tab into a field: it takes the accent border text_input has. The composer auto-grows; Shift+Enter breaks a line.",
         16, 48, 1180, 28, 19);

    // Parity fields share the top row so the geometry and caret-origin
    // rows below each get the full width. The composer can still grow to
    // six lines into the space under it.
    text(2, "Composer (placeholder + auto-grow)", 32, 88, 384, 30, 21);
    text_area(context, mk(root.ent()), draft, ComponentConfig{}
        .with_size({pixels(384 * scale), pixels(40 * scale)})
        .with_absolute_position(32 * scale, 120 * scale)
        .with_font("AtkinsonMock", pixels(19 * scale))
        .with_line_height(pixels(26 * scale))
        .with_placeholder("Write a reply...")
        .with_auto_grow()
        .with_max_lines(6)
        .with_debug_name("composer"));

    text(4, "Caller background", 432, 88, 384, 30, 21);
    text_area(context, mk(root.ent()), custom_text, ComponentConfig{}
        .with_size({pixels(384 * scale), pixels(84 * scale)})
        .with_absolute_position(432 * scale, 120 * scale)
        .with_font("AtkinsonMock", pixels(19 * scale))
        .with_line_height(pixels(26 * scale))
        .with_custom_background(afterhours::Color{88, 44, 120, 255})
        .with_debug_name("custom_area"));

    text(6, "Transparent background", 832, 88, 384, 30, 21);
    div(context, mk(root.ent()), ComponentConfig{}
        .with_size({pixels(384 * scale), pixels(100 * scale)})
        .with_absolute_position(832 * scale, 120 * scale)
        .with_background(Theme::Usage::Primary)
        .with_corner_radius(8 * scale));
    text_area(context, mk(root.ent()), ghost_text, ComponentConfig{}
        .with_size({pixels(352 * scale), pixels(72 * scale)})
        .with_absolute_position(848 * scale, 134 * scale)
        .with_font("AtkinsonMock", pixels(19 * scale))
        .with_line_height(pixels(26 * scale))
        .with_transparent_bg()
        .with_debug_name("ghost_area"));

    text(9, "Select a word and press Alt+Left: the selection collapses to its edge instead of jumping a word.",
         432, 228, 384, 52, 17);
    text(10, "Scripts can assert a multi-line field: expect_input_text composer \"hello\nworld\".",
         832, 228, 384, 52, 17);

    text(20, "Geometry", 32, 292, 560, 30, 21);
    auto selection = theme.success;
    selection.a = 150;
    auto built = text_area(context, mk(root.ent()), geometry_text, ComponentConfig{}
        .with_size({pixels(640 * scale), pixels(40 * scale)})
        .with_absolute_position(32 * scale, 326 * scale)
        .with_font("AtkinsonMock", pixels(20 * scale))
        .with_line_height(pixels(26 * scale))
        .with_padding(Padding{pixels(14 * scale), pixels(18 * scale),
                              pixels(14 * scale), pixels(18 * scale)})
        .with_caret(theme.warning, 3.f)
        .with_selection_color(selection)
        .with_auto_grow()
        .with_max_lines(5)
        .with_debug_name("geometry_area"));
    auto &geometry_state =
        built.ent().get<afterhours::text_input::HasTextAreaState>();
    if (!geometry_seeded) {
      // Seeded, not focused: the caret-origin area below owns initial
      // focus, and focusing this field shows the same selection.
      geometry_state.selection_anchor = 12;
      geometry_state.cursor_position = 22;
      geometry_state.cursor_blink_rate = 60.f;
      geometry_seeded = true;
    }
    const auto g = geometry_state.geometry();
    text(21,
         fmt::format("glyph origin {:.0f}, {:.0f}\n{} visual rows / {} capped\n"
                     "height {:.0f}px / viewport {:.0f}px\nline {:.0f}px",
                     g.glyph_origin_x, g.glyph_origin_y, g.visual_rows,
                     g.capped_rows, g.height, g.viewport_width, g.line_height),
         712, 326, 520, 120, 19);
    text(22, "18px padding / 3px caret / green selection", 32, 440, 640, 24, 17);

    text(30, "Caret origin", 32, 476, 560, 30, 21);
    text(31, "Single line / 18px padding", 32, 512, 560, 24, 17);
    text(32, "Text area / 14px inset", 660, 512, 560, 24, 17);
    text_input(context, mk(root.ent()), origin_input, ComponentConfig{}
        .with_size({pixels(560 * scale), pixels(44 * scale)})
        .with_absolute_position(32 * scale, 542 * scale)
        .with_font("AtkinsonMock", pixels(20 * scale))
        .with_padding(Padding{pixels(6 * scale), pixels(18 * scale),
                              pixels(6 * scale), pixels(18 * scale)})
        .with_debug_name("origin_input"));
    auto origin = text_area(context, mk(root.ent()), origin_area, ComponentConfig{}
        .with_size({pixels(560 * scale), pixels(88 * scale)})
        .with_absolute_position(660 * scale, 542 * scale)
        .with_font("AtkinsonMock", pixels(20 * scale))
        .with_line_height(pixels(26 * scale))
        .with_text_inset(14 * scale, 0.f)
        .with_word_wrap(false)
        .with_debug_name("origin_area"));
    if (!origin_seeded) {
      auto &state = origin.ent().get<afterhours::text_input::HasTextAreaState>();
      state.selection_anchor = 0;
      state.cursor_position = 12;
      state.cursor_blink_rate = 60.f;
      context.set_focus(origin.cmp().children.front());
      origin_seeded = true;
    }
  }
};

REGISTER_EXAMPLE_SCREEN(text_area_lab, "System Demos",
                        "text_area parity: placeholder, backgrounds, focus ring, auto-grow",
                        TextAreaLab)
