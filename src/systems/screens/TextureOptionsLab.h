#pragma once

#include "../../external.h"
#include "../../input_mapping.h"
#include "../../theme_presets.h"
#include "../ExampleScreenRegistry.h"
#include "../shapes.h"
#include <afterhours/ah.h>
#include <array>
#include <cmath>
#include <cstdint>
#include <format>
#include <string>
#include <vector>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

#include "../../plugins/screen_kit/screen_scaffold.h"

// TextureOptions. The live field on the left is stretched and rewritten and
// never minifies, so it has one level and builds nothing; the checker on
// the right asked for a chain, and the amber patch is a 64x64 rect update
// that has to reach the minified draw beside it. Levels and options in the
// captions are read back off the textures. The counts that prove the cheap
// paths are in the library test, because a mip chain nobody built looks
// exactly like one somebody did.
struct TextureOptionsLab : ScreenSystem<UIContext<InputAction>> {
  afterhours::OwnedTexture live;
  afterhours::OwnedTexture mipped;
  afterhours::OwnedTexture resolved;
  bool loaded = false;
  int rewrite = 0;
  int applied_rewrite = 0;
  size_t patch_index = 0;
  size_t applied_patch = 0;

  static constexpr std::array<std::array<int, 2>, 3> PATCHES{
      {{{64, 64}}, {{128, 64}}, {{64, 128}}}};

  static void push(std::vector<uint8_t> &pixels, afterhours::Color color) {
    pixels.insert(pixels.end(), {color.r, color.g, color.b, color.a});
  }

  static std::vector<uint8_t> field_pixels(const Theme &theme, int phase) {
    std::vector<uint8_t> pixels;
    pixels.reserve(256 * 256 * 4);
    for (int y = 0; y < 256; ++y)
      for (int x = 0; x < 256; ++x) {
        const float u = static_cast<float>(x) / 255.f;
        const float v = static_cast<float>(y) / 255.f;
        const float a = .5f + .5f * std::sin(6.f * u + 4.f * v +
                                             static_cast<float>(phase) * 1.7f);
        const float b =
            .5f + .5f * std::cos(5.f * v - 3.f * u - static_cast<float>(phase));
        push(pixels,
             afterhours::colors::mix(
                 afterhours::colors::mix(theme.primary, theme.success, a),
                 theme.warning, b * .35f));
      }
    return pixels;
  }

  static std::vector<uint8_t> checker_pixels(const Theme &theme) {
    std::vector<uint8_t> pixels;
    pixels.reserve(256 * 256 * 4);
    for (int y = 0; y < 256; ++y)
      for (int x = 0; x < 256; ++x)
        push(pixels, x % 64 < 2 || y % 64 < 2  ? theme.font
                     : ((x / 8) + (y / 8)) % 2 ? theme.accent
                                               : theme.secondary);
    return pixels;
  }

  static std::vector<uint8_t> rect_of(const std::vector<uint8_t> &pixels,
                                      int left, int top) {
    std::vector<uint8_t> out;
    for (int y = top; y < top + 64; ++y) {
      const auto first = pixels.begin() + (y * 256 + left) * 4;
      out.insert(out.end(), first, first + 64 * 4);
    }
    return out;
  }

  void apply_patch(const Theme &theme, size_t index) {
    std::vector<uint8_t> patch;
    for (int y = 0; y < 64; ++y)
      for (int x = 0; x < 64; ++x)
        push(patch, (x - 32) * (x - 32) + (y - 32) * (y - 32) < 18 * 18
                        ? theme.error
                        : theme.warning);
    mipped.update(patch, afterhours::RectangleType{
                             static_cast<float>(PATCHES[index][0]),
                             static_cast<float>(PATCHES[index][1]), 64, 64});
  }

