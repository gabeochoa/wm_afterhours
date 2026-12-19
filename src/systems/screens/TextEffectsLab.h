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

// TextEffects, the one config behind display type: a Gaussian shadow, a
// horizontal squeeze, gradient glyphs, and a chromatic pair. The playground
// stacks all four on one word, because they share a raster and shouldn't
// drift apart. The panels underneath are about measurement instead, since
// the squeeze is the only effect layout believes -- the rest paint past the
// text the way a CSS shadow does, so a text-sized box doesn't grow for them.
struct TextEffectsLab : ScreenSystem<UIContext<InputAction>> {
  int squeeze_index = 1;
  int blur_index = 2;
  bool gradient = true;
  bool chromatic = true;

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto theme = Theme{};
    apply_wm_defaults(theme);
    auto frame = begin_screen(context, entity, theme,
                              ScreenOptions{.bg_name = "text_effects_bg"});
    const float s = frame.s;
    UIStylingDefaults::get().set_grid_snapping(false);
    UIStylingDefaults::get().set_default_font("AtkinsonMock", pixels(20 * s));

    // The theme's semantic colours are tuned for fills, so display type
    // takes lightened versions rather than inventing a palette here.
    const auto warm = afterhours::colors::lighten(theme.warning, 0.35f);
    const auto hot = afterhours::colors::lighten(theme.error, 0.30f);
    const auto cool = afterhours::colors::lighten(theme.success, 0.40f);
    const auto glow = afterhours::colors::lighten(theme.primary, 0.20f);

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
    auto display = [&](float x, float y, float w, float h, float size,
                       const std::string &name) {
      return frame.layout(x, y, w, h)
          .with_font("FredokaMockBold", pixels(size * s))
          .with_custom_text_color(theme.font)
          .with_alignment(TextAlignment::Left)
          .with_ignore_pointer_events()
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

    static constexpr std::array<float, 4> squeezes{{1.f, 0.72f, 0.55f, 1.3f}};
    static constexpr std::array<const char *, 4> squeeze_names{
        {"1.00", "0.72", "0.55", "1.30"}};
    static constexpr std::array<float, 4> blurs{{0.f, 4.f, 10.f, 20.f}};
    const float squeeze = squeezes[static_cast<size_t>(squeeze_index)];
    const float blur = blurs[static_cast<size_t>(blur_index)];

    text(0, "Text effects lab", 48, 24, 700, 42, 32, "text_effects_title",
         false, true);
    text(1,
         "One TextEffects config for squeeze, blurred shadow, gradient "
         "glyphs, and fringing. Only the squeeze changes measurement.",
         48, 70, 1184, 26, 18, "", true);

    div(context, mk(frame.root.ent(), 2),
        card_box(48, 112, 760, 292, "text_effects_main_panel")
            .with_ignore_pointer_events());
    div(context, mk(frame.root.ent(), 3),
        card_box(840, 112, 392, 292, "text_effects_measure_panel")
            .with_ignore_pointer_events());
    text(10, "Playground", 72, 128, 300, 30, 20, "", false, true);

    // Everything at once, in one centred box. Centring matters here: if the
    // squeeze only moved paint, the word would drift off centre as it
    // narrows, and the blur shouldn't move it at all.
    TextEffects effects;
    effects.horizontal_scale = squeeze;
    if (blur > 0.f)
      effects.shadow = TextShadow::blurred(glow, blur * s, 0.f, 4 * s);
    if (gradient)
      effects.with_gradient(warm, hot, false);
    if (chromatic)
      effects.with_chromatic(cool, hot, 3 * s, 0.f);
    div(context, mk(frame.root.ent(), 11),
        display(72, 184, 496, 110, 84, "text_effects_playground")
            .with_label("MIDNIGHT")
            .with_alignment(TextAlignment::Center)
            .with_text_effects(effects));

    text(12,
         std::string("Squeeze ") +
             squeeze_names[static_cast<size_t>(squeeze_index)] + ", blur " +
             std::to_string(static_cast<int>(blur)) + "px, " +
             (gradient ? "vertical gradient" : "flat fill") + ", " +
             (chromatic ? "fringing on" : "fringing off"),
         72, 330, 496, 24, 17, "text_effects_value");
    text(13,
         "The word stays centred at every squeeze, because alignment reads "
         "the squeezed advance.",
         72, 356, 496, 44, 17, "", true);

    if (control(20, "Next squeeze", 172, "text_effects_next_squeeze"))
      squeeze_index = (squeeze_index + 1) % static_cast<int>(squeezes.size());
    if (control(21, "Next blur", 220, "text_effects_next_blur"))
      blur_index = (blur_index + 1) % static_cast<int>(blurs.size());
    if (control(22, gradient ? "Flat fill" : "Gradient fill", 268,
                "text_effects_toggle_gradient"))
      gradient = !gradient;
    if (control(23, chromatic ? "Hide fringing" : "Show fringing", 316,
                "text_effects_toggle_chromatic"))
      chromatic = !chromatic;

    // Text-sized boxes with a visible fill, so the box itself is the
    // measurement. The blurred one keeps its box and paints outside it.
    text(30, "What layout believes", 864, 128, 340, 30, 20, "", false, true);
    auto measured = [&](int id, float y, const std::string &name,
                        const TextEffects &fx) {
      return div(context, mk(frame.root.ent(), id),
                 ComponentConfig{}
                     .with_size({Size{Dim::Text}, pixels(44 * s)})
                     .with_absolute_position(864 * s, y * s)
                     .with_custom_background(theme.secondary)
                     .with_corner_radius(6 * s)
                     .with_label("SPECTRE")
                     .with_font("FredokaMockBold", pixels(36 * s))
                     .with_custom_text_color(theme.font)
                     .with_alignment(TextAlignment::Left)
                     .with_text_effects(fx)
                     .with_ignore_pointer_events()
                     .with_debug_name(name));
    };
    TextEffects squeezed;
    squeezed.horizontal_scale = 0.55f;
    TextEffects bloomed;
    bloomed.shadow = TextShadow::blurred(glow, 12 * s);
    measured(31, 172, "text_effects_measured_plain", TextEffects{});
    measured(32, 232, "text_effects_measured_squeezed", squeezed);
    measured(33, 292, "text_effects_measured_blurred", bloomed);
    text(34,
         "Plain, squeezed to 0.55, and blurred, each in a Dim::Text box. "
         "Only the middle box shrinks; the bloom paints past its own.",
         864, 344, 344, 52, 16, "", true);

    text(40, "Wrapping and ellipsis", 48, 424, 460, 30, 20, "", false, true);
    text(41, "Gradient fill", 451, 424, 300, 30, 20, "", false, true);
    text(42, "Fringing and bloom", 854, 424, 340, 30, 20, "", false, true);
    div(context, mk(frame.root.ent(), 43),
        card_box(48, 460, 378, 164, "text_effects_wrap_panel")
            .with_ignore_pointer_events());
    div(context, mk(frame.root.ent(), 44),
        card_box(451, 460, 378, 164, "text_effects_gradient_panel")
            .with_ignore_pointer_events());
    div(context, mk(frame.root.ent(), 45),
        card_box(854, 460, 378, 164, "text_effects_fringe_panel")
            .with_ignore_pointer_events());

    // The same sentence in the same width twice. More words fit a line when
    // the advance shrinks, and the ellipsis has to count what's left the
    // same way.
    const std::string sentence =
        "Every line break and cut point reads the squeezed advance, not "
        "the face's own.";
    auto paragraph = [&](int id, float y, float h, const std::string &name,
                         TextOverflow overflow, const TextEffects &fx) {
      return div(context, mk(frame.root.ent(), id),
                 frame.layout(72, y, 330, h)
                     .with_label(sentence)
                     .with_font("AtkinsonMock", pixels(19 * s))
                     .with_custom_text_color(theme.font)
                     .with_text_overflow(overflow)
                     .with_text_effects(fx)
                     .with_ignore_pointer_events()
                     .with_debug_name(name));
    };
    paragraph(50, 476, 52, "text_effects_wrap_plain", TextOverflow::Wrap,
              TextEffects{});
    paragraph(51, 536, 52, "text_effects_wrap_squeezed", TextOverflow::Wrap,
              squeezed);
    paragraph(52, 592, 24, "text_effects_ellipsis", TextOverflow::Ellipsis,
              squeezed);

    TextEffects across;
    across.with_gradient(cool, theme.accent, true);
    TextEffects down;
    down.with_gradient(warm, hot, false);
    div(context, mk(frame.root.ent(), 60),
        display(475, 484, 330, 58, 52, "text_effects_gradient_across")
            .with_label("HORIZON")
            .with_text_effects(across));
    div(context, mk(frame.root.ent(), 61),
        display(475, 552, 330, 58, 52, "text_effects_gradient_down")
            .with_label("EMBER")
            .with_text_effects(down));

    TextEffects fringe;
    fringe.with_chromatic(cool, hot, 4 * s, 0.f);
    TextEffects bloom;
    bloom.shadow = TextShadow::blurred(glow, 14 * s);
    div(context, mk(frame.root.ent(), 70),
        display(878, 484, 330, 58, 52, "text_effects_fringe")
            .with_label("SIGNAL")
            .with_text_effects(fringe));
    div(context, mk(frame.root.ent(), 71),
        display(878, 552, 330, 58, 52, "text_effects_bloom")
            .with_label("NEON")
            .with_custom_text_color(theme.focus)
            .with_text_effects(bloom));

    text(80,
         "Plain, squeezed, then squeezed with an ellipsis. All three boxes "
         "are 330px wide.",
         48, 632, 378, 52, 16, "", true);
    text(81,
         "Across the measured advance, then down the line height. The stops "
         "land where measurement said the text is.",
         451, 632, 378, 52, 16, "", true);
    text(82,
         "A tinted pair either side of the fill, and a shadow with no "
         "offset, which is a bloom rather than a drop.",
         854, 632, 378, 52, 16, "", true);
  }
};

REGISTER_EXAMPLE_SCREEN(text_effects_lab, "System Demos",
                        "TextEffects: squeeze and measurement, blurred "
                        "shadow, gradient glyphs, chromatic pair",
                        TextEffectsLab)
