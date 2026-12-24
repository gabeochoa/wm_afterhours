#pragma once

#include "screen_scaffold.h"
#include <afterhours/src/plugins/files.h>
#include <cmath>
#include <filesystem>
#include <string>

namespace model_panel {

// Render in update and blit in the UI; a bake can't nest in the batch.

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
    afterhours::draw_texture_pro(
        target.texture,
        {0.f, 0.f, static_cast<float>(target.texture.width),
         -static_cast<float>(target.texture.height)},
        rect, {0.f, 0.f}, 0.f, raylib::WHITE);
  }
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


inline raylib::Camera3D camera(Vector3Type position, Vector3Type target,
                               float fovy) {
  raylib::Camera3D cam{};
  cam.position = position;
  cam.target = target;
  cam.up = {0, 1, 0};
  cam.fovy = fovy;
  cam.projection = raylib::CAMERA_PERSPECTIVE;
  return cam;
}

inline void show(ScreenFrame &frame, afterhours::Color background, float x,
                 float y, float w, float h, const Panel &value,
                 const std::string &name) {
  const auto copy = value;
  afterhours::ui::imm::div(
      *frame.context,
      afterhours::ui::imm::mk(frame.root.ent(),
                              ScreenFrame::identity(name, {})),
      frame.layout(x, y, w, h)
          .with_custom_background(background)
          .with_ignore_pointer_events()
          .with_debug_name(name)
          .with_on_draw_fg([copy](RectangleType r) { copy.blit(r); }));
}
inline void show_crop(ScreenFrame &frame, afterhours::Color background,
                      float x, float y, float size, const Panel &value,
                      const std::string &name, float cx, float cy,
                      float crop) {
  const auto copy = value;
  afterhours::ui::imm::div(
      *frame.context,
      afterhours::ui::imm::mk(frame.root.ent(),
                              ScreenFrame::identity(name, {})),
      frame.layout(x, y, size, size)
          .with_custom_background(background)
          .with_ignore_pointer_events()
          .with_debug_name(name)
          .with_on_draw_fg([copy, cx, cy, crop](RectangleType r) {
            copy.blit_crop(r, cx, cy, crop);
          }));
}

} // namespace model_panel
