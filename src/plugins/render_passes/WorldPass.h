#pragma once

#include "../../input_mapping.h"
#include "../gallery_shell/ExampleScreenRegistry.h"
#include <afterhours/ah.h>
#include <afterhours/src/plugins/ui.h>

// Before the screen renderer: it clears the commands WorldQueue needs.
struct WorldScreen {
  virtual ~WorldScreen() = default;
  // The screen background must stay transparent or UI covers this.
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
