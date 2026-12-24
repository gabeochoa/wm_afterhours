#pragma once

#include "lab_chrome.h"
#include <afterhours/src/drawing_helpers_3d.h>
#include <filesystem>
#include <format>
#include <span>

namespace model_lab {

inline constexpr float CONTENT_Y = 140.f;
inline constexpr float VIEWPORT_W = 800.f;
inline constexpr float VIEWPORT_H = 500.f;
inline constexpr float SIDE_X = 824.f;
inline constexpr float SIDE_W = 320.f;

inline std::filesystem::path vendor_model(const std::string &relative) {
  const auto resources =
      afterhours::files::get_resource_path("", "gamecontrollerdb.txt")
          .parent_path();
  return resources.parent_path() / "vendor/afterhours/examples/catalog/3d" /
         relative;
}

inline afterhours::Color sky(const afterhours::ui::Theme &theme) {
  return afterhours::colors::mix(theme.primary, theme.font, .68f);
}

inline afterhours::Color ground(const afterhours::ui::Theme &theme) {
  return afterhours::colors::mix(theme.success, theme.font, .28f);
}

struct Viewport {
  raylib::RenderTexture2D target{};

  Viewport() = default;
  Viewport(const Viewport &) = delete;
  Viewport &operator=(const Viewport &) = delete;

  ~Viewport() {
    if (target.id != 0 && afterhours::graphics::is_window_ready())
      raylib::UnloadRenderTexture(target);
  }

  // Target, not scissor: BeginMode3D centres on the whole screen.
  template <typename Draw>
  void render(afterhours::Camera3D camera, afterhours::Color clear,
              Draw &&draw) {
    if (target.id == 0) {
      target = raylib::LoadRenderTexture(static_cast<int>(VIEWPORT_W),
                                         static_cast<int>(VIEWPORT_H));
      raylib::SetTextureFilter(target.texture, raylib::TEXTURE_FILTER_BILINEAR);
    }
    raylib::BeginTextureMode(target);
    raylib::ClearBackground(clear);
    raylib::BeginMode3D(camera);
    draw();
    raylib::EndMode3D();
    raylib::EndTextureMode();
  }

  void paint(RectangleType rect) const { // negative height: targets are upside down
    if (target.id == 0)
      return;
    afterhours::draw_texture_pro(
        target.texture, RectangleType{0.f, 0.f, VIEWPORT_W, -VIEWPORT_H}, rect,
        Vector2Type{0.f, 0.f}, 0.f, afterhours::colors::white());
  }
};

inline void
show(ScreenFrame &frame, Viewport &viewport, const std::string &name,
     std::source_location location = std::source_location::current()) {
  using namespace afterhours::ui::imm;
  div(*frame.context,
      mk(frame.root.ent(), ScreenFrame::identity(name, {}), location),
      frame.layout(0, CONTENT_Y, VIEWPORT_W, VIEWPORT_H)
          .with_custom_background(frame.theme.surface)
          .with_corner_radius(12 * frame.s)
          .with_ignore_pointer_events()
          .with_debug_name(name)
          .with_on_draw_fg(
              [&viewport](RectangleType rect) { viewport.paint(rect); }));
}

inline bool
button(ScreenFrame &frame, const std::string &label, float x, float y, float w,
       const std::string &name, bool disabled = false, bool primary = false,
       std::source_location location = std::source_location::current()) {
  using namespace afterhours::ui;
  using namespace afterhours::ui::imm;
  return imm::button(
      *frame.context,
      mk(frame.root.ent(), ScreenFrame::identity(name, {}), location),
      frame.layout(x, y, w, 42)
          .with_label(label)
          .with_font(frame.font, pixels(17 * frame.s))
          .with_background(primary ? Theme::Usage::Primary
                                   : Theme::Usage::Secondary)
          .with_corner_radius(8 * frame.s)
          .with_disabled(disabled)
          .with_debug_name(name));
}

inline void side_panel(ScreenFrame &frame, const std::string &name) {
  frame.panel(SIDE_X, CONTENT_Y, SIDE_W, VIEWPORT_H, name);
}

inline ScreenFrame begin(afterhours::ui::UIContext<InputAction> &context,
                         afterhours::Entity &entity, const char *bg) {
  return begin_screen(context, entity, afterhours::ui::theme_presets::neon_dark(),
                      ScreenOptions{.bg_name = bg,
                                    .centered_stage = true,
                                    .stage_width = 1144,
                                    .lab_defaults = true});
}

inline afterhours::Camera3D camera(Vector3Type position, Vector3Type target,
                                   float fovy) {
  return {.position = position,
          .target = target,
          .up = {0.f, 1.f, 0.f},
          .fovy = fovy,
          .projection = raylib::CAMERA_PERSPECTIVE};
}

inline void rows(ScreenFrame &frame, std::span<const std::string> values,
                 float y, const char *prefix) {
  for (size_t i = 0; i < values.size(); i++)
    frame.text(values[i], SIDE_X + 20, y + float(i) * 32, 280, 26, 17,
               {.name = std::format("{}_row_{}", prefix, i)});
}

} // namespace model_lab
