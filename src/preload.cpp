#include "app_files.h"
#include "preload.h"

#include <afterhours/src/gestures_macos.h>

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <cstdarg>
#include <cstdio>
#include <iostream>
#include <sstream>
#include <vector>

#include "font_config.h"
#include "log.h"
#include "rl.h"

#include "input_mapping.h"
#include "settings.h"
#include "wm_defaults.h"
#include <afterhours/src/graphics.h>
#include <afterhours/src/plugins/color.h>
#include <afterhours/src/plugins/audio_helpers.h>
#include <afterhours/src/plugins/files.h>
#include <afterhours/src/plugins/toast.h>
#include <afterhours/src/plugins/ui/theme.h>

using namespace afterhours;

#ifdef AFTER_HOURS_ENABLE_MCP
extern bool g_mcp_mode;

// Custom log callback that writes to stderr instead of stdout
static void mcp_trace_log_callback(int logLevel, const char *text,
                                   va_list args) {
  if (logLevel < raylib::LOG_ERROR) {
    return; // In MCP mode, only log errors
  }
  char buffer[1024];
  vsnprintf(buffer, sizeof(buffer), text, args);
  fprintf(stderr, "%s\n", buffer);
}
#endif

static void load_gamepad_mappings() {
  std::ifstream ifs(
      files::get_resource_path("", "gamecontrollerdb.txt").string().c_str());
  if (!ifs.is_open()) {
    log_warn("failed to load game controller db");
    return;
  }
  std::stringstream buffer;
  buffer << ifs.rdbuf();
  input::set_gamepad_mappings(buffer.str().c_str());
}

Preload::Preload() {}

Preload &Preload::init(const char *title) {
  files::init(APP_NAME, "resources");
  migrate_theme_export(files::get_save_path());

  int width = Settings::get().get_screen_width();
  int height = Settings::get().get_screen_height();

  // In MCP mode, redirect raylib logs to stderr to keep stdout clean for JSON
#ifdef AFTER_HOURS_ENABLE_MCP
  if (g_mcp_mode) {
    raylib::SetTraceLogCallback(mcp_trace_log_callback);
  }
#endif

  // Set log level BEFORE InitWindow to suppress init messages
  afterhours::graphics::set_trace_log_level(afterhours::graphics::LOG_ERROR);

  afterhours::graphics::set_config_flags(raylib::FLAG_WINDOW_HIGHDPI);
  afterhours::graphics::init_window(width, height, title);

  // The pinch monitor is app-wide, but installing it before there is an app to
  // monitor is pointless -- do it once the window exists.
  afterhours::gestures::install_pinch_monitor();
  afterhours::graphics::set_window_size(width, height);
  afterhours::graphics::set_window_state(afterhours::graphics::FLAG_WINDOW_RESIZABLE);

  afterhours::graphics::set_target_fps(200);

  afterhours::SetAudioStreamBufferSizeDefault(4096);
  afterhours::InitAudioDevice();
  if (!afterhours::IsAudioDeviceReady()) {
    log_warn("audio device not ready; continuing without audio");
  }
  afterhours::SetMasterVolume(1.f);

  afterhours::graphics::set_exit_key(0);

  load_gamepad_mappings();

  return *this;
}

namespace {

// Helper function to load fonts in headless mode
// raylib's LoadFont/LoadFontEx fail to create textures in headless mode,
// but manually creating the atlas and texture works
} // namespace

void apply_ui_styling_defaults() {
  ui::imm::ThemeDefaults::get()
      .set_theme_color(ui::Theme::Usage::Primary, colors::UI_GREEN)
      .set_theme_color(ui::Theme::Usage::Error, colors::UI_RED)
      .set_theme_color(ui::Theme::Usage::Font, colors::UI_WHITE)
      .set_theme_color(ui::Theme::Usage::DarkFont,
                       afterhours::Color{30, 30, 30, 255})
      .set_theme_color(ui::Theme::Usage::Background, colors::UI_BLACK)
      .set_theme_color(ui::Theme::Usage::Surface,
                       afterhours::Color{40, 40, 50, 255})
      .set_theme_color(ui::Theme::Usage::Secondary, raylib::YELLOW)
      .set_theme_color(ui::Theme::Usage::Accent, raylib::GREEN);

  // These screens were laid out against the 5px the renderer used to reserve
  // inside every label, so they ask for it back rather than each growing its
  // own padding. A new screen should prefer real padding. Zero on y: a single
  // line is centred anyway, so the 5 only ever shrank the fit budget and made
  // short boxes report overflow.
  ui::imm::ThemeDefaults::get().theme.text_inset = {5.f, 0.f};

  ui::imm::UIStylingDefaults::get().set_default_font(
      "AtkinsonMock", ui::imm::TypographyScale::base());

  // Hear about text too small to read; the library still clamps it for now.
  ui::imm::ThemeDefaults::get().theme.min_font_size_warn_720p = 16.f;
  ui::imm::ThemeDefaults::get().app_default.min_font_size_warn_720p = 16.f;

  apply_wm_defaults(ui::imm::ThemeDefaults::get().theme);
  apply_wm_defaults(ui::imm::ThemeDefaults::get().app_default);

  ui::imm::UIStylingDefaults::get().set_grid_snapping(true);
}

