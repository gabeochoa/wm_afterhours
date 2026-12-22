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

} // namespace art
