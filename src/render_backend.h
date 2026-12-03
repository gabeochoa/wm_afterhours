#pragma once

#include "rl.h"

namespace render_backend {
inline bool draw_directly_to_window = false;
inline void BeginDrawing() { afterhours::graphics::begin_drawing(); }

inline void EndDrawing() { afterhours::graphics::end_drawing(); }

inline void BeginTextureMode(afterhours::graphics::RenderTextureType &target) {
  afterhours::begin_texture_mode(target);
}

inline void EndTextureMode() { afterhours::end_texture_mode(); }

inline void ClearBackground(raylib::Color color) {
  afterhours::graphics::clear_background(color);
}
} // namespace render_backend
