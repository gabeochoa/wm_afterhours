#pragma once

#include "lab_chrome.h"
#include <afterhours/src/drawing_helpers_3d.h>
#include <algorithm>
#include <cmath>
#include <initializer_list>

namespace toss_rock_lab {

inline afterhours::Camera3D camera(Vector3Type position, Vector3Type target,
                                   float fovy) {
  afterhours::Camera3D cam{};
  cam.position = position;
  cam.target = target;
  cam.up = {0.f, 1.f, 0.f};
  cam.fovy = fovy;
  cam.projection = afterhours::camera::PERSPECTIVE;
  return cam;
}

inline size_t snap(float &t, int stops) {
  const int i = std::clamp(
      static_cast<int>(std::lround(t * static_cast<float>(stops - 1))), 0,
      stops - 1);
  t = static_cast<float>(i) / static_cast<float>(stops - 1);
  return static_cast<size_t>(i);
}

// Full-stage viewport: the projection is screen-wide, the scissor clips.
template <typename Draw>
void viewport(ScreenFrame &frame, afterhours::Color sky, const char *name,
              Draw draw) {
  afterhours::ui::imm::div(
      *frame.context, afterhours::ui::imm::mk(frame.root.ent(), 10),
      frame.layout(0, 138, 1144, 420)
          .with_custom_background(sky)
          .with_ignore_pointer_events()
          .with_debug_name(name)
          .with_on_draw_fg([draw](RectangleType r) mutable {
            afterhours::ScopedScissor clip(
                static_cast<int>(r.x), static_cast<int>(r.y),
                static_cast<int>(r.width), static_cast<int>(r.height));
            draw();
          }));
}

inline void readout_column(
    ScreenFrame &frame, const char *title, float x, float title_w,
    float rows_w, const char *name_prefix,
    std::initializer_list<std::pair<std::string, std::string>> rows,
    std::source_location location = std::source_location::current()) {
  frame.text(title, x, 574, title_w, 26, 20, {.bold = true}, location);
  lab::readouts(
      frame, x, 608, rows_w,
      std::span<const std::pair<std::string, std::string>>(rows.begin(),
                                                           rows.end()),
      {.row_h = 26, .name_prefix = name_prefix}, location);
}

} // namespace toss_rock_lab
