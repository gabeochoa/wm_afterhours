#pragma once

// Textures cached by path, plus the paint call every mockup rebuilds.
//
// Twenty-four screens lazy-loaded their own art behind a `loaded` flag,
// and the shared helper only ever had one user because it allowed a
// single folder and bilinear only. Real screens don't fit that: Casual
// Settings takes one pill from its own folder and the rest from
// mobile_settings, AIM Chat wants point filtering on its icons, and
// several screens leave a big backdrop unfiltered on purpose. So the
// unit here is one path, and the filter belongs to the entry.
//
// The cache also means art shared between screens is one GPU texture.
// Casual and Angry Birds both draw mobile_settings/forest.png, and
// before this they uploaded it twice and neither unloaded it.
//
// Ownership stays with the cache for the life of the app, which is what
// the screens already did in practice. A screen that unloads its
// textures in a destructor shouldn't use this.

#include "screen_scaffold.h"
#include <cmath>
#include <span>
#include <unordered_map>

namespace art {

// One texture from resources/images/<path>, loaded the first time anyone
// asks. A missing file caches the empty texture, so a screen doesn't
// retry the disk every frame and paint() draws nothing.
inline raylib::Texture2D
texture(const std::string &path,
        int filter = raylib::TEXTURE_FILTER_BILINEAR) {
  static std::unordered_map<std::string, raylib::Texture2D> cache;
  const std::string key = std::to_string(filter) + ":" + path;
  if (const auto found = cache.find(key); found != cache.end())
    return found->second;
  const std::string full =
      afterhours::files::get_resource_path("images", path).string();
  auto loaded = afterhours::load_texture(full.c_str());
  if (loaded.id != 0)
    afterhours::set_texture_filter(loaded, filter);
  cache.emplace(key, loaded);
  return loaded;
}

// Art that a screen leaves at the loader's own filtering. Naming it beats
// a magic filter argument at the call site, and it keeps a conversion
// from quietly smoothing a backdrop.
inline raylib::Texture2D texture_unfiltered(const std::string &path) {
  return texture(path, raylib::TEXTURE_FILTER_POINT);
}

// Fill an array from paths. Per-entry folders are just paths, which is
// the thing the old helper couldn't express.
template <size_t N>
void load(std::array<raylib::Texture2D, N> &art,
          const std::array<const char *, N> &paths,
          int filter = raylib::TEXTURE_FILTER_BILINEAR) {
  for (size_t i = 0; i < N; ++i)
    art[i] = texture(paths[i], filter);
}

// The whole texture into a rect. Rotation turns about the centre, which
// is how the kart and the spinners use it.
inline void paint(raylib::Texture2D texture, RectangleType r,
                  float rotation = 0.f,
                  afterhours::Color tint = {255, 255, 255, 255}) {
  if (texture.id == 0)
    return;
  const raylib::Vector2 origin{rotation == 0.f ? 0.f : r.width / 2,
                               rotation == 0.f ? 0.f : r.height / 2};
  r.x += origin.x;
  r.y += origin.y;
  afterhours::draw_texture_pro(
      texture,
      {0.f, 0.f, static_cast<float>(texture.width),
       static_cast<float>(texture.height)},
      r, origin, rotation, tint);
}


// raylib's roundness is a fraction of half the short side, so a CSS
// radius has to go through the rect it's applied to.
inline float roundness(RectangleType r, float radius) {
  return std::clamp(2.f * radius / std::min(r.width, r.height), 0.f, 1.f);
}

// Winding matters to raylib and callers shouldn't have to think about it.
inline void triangle(Vector2Type a, Vector2Type b, Vector2Type c,
                     afterhours::Color color) {
  if ((b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x) > 0)
    std::swap(b, c);
  afterhours::draw_triangle(a, b, c, color);
}

// Convex polygons only, which is every slanted shape in the mockups.
inline void polygon(std::span<const Vector2Type> points,
                    afterhours::Color color) {
  for (size_t i = 1; i + 1 < points.size(); ++i)
    triangle(points[0], points[i], points[i + 1], color);
}
inline void polygon(std::initializer_list<Vector2Type> points,
                    afterhours::Color color) {
  polygon(std::span<const Vector2Type>(points.begin(), points.size()), color);
}

// Edges as lines, so a slanted cut keeps its slant instead of showing the
// square corners of a rectangle outline across it.
inline void polygon_outline(std::span<const Vector2Type> points,
                            float thickness, afterhours::Color color) {
  for (size_t i = 0; i < points.size(); ++i)
    afterhours::draw_line_ex(points[i], points[(i + 1) % points.size()],
                             thickness, color);
}
inline void polygon_outline(std::initializer_list<Vector2Type> points,
                            float thickness, afterhours::Color color) {
  polygon_outline(std::span<const Vector2Type>(points.begin(), points.size()),
                  thickness, color);
}

// There's no skew transform in afterhours, so skewed buttons are
// parallelograms drawn behind rectangular widgets.
inline void skew_plate(RectangleType r, float offset, afterhours::Color color) {
  const Vector2Type a{r.x + offset, r.y};
  const Vector2Type b{r.x + r.width, r.y};
  const Vector2Type c{r.x + r.width - offset, r.y + r.height};
  const Vector2Type d{r.x, r.y + r.height};
  afterhours::draw_triangle(a, d, b, color);
  afterhours::draw_triangle(b, d, c, color);
}

// The chevrons in footer labels aren't in the font atlas.
inline void chevron(RectangleType r, bool points_left, afterhours::Color color) {
  const float tip = points_left ? r.x : r.x + r.width;
  const float arms = points_left ? r.x + r.width : r.x;
  const float cy = r.y + r.height * .5f;
  const float thickness = r.height * .18f;
  afterhours::draw_line_ex({arms, r.y}, {tip, cy}, thickness, color);
  afterhours::draw_line_ex({tip, cy}, {arms, r.y + r.height}, thickness, color);
}

// The bundled faces carry none of the mocks' icon glyphs, so controls draw
// their own. Coordinates are design units around the given centre.
inline void icon(const std::string &name, float cx, float cy, float s,
                      afterhours::Color color, bool on = false) {
  const auto line = [&](float ax, float ay, float bx, float by, float t = 1.8f) {
    afterhours::draw_line_ex({cx + ax * s, cy + ay * s}, {cx + bx * s, cy + by * s}, t * s, color);
  };
  const auto rect = [&](float x, float y, float w, float h) {
    afterhours::draw_rectangle({cx + x * s, cy + y * s, w * s, h * s}, color);
  };
  if (name == "home") {
    line(-8, 0, 0, -8); line(0, -8, 8, 0); line(-6, -1, -6, 8); line(6, -1, 6, 8);
    line(-6, 8, 6, 8); rect(-2, 2, 4, 6);
  } else if (name == "pulse") {
    line(-9, 0, -4, 0); line(-4, 0, -1, -7); line(-1, -7, 3, 7); line(3, 7, 6, 0); line(6, 0, 9, 0);
  } else if (name == "gear") {
    afterhours::draw_ring(cx, cy, 3 * s, 5.5f * s, 28, color);
    for (int i = 0; i < 8; ++i) {
      const float a = i * .7853982f;
      afterhours::draw_line_ex({cx + std::cos(a) * 6.5f * s, cy + std::sin(a) * 6.5f * s},
                               {cx + std::cos(a) * 9.5f * s, cy + std::sin(a) * 9.5f * s}, 3 * s, color);
    }
  } else if (name == "grid") {
    for (int i = 0; i < 4; ++i) rect(i % 2 ? 2 : -7, i / 2 ? 2 : -7, 5, 5);
  } else if (name == "play") {
    afterhours::draw_triangle({cx - 4 * s, cy - 7 * s}, {cx - 4 * s, cy + 7 * s},
                              {cx + 7 * s, cy}, color);
  } else if (name == "tv") {
    afterhours::draw_rectangle_lines_ex({cx - 8 * s, cy - 6 * s, 16 * s, 11 * s}, 1.8f * s, color);
    line(-4, 9, 4, 9);
  } else if (name == "music") {
    line(2, -8, 2, 5); line(2, -8, 8, -6); line(8, -6, 8, 3);
    afterhours::draw_ellipse(static_cast<int>(cx - s), static_cast<int>(cy + 6 * s), 4 * s, 3 * s, color);
    afterhours::draw_ellipse(static_cast<int>(cx + 5 * s), static_cast<int>(cy + 4 * s), 4 * s, 3 * s, color);
  } else if (name == "heart") {
    afterhours::draw_circle_v({cx - 4 * s, cy - 2 * s}, 4.5f * s, color);
    afterhours::draw_circle_v({cx + 4 * s, cy - 2 * s}, 4.5f * s, color);
    afterhours::draw_triangle({cx - 8 * s, cy}, {cx + 8 * s, cy}, {cx, cy + 9 * s}, color);
  } else if (name == "list") {
    for (int i = 0; i < 3; ++i) { rect(-8, -7 + i * 6, 3, 3); rect(-2, -7 + i * 6, 10, 3); }
  } else if (name == "chevron") {
    line(-4, -2, 0, 3); line(0, 3, 4, -2);
  } else if (name == "plus") {
    if (on) { line(-7, 0, -2, 6, 2.4f); line(-2, 6, 8, -6, 2.4f); }
    else { rect(-1.2f, -8, 2.4f, 16); rect(-8, -1.2f, 16, 2.4f); }
  }
}

struct KeycapStyle {
  const char *font = "AtkinsonMock";
  float font_size = 14;
  afterhours::Color ink{255, 255, 255, 255};
  std::optional<afterhours::Color> background;
  std::optional<afterhours::Color> border;
  float border_width = 1;
  float radius = 4;
};

// A key cap on the caller's box, since mockups place these with their own
// geometry helpers. Colours and face are the mock's; the centred label,
// inset and pointer behaviour aren't worth re-deciding each time.
inline afterhours::ui::imm::ComponentConfig
keycap(afterhours::ui::imm::ComponentConfig box, const std::string &label,
       float scale, const KeycapStyle &style = {},
       const std::string &name = "") {
  box.with_label(label)
      .with_font(style.font, afterhours::ui::pixels(style.font_size * scale))
      .with_custom_text_color(style.ink)
      .with_alignment(afterhours::ui::TextAlignment::Center)
      .with_corner_radius(style.radius * scale)
      .with_ignore_pointer_events()
      .with_debug_name(name);
  if (style.background)
    box.with_custom_background(*style.background);
  if (style.border)
    box.with_border(*style.border, style.border_width * scale);
  return box;
}

} // namespace art
