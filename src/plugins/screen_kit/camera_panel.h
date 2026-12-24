#pragma once

// The camera plugin, kept in its own translation unit because it can't
// share one with the screens: afterhours::camera is a struct in
// plugins/camera.h and a namespace in drawing_helpers_3d.h, and WM's
// screens all compile together with the 3D helpers. Including both is
// ill-formed, so the lab calls across this seam instead.

#include "model_panel.h"

namespace camera_panel {

// A world panel through camera::HasCamera, with a fixed overlay drawn
// after the bracket. Returns the overlay bar's pixel count, which is how
// the lab shows the overlay didn't move with the world.
long render(model_panel::Panel &panel, float zoom, Vector2Type target,
            const afterhours::ui::Theme &theme);

} // namespace camera_panel
