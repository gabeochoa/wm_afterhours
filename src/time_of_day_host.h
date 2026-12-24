#pragma once

#include <afterhours/src/plugins/time_of_day.h>

// The host owns the clock, as a game would. It's paused because WM is a
// gallery: a running clock would make every later baseline depend on how
// long the reader spent on the village, and the screen sets the hour it
// opens at.
inline void install_time_of_day(afterhours::SystemManager &systems) {
  afterhours::PluginContext(systems).use(
      afterhours::TimeOfDayPlugin{.hour = 19.5f, .paused = true});
}
