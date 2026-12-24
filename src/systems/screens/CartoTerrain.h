#pragma once

// One small world for the three terrain labs: a lake on the east, a
// grassy slope on the west, and a ridge with a saddle in it to the
// north. The height is a plain analytic function, so every lab can
// hand it to a different library answer -- horizon culling, surface
// materials, world anchors -- and still draw the same place.

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/drawing_helpers_3d.h>
#include <algorithm>
#include <cmath>
#include <functional>
#include <optional>
#include <tuple>

namespace carto_terrain {

inline constexpr float WATER_LEVEL = -0.5f;

inline float height(float x, float z) {
  const float shore = 5.f * std::sin(z * 0.035f);
  const float near_waves = std::exp(-std::abs(z) / 40.f);
  const float base =
      0.4f - 2.8f * std::tanh((x - shore) / 10.f) +
      0.35f * std::sin(z * 0.45f) * near_waves +
      0.18f * std::sin(x * 0.55f + z * 0.3f) * near_waves +
      0.7f * std::sin(x * 0.07f + z * 0.05f) * (1.f - near_waves) +
      3.6f / (1.f + std::exp(-(z - 58.f) / 14.f));
  const float crest = 105.f + 8.f * std::sin(x / 38.f);
  const float ridge =
      34.f * std::exp(-(z - crest) * (z - crest) / 900.f) *
      (1.f - 0.88f * std::exp(-(x - 30.f) * (x - 30.f) / 350.f)) *
      (1.f + 0.14f * std::sin(x / 23.f) + 0.07f * std::sin(x / 9.f));
  return base + ridge;
}

inline std::optional<float> sample(float x, float z) {
  if (std::abs(x) > 280.f || z < -60.f || z > 340.f)
    return std::nullopt;
  return height(x, z);
}

struct Palette {
  afterhours::Color sky_top, sky_low, grass, grass_dark, sand, path, rock, peak,
      water, water_light, wood, wood_light, cream, roof, ink, marker, amber,
      leaf, leaf_light, paper;
};

inline Palette palette(const afterhours::ui::Theme &theme) {
  namespace colors = afterhours::colors;
  return {
      .sky_top = colors::lighten(theme.primary, 0.42f),
      .sky_low = colors::lighten(theme.primary, 0.80f),
      .grass = colors::lighten(theme.secondary, 0.20f),
      .grass_dark = theme.secondary,
      .sand = colors::lighten(theme.warning, 0.48f),
      .path = colors::mix(theme.warning, theme.font_muted, 0.35f),
      .rock = colors::mix(theme.font_muted, theme.surface, 0.30f),
      .peak = colors::lighten(theme.font_muted, 0.45f),
      .water = colors::lighten(theme.primary, 0.20f),
      .water_light = colors::lighten(theme.primary, 0.55f),
      .wood = colors::mix(theme.warning, theme.darkfont, 0.30f),
      .wood_light = colors::lighten(theme.warning, 0.12f),
      .cream = colors::lighten(theme.warning, 0.80f),
      .roof = colors::lighten(theme.error, 0.10f),
      .ink = theme.darkfont,
      .marker = colors::lighten(theme.error, 0.28f),
      .amber = colors::lighten(theme.accent, 0.38f),
      .leaf = colors::darken(theme.secondary, 0.82f),
      .leaf_light = colors::lighten(theme.success, 0.08f),
      .paper = theme.font,
  };
}

// Flat shading from the terrain's own slope -- the draw calls here
// carry no lighting, and an unshaded hillside reads as a flat card.
inline afterhours::Color shade(afterhours::Color color, float x, float z) {
  const float e = 0.7f;
  const float dx = (height(x + e, z) - height(x - e, z)) / (2.f * e);
  const float dz = (height(x, z + e) - height(x, z - e)) / (2.f * e);
  const float len = std::sqrt(dx * dx + 1.f + dz * dz);
  const float sun = (0.45f * -dx + 0.82f + 0.38f * dz) / len;
  const float factor = 0.66f + 0.50f * std::clamp(sun, 0.f, 1.f);
  return factor >= 1.f ? afterhours::colors::lighten(color, factor - 1.f)
                       : afterhours::colors::darken(color, factor);
}

inline afterhours::Color ground_color(const Palette &colors, float x, float z) {
  const float h = height(x, z);
  if (h > 30.f)
    return colors.peak;
  if (h > 13.f)
    return afterhours::colors::mix(colors.grass_dark, colors.rock, 0.65f);
  if (h > 6.f)
    return colors.grass_dark;
  if (h < WATER_LEVEL + 0.55f)
    return colors.sand;
  return colors.grass;
}

inline void quad(afterhours::Vector3Type a, afterhours::Vector3Type b,
                 afterhours::Vector3Type c, afterhours::Vector3Type d,
                 afterhours::Color color) {
  afterhours::draw_triangle_3d(a, b, c, color);
  afterhours::draw_triangle_3d(a, c, d, color);
  afterhours::draw_triangle_3d(a, c, b, color);
  afterhours::draw_triangle_3d(a, d, c, color);
}

inline void
draw_ground(const Palette &colors, float x0, float x1, float z0, float z1,
            float step,
            const std::function<afterhours::Color(float, float)> &tint = {}) {
  const auto point = [](float x, float z) {
    return afterhours::Vector3Type{x, height(x, z), z};
  };
  for (float x = x0; x < x1 - 0.01f; x += step)
    for (float z = z0; z < z1 - 0.01f; z += step) {
      const float cx = x + step / 2.f, cz = z + step / 2.f;
      const auto base = tint ? tint(cx, cz) : ground_color(colors, cx, cz);
      quad(point(x, z), point(x + step, z), point(x + step, z + step),
           point(x, z + step), shade(base, cx, cz));
    }
}

inline void draw_world(
    const Palette &colors, float water_level,
    const std::function<afterhours::Color(float, float)> &near_tint = {}) {
  draw_ground(colors, -112.f, 112.f, 12.f, 162.f, 2.8f);
  draw_ground(colors, -48.f, 48.f, -30.f, 12.f, 1.f, near_tint);
  afterhours::draw_plane({4.f, water_level, 55.f}, {150.f, 190.f},
                         colors.water);
  // A few pale streaks where the lake is actually deep enough to hold one.
  for (int i = 0; i < 70; ++i) {
    const float x = 7.f + std::fmod(float(i) * 7.31f, 46.f);
    const float z = -12.f + std::fmod(float(i) * 11.17f, 72.f);
    if (height(x, z) > water_level - 0.4f)
      continue;
    const float len = 1.2f + std::fmod(float(i) * 0.71f, 2.2f);
    afterhours::draw_line_3d({x, water_level + 0.03f, z},
                             {x + len, water_level + 0.03f, z},
                             colors.water_light);
  }
}

inline void conifer(const Palette &colors, float x, float z, float size) {
  const float ground = height(x, z);
  afterhours::draw_cylinder({x, ground, z}, 0.09f * size, 0.13f * size,
                            1.1f * size, 6, colors.wood);
  afterhours::draw_cylinder({x, ground + 0.8f * size, z}, 0.05f, 1.05f * size,
                            2.6f * size, 8, colors.leaf);
  afterhours::draw_cylinder({x, ground + 2.2f * size, z}, 0.04f, 0.72f * size,
                            2.0f * size, 8, colors.leaf_light);
}

inline void trees(const Palette &colors) {
  for (const auto &[x, z, s] : {std::tuple{-15.f, 7.f, 1.1f},
                                {-12.f, 10.f, 1.3f},
                                {-18.f, 2.f, 1.f},
                                {-9.f, 12.f, 1.2f},
                                {-20.f, 10.f, 1.4f},
                                {-14.f, -6.f, 0.9f},
                                {-6.f, 14.f, 1.1f},
                                {-24.f, 16.f, 1.3f},
                                {-17.f, 20.f, 1.2f},
                                {-30.f, 26.f, 1.4f},
                                {-10.f, 24.f, 1.2f},
                                {-38.f, 12.f, 1.2f},
                                {-26.f, 34.f, 1.3f},
                                {-16.f, 38.f, 1.2f},
                                {-44.f, 30.f, 1.4f}})
    conifer(colors, x, z, s);
}

// Axis-aligned cottage, door on the -z face. base is the foundation
// bottom the caller anchored; sill is the top of the door threshold.
inline void house(const Palette &colors, float x, float z, float base,
                  float sill, float w = 4.6f, float d = 3.6f,
                  float wall = 2.7f) {
  const float floor = sill;
  afterhours::draw_cube({x, (base + floor) / 2.f, z}, w + 0.2f,
                        std::max(0.1f, floor - base), d + 0.2f, colors.rock);
  afterhours::draw_cube({x, floor + wall / 2.f, z}, w, wall, d, colors.cream);
  const float eave = floor + wall, ridge_y = eave + 1.5f;
  const float x0 = x - w / 2.f - 0.35f, x1 = x + w / 2.f + 0.35f;
  const float z0 = z - d / 2.f - 0.35f, z1 = z + d / 2.f + 0.35f;
  quad({x0, eave, z0}, {x1, eave, z0}, {x1, ridge_y, z}, {x0, ridge_y, z},
       colors.roof);
  quad({x0, eave, z1}, {x1, eave, z1}, {x1, ridge_y, z}, {x0, ridge_y, z},
       afterhours::colors::darken(colors.roof, 0.85f));
  for (float gx : {x - w / 2.f, x + w / 2.f}) {
    afterhours::draw_triangle_3d({gx, eave, z - d / 2.f},
                                 {gx, eave, z + d / 2.f}, {gx, ridge_y, z},
                                 colors.cream);
    afterhours::draw_triangle_3d({gx, eave, z + d / 2.f},
                                 {gx, eave, z - d / 2.f}, {gx, ridge_y, z},
                                 colors.cream);
  }
  afterhours::draw_cube({x + w / 2.f - 0.6f, ridge_y + 0.3f, z + 0.4f}, 0.45f,
                        1.1f, 0.45f, colors.rock);
  afterhours::draw_cube({x, sill + 0.95f, z - d / 2.f - 0.05f}, 0.95f, 1.9f,
                        0.1f, colors.wood);
  afterhours::draw_sphere({x + 0.32f, sill + 0.95f, z - d / 2.f - 0.14f}, 0.07f,
                          colors.amber);
  for (float wx : {x - 1.55f, x + 1.55f}) {
    afterhours::draw_cube({wx, floor + 1.65f, z - d / 2.f - 0.04f}, 0.9f, 1.0f,
                          0.08f, colors.water);
    afterhours::draw_cube({wx, floor + 1.65f, z - d / 2.f - 0.09f}, 0.08f, 1.0f,
                          0.04f, colors.cream);
    afterhours::draw_cube({wx, floor + 1.65f, z - d / 2.f - 0.09f}, 0.9f, 0.08f,
                          0.04f, colors.cream);
  }
}

inline void pier(const Palette &colors, float deck_y) {
  for (float x = 2.5f; x < 9.5f; x += 0.58f)
    afterhours::draw_cube({x + 0.26f, deck_y - 0.08f, 3.5f}, 0.5f, 0.16f, 1.5f,
                          int((x - 2.5f) / 0.58f) % 2 ? colors.wood
                                                      : colors.wood_light);
  for (float x : {3.2f, 5.8f, 8.6f})
    for (float z : {2.9f, 4.1f}) {
      const float bed = height(x, z);
      afterhours::draw_cube({x, (bed + deck_y) / 2.f, z}, 0.18f, deck_y - bed,
                            0.18f, colors.wood);
    }
}

// The 3D viewport both village labs share: sky, then the scene clipped
// to the rect. The projection centres on the screen, so the rect wants
// to sit roughly centred too.
inline void viewport(afterhours::RectangleType r, const Palette &colors,
                     afterhours::Vector3Type position,
                     afterhours::Vector3Type target, float fovy,
                     const std::function<void()> &scene) {
  afterhours::draw_rectangle_gradient_v(r, colors.sky_top, colors.sky_low);
  afterhours::Camera3D cam{};
  cam.position = position;
  cam.target = target;
  cam.up = {0.f, 1.f, 0.f};
  cam.fovy = fovy;
  cam.projection = afterhours::camera::PERSPECTIVE;
  afterhours::ScopedScissor clip(static_cast<int>(r.x), static_cast<int>(r.y),
                                 static_cast<int>(r.width),
                                 static_cast<int>(r.height));
  afterhours::ScopedMode3D scope(cam);
  scene();
}

} // namespace carto_terrain
