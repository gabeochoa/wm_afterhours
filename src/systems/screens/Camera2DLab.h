#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// A 1280x720 world through camera::View2D on the left, and the resolution
// state a callback app owns on the right. Both halves are maths the games
// used to hand-roll, so the readouts come straight from the view and the
// state: a clamped camera that slid, or a letterbox that stretched the
// disc, would have nowhere to hide.
//
// The body lives in src/systems/Camera2DLab.cpp, and that's forced rather
// than tidy: plugins/camera.h defines afterhours::camera as a struct while
// drawing_helpers_3d.h defines it as a namespace holding PERSPECTIVE, so
// the two headers can't appear in one translation unit. WM includes every
// screen into main.cpp, which is where the collision surfaced.
struct Camera2DLab : ScreenSystem<UIContext<InputAction>> {
  float stop_t = 1.f / 3.f;

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override;
};

REGISTER_EXAMPLE_SCREEN(camera_2d_lab, "System Demos",
                        "View2D fit, zoom, clamp and follow, plus a "
                        "letterboxed resolution state",
                        Camera2DLab)
