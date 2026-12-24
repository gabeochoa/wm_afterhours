#pragma once

// The world pass WM didn't have. Screens are update systems that build
// an imm tree, and the render order was the texture, the batched screen
// UI, then blur: nothing a game drew itself could sort against a panel,
// and a draw closure couldn't stand in for it either, because the
// batched renderer clears the frame's render commands before it
// executes the buffer the closure sits in. WorldQueue::flush needs
// those commands, so it has to run before the screen renderer.
//
// RenderWorldPass is that seam, registered right after BeginWorldRender
// in every loop. A screen that wants the canvas implements WorldScreen
// and paints its backdrop, its own nodes and its panels there; every
// other screen doesn't, and this costs one dynamic_cast a frame.

#include "../../input_mapping.h"
#include "../gallery_shell/ExampleScreenRegistry.h"
#include <afterhours/ah.h>
#include <afterhours/src/plugins/ui.h>

struct WorldScreen {
  virtual ~WorldScreen() = default;
  // Called inside the frame's target, after layout and before the
  // screen UI. The screen's own background has to leave the canvas
  // alone, or the UI pass will cover what this painted.
  virtual void render_world(afterhours::ui::UIContext<InputAction> &context,
                            afterhours::ui::FontManager &fonts) = 0;
};

struct RenderWorldPass : afterhours::System<> {
  void once(float) override {
    auto *screen = dynamic_cast<WorldScreen *>(g_current_screen);
    if (!screen)
      return;
    auto *context = afterhours::EntityHelper::get_singleton_cmp<
        afterhours::ui::UIContext<InputAction>>();
    auto *fonts =
        afterhours::EntityHelper::get_singleton_cmp<afterhours::ui::FontManager>();
    if (context && fonts)
      screen->render_world(*context, *fonts);
  }
};
