#include "../plugins/screen_kit/camera_panel.h"
#include <afterhours/src/graphics.h>
#include <afterhours/src/plugins/camera.h>
#include <type_traits>

// #969 also made collision speak the backend's vector. WM typedefs the
// same name to the same type, so the check is the whole consumer story.
static_assert(std::is_same_v<::vec2, Vector2Type>);

namespace camera_panel {

long render(model_panel::Panel &panel, float zoom, Vector2Type target,
            const afterhours::ui::Theme &theme) {
  panel.create(528, 480);
  // The plugin's own state, not a singleton: registering its begin/end
  // systems in WM would transform the whole UI, so the lab brackets its
  // panel and leaves the component on the stack.
  afterhours::camera::HasCamera holder;
  holder.set_position(target);
  holder.set_offset(Vector2Type{264.f, 240.f});
  holder.set_zoom(zoom);
  holder.set_rotation(0.f);

  const auto ground = afterhours::colors::mix(theme.success, theme.surface, 0.55f);
  const auto grid = afterhours::colors::mix(theme.success, theme.font_muted, 0.3f);
  raylib::BeginTextureMode(panel.target);
  raylib::ClearBackground(ground);
  afterhours::graphics::begin_mode_2d(holder.camera.to_graphics());
  for (float v = -320.f; v <= 320.f; v += 32.f) {
    afterhours::draw_line_ex({v, -320.f}, {v, 320.f}, 1.5f, grid);
    afterhours::draw_line_ex({-320.f, v}, {320.f, v}, 1.5f, grid);
  }
  const struct {
    float x, y;
    afterhours::Color color;
  } houses[] = {{-190, -120, theme.warning}, {-60, -150, theme.accent},
                {90, -110, theme.error},    {190, -40, theme.warning},
                {-170, 60, theme.accent},    {-40, 110, theme.error},
                {120, 90, theme.warning},   {210, 150, theme.accent},
                {40, -30, theme.font_muted}};
  for (const auto &house : houses) {
    afterhours::draw_rectangle({house.x, house.y, 56.f, 42.f}, house.color);
    afterhours::draw_triangle({house.x - 4.f, house.y},
                              {house.x + 60.f, house.y},
                              {house.x + 28.f, house.y - 26.f}, theme.darkfont);
    afterhours::draw_rectangle({house.x + 20.f, house.y + 16.f, 16.f, 26.f},
                               theme.darkfont);
  }
  afterhours::draw_circle_v({0.f, 0.f}, 13.f, theme.error);
  afterhours::draw_circle_lines_v({0.f, 0.f}, 22.f, theme.font);
  afterhours::graphics::end_mode_2d();

  // Overlay, in screen space again.
  afterhours::draw_rectangle({0.f, 0.f, 528.f, 44.f}, theme.success);
  afterhours::draw_circle_v({30.f, 22.f}, 12.f, theme.font);
  afterhours::draw_rectangle({58.f, 14.f, 150.f, 16.f}, theme.font);
  afterhours::draw_rectangle({400.f, 14.f, 100.f, 16.f}, theme.warning);
  raylib::EndTextureMode();

  model_panel::Pixels pixels(panel);
  long bar = 0;
  for (int i = 0; pixels.data() && i < pixels.count(); ++i)
    if (pixels.data()[i].r == theme.success.r &&
        pixels.data()[i].g == theme.success.g &&
        pixels.data()[i].b == theme.success.b)
      ++bar;
  return bar;
}

} // namespace camera_panel
