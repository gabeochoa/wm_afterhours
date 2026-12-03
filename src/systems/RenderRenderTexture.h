#include "../game.h"
#include "../render_backend.h"
#include "LetterboxLayout.h"

struct RenderRenderTexture : afterhours::System<> {
  virtual ~RenderRenderTexture() {}
  virtual void once(float) const override {
    if (render_backend::draw_directly_to_window) return;
    const int window_w = afterhours::graphics::get_screen_width();
    const int window_h = afterhours::graphics::get_screen_height();
    const int content_w = mainRT.width();
    const int content_h = mainRT.height();

    const LetterboxLayout layout =
        compute_letterbox_layout(window_w, window_h, content_w, content_h);

    const RectangleType src{0.0f, 0.0f, (float)mainRT.width(),
                                -(float)mainRT.height()};
    afterhours::draw_texture_pro(afterhours::texture_of(mainRT.rt), src, layout.dst, {0.0f, 0.0f}, 0.0f,
                           raylib::WHITE);
  }
};
