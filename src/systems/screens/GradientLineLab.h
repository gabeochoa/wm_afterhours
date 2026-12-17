#pragma once

#include "../../external.h"
#include "../../input_mapping.h"
#include "../../plugins/screen_kit/screen_scaffold.h"
#include "../../theme_presets.h"
#include "../ExampleScreenRegistry.h"
#include "../shapes.h"
#include <afterhours/ah.h>
#include <array>
#include <string>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// ComponentConfig::with_gradient / with_line, and imm::line. One playground
// box carries a gradient, a line, and a success-coloured background that
// only appears when you hide the gradient, which is the clearest way to
// show which fill wins. The library example doesn't cover rotation, but
// both renderers carry it, so the playground offers it too.
struct GradientLineLab : ScreenSystem<UIContext<InputAction>> {
  bool horizontal = true;
  bool show_gradient = true;
  int line_index = 0;
  int thickness_index = 1;
  bool rotated = false;

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto theme = Theme{};
    apply_wm_defaults(theme);
    auto frame = begin_screen(context, entity, theme,
                              ScreenOptions{.bg_name = "gradient_lab_bg"});
    const float s = frame.s;
    UIStylingDefaults::get().set_grid_snapping(false);
    UIStylingDefaults::get().set_default_font("AtkinsonMock", pixels(20 * s));

    auto text = [&](int id, const std::string &label, float x, float y,
                    float w, float h, float size,
                    const std::string &name = "", bool muted = false,
                    bool bold = false) {
      auto config = frame.layout(x, y, w, h)
                        .with_label(label)
                        .with_font("AtkinsonMock", pixels(size * s))
                        .with_custom_text_color(muted ? theme.font_muted
                                                      : theme.font)
                        .with_text_overflow(TextOverflow::Wrap)
                        .with_ignore_pointer_events()
                        .with_debug_name(name);
      if (bold)
        config.with_font_weight(afterhours::colors::FontWeight::Bold);
      return div(context, mk(frame.root.ent(), id), config);
    };
    auto card_box = [&](float x, float y, float w, float h,
                        const std::string &name) {
      return shapes::card(theme)
          .with_size({pixels(w * s), pixels(h * s)})
          .with_absolute_position(x * s, y * s)
          .with_corner_radius(12 * s)
          .with_debug_name(name);
    };
    auto control = [&](int id, const std::string &label, float y,
                       const std::string &name) {
      return button(context, mk(frame.root.ent(), id),
                    frame.layout(592, y, 192, 40)
                        .with_label(label)
                        .with_font("AtkinsonMock", pixels(17 * s))
                        .with_background(Theme::Usage::Secondary)
                        .with_corner_radius(8 * s)
                        .with_debug_name(name));
    };

    struct LinePreset {
      const char *name;
      Vector2Type from;
      Vector2Type to;
    };
    const std::array<LinePreset, 4> presets{{
        {"corner to corner, down", {0.f, 0.f}, {1.f, 1.f}},
        {"corner to corner, up", {0.f, 1.f}, {1.f, 0.f}},
        {"shallow rise", {0.f, 0.8f}, {1.f, 0.2f}},
        {"inset diagonal", {0.15f, 0.15f}, {0.85f, 0.85f}},
    }};
    static constexpr std::array<float, 3> thicknesses{{2.f, 4.f, 9.f}};
    const auto &preset = presets[static_cast<size_t>(line_index)];
    const float thickness = thicknesses[static_cast<size_t>(thickness_index)];

    text(0, "Gradient and line lab", 48, 24, 700, 42, 32, "gradient_title",
         false, true);
    text(1,
         "with_gradient and with_line on any widget, plus imm::line when "
         "the line is the widget. Endpoints run from 0 to 1 in rect space.",
         48, 70, 1184, 26, 18, "", true);

    div(context, mk(frame.root.ent(), 2),
        card_box(48, 112, 760, 312, "gradient_main_panel")
            .with_ignore_pointer_events());
    div(context, mk(frame.root.ent(), 3),
        card_box(840, 112, 392, 312, "gradient_wins_panel")
            .with_ignore_pointer_events());
    text(10, "Playground", 72, 128, 300, 30, 20, "", false, true);

    // The specimen keeps its success background in every state. While the
    // gradient is set it replaces that fill completely, and hiding the
    // gradient is what brings the green back. Room around the box is for
    // the rotation, which moves corners rather than the layout rect.
    auto specimen = ComponentConfig{}
                        .with_size({pixels(420 * s), pixels(160 * s)})
                        .with_absolute_position(110 * s, 176 * s)
                        .with_custom_background(theme.success)
                        .with_line(preset.from, preset.to, theme.font,
                                   thickness * s)
                        .with_rotation(rotated ? 6.f : 0.f)
                        .with_corner_radius(0)
                        .with_ignore_pointer_events()
                        .with_debug_name("gradient_playground");
    if (show_gradient)
      specimen.with_gradient(theme.primary, theme.accent, horizontal);
    div(context, mk(frame.root.ent(), 11), specimen);

    text(12,
         show_gradient ? std::string("Fill: ") +
                             (horizontal ? "horizontal" : "vertical") +
                             " gradient over a success background"
                       : "Fill: the success background on its own",
         72, 364, 496, 24, 17, "gradient_fill_value");
    text(13,
         "Line: " + std::string(preset.name) + ", " +
             std::to_string(static_cast<int>(thickness)) + "px, " +
             (rotated ? "rotated 6 degrees" : "straight"),
         72, 390, 496, 24, 17, "gradient_line_value", true);

