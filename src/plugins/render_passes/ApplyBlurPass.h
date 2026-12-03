#pragma once

// Canonical ApplyBlurPass (WM pluginization Batch 3 Lane H, WM-local
// render_passes plugin). The historical path src/systems/ApplyBlurPass.h
// is now a compatibility shim including this header. Only the relative
// includes below were adjusted for the new depth; post-UI pass order,
// direct-to-window scale path, and mainRT path are unchanged.

#include "../../game.h"
#include "../../render_backend.h"
#include <afterhours/ah.h>
#include <afterhours/src/plugins/effects.h>
#include <afterhours/src/plugins/ui.h>

struct ApplyBlurPass : afterhours::System<> {
  std::optional<afterhours::effects::BlurPass> pass;
  virtual ~ApplyBlurPass() {}
  void once(float) override {
    auto &requests = afterhours::ui::blur_requests();
    if (requests.empty()) return;
    if (!pass) pass.emplace();
    if (render_backend::draw_directly_to_window) {
      const Vector2Type screen_px{static_cast<float>(afterhours::graphics::get_render_width()), static_cast<float>(afterhours::graphics::get_render_height())};
      const float scale = screen_px.x / static_cast<float>(std::max(1, afterhours::graphics::get_screen_width()));
      for (const auto &r : requests) pass->apply_screen(r.rect, r.radius, scale, screen_px);
    } else {
      for (const auto &r : requests) pass->apply(mainRT.rt, r.rect, r.radius);
    }
    requests.clear();
  }
};
