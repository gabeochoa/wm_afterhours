#pragma once

// Fixed 3D panels for the model labs. A shadow pass or a house-of-cards
// bake has no business running inside a UI draw callback, halfway through
// the batched renderer, and a scene rebuilt every frame can't be a stable
// baseline either. The lab renders each panel once during update, from a
// fixed camera, and the UI only blits the texture.

#include "screen_scaffold.h"
#include <afterhours/src/plugins/files.h>
#include <cmath>
#include <filesystem>
#include <string>

namespace model_panel {

// WM ships no model files of its own. These are the example models the
// afterhours submodule already carries, so a lab adds no binaries; a
// bundle without the submodule gets an empty panel and a readout that
// says so.
inline std::string vendored_model(const std::string &relative) {
  const auto anchor =
      afterhours::files::get_resource_path("images", "avatar_devteam.png");
  const auto path = anchor.parent_path().parent_path().parent_path() /
                    "vendor" / "afterhours" /
                    "examples" / "catalog" / "3d" / relative;
  return std::filesystem::exists(path) ? path.string() : std::string{};
}

struct Panel {
  raylib::RenderTexture2D target{};

  bool valid() const { return target.id != 0; }
  void create(int width, int height) {
    if (!valid())
      target = raylib::LoadRenderTexture(width, height);
  }
  void blit(RectangleType rect) const {
    if (!valid())
      return;
    // Render textures are upside down in raylib; the negative height
    // turns the source back over.
    afterhours::draw_texture_pro(
        target.texture,
        {0.f, 0.f, static_cast<float>(target.texture.width),
         -static_cast<float>(target.texture.height)},
        rect, {0.f, 0.f}, 0.f, raylib::WHITE);
  }
  // A square of the panel, magnified with point filtering so an edge
  // reads as pixels rather than as a blur.
  void blit_crop(RectangleType rect, float source_x, float source_y,
                 float source_size) const {
    if (!valid())
      return;
    raylib::SetTextureFilter(target.texture, raylib::TEXTURE_FILTER_POINT);
    afterhours::draw_texture_pro(
        target.texture,
        {source_x, static_cast<float>(target.texture.height) - source_y,
         source_size, -source_size},
        rect, {0.f, 0.f}, 0.f, raylib::WHITE, raylib::TEXTURE_FILTER_POINT);
  }
};

struct Pixels {
  raylib::Image image{};
  explicit Pixels(const Panel &panel) {
    image = raylib::LoadImageFromTexture(panel.target.texture);
    raylib::ImageFlipVertical(&image);
    raylib::ImageFormat(&image, raylib::PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
  }
  ~Pixels() { raylib::UnloadImage(image); }
  Pixels(const Pixels &) = delete;
  Pixels &operator=(const Pixels &) = delete;
  const raylib::Color *data() const {
    return static_cast<const raylib::Color *>(image.data);
  }
  int count() const { return image.width * image.height; }
};

// How a panel differs from the identical scene without the feature.
// Sampling a pixel you hope is in shadow passes for the wrong reasons as
// soon as the scene moves; a shadow darkens a lot and brightens nothing.
struct Difference {
  long darker = 0;
  long brighter = 0;
  long changed = 0;
};
inline Difference difference(const Panel &before, const Panel &after) {
  Difference out;
  if (!before.valid() || !after.valid())
    return out;
  Pixels a(before), b(after);
  if (!a.data() || !b.data() || a.count() != b.count())
    return out;
  for (int i = 0; i < a.count(); ++i) {
    const int la = a.data()[i].r + a.data()[i].g + a.data()[i].b;
    const int lb = b.data()[i].r + b.data()[i].g + b.data()[i].b;
    if (lb < la - 24)
      ++out.darker;
    else if (lb > la + 24)
      ++out.brighter;
    if (std::abs(lb - la) > 24)
      ++out.changed;
  }
  return out;
}

inline long covered(const Panel &panel, raylib::Color background) {
  if (!panel.valid())
    return 0;
  Pixels pixels(panel);
  long out = 0;
  for (int i = 0; pixels.data() && i < pixels.count(); ++i)
    if (std::abs(pixels.data()[i].r - background.r) +
            std::abs(pixels.data()[i].g - background.g) +
            std::abs(pixels.data()[i].b - background.b) >
        12)
      ++out;
  return out;
}

} // namespace model_panel