    if (control(20, "Flip direction", 172, "gradient_flip_direction"))
      horizontal = !horizontal;
    if (control(21, show_gradient ? "Hide gradient" : "Show gradient", 220,
                "gradient_toggle_fill"))
      show_gradient = !show_gradient;
    if (control(22, "Next line", 268, "gradient_next_line"))
      line_index = (line_index + 1) % static_cast<int>(presets.size());
    if (control(23, "Next thickness", 316, "gradient_next_thickness"))
      thickness_index =
          (thickness_index + 1) % static_cast<int>(thicknesses.size());
    if (control(24, rotated ? "Straighten it" : "Rotate 6 degrees", 364,
                "gradient_toggle_rotation"))
      rotated = !rotated;

    text(30, "The gradient wins", 864, 128, 340, 30, 20, "", false, true);
    auto mini = [&](float x, const std::string &name) {
      return ComponentConfig{}
          .with_size({pixels(106 * s), pixels(80 * s)})
          .with_absolute_position(x * s, 172 * s)
          .with_custom_background(theme.success)
          .with_corner_radius(10 * s)
          .with_ignore_pointer_events()
          .with_debug_name(name);
    };
    div(context, mk(frame.root.ent(), 31), mini(864, "gradient_flat"));
    div(context, mk(frame.root.ent(), 32),
        mini(982, "gradient_horizontal")
            .with_gradient(theme.primary, theme.accent, true));
    div(context, mk(frame.root.ent(), 33),
        mini(1100, "gradient_vertical")
            .with_gradient(theme.primary, theme.accent, false));
    text(34, "Flat success", 864, 258, 106, 22, 16, "", true);
    text(35, "Horizontal", 982, 258, 106, 22, 16, "", true);
    text(36, "Vertical", 1100, 258, 106, 22, 16, "", true);
    text(37,
         "Both gradients carry the same green background, and it isn't "
         "painted, whichever order you set them in. They also ignore the "
         "rounded corners the flat box keeps.",
         864, 288, 344, 64, 16, "", true);

    // No text colour named: auto contrast seeds from the gradient stops,
    // using whichever stop is harder to read against.
    div(context, mk(frame.root.ent(), 38),
        ComponentConfig{}
            .with_size({pixels(344 * s), pixels(48 * s)})
            .with_absolute_position(864 * s, 360 * s)
            .with_gradient(theme.secondary, theme.primary, true)
            .with_label("Text picks its own colour")
            .with_font("AtkinsonMock", pixels(17 * s))
            .with_alignment(TextAlignment::Center)
            .with_corner_radius(0)
            .with_ignore_pointer_events()
            .with_debug_name("gradient_auto_text"));

    text(40, "Default line sizing", 48, 444, 460, 30, 20, "", false, true);

    // With no explicit size, imm::line fills each axis its endpoints span
    // and stays thickness-thick on the rest. That's easy to believe for a
    // rule and worth seeing for a diagonal, which gets a whole box.
    auto diagonal_panel =
        div(context, mk(frame.root.ent(), 41),
            card_box(48, 480, 378, 144, "line_diagonal_panel"));
    line(context, mk(diagonal_panel.ent(), 0), Vector2Type{0.f, 0.f},
         Vector2Type{1.f, 1.f}, theme.accent, 3.f * s,
         ComponentConfig{}
             .with_ignore_pointer_events()
             .with_debug_name("line_default_diagonal"));

    auto rule_panel = div(context, mk(frame.root.ent(), 42),
                          card_box(451, 480, 378, 144, "line_rule_panel")
                              .with_flex_direction(FlexDirection::Column)
                              .with_justify_content(JustifyContent::Center));
    line(context, mk(rule_panel.ent(), 0), Vector2Type{0.f, 0.5f},
         Vector2Type{1.f, 0.5f}, theme.font, 3.f * s,
         ComponentConfig{}
             .with_ignore_pointer_events()
             .with_debug_name("line_default_rule"));

    auto vertical_panel =
        div(context, mk(frame.root.ent(), 43),
            card_box(854, 480, 378, 144, "line_vertical_panel")
                .with_flex_direction(FlexDirection::Row)
                .with_justify_content(JustifyContent::Center));
    line(context, mk(vertical_panel.ent(), 0), Vector2Type{0.5f, 0.f},
         Vector2Type{0.5f, 1.f}, theme.warning, 3.f * s,
         ComponentConfig{}
             .with_ignore_pointer_events()
             .with_debug_name("line_default_vertical"));

    text(50,
         "Diagonal, {0,0} to {1,1}. No size, so it fills the panel instead "
         "of collapsing into a strip.",
         48, 632, 378, 52, 16, "", true);
    text(51,
         "Horizontal rule, {0,0.5} to {1,0.5}. Full width, and only the 3px "
         "thickness tall.",
         451, 632, 378, 52, 16, "", true);
    text(52,
         "Vertical rule, {0.5,0} to {0.5,1}. Full height, 3px wide. One "
         "line per widget, so a cross takes two.",
         854, 632, 378, 52, 16, "", true);
  }
};

REGISTER_EXAMPLE_SCREEN(gradient_line_lab, "System Demos",
                        "with_gradient, with_line, and imm::line: direction, "
                        "precedence, endpoints, default sizing",
                        GradientLineLab)