  void ensure_loaded(const Theme &theme) {
    if (loaded)
      return;
    loaded = true;
    live = afterhours::OwnedTexture::from_rgba(
        field_pixels(theme, 0), 256, 256,
        afterhours::TextureOptions::live_field());
    mipped = afterhours::OwnedTexture::from_rgba(
        checker_pixels(theme), 256, 256,
        afterhours::TextureOptions{true, afterhours::TextureFilter::Trilinear,
                                   afterhours::TextureWrap::Clamp});
    apply_patch(theme, 0);

    // Trilinear with no chain is an incomplete texture, which GL samples
    // black, so the options resolve to bilinear and say so.
    std::vector<uint8_t> strip;
    for (int y = 0; y < 16; ++y)
      for (int x = 0; x < 16; ++x)
        push(strip, afterhours::colors::mix(theme.primary, theme.warning,
                                            static_cast<float>(x) / 15.f));
    resolved = afterhours::OwnedTexture::from_rgba(
        strip, 16, 16,
        afterhours::TextureOptions{false, afterhours::TextureFilter::Trilinear,
                                   afterhours::TextureWrap::Clamp});
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto theme = Theme{};
    apply_wm_defaults(theme);
    auto frame = begin_screen(context, entity, theme,
                              ScreenOptions{.bg_name = "options_lab_bg"});
    const float s = frame.s;
    UIStylingDefaults::get().set_grid_snapping(false);
    UIStylingDefaults::get().set_default_font("AtkinsonMock", pixels(20 * s));
    ensure_loaded(theme);
    if (applied_rewrite != rewrite) {
      live.update(field_pixels(theme, rewrite));
      applied_rewrite = rewrite;
    }
    if (applied_patch != patch_index) {
      mipped.update(rect_of(checker_pixels(theme), PATCHES[applied_patch][0],
                            PATCHES[applied_patch][1]),
                    afterhours::RectangleType{
                        static_cast<float>(PATCHES[applied_patch][0]),
                        static_cast<float>(PATCHES[applied_patch][1]), 64, 64});
      apply_patch(theme, patch_index);
      applied_patch = patch_index;
    }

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

    auto image = [&](float x, float y, float w, float h,
                     afterhours::TextureType texture,
                     afterhours::RectangleType source,
                     const std::string &name) {
      return div(
          context, mk(frame.root.ent(), next++),
          frame.layout(x, y, w, h)
              .with_custom_background(theme.secondary)
              .with_ignore_pointer_events()
              .with_on_draw_fg([texture, source](afterhours::RectangleType r) {
                afterhours::draw_texture_pro(texture, source, r, {0, 0}, 0,
                                             afterhours::colors::white());
              })
              .with_debug_name(name));
    };
    const auto filter_name = [](afterhours::TextureFilter filter) {
      return filter == afterhours::TextureFilter::Trilinear ? "trilinear"
             : filter == afterhours::TextureFilter::Point   ? "point"
                                                            : "bilinear";
    };

    text("Texture options", 48, 20, 600, 42, 32, "options_title", false, true);
    if (control("Rewrite field", 824, 20, 192, "options_rewrite"))
      ++rewrite;
    if (control("Move patch", 1040, 20, 192, "options_move_patch"))
      patch_index = (patch_index + 1) % PATCHES.size();

    panel(48, 84, 578, 336, "options_live_panel");
    panel(654, 84, 578, 336, "options_mipped_panel");
    text("Live field", 72, 100, 400, 30, 20, "", false, true);
    text("Mipped, with a rect edit", 678, 100, 500, 30, 20, "", false, true);

    image(96, 150, 482, 220, live.handle, {0, 0, 256, 256}, "options_live");
    text(std::format("{} mip level, {}, clamp, rewrite {}", live.mip_levels(),
                     filter_name(live.options().filter), rewrite),
         72, 382, 520, 24, 16, "options_live_value", true);

    image(720, 150, 220, 220, mipped.handle, {0, 0, 256, 256},
          "options_mipped");
    image(1016, 222, 48, 48, mipped.handle, {0, 0, 256, 256},
          "options_minified");
    text("At 48px", 992, 282, 120, 24, 16, "", true);
    text(std::format("{} mip levels, {}, clamp, patch {},{}",
                     mipped.mip_levels(), filter_name(mipped.options().filter),
                     PATCHES[patch_index][0], PATCHES[patch_index][1]),
         678, 382, 530, 24, 16, "options_mipped_value", true);

    panel(48, 444, 760, 228, "options_chain_panel");
    panel(840, 444, 392, 228, "options_resolved_panel");
    text("The chain, halving", 72, 460, 400, 30, 20, "", false, true);
    text("Resolved, not black", 864, 460, 344, 30, 20, "", false, true);

    const std::array<float, 5> sizes{{128.f, 64.f, 32.f, 16.f, 8.f}};
    const std::array<float, 5> lefts{{72.f, 264.f, 392.f, 488.f, 568.f}};
    for (size_t i = 0; i < sizes.size(); ++i) {
      image(lefts[i], 616 - sizes[i], sizes[i], sizes[i], mipped.handle,
            {0, 0, 256, 256}, std::format("options_chain_{}", i));
      text(std::format("{:.0f}", sizes[i]), lefts[i], 626, 80, 24, 15, "",
           true);
    }

    image(864, 516, 344, 72, resolved.handle, {0, 0, 16, 16},
          "options_resolved");
    text(std::format("No mips + trilinear becomes {}",
                     filter_name(resolved.options().filter)),
         864, 606, 344, 24, 16, "options_resolved_value", true);
  }
};

REGISTER_EXAMPLE_SCREEN(texture_options_lab, "System Demos",
                        "TextureOptions: a live field with one level, a mip "
                        "chain with a rect edit, and resolved options",
                        TextureOptionsLab)
