#pragma once

#include <afterhours/ah.h>
#include <afterhours/src/plugins/json.h>
#include <filesystem>

namespace focus_audit {
afterhours::Json snapshot(bool include_elements = false);
void write(const std::filesystem::path &path, const afterhours::Json &data);
bool capture_crop(const std::filesystem::path &path,
                  const afterhours::Json &sample);
void register_systems(afterhours::SystemManager &systems);
}
