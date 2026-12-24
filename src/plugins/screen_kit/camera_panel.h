#pragma once

// Own translation unit: afterhours::camera is both a struct and a namespace.
#include "model_panel.h"

namespace camera_panel {

long render(model_panel::Panel &panel, float zoom, Vector2Type target,
            const afterhours::ui::Theme &theme);

} // namespace camera_panel