void restore_ui_styling_defaults() {
  // Snapshot, not re-apply: apply_ui_styling_defaults only patches colours onto
  // whatever theme is current, so it cannot undo a screen's whole-theme
  // set_theme(). The first call here is what defines "pristine".
  static const ui::Theme pristine_theme = [] {
    apply_ui_styling_defaults();
    return ui::imm::ThemeDefaults::get().theme;
  }();
  // Every field, because the singleton won't copy. This list missed
  // pseudo_locale, so PseudoLocaleLab's stress mode leaked into whatever
  // screen came next; a field the library adds later belongs here too.
  struct Snapshot {
    std::map<ui::imm::ComponentType, ui::imm::ComponentConfig> configs;
    std::string font_name;
    ui::Size font_size;
    bool grid_snapping;
    ui::PseudoLocale pseudo_locale;
    bool sort_draws_by_layer;
    ui::ScalingMode scaling_mode;
    ui::ValidationConfig validation;
  };
  static const Snapshot pristine = [] {
    auto &sd = ui::imm::UIStylingDefaults::get();
    return Snapshot{sd.component_configs,   sd.default_font_name,
                    sd.default_font_size,   sd.enable_grid_snapping,
                    sd.pseudo_locale,       sd.sort_draws_by_layer,
                    sd.scaling_mode,        sd.validation};
  }();

  // Both slots: begin_frame restores `theme` from `app_default` every frame,
  // so writing only the former would be undone before anything drew.
  ui::imm::ThemeDefaults::get().theme = pristine_theme;
  ui::imm::ThemeDefaults::get().app_default = pristine_theme;
  auto &sd = ui::imm::UIStylingDefaults::get();
  sd.component_configs = pristine.configs;
  sd.default_font_name = pristine.font_name;
  sd.default_font_size = pristine.font_size;
  sd.enable_grid_snapping = pristine.grid_snapping;
  sd.pseudo_locale = pristine.pseudo_locale;
  sd.sort_draws_by_layer = pristine.sort_draws_by_layer;
  sd.scaling_mode = pristine.scaling_mode;
  sd.validation = pristine.validation;
}

Preload &Preload::make_singleton() {
  auto &sophie = EntityHelper::createEntity();
  {
    layered_input<InputLayer>::add_singleton_components(
        sophie, get_layered_mapping(), InputLayer::App);
    sophie.addComponent<input::ProvidesInputConfig>();
    EntityHelper::registerSingleton<input::ProvidesInputConfig>(sophie);
    window_manager::add_singleton_components(
        sophie,
        window_manager::Resolution{.width = Settings::get().get_screen_width(),
                                   .height = Settings::get().get_screen_height()},
        200);
    ui::init_ui_plugin<InputAction>();

    load_ui_fonts();

    apply_ui_styling_defaults();
  }
  return *this;
}

Preload::~Preload() {
  if (afterhours::IsAudioDeviceReady()) {
    afterhours::CloseAudioDevice();
  }
  if (afterhours::graphics::is_window_ready()) {
    afterhours::graphics::close_window();
  }
}

void load_ui_fonts(std::string_view screen) {
  auto *font_mgr = EntityHelper::get_singleton_cmp<ui::FontManager>();
  if (!font_mgr) return;
  for (const auto &font_def : font_config::get_all_fonts()) {
    if (font_mgr->fonts.contains(font_def.name)) continue;
    if (!font_def.screens.empty() &&
        std::find(font_def.screens.begin(), font_def.screens.end(), screen) ==
            font_def.screens.end()) continue;
    const auto started = std::chrono::steady_clock::now();
    const auto path = files::get_resource_path("fonts", font_def.filename).string();
    auto codepoints = font_def.get_codepoints ? font_def.get_codepoints()
                                             : std::vector<int>{};
    auto font = font_def.needs_codepoints
        ? afterhours::load_font_from_file_with_codepoints(
              path.c_str(), codepoints.data(), static_cast<int>(codepoints.size()),
              font_def.raster_size)
        : afterhours::load_font_from_file(path.c_str(), font_def.raster_size);
    if (font.glyphCount <= 0) {
      log_warn("Failed to load font: {}", font_def.name);
      continue;
    }
    font_mgr->load_font(font_def.name, font);
    if (std::getenv("WM_PROFILE_STARTUP")) {
      const auto elapsed = std::chrono::duration<double, std::milli>(
          std::chrono::steady_clock::now() - started).count();
      std::cerr << "[startup] font=" << font_def.name << " ms=" << elapsed
                << " glyphs=" << font.glyphCount << '\n';
    }
  }
  for (const auto &[name, source] : font_config::aliases) {
    auto font = font_mgr->fonts.find(source);
    if (font == font_mgr->fonts.end()) continue;
    font_mgr->load_font(name, font->second);
  }
}
