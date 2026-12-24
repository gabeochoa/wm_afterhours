#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/drawing_helpers.h>
#include <afterhours/src/image.h>
#include <afterhours/src/noise.h>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// One seed through the four scalar fields in noise.h, painted with one
// terrain palette so the only difference on screen is the field itself.
// The fields are sampled into textures when the seed or the octave count
// changes and cached after that: sampling 300k pixels of fBm inside a draw
// closure would make the screen pay for a picture that cannot change.
struct NoiseLab : ScreenSystem<UIContext<InputAction>> {
  static constexpr int FIELD_W = 272;
  static constexpr int FIELD_H = 300;
  static constexpr float LATTICE_PX = 68.f;
  static constexpr std::array<std::uint32_t, 4> SEEDS{{7u, 42u, 1337u, 2026u}};
  static constexpr std::array<int, 4> OCTAVES{{1, 3, 6, 8}};

  struct Field {
    afterhours::OwnedTexture texture{};
    float low = 0.f;
    float high = 0.f;
    float probe = 0.f;
  };

  std::array<Field, 4> fields{};
  std::uint32_t built_seed = 0;
  int built_octaves = 0;
  float seed_t = 1.f / 3.f;
  float octaves_t = 2.f / 3.f;

  // The one palette every panel shares. The short sand step is what turns
  // a height into a coastline instead of a gradient.
  static afterhours::Color terrain(float t) {
    static constexpr std::array<std::pair<float, afterhours::Color>, 7> STOPS{{
        {0.00f, {16, 52, 92, 255}},
        {0.42f, {28, 110, 140, 255}},
        {0.47f, {226, 202, 146, 255}},
        {0.56f, {92, 148, 82, 255}},
        {0.72f, {52, 102, 66, 255}},
        {0.86f, {128, 116, 104, 255}},
        {1.00f, {242, 244, 246, 255}},
    }};
    t = std::clamp(t, 0.f, 1.f);
    for (size_t i = 1; i < STOPS.size(); ++i) {
      if (t > STOPS[i].first)
        continue;
      const float span = STOPS[i].first - STOPS[i - 1].first;
      return afterhours::gradient_lerp(STOPS[i - 1].second, STOPS[i].second,
                                        (t - STOPS[i - 1].first) / span);
    }
    return STOPS.back().second;
  }

  void rebuild(std::uint32_t seed, int octaves) {
    if (seed == built_seed && octaves == built_octaves)
      return;
    built_seed = seed;
    built_octaves = octaves;
    const afterhours::noise::Noise world{seed};
    // Value already lives in [0, 1]; the signed fields are centred the same
    // way Noise::height centres fBm, and the raw values stay in the readouts.
    const std::array<std::function<float(float, float)>, 4> samplers{{
        [&](float x, float y) { return world.value(x, y); },
        [&](float x, float y) { return world.perlin(x, y); },
        [&](float x, float y) { return world.simplex(x, y); },
        [&](float x, float y) { return world.fbm(x, y, octaves); },
    }};
    for (size_t i = 0; i < fields.size(); ++i) {
      afterhours::Image image{
          FIELD_W, FIELD_H,
          std::vector<std::uint8_t>(static_cast<size_t>(FIELD_W) * FIELD_H * 4)};
      float low = 9.f, high = -9.f;
      for (int y = 0; y < FIELD_H; ++y)
        for (int x = 0; x < FIELD_W; ++x) {
          const float v = samplers[i](static_cast<float>(x) / LATTICE_PX,
                                      static_cast<float>(y) / LATTICE_PX);
          low = std::min(low, v);
          high = std::max(high, v);
          const afterhours::Color c =
              terrain(i == 0 ? v : v * 0.5f + 0.5f);
          const size_t at = (static_cast<size_t>(y) * FIELD_W + x) * 4;
          image.rgba[at] = c.r;
          image.rgba[at + 1] = c.g;
          image.rgba[at + 2] = c.b;
          image.rgba[at + 3] = c.a;
        }
      fields[i].texture = afterhours::texture_from_image(image);
      fields[i].low = low;
      fields[i].high = high;
      fields[i].probe = samplers[i](1.25f, 2.5f);
    }
  }

