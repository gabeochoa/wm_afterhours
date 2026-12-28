#pragma once

#include <afterhours/src/plugins/time_of_day.h>

// Paused: a running clock would move later baselines.
inline void install_time_of_day(afterhours::SystemManager &systems) {
  afterhours::PluginContext(systems).use(
      afterhours::TimeOfDayPlugin{.hour = 19.5f, .paused = true});
}
