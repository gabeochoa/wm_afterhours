#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// Body in Camera2DLab.cpp: camera.h and drawing_helpers_3d.h collide.
struct Camera2DLab : ScreenSystem<UIContext<InputAction>> {
  float stop_t = 1.f / 3.f;

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override;
};

REGISTER_EXAMPLE_SCREEN(camera_2d_lab, "System Demos",
                        "View2D fit, zoom, clamp and follow, plus a "
                        "letterboxed resolution state",
                        Camera2DLab)