  static int snap(float &t, int count) {
    const int i = std::clamp(static_cast<int>(std::lround(
                                 t * static_cast<float>(count - 1))),
                             0, count - 1);
    t = static_cast<float>(i) / static_cast<float>(count - 1);
    return i;
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{.bg_name = "noise_bg",
                      .centered_stage = true,
                      .stage_width = 1144,
                      .lab_defaults = true});
    const float s = frame.s;
    lab::header(frame, "Scalar noise",
                "One seed and one terrain palette, so the four panels differ "
                "only where their fields do.",
                {.title_name = "noise_title"});
    const std::uint32_t seed = SEEDS[static_cast<size_t>(snap(seed_t, 4))];
    const int octaves = OCTAVES[static_cast<size_t>(snap(octaves_t, 4))];
    rebuild(seed, octaves);

    const std::array<std::string, 4> names{
        "value(x, y)", "perlin(x, y)", "simplex(x, y)",
        fmt::format("fbm(x, y, {})", octaves)};
    const std::array<const char *, 4> notes{
        "[0, 1]; corners are peaks", "[-1, 1]; zero on the lattice",
        "[-1, 1]; no square lattice", "octaves add detail, not height"};
    for (size_t i = 0; i < fields.size(); ++i) {
      const float x = std::array<float, 4>{0.f, 291.f, 582.f, 872.f}[i];
      div(context, mk(frame.root.ent(), 10 + static_cast<int>(i)),
          frame.layout(x, 140, 272, 300)
              .with_custom_background(frame.theme.surface)
              .with_ignore_pointer_events()
              .with_debug_name(fmt::format("noise_panel_{}", i))
              .with_on_draw_fg([handle = fields[i].texture.handle,
                                ink = frame.ink](RectangleType r) {
                afterhours::draw_texture_pro(
                    handle,
                    {0.f, 0.f, static_cast<float>(FIELD_W),
                     static_cast<float>(FIELD_H)},
                    r, {0.f, 0.f}, 0.f, {255, 255, 255, 255});
                afterhours::draw_rectangle_outline(r, ink, 1.f);
              }));
      frame.text(names[i], x, 450, 272, 26, 19,
                 {.name = fmt::format("noise_name_{}", i), .bold = true});
      frame.text(fmt::format("measured [{:.3f}, {:.3f}]", fields[i].low,
                             fields[i].high),
                 x, 478, 272, 24, 17,
                 {.name = fmt::format("noise_range_{}", i)});
      frame.text(fmt::format("at (1.25, 2.5): {:.4f}", fields[i].probe), x,
                 502, 272, 24, 17,
                 {.name = fmt::format("noise_probe_{}", i), .muted = true});
      frame.text(notes[i], x, 526, 272, 24, 16,
                 {.muted = true, .key = 60 + static_cast<int>(i)});
    }

    lab::section(frame, {0, 568, 1144, 112}, "",
                 {.name = "noise_controls"});
    frame.text(fmt::format("Seed · {}", seed), 24, 588, 300, 26, 18,
               {.name = "noise_seed_value"});
    slider(context, mk(frame.root.ent(), 201), seed_t,
           frame.layout(24, 624, 300, 28)
               .with_corner_radius(8 * s)
               .with_debug_name("noise_seed"));
    frame.text(fmt::format("fBm octaves · {}", octaves), 372, 588, 300, 26,
               18, {.name = "noise_octaves_value"});
    slider(context, mk(frame.root.ent(), 202), octaves_t,
           frame.layout(372, 624, 300, 28)
               .with_corner_radius(8 * s)
               .with_debug_name("noise_octaves"));
    frame.text(fmt::format("noise::Noise{{{}}} · {} samples a panel · one "
                           "feature about every {:.0f}px",
                           seed, FIELD_W * FIELD_H, LATTICE_PX),
               720, 592, 400, 52, 17,
               {.name = "noise_status", .muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(noise_lab, "System Demos",
                        "value, Perlin, simplex and fBm under one seed",
                        NoiseLab)
