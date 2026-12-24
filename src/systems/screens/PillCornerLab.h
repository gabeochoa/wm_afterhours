#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/plugins/ui/theme_io.h>
#include <bitset>
#include <cmath>
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// AH #744 (with_pill), #832 (the corner-bit mapping) and #831 (the pure
// auto-text fallback). The chips at the top are the same chip three ways,
// the grid asks all sixteen masks instead of trusting top-left, and the
// greys at the bottom are the ones where neither theme colour reaches
// 4.5:1, so the fallback is what you're reading.
struct PillCornerLab : ScreenSystem<UIContext<InputAction>> {
  bool tall = false;
  bool notifications = true;
  int selected_mask = 0b1000;

  static std::string mask_names(std::bitset<4> bits) {
    const std::array<const char *, 4> names{"bottom-right", "bottom-left",
                                            "top-right", "top-left"};
    std::string out;
    for (int bit = 3; bit >= 0; --bit) {
      if (!bits.test(static_cast<size_t>(bit)))
        continue;
      if (!out.empty())
        out += ", ";
      out += names[static_cast<size_t>(bit)];
    }
    return out.empty() ? "none, all sharp" : out;
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(context, entity, theme_presets::neon_dark(),
                              ScreenOptions{.bg_name = "pill_corner_bg",
                                            .centered_stage = true,
                                            .stage_width = 1144,
                                            .lab_defaults = true});
    const float s = frame.s;
    const auto action = lab::header(
        frame, "Pills, corners and auto text",
        "A capsule spelled as a word, every corner mask, and the greys "
        "that need the fallback.",
        {.title_name = "pill_corner_title", .action_w = 190});
    if (frame.button(tall ? "Shorter chips" : "Taller chips", action.x,
                     action.y, action.w,
                     {.name = "pill_height", .height = action.h}))
      tall = !tall;

    lab::section(frame, {0, 136, 1144, 142}, "The same chip, three spellings",
                 {.name = "pill_panel"});
    const float chip_h = tall ? 64.f : 52.f;
    // with_pill after layout(), which sets a sharp radius on purpose.
    auto pill_config = frame.layout(30, 188, 250, chip_h)
                           .with_label("with_pill()")
                           .with_font("AtkinsonMock", pixels(18 * s))
                           .with_custom_background(frame.theme.font)
                           .with_custom_text_color(frame.theme.darkfont)
                           .with_pill()
                           .with_debug_name("pill_chip");
    auto pill = button(context, mk(frame.root.ent(), 100), pill_config);
    auto fraction =
        button(context, mk(frame.root.ent(), 101),
               frame.layout(310, 188, 250, chip_h)
                   .with_label("fraction 0.5")
                   .with_font("AtkinsonMock", pixels(18 * s))
                   .with_custom_background(frame.theme.font)
                   .with_custom_text_color(frame.theme.darkfont)
                   .with_roundness_fraction(0.5f)
                   .with_rounded_corners(std::bitset<4>(0b1111))
                   .with_debug_name("fraction_chip"));
    button(context, mk(frame.root.ent(), 102),
           frame.layout(590, 188, 250, chip_h)
               .with_label("corner_radius(12)")
               .with_font("AtkinsonMock", pixels(18 * s))
               .with_custom_background(frame.theme.font)
               .with_custom_text_color(frame.theme.darkfont)
               .with_rounded_corners(std::bitset<4>(0b1111))
               .with_corner_radius(12 * s)
               .with_debug_name("fixed_chip"));
    toggle_switch(context, mk(frame.root.ent(), 110), notifications,
                  frame.layout(880, 196, 234, 44)
                      .with_label("Track is a capsule")
                      .with_font("AtkinsonMock", pixels(17 * s))
                      .with_debug_name("pill_toggle"));
    const float pill_r = pill.ent().get<HasRoundedCorners>().roundness;
    const float fraction_r =
        fraction.ent().get<HasRoundedCorners>().roundness;
    frame.text(std::format("Pill roundness {:.2f} (corner {:.0f}px on a "
                           "{:.0f}px chip). Fraction {:.2f} is half of that, "
                           "not half way to round.",
                           pill_r, pill_r * chip_h / 2.f, chip_h, fraction_r),
               30, 258, 900, 24, 16, {.name = "pill_readout", .muted = true});

    lab::section(frame, {0, 292, 1144, 252},
                 "All sixteen corner masks, bits read TL TR BL BR",
                 {.name = "corner_mask_panel"});
    ElementResult chosen;
    for (int mask = 0; mask < 16; ++mask) {
      const std::bitset<4> bits(static_cast<unsigned long long>(mask));
      const float x = 30 + static_cast<float>(mask % 8) * 138;
      const float y = 350 + static_cast<float>(mask / 8) * 88;
      auto cell =
          button(context, mk(frame.root.ent(), 200 + mask),
                 frame.layout(x, y, 116, 72)
                     .with_label(bits.to_string())
                     .with_font("AtkinsonMock", pixels(18 * s))
                     .with_custom_background(mask == selected_mask
                                                 ? frame.theme.accent
                                                 : frame.theme.font)
                     .with_custom_text_color(mask == selected_mask
                                                 ? frame.theme.font
                                                 : frame.theme.darkfont)
                     .with_border(frame.theme.control_border(), 2 * s)
                     .with_roundness_fraction(0.85f)
                     .with_rounded_corners(bits)
                     .with_debug_name(std::format("corner_mask_{}", mask)));
      if (cell)
        selected_mask = mask;
      if (mask == selected_mask)
        chosen = cell;
    }
    const std::bitset<4> chosen_bits =
        chosen.live() && chosen.ent().has<HasRoundedCorners>()
                      ? chosen.ent().get<HasRoundedCorners>().get()
                      : std::bitset<4>();
    frame.text(std::format("Mask {} rounds: {}. Click any mask.",
                           chosen_bits.to_string(), mask_names(chosen_bits)),
               30, 516, 1000, 24, 17, {.name = "corner_readout"});

    lab::section(frame, {0, 558, 1144, 142},
                 "Auto text where the theme colours miss 4.5:1",
                 {.name = "auto_text_panel"});
    struct Swatch {
      const char *hex;
      const char *note;
    };
    const std::array<Swatch, 4> swatches{{
        {"#737373", "both theme colours miss"},
        {"#777777", "both miss, black wins"},
        {"#505050", "theme font already passes"},
        {"#969696", "theme dark font passes"},
    }};
    for (size_t i = 0; i < swatches.size(); ++i) {
      const auto bg = afterhours::ui::theme_io::parse_color(swatches[i].hex)
                          .value_or(frame.theme.surface);
      const float x = 30 + static_cast<float>(i) * 276;
      // No text colour on purpose: the label's own auto-contrast picks it.
      div(context, mk(frame.root.ent(), 300 + static_cast<int>(i)),
          frame.layout(x, 612, 252, 52)
              .with_custom_background(bg)
              .with_corner_radius(8 * s)
              .with_label(std::format("Aa {}", swatches[i].hex))
              .with_font("AtkinsonMock", pixels(20 * s))
              .with_alignment(TextAlignment::Center)
              .with_auto_text_color(true)
              .with_ignore_pointer_events()
              .with_debug_name(std::format("auto_text_{}", i)));
      const auto ink = afterhours::colors::auto_text_color(
          bg, frame.theme.font, frame.theme.darkfont);
      frame.text(
          std::format("{:.2f}:1  {}", afterhours::colors::contrast_ratio(ink, bg),
                      swatches[i].note),
          x, 668, 252, 24, 15,
          {.name = std::format("auto_text_note_{}", i),
           .muted = true,
           .alignment = TextAlignment::Center,
           .key = 320 + static_cast<int>(i)});
    }
  }
};

REGISTER_EXAMPLE_SCREEN(pill_corner_lab, "Component Galleries",
                        "with_pill beside the fraction it replaces, all "
                        "sixteen corner masks, and auto text on the greys "
                        "where the theme misses 4.5:1",
                        PillCornerLab)
