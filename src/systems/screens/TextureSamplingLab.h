#pragma once

#include "../ExampleScreenRegistry.h"
#include "../shapes.h"
#include <array>
#include <cstdint>
#include <format>
#include <string>
#include <vector>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

#include "../../plugins/screen_kit/screen_scaffold.h"

struct TextureSamplingLab : ScreenSystem<UIContext<InputAction>> {
  afterhours::OwnedTexture isotropic, anisotropic, point, bilinear, tile;
  bool loaded = false;
  int selected = 16;

  static void push(std::vector<uint8_t> &pixels, afterhours::Color color) {
    pixels.insert(pixels.end(), {color.r, color.g, color.b, color.a});
  }

  void ensure_loaded(const Theme &theme) {
    if (loaded)
      return;
    loaded = true;

    const auto make = [](int n, auto color) {
      std::vector<uint8_t> out;
      out.reserve(n * n * 4);
      for (int y = 0; y < n; ++y)
        for (int x = 0; x < n; ++x)
          push(out, color(x, y));
      return out;
    };
    const auto atlas = make(512, [&](int x, int y) {
      return y % 64 < 5 ? theme.warning
                        : (x / 4) % 2 ? theme.primary : theme.font;
    });
    // No filter named first: trilinear is what loading means now.
    isotropic = afterhours::OwnedTexture::from_rgba(atlas, 512, 512);
    anisotropic = afterhours::OwnedTexture::from_rgba(atlas, 512, 512);
    anisotropic.set_anisotropy(selected);
    const auto checker = make(16, [&](int x, int y) {
      return ((x / 4) + (y / 4)) % 2 ? theme.accent : theme.secondary;
    });
    point = afterhours::OwnedTexture::from_rgba(checker, 16, 16,
                                                afterhours::TEXTURE_FILTER_POINT);
    bilinear = afterhours::OwnedTexture::from_rgba(
        checker, 16, 16, afterhours::TEXTURE_FILTER_BILINEAR);
    tile = afterhours::OwnedTexture::from_rgba(
        make(32, [&](int x, int y) {
          return x < 3 || y < 3 ? theme.font
                                : x > y ? theme.success : theme.primary;
        }),
        32, 32, afterhours::TEXTURE_FILTER_POINT);
    tile.set_wrap(afterhours::TEXTURE_WRAP_REPEAT);
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto theme = Theme{};
    apply_wm_defaults(theme);
    auto frame = begin_screen(context, entity, theme,
                              ScreenOptions{.bg_name = "sampling_lab_bg"});
    const float s = frame.s;
    UIStylingDefaults::get().set_grid_snapping(false);
    UIStylingDefaults::get().set_default_font("AtkinsonMock", pixels(20 * s));
    ensure_loaded(theme);
    if (anisotropic.anisotropy() != selected)
      anisotropic.set_anisotropy(selected);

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

    text("Texture sampling", 48, 20, 600, 42, 32, "sampling_title", false,
         true);

    panel(48, 84, 880, 336, "sampling_main_panel");
    panel(952, 84, 280, 336, "sampling_control_panel");
    text("512 stripes, squeezed", 72, 100, 500, 30, 20, "", false, true);
    text("Anisotropy", 976, 100, 232, 30, 20, "", false, true);

    text(std::format("Loaded default: {}, {}x",
                     isotropic.filter() == afterhours::TEXTURE_FILTER_TRILINEAR
                         ? "trilinear"
                         : "not trilinear",
                     isotropic.anisotropy()),
         72, 146, 500, 24, 16, "sampling_default_value", true);
    image(72, 176, 832, 56, isotropic.handle, {0, 0, 512, 512},
          "sampling_isotropic");
    text(std::format("Anisotropy, {}x", anisotropic.anisotropy()), 72, 252, 500,
         24, 16, "sampling_aniso_value", true);
    image(72, 282, 832, 56, anisotropic.handle, {0, 0, 512, 512},
          "sampling_anisotropic");
    text("512x512 into 832x56, stripes four texels wide", 72, 362, 700, 24, 16,
         "", true);

    const std::array<int, 4> levels{{1, 4, 8, 16}};
    for (size_t i = 0; i < levels.size(); ++i)
      if (control(std::format("{}x", levels[i]), 976,
                  146 + static_cast<float>(i) * 52, 232,
                  std::format("sampling_aniso_{}", levels[i]),
                  selected == levels[i]))
        selected = levels[i];
    text("Asking for anisotropy\npromotes the filter to\ntrilinear.", 976, 362,
         232, 52, 15, "", true);

    const std::array<float, 3> columns{{48.f, 451.f, 854.f}};
    const std::array<const char *, 3> headings{{"Point", "Bilinear", "Repeat"}};
    for (size_t i = 0; i < columns.size(); ++i) {
      panel(columns[i], 444, 378, 228, std::format("sampling_panel_{}", i));
      text(headings[i], columns[i] + 24, 460, 330, 30, 20, "", false, true);
    }
    struct Specimen {
      afterhours::TextureType texture;
      afterhours::RectangleType source;
      const char *name, *caption;
    };
    // Repeat: five tiles of source, wrap survives the point filter.
    const std::array<Specimen, 3> specimens{{
        {point.handle, {0, 0, 16, 16}, "sampling_point", "16x16, nearest texel"},
        {bilinear.handle, {0, 0, 16, 16}, "sampling_bilinear", "16x16, blended"},
        {tile.handle, {0, 0, 160, 32}, "sampling_repeat", "32 texels, five tiles"},
    }};
    for (size_t i = 0; i < specimens.size(); ++i) {
      image(columns[i] + 24, 508, 330, 104, specimens[i].texture,
            specimens[i].source, specimens[i].name);
      text(specimens[i].caption, columns[i] + 24, 630, 330, 24, 16, "", true);
    }
  }
};

REGISTER_EXAMPLE_SCREEN(texture_sampling_lab, "System Demos",
                        "Texture anisotropy and the trilinear default: a "
                        "squeezed atlas, point, bilinear and repeat wrap",
                        TextureSamplingLab)
