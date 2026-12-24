#pragma once

#include "../ExampleScreenRegistry.h"
#include "../shapes.h"
#include <array>
#include <format>
#include <string>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

#include "../../plugins/screen_kit/screen_scaffold.h"

struct GaussianShadowLab : ScreenSystem<UIContext<InputAction>> {
  size_t blur_index = 2;

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto theme = theme_presets::cozy_kraft();
    auto frame = begin_screen(context, entity, theme,
                              ScreenOptions{.bg_name = "shadow_lab_bg"});
    const float s = frame.s;
    UIStylingDefaults::get().set_grid_snapping(false);
    UIStylingDefaults::get().set_default_font("AtkinsonMock", pixels(20 * s));

    int next = 0;
    auto text = [&](const std::string &label, float x, float y, float w,
                    float h, float size, const std::string &name = "",
                    bool muted = false, bool bold = false) {
      auto config =
          frame.layout(x, y, w, h)
              .with_label(label)
              .with_font("AtkinsonMock", pixels(size * s))
              .with_custom_text_color(muted ? theme.font_muted : theme.font)
              .with_text_overflow(TextOverflow::Wrap)
              .with_ignore_pointer_events()
              .with_debug_name(name);
      if (bold)
        config.with_font_weight(afterhours::colors::FontWeight::Bold);
      return div(context, mk(frame.root.ent(), next++), config);
    };
    auto panel = [&](float x, float y, float w, float h,
                     const std::string &name) {
      return div(context, mk(frame.root.ent(), next++),
                 shapes::card(theme)
                     .with_size({pixels(w * s), pixels(h * s)})
                     .with_absolute_position(x * s, y * s)
                     .with_corner_radius(12 * s)
                     .with_ignore_pointer_events()
                     .with_debug_name(name));
    };
    auto control = [&](const std::string &label, float x, float y, float w,
                       const std::string &name, bool selected = false) {
      return button(context, mk(frame.root.ent(), next++),
                    frame.layout(x, y, w, 40)
                        .with_label(label)
                        .with_font("AtkinsonMock", pixels(17 * s))
                        .with_custom_background(selected ? theme.primary
                                                         : theme.secondary)
                        .with_corner_radius(8 * s)
                        .with_debug_name(name));
    };

    const auto shade = [&](unsigned char alpha) {
      return afterhours::colors::set_opacity(theme.font, alpha);
    };
    auto card = [&](float x, float y, float w, float h, float radius,
                    const std::string &name) {
      return frame.layout(x, y, w, h)
          .with_custom_background(theme.surface)
          .with_border(theme.subtle_border(), s)
          .with_rounded_corners(RoundedCorners().all_round())
          .with_corner_radius(radius * s)
          .with_ignore_pointer_events()
          .with_debug_name(name);
    };

    const auto place = [&](auto config) {
      return div(context, mk(frame.root.ent(), next++), config);
    };
    static constexpr std::array<float, 4> BLURS{{11.f, 24.f, 40.f, 70.f}};
    const float blur = BLURS[blur_index];

    text("Gaussian shadows", 48, 20, 600, 42, 32, "shadow_title", false, true);
    if (control("Next blur", 1040, 20, 192, "shadow_next_blur"))
      blur_index = (blur_index + 1) % BLURS.size();

    panel(48, 84, 578, 336, "shadow_layered_panel");
    panel(654, 84, 578, 336, "shadow_gaussian_panel");
    text("Layered", 72, 100, 400, 30, 20, "", false, true);
    text("Gaussian", 678, 100, 400, 30, 20, "", false, true);

    place(card(187, 182, 300, 150, 16, "shadow_layered")
            .with_soft_shadow(0, 8 * s, blur * s, shade(115)));
    place(card(793, 182, 300, 150, 16, "shadow_gaussian")
            .with_gaussian_shadow(0, 8 * s, blur * s, shade(115)));
    text(std::format("Spread {:.0f}, layered rectangles", blur), 72, 376, 500,
         24, 16, "shadow_layered_value", true);
    text(std::format("Blur {:.0f}, sigma {:.1f}, one mask", blur, blur / 2),
         678, 376, 500, 24, 16, "shadow_gaussian_value", true);

    struct Token {
      const char *heading, *caption, *name;
      float offset_y, blur;
      unsigned char alpha;
      float spread;
    };
    const std::array<Token, 4> tokens{{
        {"Window", "32%, blur 11, y 4", "shadow_window", 4, 11, 82, 0},
        {"Mini window", "45%, sigma 5.5, y 5", "shadow_mini", 5, 11, 115, 0},
        {"Popover", "25%, blur 10, y 3", "shadow_popover", 3, 10, 64, 0},
        {"Spread", "Blur 24, spread 8 a side", "shadow_spread", 6, 24, 100, 8},
    }};
    for (size_t i = 0; i < tokens.size(); ++i) {
      const auto &token = tokens[i];
      const float x = 48 + i * 303.f;
      panel(x, 444, 275, 228, std::format("shadow_panel_{}", i));
      text(token.heading, x + 20, 460, 235, 30, 20, "", false, true);
      auto specimen = card(x + 47, 522, 180, 92, 13, token.name);
      // Mini window states sigma: same shadow as blur 11.
      if (i == 1)
        specimen.with_gaussian_shadow_sigma(0, token.offset_y * s, 5.5f * s,
                                            shade(token.alpha));
      else
        specimen.with_gaussian_shadow(0, token.offset_y * s, token.blur * s,
                                      shade(token.alpha), token.spread * s);
      place(specimen);
      text(token.caption, x + 20, 632, 235, 24, 15, "", true);
    }
  }
};

REGISTER_EXAMPLE_SCREEN(gaussian_shadow_lab, "System Demos",
                        "with_gaussian_shadow: the same number as a layered "
                        "spread and a CSS blur, plus the reference tokens",
                        GaussianShadowLab)
