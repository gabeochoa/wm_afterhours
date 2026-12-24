#pragma once

#include "../game.h"
#include "../render_backend.h"
#include "../settings.h"
#include <afterhours/ah.h>
#include <afterhours/src/graphics.h>
#include <afterhours/src/plugins/window_manager.h>

struct UpdateRenderTexture : afterhours::System<> {
  afterhours::window_manager::Resolution resolution;

  virtual ~UpdateRenderTexture() {}

  void once(float) override {
    afterhours::window_manager::ProvidesCurrentResolution *pcr =
        afterhours::EntityHelper::get_singleton_cmp<
            afterhours::window_manager::ProvidesCurrentResolution>();
    if (!pcr) return;
    if (render_backend::draw_directly_to_window) {
      pcr->current_resolution = {afterhours::graphics::get_screen_width(), afterhours::graphics::get_screen_height()};
      resolution = pcr->current_resolution;
      Settings::get().update_resolution(resolution);
      return;
    }
    if (afterhours::graphics::is_headless() && !mainRT.owns &&
        mainRT.rt.id != afterhours::graphics::get_render_texture().id) {
      // The backend applied a queued set_window_size between passes and
      // replaced its target, so the borrowed mainRT points at a target
      // that no longer exists. Headless skips CollectCurrentResolution,
      // so this is also where the new size reaches layout. A windowed
      // run doesn't need it: the collector reads the window back.
      mainRT = afterhours::RenderTarget::borrow(
          afterhours::graphics::get_render_texture());
      pcr->current_resolution = {afterhours::graphics::get_screen_width(),
                                 afterhours::graphics::get_screen_height()};
      pcr->should_refetch = false;
      resolution = pcr->current_resolution;
      Settings::get().update_resolution(resolution);
      screenRT.ensure(resolution.width, resolution.height);
      return;
    }
    if (pcr->current_resolution == resolution) return;
    resolution = pcr->current_resolution;
    Settings::get().update_resolution(resolution);
    if (afterhours::graphics::is_headless()) {
      // mainRT is owned by the graphics backend in headless mode: resize
      // the backend target in place, then re-borrow it.
      auto &target = afterhours::graphics::get_render_texture();
      afterhours::unload_render_texture(target);
      target = afterhours::load_render_texture(resolution.width,
                                               resolution.height);
      mainRT = afterhours::RenderTarget::borrow(target);
    } else {
      mainRT.ensure(resolution.width, resolution.height);
    }
    screenRT.ensure(resolution.width, resolution.height);
  }
};
