#pragma once

#include "../ExampleScreenRegistry.h"
#include "../shapes.h"
#include <array>
#include <cmath>
#include <cstdint>
#include <format>
#include <string>
#include <vector>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

#include "../../plugins/screen_kit/screen_scaffold.h"

struct TextureOptionsLab : ScreenSystem<UIContext<InputAction>> {
  afterhours::OwnedTexture live, mipped, resolved;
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

  template <typename Color>
  static std::vector<uint8_t> make(int n, Color color) {
    std::vector<uint8_t> out;
    out.reserve(n * n * 4);
    for (int y = 0; y < n; ++y)
      for (int x = 0; x < n; ++x)
        push(out, color(x, y));
    return out;
  }
  static afterhours::RectangleType patch_rect(size_t i) {
    return {static_cast<float>(PATCHES[i][0]),
            static_cast<float>(PATCHES[i][1]), 64, 64};
  }

  static std::vector<uint8_t> field_pixels(const Theme &theme, int phase) {
    return make(256, [&](int x, int y) {
      const float u = x / 255.f, v = y / 255.f;
      const float a = .5f + .5f * std::sin(6.f * u + 4.f * v + phase * 1.7f);
      const float b = .5f + .5f * std::cos(5.f * v - 3.f * u - phase);
      return afterhours::colors::mix(
          afterhours::colors::mix(theme.primary, theme.success, a),
          theme.warning, b * .35f);
    });
  }

  static std::vector<uint8_t> checker_pixels(const Theme &theme) {
    return make(256, [&](int x, int y) {
      return x % 64 < 2 || y % 64 < 2  ? theme.font
             : ((x / 8) + (y / 8)) % 2 ? theme.accent
                                       : theme.secondary;
    });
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
    mipped.update(make(64, [&](int x, int y) {
                    return (x - 32) * (x - 32) + (y - 32) * (y - 32) < 18 * 18
                               ? theme.error
                               : theme.warning;
                  }),
                  patch_rect(index));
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

    // Trilinear with no chain resolves to bilinear, not black.
    resolved = afterhours::OwnedTexture::from_rgba(
        make(16, [&](int x, int) {
          return afterhours::colors::mix(theme.primary, theme.warning, x / 15.f);
        }),
        16, 16,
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
                    patch_rect(applied_patch));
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

    const std::array<std::array<float, 2>, 5> chain{
        {{{72, 128}}, {{264, 64}}, {{392, 32}}, {{488, 16}}, {{568, 8}}}};
    for (size_t i = 0; i < chain.size(); ++i) {
      const auto [x, size] = chain[i];
      image(x, 616 - size, size, size, mipped.handle, {0, 0, 256, 256},
            std::format("options_chain_{}", i));
      text(std::format("{:.0f}", size), x, 626, 80, 24, 15, "", true);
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
