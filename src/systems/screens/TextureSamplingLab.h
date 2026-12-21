#pragma once

#include "../../external.h"
#include "../../input_mapping.h"
#include "../../theme_presets.h"
#include "../ExampleScreenRegistry.h"
#include "../shapes.h"
#include <afterhours/ah.h>
#include <array>
#include <cstdint>
#include <format>
#include <string>
#include <vector>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

#include "../../plugins/screen_kit/screen_scaffold.h"

// Texture anisotropy and the trilinear default. The atlas is fine vertical
// stripes squeezed to a strip, which gives every pixel a footprint far
// taller than it is wide: the shape a receding floor makes, without a
// camera to arrange it. Isotropic filtering picks one coarse mip level and
// washes the stripes out; anisotropy samples along the long axis. Every
// readout is read back off the texture rather than restated.
struct TextureSamplingLab : ScreenSystem<UIContext<InputAction>> {
  afterhours::OwnedTexture isotropic;
  afterhours::OwnedTexture anisotropic;
  afterhours::OwnedTexture point;
  afterhours::OwnedTexture bilinear;
  afterhours::OwnedTexture tile;
  bool loaded = false;
  int selected = 16;

  static void push(std::vector<uint8_t> &pixels, afterhours::Color color) {
    pixels.insert(pixels.end(), {color.r, color.g, color.b, color.a});
  }

  void ensure_loaded(const Theme &theme) {
    if (loaded)
      return;
    loaded = true;

    std::vector<uint8_t> atlas;
    atlas.reserve(512 * 512 * 4);
    for (int y = 0; y < 512; ++y)
      for (int x = 0; x < 512; ++x)
        push(atlas, y % 64 < 5    ? theme.warning
                    : (x / 4) % 2 ? theme.primary
                                  : theme.font);
    // No filter named on the first one: trilinear is what loading means now.
    isotropic = afterhours::OwnedTexture::from_rgba(atlas, 512, 512);
    anisotropic = afterhours::OwnedTexture::from_rgba(atlas, 512, 512);
    anisotropic.set_anisotropy(selected);

    std::vector<uint8_t> checker;
    for (int y = 0; y < 16; ++y)
      for (int x = 0; x < 16; ++x)
        push(checker, ((x / 4) + (y / 4)) % 2 ? theme.accent : theme.secondary);
    point = afterhours::OwnedTexture::from_rgba(
        checker, 16, 16, afterhours::TEXTURE_FILTER_POINT);
    bilinear = afterhours::OwnedTexture::from_rgba(
        checker, 16, 16, afterhours::TEXTURE_FILTER_BILINEAR);

    std::vector<uint8_t> tile_pixels;
    for (int y = 0; y < 32; ++y)
      for (int x = 0; x < 32; ++x)
        push(tile_pixels, x < 3 || y < 3 ? theme.font
                          : x > y        ? theme.success
                                         : theme.primary);
    tile = afterhours::OwnedTexture::from_rgba(
        tile_pixels, 32, 32, afterhours::TEXTURE_FILTER_POINT);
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
    image(72, 508, 330, 104, point.handle, {0, 0, 16, 16}, "sampling_point");
    image(475, 508, 330, 104, bilinear.handle, {0, 0, 16, 16},
          "sampling_bilinear");
    // Five tiles of source for one 32-texel texture, and the wrap survives
    // the point filter it was given first.
    image(878, 508, 330, 104, tile.handle, {0, 0, 160, 32}, "sampling_repeat");
    text("16x16, nearest texel", 72, 630, 330, 24, 16, "", true);
    text("16x16, blended", 475, 630, 330, 24, 16, "", true);
    text("32 texels, five tiles", 878, 630, 330, 24, 16, "", true);
  }
};

REGISTER_EXAMPLE_SCREEN(texture_sampling_lab, "System Demos",
                        "Texture anisotropy and the trilinear default: a "
                        "squeezed atlas, point, bilinear and repeat wrap",
                        TextureSamplingLab)
