#include "../game.h"
#include "../render_backend.h"
#include "LetterboxLayout.h"

struct RenderRenderTexture : afterhours::System<> {
  virtual ~RenderRenderTexture() {}
  virtual void once(float) const override {
    if (render_backend::draw_directly_to_window) return;
    const int window_w = raylib::GetScreenWidth();
    const int window_h = raylib::GetScreenHeight();
    const int content_w = mainRT.texture.width;
    const int content_h = mainRT.texture.height;

    const LetterboxLayout layout =
        compute_letterbox_layout(window_w, window_h, content_w, content_h);

    const raylib::Rectangle src{0.0f, 0.0f, (float)mainRT.texture.width,
                                -(float)mainRT.texture.height};
    afterhours::draw_texture_pro(mainRT.texture, src, layout.dst, {0.0f, 0.0f}, 0.0f,
                           raylib::WHITE);
  }
};
