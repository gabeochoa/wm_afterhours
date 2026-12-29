#include "screenshot_validation.h"

#include "../../log.h"
#include "../../rl.h"

#include <afterhours/src/graphics.h>
#include <afterhours/src/image.h>
#include <afterhours/src/plugins/files.h>
#include <afterhours/src/plugins/json.h>
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>

// External reference to the main render texture from game.cpp
extern afterhours::RenderTarget mainRT;

namespace screenshot_validation {

// Global flag for update-baselines mode
static bool g_update_baselines = false;

void set_update_baselines(bool update) { g_update_baselines = update; }

bool is_update_baselines() { return g_update_baselines; }

float calculate_image_diff_percentage(const std::string &path1,
                                      const std::string &path2) {
  auto img1_opt = afterhours::load_image(path1);
  auto img2_opt = afterhours::load_image(path2);

  if (!img1_opt || !img2_opt) {
    return 100.0f; // Can't compare, treat as completely different
  }
  const afterhours::Image &img1 = *img1_opt;
  const afterhours::Image &img2 = *img2_opt;

  // Size mismatch means different
  if (img1.width != img2.width || img1.height != img2.height) {
    log_warn("Image size mismatch: {}x{} vs {}x{}", img1.width, img1.height,
             img2.width, img2.height);
    return 100.0f;
  }

  const auto *pixels1 = reinterpret_cast<const afterhours::Color *>(
      img1.rgba.data());
  const auto *pixels2 = reinterpret_cast<const afterhours::Color *>(
      img2.rgba.data());

  int total_pixels = img1.width * img1.height;
  long long changed = 0;

  // Share of pixels that visibly changed, not total colour energy over the
  // theoretical maximum. The old metric divided by every pixel differing by
  // 255 on all three channels, so reaching 1% took roughly a hundredth of the
  // frame flipping black to white. A screen that grew two buttons and a line
  // of text moved 2.4% of its pixels and still scored under threshold.
  for (int i = 0; i < total_pixels; i++) {
    const int dr = std::abs(static_cast<int>(pixels1[i].r) -
                            static_cast<int>(pixels2[i].r));
    const int dg = std::abs(static_cast<int>(pixels1[i].g) -
                            static_cast<int>(pixels2[i].g));
    const int db = std::abs(static_cast<int>(pixels1[i].b) -
                            static_cast<int>(pixels2[i].b));
    // Renders are deterministic, so this only forgives encoder rounding.
    if (std::max({dr, dg, db}) > 8)
      changed++;
  }

  return (static_cast<float>(changed) / static_cast<float>(total_pixels)) *
         100.0f;
}

bool save_screenshot_to(const std::string &path) {
  const auto capture = afterhours::capture_render_texture_png(mainRT.rt);
  if (!capture) {
    log_warn("Failed to capture screenshot: {}", path);
    return false;
  }
  const std::string_view bytes(reinterpret_cast<const char *>(capture->bytes.data()),
                               capture->bytes.size());
  if (!afterhours::files::write_string_atomic(path, bytes)) {
    log_warn("Failed to write screenshot: {}", path);
    return false;
  }
  return true;
}

// One threshold, used both to fail a run and to decide what --update-baselines
// is allowed to rewrite. They have to agree or the refresh reintroduces exactly
// what the check just let through.
// 0.05% of 1280x720 is ~460 pixels: enough for a few antialiased edges, not
// enough to hide a moved label. At the old 1.0% (~9200 px) a full-width button
// changing colour scored ~0.4% and passed, and the screen baselines had 76 of
// 108 quietly drifted before anyone measured. Renders are deterministic
// run-to-run, so a screen needing more slack should be named, not tolerated.
static constexpr float DIFF_THRESHOLD_PCT = 0.05f;

static float threshold_for(const std::string &screen_name) {
  std::ifstream in("screenshot-baselines/manifest.json");
  if (!in)
    return DIFF_THRESHOLD_PCT;
  try {
    const auto manifest = afterhours::Json::parse(in, nullptr, true, true);
    const auto overrides = manifest["overrides"];
    if (overrides.contains(screen_name))
      return overrides[screen_name].get<float>();
    if (overrides.contains(screen_name + "_720p"))
      return overrides[screen_name + "_720p"].get<float>();
  } catch (const std::exception &e) {
    log_warn("[validate_screen] ignoring baseline manifest: {}", e.what());
  }
  return DIFF_THRESHOLD_PCT;
}

bool validate_screen_against_baseline(const std::string &screen_name) {
  std::string baseline_dir = "baseline_screenshots";
  std::string baseline_path = baseline_dir + "/" + screen_name + ".png";
  std::string temp_path = "/tmp/validate_" + screen_name + ".png";

  // Take screenshot of current state
  if (!save_screenshot_to(temp_path)) return false;

  const bool have_baseline = std::filesystem::exists(baseline_path);
  const float threshold = threshold_for(screen_name);

  // Rewriting every baseline hides drift. A capture that passes is not
  // necessarily pixel-identical -- it is within the 1% threshold -- so an
  // unconditional overwrite quietly commits whatever has crept in since, on
  // screens the current change never touched. Refresh only what is missing or
  // actually failing, and say which.
  if (g_update_baselines) {
    std::filesystem::create_directories(baseline_dir);
    const float drift =
        have_baseline ? calculate_image_diff_percentage(baseline_path, temp_path)
                      : 100.f;
    if (have_baseline && drift <= threshold) {
      log_info("[validate_screen] Kept baseline: {} (within threshold at "
               "{:.4f}%)",
               screen_name, drift);
      return true;
    }
    std::filesystem::copy_file(
        temp_path, baseline_path,
        std::filesystem::copy_options::overwrite_existing);
    log_info("[validate_screen] {} baseline: {} ({:.4f}%)",
             have_baseline ? "Updated" : "Created", baseline_path, drift);
    return true;
  }

  if (!have_baseline) {
    log_warn("[validate_screen] Baseline not found: {}", baseline_path);
    log_warn("Run with --update-baselines to create it");
    return false;
  }

  // Compare images
  float diff_pct = calculate_image_diff_percentage(baseline_path, temp_path);
  log_info("[validate_screen] {} diff: {:.4f}%", screen_name, diff_pct);

  if (diff_pct > threshold) {
    log_warn("[validate_screen] FAILED: {} differs by {:.4f}% (threshold: {}%)",
             screen_name, diff_pct, threshold);
    // Keep the temp file for debugging
    std::string fail_path = "/tmp/validate_FAILED_" + screen_name + ".png";
    std::filesystem::copy_file(
        temp_path, fail_path,
        std::filesystem::copy_options::overwrite_existing);
    log_warn("Failed screenshot saved to: {}", fail_path);
    return false;
  }

  return true;
}

} // namespace screenshot_validation
