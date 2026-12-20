#pragma once

#include <filesystem>
#include <system_error>

inline constexpr const char *APP_NAME = "wm_afterhours";

inline bool migrate_theme_export(const std::filesystem::path &save_path) {
  namespace fs = std::filesystem;
  const fs::path current = save_path / "theme_builder_export.theme";
  const fs::path old = save_path.parent_path() / "Prime Pressure" /
                       "theme_builder_export.theme";
  std::error_code ec;
  if (save_path.empty() || fs::exists(current, ec) ||
      !fs::is_regular_file(old, ec))
    return false;
  fs::create_directories(save_path, ec);
  if (ec)
    return false;
  return fs::copy_file(old, current, ec) && !ec;
}
