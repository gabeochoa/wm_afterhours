#include "game.h"


#include "components.h"
#include "input_mapping.h"
#include "log.h"
#include "log/log_runtime.h"
#include "preload.h"
#include "render_backend.h"
#include "settings.h"
#include "time_of_day_host.h"
#include "systems/ExampleScreenRegistry.h"
#include "testing/ui_tree_dump.h"
#include "testing/focus_audit.h"
#include "systems/ApplyBlurPass.h"
#include "systems/RenderRenderTexture.h"
#include "systems/RenderScreenHUD.h"
#include "systems/RenderSystemHelpers.h"
#include "plugins/render_passes/WorldPass.h"
#include "systems/RenderTestFeedback.h"
#include "systems/ScreenNavigator.h"
#include "systems/ProfilerOverlay.h"
#include <afterhours/src/plugins/profiling.h>
#include "systems/SetupSimpleButtonTest.h"
#include "systems/SetupTabbingTest.h"
#include "systems/TestSystem.h"
#include "systems/UpdateRenderTexture.h"
#include "testing/e2e_integration.h"
#include "testing/screenshot_validation.h"
#include "testing/test_app.h"
#include "testing/test_input.h"
#include "testing/test_macros.h"
#include <afterhours/src/graphics.h>
#include <afterhours/src/plugins/files.h>
#include <afterhours/src/plugins/clipboard.h>

#include <afterhours/src/plugins/animation.h>
#include <afterhours/src/plugins/ui_motion.h>
#include <afterhours/src/plugins/e2e_testing/audio_commands.h>
#include <afterhours/src/plugins/e2e_testing/e2e_testing.h>
#include <afterhours/src/plugins/e2e_testing/ui_commands.h>
#include <afterhours/src/plugins/e2e_testing/time_of_day_commands.h>
#include <afterhours/src/plugins/modal.h>
#include <afterhours/src/plugins/toast.h>
#include <afterhours/src/plugins/ui/ui_collection.h>
#include <afterhours/src/plugins/ui/validation_systems.h>
#include <chrono>
#include <fstream>
#include <iostream>
#include <thread>

static void retire_old_screen_ui() {
  const auto retire = [](const auto &entities) {
    for (const auto &e : entities) {
      if (!e || !e->template has<afterhours::ui::UIComponent>())
        continue;
      e->template get<afterhours::ui::UIComponent>().was_rendered_to_screen = false;
      // The old screen isn't drawn any more, so its repeating tracks
      // shouldn't keep an on-demand host awake or move the next screen.
      if (e->template has<afterhours::motion::HasTracks>()) {
        auto &tracks = e->template get<afterhours::motion::HasTracks>();
        tracks.floats.clear();
        tracks.vec2s.clear();
        tracks.rects.clear();
        tracks.colors.clear();
        tracks.timers.clear();
      }
    }
  };
  if (auto &root = afterhours::motion::root_entity();
      root.has<afterhours::motion::HasTracks>()) {
    auto &tracks = root.get<afterhours::motion::HasTracks>();
    tracks.floats.clear();
    tracks.vec2s.clear();
    tracks.rects.clear();
    tracks.colors.clear();
    tracks.timers.clear();
  }
  retire(afterhours::EntityHelper::get_entities());
  retire(afterhours::ui::UICollectionHolder::get().collection.get_entities());
}

static bool focused_slider_claims_page_keys() {
  auto *ctx =
      afterhours::EntityHelper::get_singleton_cmp<UIContext<InputAction>>();
  if (!ctx)
    return false;
  auto focused = afterhours::ui::UICollectionHolder::getEntityForID(ctx->focus_id);
  return focused.valid() &&
         focused.asE().has<afterhours::ui::HasSliderState>() &&
         focused.asE().get<afterhours::ui::HasSliderState>().full_keyboard;
}

// A scrolling view clears last_action when it takes the key, and a focused
// slider that asked for the full keyboard pages its own value. Either
// claim beats gallery navigation.
static bool page_key_left_for_gallery(InputAction action) {
  auto *ctx = afterhours::EntityHelper::get_singleton_cmp<
      afterhours::ui::UIContext<InputAction>>();
  return !focused_slider_claims_page_keys() &&
         (!ctx || ctx->last_action == action);
}

// Configure UI validation for design rule enforcement
// Call this before running any screens
static void configure_validation() {
  auto &config =
      afterhours::ui::imm::UIStylingDefaults::get().get_validation_config_mut();
  config.mode = afterhours::ui::ValidationMode::Warn;
  config.enforce_screen_bounds = true;
  config.enforce_child_containment = true;
  config.enforce_contrast_ratio = true;
  config.enforce_min_font_size = true;
  config.enforce_zero_size_detection = true;
  config.enforce_absolute_margin_conflict = true;
  config.enforce_label_has_font = true;
  config.safe_area_margin = 16.0f;
  config.min_font_size = 12.0f;
  config.min_contrast_ratio = 4.5f;
  config.highlight_violations = true; // Draw red borders on violations
}

#ifdef AFTER_HOURS_ENABLE_MCP
#include "engine/input_injector.h"
#include <afterhours/src/plugins/mcp_server.h>
#include <sstream>

#ifdef AFTER_HOURS_ENABLE_MCP
extern bool g_mcp_mode;
extern int g_saved_stdout_fd;
#endif

namespace {

std::string dump_ui_tree() {
  return ui_tree_dump::build_all().dump(2);
}

std::vector<uint8_t> capture_screenshot_png() {
  auto capture = afterhours::capture_render_texture_png(mainRT.rt);
  if (!capture) return {};
  return std::move(capture->bytes);
}

void init_mcp() {
  if (!g_mcp_mode) {
    return;
  }

  afterhours::mcp::MCPConfig config;
  config.get_screen_size = []() {
    return std::make_pair(Settings::get().get_screen_width(),
                          Settings::get().get_screen_height());
  };
  config.capture_screenshot = capture_screenshot_png;
  config.mouse_move = [](int x, int y) {
    input_injector::set_mouse_position(x, y);
  };
  config.mouse_click = [](int x, int y, int /* button */) {
    RectangleType rect{static_cast<float>(x), static_cast<float>(y), 1.0f,
                           1.0f};
    input_injector::schedule_mouse_click_at(rect);
    input_injector::inject_scheduled_click();
  };
  config.key_down = [](int keycode) { input_injector::set_key_down(keycode); };
  config.key_up = [](int keycode) { input_injector::set_key_up(keycode); };
  config.dump_ui_tree = dump_ui_tree;

  afterhours::mcp::init(config, g_saved_stdout_fd);
}
} // namespace
#endif

bool running = true;
afterhours::RenderTarget mainRT;
afterhours::RenderTarget screenRT;
raylib::Font uiFont;

void game() {
  // Configure UI validation for design rule enforcement
  configure_validation();

  mainRT.ensure(Settings::get().get_screen_width(),
                  Settings::get().get_screen_height());
  screenRT.ensure(Settings::get().get_screen_width(),
                    Settings::get().get_screen_height());
  uiFont = afterhours::load_font_from_file(
      afterhours::files::get_resource_path("fonts", "AtkinsonHyperlegible-Regular.ttf")
          .string()
          .c_str(), 192);

  afterhours::SystemManager systems;

  {
    afterhours::window_manager::enforce_singletons(systems);
    afterhours::ui::enforce_singletons<InputAction>(systems);
    afterhours::layered_input<InputLayer>::enforce_singletons(systems);
    afterhours::toast::enforce_singletons(systems);
    afterhours::modal::enforce_singletons(systems);
  }

  TestSystem *test_system_ptr = nullptr;

  {
    afterhours::layered_input<InputLayer>::register_update_systems(systems);
    afterhours::window_manager::register_update_systems(systems);
    afterhours::toast::register_update_systems(systems);
    afterhours::toast::register_layout_systems<InputAction>(systems);
    afterhours::modal::register_update_systems<InputAction>(systems);
    afterhours::motion::register_update_systems(systems);
    afterhours::ui_motion::register_bridge<afterhours::ui::UIContext<InputAction>>();

    auto test_system = std::make_unique<TestSystem>();
    test_system_ptr = test_system.get();
    systems.register_update_system(std::move(test_system));
  }

  {
    systems.register_render_system(std::make_unique<BeginWorldRender>());
    systems.register_render_system(std::make_unique<RenderWorldPass>());
    afterhours::modal::register_render_systems<InputAction>(systems);
    afterhours::ui::register_batched_render_systems<InputAction>(
        systems, InputAction::ToggleUILayoutDebug);
    afterhours::ui::validation::register_render_overlay<InputAction>(systems);
    systems.register_render_system(std::make_unique<ApplyBlurPass>());
    systems.register_render_system(std::make_unique<EndWorldRender>());
    systems.register_render_system(
        std::make_unique<BeginPostProcessingRender>());
    systems.register_render_system(std::make_unique<RenderRenderTexture>());
    systems.register_render_system(std::make_unique<EndDrawing>());
  }

  afterhours::ui::validation::register_update_systems(systems);

  while (running && !afterhours::graphics::window_should_close()) {
    float dt = afterhours::graphics::get_frame_time();
    systems.run(dt);
#if AFTERHOURS_ENABLE_PROFILING
    afterhours::profiling::default_collector().end_frame();
#endif

    if (test_system_ptr && test_system_ptr->is_complete()) {
      std::string error = test_system_ptr->get_error();
      if (!error.empty()) {
        std::cout << "Test '" << test_system_ptr->get_test_name()
                  << "' failed: " << error << std::endl;
        running = false;
      } else {
        std::cout << "Test '" << test_system_ptr->get_test_name() << "' passed!"
                  << std::endl;
        running = false;
      }
    }
  }
}

void run_test(const std::string &test_name, bool slow_mode, bool hold_on_end) {
  configure_validation();

  TestRegistry &registry = TestRegistry::get();
  auto it = registry.tests.find(test_name);
  if (it == registry.tests.end()) {
    std::cout << "Test '" << test_name << "' not found" << std::endl;
    return;
  }

  test_input::slow_test_mode = slow_mode;
  test_input::test_mode = true;

  mainRT.ensure(Settings::get().get_screen_width(),
                  Settings::get().get_screen_height());
  screenRT.ensure(Settings::get().get_screen_width(),
                    Settings::get().get_screen_height());
  uiFont = afterhours::load_font_from_file(
      afterhours::files::get_resource_path("fonts", "AtkinsonHyperlegible-Regular.ttf")
          .string()
          .c_str(), 192);

  afterhours::SystemManager systems;

  {
    afterhours::window_manager::enforce_singletons(systems);
    afterhours::ui::enforce_singletons<InputAction>(systems);
    afterhours::layered_input<InputLayer>::enforce_singletons(systems);
    afterhours::toast::enforce_singletons(systems);
    afterhours::modal::enforce_singletons(systems);
  }

  TestSystem *test_system_ptr = nullptr;

  {
    afterhours::layered_input<InputLayer>::register_update_systems(systems);
    afterhours::window_manager::register_update_systems(systems);
    afterhours::toast::register_update_systems(systems);
    afterhours::toast::register_layout_systems<InputAction>(systems);
    afterhours::modal::register_update_systems<InputAction>(systems);
    afterhours::motion::register_update_systems(systems);
    afterhours::ui_motion::register_bridge<afterhours::ui::UIContext<InputAction>>();

    systems.register_update_system(std::make_unique<UpdateRenderTexture>());

    auto test_system = std::make_unique<TestSystem>();
    test_system_ptr = test_system.get();
    systems.register_update_system(std::move(test_system));

    // Register UI pre-update systems (clears, resets)
    afterhours::ui::register_before_ui_updates<InputAction>(systems);

    // Register the test UI so buttons exist when processed
    // Check if test name starts with a registered screen name
    // Use longest match to avoid "text" matching before "text_input"
    bool screen_found = false;
    std::string best_match;
    for (const auto &screen_name :
         ExampleScreenRegistry::get().get_screen_names()) {
      if (test_name.find(screen_name + "_") == 0 || test_name == screen_name) {
        if (screen_name.size() > best_match.size()) {
          best_match = screen_name;
        }
      }
    }
    if (!best_match.empty()) {
      auto screen = ExampleScreenRegistry::get().create_screen(best_match);
      if (screen) {
        // Set as current screen so ScreenSystem runs
        g_current_screen = screen.get();
        systems.register_update_system(std::move(screen));
        screen_found = true;
      }
    }

    if (!screen_found) {
      // Fall back to built-in test setups
      if (test_name == "tabbing") {
        systems.register_update_system(std::make_unique<SetupTabbingTest>());
      } else {
        systems.register_update_system(
            std::make_unique<SetupSimpleButtonTest>());
      }
    }

    // Register UI post-update systems (HandleClicks, HandleTabbing, layout,
    // etc.)
    afterhours::ui::register_after_ui_updates<InputAction>(systems);
  }

  {
    systems.register_render_system(std::make_unique<BeginWorldRender>());
    systems.register_render_system(std::make_unique<RenderWorldPass>());
    afterhours::modal::register_render_systems<InputAction>(systems);
    afterhours::ui::register_batched_render_systems<InputAction>(
        systems, InputAction::ToggleUILayoutDebug);
    afterhours::ui::validation::register_render_overlay<InputAction>(systems);
    systems.register_render_system(std::make_unique<ApplyBlurPass>());
    systems.register_render_system(std::make_unique<EndWorldRender>());
    systems.register_render_system(
        std::make_unique<BeginPostProcessingRender>());
    systems.register_render_system(std::make_unique<RenderRenderTexture>());

    systems.register_render_system(std::make_unique<RenderTestFeedback>());
    systems.register_render_system(std::make_unique<EndDrawing>());
  }

  afterhours::ui::validation::register_update_systems(systems);

  TestApp test = it->second();
  test_system_ptr->set_test(test_name, std::move(test));

  while (running && !afterhours::graphics::window_should_close()) {
    float dt = afterhours::graphics::get_frame_time();
    systems.run(dt);
#if AFTERHOURS_ENABLE_PROFILING
    afterhours::profiling::default_collector().end_frame();
#endif

    if (test_input::slow_test_mode) {
      std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }

    if (test_system_ptr && test_system_ptr->is_complete()) {
      std::string error = test_system_ptr->get_error();
      if (!error.empty()) {
        std::cout << "Test '" << test_system_ptr->get_test_name()
                  << "' failed: " << error << std::endl;
        if (!hold_on_end) {
          running = false;
        }
      } else {
        std::cout << "Test '" << test_system_ptr->get_test_name() << "' passed!"
                  << std::endl;
        if (!hold_on_end) {
          running = false;
        }
      }
      if (hold_on_end) {
        std::cout << "Test complete. Window will stay open. Press ESC to exit."
                  << std::endl;
      }
    }
  }
}

struct ScreenCyclerSystem : afterhours::System<> {
  afterhours::SystemBase *current_screen = nullptr;
  afterhours::SystemManager *systems_ptr = nullptr;
  std::function<bool()> navigation_open;

  bool should_run(float) const override {
    return !navigation_open || !navigation_open();
  }

  virtual void once(const float dt) override {
    if (!current_screen || !systems_ptr) {
      return;
    }
    current_screen->once(dt);
  }

  virtual void for_each(afterhours::Entity &entity, const float dt) override {
    if (!current_screen) {
      return;
    }
    current_screen->for_each(entity, dt);
  }

  virtual void for_each(const afterhours::Entity &entity,
                        const float dt) const override {
    if (!current_screen) {
      return;
    }
    current_screen->for_each(entity, dt);
  }

  virtual void for_each_derived(afterhours::Entity &entity,
                                const float dt) override {
    if (!current_screen) {
      return;
    }
    current_screen->for_each_derived(entity, dt);
  }

  virtual void for_each_derived(const afterhours::Entity &entity,
                                const float dt) const override {
    if (!current_screen) {
      return;
    }
    current_screen->for_each_derived(entity, dt);
  }

  virtual void after(const float dt) override {
    if (!current_screen) {
      return;
    }
    current_screen->after(dt);
  }
};

void run_screen_demo(const std::string &screen_name, bool /* hold_on_end */,
                     bool profile) {
  configure_validation();
  render_backend::draw_directly_to_window = true;
#ifdef AFTER_HOURS_ENABLE_MCP
  render_backend::draw_directly_to_window = !g_mcp_mode;
#endif

  mainRT.ensure(Settings::get().get_screen_width(),
                  Settings::get().get_screen_height());
  screenRT.ensure(Settings::get().get_screen_width(),
                    Settings::get().get_screen_height());

  uiFont = afterhours::load_font_from_file(
      afterhours::files::get_resource_path("fonts", "AtkinsonHyperlegible-Regular.ttf")
          .string()
          .c_str(), 192);

#ifdef AFTER_HOURS_ENABLE_MCP
  init_mcp();
#endif

  std::vector<std::string> screen_names =
      ExampleScreenRegistry::get().get_screen_names();
  if (screen_names.empty()) {
    std::cerr << "ERROR: No screens available" << std::endl;
    return;
  }

  int current_screen_index = 0;
  for (size_t i = 0; i < screen_names.size(); i++) {
    if (screen_names[i] == screen_name) {
      current_screen_index = static_cast<int>(i);
      break;
    }
  }

  afterhours::SystemManager systems;

  {
    afterhours::window_manager::enforce_singletons(systems);
    afterhours::ui::enforce_singletons<InputAction>(systems);
    afterhours::layered_input<InputLayer>::enforce_singletons(systems);
    afterhours::toast::enforce_singletons(systems);
    afterhours::modal::enforce_singletons(systems);
  }

  {
    if (!render_backend::draw_directly_to_window) {
      systems.register_update_system(std::make_unique<afterhours::window_manager::CollectCurrentResolution>());
    }
    install_time_of_day(systems);
    systems.register_update_system(std::make_unique<afterhours::window_manager::CollectAvailableResolutions>());
    systems.register_update_system(std::make_unique<UpdateRenderTexture>());
    afterhours::layered_input<InputLayer>::register_update_systems(systems);
    afterhours::toast::register_update_systems(systems);
    afterhours::toast::register_layout_systems<InputAction>(systems);
    afterhours::modal::register_update_systems<InputAction>(systems);
    afterhours::motion::register_update_systems(systems);
    afterhours::ui_motion::register_bridge<afterhours::ui::UIContext<InputAction>>();
  }

  {
    systems.register_render_system(std::make_unique<BeginWorldRender>());
    systems.register_render_system(std::make_unique<RenderWorldPass>());
    afterhours::modal::register_render_systems<InputAction>(systems);
    afterhours::ui::register_batched_render_systems<InputAction>(
        systems, InputAction::ToggleUILayoutDebug);
    afterhours::ui::validation::register_render_overlay<InputAction>(systems);
    systems.register_render_system(std::make_unique<ApplyBlurPass>());
    systems.register_render_system(std::make_unique<EndWorldRender>());
    systems.register_render_system(
        std::make_unique<BeginPostProcessingRender>());
    systems.register_render_system(std::make_unique<RenderRenderTexture>());
    systems.register_render_system(std::make_unique<RenderScreenHUD>());
    systems.register_render_system(std::make_unique<EndDrawing>());
  }

  // Initialize HUD state
  ScreenHUDState::total_screens = static_cast<int>(screen_names.size());

  std::unique_ptr<afterhours::SystemBase> current_screen_system;
  std::unique_ptr<ScreenCyclerSystem> cycler_system =
      std::make_unique<ScreenCyclerSystem>();
  cycler_system->systems_ptr = &systems;
  ScreenCyclerSystem *cycler_ptr = cycler_system.get();

  auto load_screen = [&](int index) {
    if (index < 0 || index >= static_cast<int>(screen_names.size())) {
      return;
    }

    // Reset the UIContext focus state and mark old UI as not rendered
    // This prevents tabbing/clicking on elements from old screens
    auto *ui_context = afterhours::EntityHelper::get_singleton_cmp<
        afterhours::ui::UIContext<InputAction>>();
    if (ui_context) {
      ui_context->reset();
      restore_ui_styling_defaults();
    }

    // Mark all UI entities as not rendered to prevent input handling
    retire_old_screen_ui();

    std::string new_screen_name = screen_names[index];
    current_screen_system =
        ExampleScreenRegistry::get().create_screen(new_screen_name);
    if (!current_screen_system) {
      std::cerr << "ERROR: Failed to create screen: " << new_screen_name
                << std::endl;
      return;
    }
    cycler_ptr->current_screen = current_screen_system.get();
    g_current_screen = current_screen_system.get();

    // Update HUD state
    ScreenHUDState::current_screen_name = new_screen_name;
    ScreenHUDState::current_screen_description =
        ExampleScreenRegistry::get().get_screen_description(new_screen_name);
    ScreenHUDState::current_index = index;

#ifdef AFTER_HOURS_ENABLE_MCP
    if (g_mcp_mode) {
      std::cerr << "Switched to screen: " << new_screen_name << std::endl;
    } else {
      std::cout << "Switched to screen: " << new_screen_name << std::endl;
    }
#else
    std::cout << "Switched to screen: " << new_screen_name << std::endl;
#endif
  };

  auto profiler_system = std::make_unique<ProfilerOverlay>(profile);
  ProfilerOverlay *profiler = profiler_system.get();
  auto navigator_system = std::make_unique<ScreenNavigator>();
  ScreenNavigator *navigator = navigator_system.get();
  navigator->build_rows(screen_names);
  profiler->navigation_open = [navigator] { return navigator->visible; };
  navigator->show_launcher = true;
  profiler->show_launcher = true;
  cycler_ptr->navigation_open = [navigator] { return navigator->visible; };
  navigator->on_pick = [&](int index) {
    current_screen_index = index;
    load_screen(current_screen_index);
  };

  {
    afterhours::ui::register_before_ui_updates<InputAction>(systems);

    load_screen(current_screen_index);
    if (!current_screen_system) {
      std::cerr << "ERROR: Failed to create initial screen: " << screen_name
                << std::endl;
      return;
    }
    systems.register_update_system(std::move(cycler_system));
    // After the screen, so the sidebar builds over whatever it drew.
    systems.register_update_system(std::move(navigator_system));
    systems.register_update_system(std::move(profiler_system));

    afterhours::ui::register_after_ui_updates<InputAction>(systems);
  }

  afterhours::ui::validation::register_update_systems(systems);

  while (running && !afterhours::graphics::window_should_close()) {
#ifdef AFTER_HOURS_ENABLE_MCP
    if (g_mcp_mode) {
      // Process any pending input injections BEFORE systems run
      input_injector::update_key_hold(afterhours::graphics::get_frame_time());

      // Check if exit was requested via MCP
      if (afterhours::mcp::exit_requested()) {
        running = false;
        break;
      }
    }
#endif

    // Escape closes the window unless a modal, screen navigator, or
    // temporary layer (open dropdown/menu/focused text input) is active.
    const bool escape_pressed = !g_mcp_mode && afterhours::input::is_key_pressed(raylib::KEY_ESCAPE);
    bool escape_claimed = navigator->visible || afterhours::modal::is_active();
    if (escape_pressed && !escape_claimed) {
      if (auto *ui_ctx = afterhours::EntityHelper::get_singleton_cmp<UIContext<InputAction>>()) {
        for (afterhours::EntityID cur = ui_ctx->focus_id, depth = 0;
             depth < 64 && cur >= 0 && cur != ui_ctx->ROOT; ++depth) {
          auto opt = afterhours::ui::UICollectionHolder::getEntityForID(cur);
          if (!opt.valid()) break;
          afterhours::Entity &e = opt.asE();
          if (e.get_or_default(&afterhours::ui::imm::HasMenuState::was_open_last_frame, false) ||
              e.get_or_default(&afterhours::ui::HasDropdownState::was_open_last_frame, false) ||
              e.get_or_default(&afterhours::text_input::HasTextInputState::escape_blurs, false)) {
            escape_claimed = true;
            break;
          }
          if (!e.has<afterhours::ui::UIComponent>()) break;
          cur = e.get<afterhours::ui::UIComponent>().parent;
        }
      }
      if (!escape_claimed) {
        running = false;
        break;
      }
    }

    // Backtick, out of the way of the filter box and of widget tabbing.
    if (!afterhours::modal::is_active() && afterhours::input::is_key_pressed(raylib::KEY_GRAVE)) {
      if (navigator->visible) navigator->visible = false;
      else navigator->open();
    }
    navigator->current_index = current_screen_index;

    float dt = afterhours::graphics::get_frame_time();
    systems.run(dt);
#if AFTERHOURS_ENABLE_PROFILING
    afterhours::profiling::default_collector().end_frame();
#endif

    // After systems: scrolling views and sliders get first claim on Page keys.
    if (!navigator->visible && !afterhours::modal::is_active()) {
      const bool next =
          (afterhours::input::is_key_pressed(raylib::KEY_PAGE_DOWN) &&
           page_key_left_for_gallery(InputAction::ScrollPageDown)) ||
          afterhours::input::is_key_pressed(raylib::KEY_PERIOD);
      const bool prev =
          !next && ((afterhours::input::is_key_pressed(raylib::KEY_PAGE_UP) &&
                     page_key_left_for_gallery(InputAction::ScrollPageUp)) ||
                    afterhours::input::is_key_pressed(raylib::KEY_COMMA));
      if (next || prev) {
        const int count = static_cast<int>(screen_names.size());
        current_screen_index =
            (current_screen_index + (next ? 1 : count - 1)) % count;
        load_screen(current_screen_index);
      }
    }

#ifdef AFTER_HOURS_ENABLE_MCP
    if (g_mcp_mode) {
      // Release click state AFTER systems processed it
      input_injector::release_scheduled_click();
      input_injector::reset_frame();

      // Process MCP commands AFTER rendering so screenshots capture the current
      // frame New clicks scheduled here will be processed in the NEXT frame
      afterhours::mcp::update();
    }
#endif
  }

#ifdef AFTER_HOURS_ENABLE_MCP
  if (g_mcp_mode) {
    afterhours::mcp::shutdown();
  }
#endif
}

int run_e2e_tests(const e2e::E2EArgs &args,
                  afterhours::testing::E2ERunner &runner, bool profile) {
  afterhours::clipboard::MemoryProvider clipboard_provider;
  std::optional<afterhours::clipboard::ScopedProvider> clipboard_scope;
  if (afterhours::graphics::is_headless()) clipboard_scope.emplace(clipboard_provider);
  configure_validation();

  // Set global update-baselines flag
  screenshot_validation::set_update_baselines(args.update_baselines);
  if (screenshot_validation::is_update_baselines()) {
    log_info("[E2E] Running in update-baselines mode - screenshots will be "
             "saved as new baselines");
  }

  if (args.quiet) {
    set_runtime_log_level(LogLevel::LOG_NOTHING);
  }

  // Enable test mode for both test_input systems
  test_input::test_mode = true;
  afterhours::testing::test_input::detail::test_mode = true;

  // Initialize render textures
  if (afterhours::graphics::is_headless()) {
    // In headless mode, use the graphics backend's render texture
    mainRT = afterhours::RenderTarget::borrow(
        afterhours::graphics::get_render_texture());
    screenRT.ensure(Settings::get().get_screen_width(),
                    Settings::get().get_screen_height());
    // Skip uiFont loading - not needed in headless mode (HUD skips rendering)
  } else {
    mainRT.ensure(Settings::get().get_screen_width(),
                  Settings::get().get_screen_height());
    screenRT.ensure(Settings::get().get_screen_width(),
                    Settings::get().get_screen_height());
    uiFont = afterhours::load_font_from_file(
        afterhours::files::get_resource_path("fonts", "AtkinsonHyperlegible-Regular.ttf")
            .string()
            .c_str(), 192);
  }

  std::vector<std::string> screen_names =
      ExampleScreenRegistry::get().get_screen_names();
  if (screen_names.empty()) {
    std::cerr << "ERROR: No screens available for E2E testing" << std::endl;
    return 1;
  }

  int current_screen_index = 0;

  afterhours::SystemManager systems;

  {
    afterhours::window_manager::enforce_singletons(systems);
    afterhours::ui::enforce_singletons<InputAction>(systems);
    afterhours::layered_input<InputLayer>::enforce_singletons(systems);
    afterhours::toast::enforce_singletons(systems);
    afterhours::modal::enforce_singletons(systems);
  }

  {
    afterhours::layered_input<InputLayer>::register_update_systems(systems);
    // Skip CollectCurrentResolution in headless mode — Raylib's
    // GetRenderWidth() returns 0 without a window, which overwrites
    // the correct resolution set by make_singleton().
    if (!afterhours::graphics::is_headless()) {
      afterhours::window_manager::register_update_systems(systems);
    }
    afterhours::toast::register_update_systems(systems);
    afterhours::toast::register_layout_systems<InputAction>(systems);
    afterhours::modal::register_update_systems<InputAction>(systems);
    afterhours::motion::register_update_systems(systems);
    afterhours::ui_motion::register_bridge<afterhours::ui::UIContext<InputAction>>();
    install_time_of_day(systems);
    systems.register_update_system(std::make_unique<UpdateRenderTexture>());
  }

  {
    systems.register_render_system(std::make_unique<BeginWorldRender>());
    systems.register_render_system(std::make_unique<RenderWorldPass>());
    afterhours::modal::register_render_systems<InputAction>(systems);
    afterhours::ui::register_batched_render_systems<InputAction>(
        systems, InputAction::ToggleUILayoutDebug);
    afterhours::ui::validation::register_render_overlay<InputAction>(systems);
    systems.register_render_system(std::make_unique<ApplyBlurPass>());
    systems.register_render_system(std::make_unique<EndWorldRender>());
    systems.register_render_system(
        std::make_unique<BeginPostProcessingRender>());
    systems.register_render_system(std::make_unique<RenderRenderTexture>());
    systems.register_render_system(std::make_unique<RenderScreenHUD>());
    systems.register_render_system(std::make_unique<EndDrawing>());
  }

  // Initialize HUD state
  ScreenHUDState::total_screens = static_cast<int>(screen_names.size());

  std::unique_ptr<afterhours::SystemBase> current_screen_system;
  std::unique_ptr<ScreenCyclerSystem> cycler_system =
      std::make_unique<ScreenCyclerSystem>();
  cycler_system->systems_ptr = &systems;
  ScreenCyclerSystem *cycler_ptr = cycler_system.get();

  auto load_screen = [&](int index) {
    if (index < 0 || index >= static_cast<int>(screen_names.size())) {
      return;
    }

    auto *ui_context = afterhours::EntityHelper::get_singleton_cmp<
        afterhours::ui::UIContext<InputAction>>();
    if (ui_context) {
      ui_context->reset();
      ui_context->has_interacted = false;
      restore_ui_styling_defaults();
    }

    retire_old_screen_ui();

    std::string new_screen_name = screen_names[index];
    current_screen_system =
        ExampleScreenRegistry::get().create_screen(new_screen_name);
    if (!current_screen_system) {
      std::cerr << "ERROR: Failed to create screen: " << new_screen_name
                << std::endl;
      return;
    }
    cycler_ptr->current_screen = current_screen_system.get();
    g_current_screen = current_screen_system.get();

    ScreenHUDState::current_screen_name = new_screen_name;
    ScreenHUDState::current_screen_description =
        ExampleScreenRegistry::get().get_screen_description(new_screen_name);
    ScreenHUDState::current_index = index;

    if (!args.quiet) {
      std::cout << "[E2E] Loaded screen: " << new_screen_name << std::endl;
    }
  };

  auto profiler_system = std::make_unique<ProfilerOverlay>(profile);
  ProfilerOverlay *profiler = profiler_system.get();
  auto navigator_system = std::make_unique<ScreenNavigator>();
  ScreenNavigator *navigator = navigator_system.get();
  navigator->build_rows(screen_names);
  profiler->navigation_open = [navigator] { return navigator->visible; };
  cycler_ptr->navigation_open = [navigator] { return navigator->visible; };
  navigator->on_pick = [&](int index) {
    current_screen_index = index;
    load_screen(index);
  };

  {
    afterhours::ui::register_before_ui_updates<InputAction>(systems);

    load_screen(current_screen_index);
    if (!current_screen_system) {
      std::cerr << "ERROR: Failed to create initial screen" << std::endl;
      return 1;
    }
    systems.register_update_system(std::move(cycler_system));
    systems.register_update_system(std::move(navigator_system));
    systems.register_update_system(std::move(profiler_system));

    afterhours::ui::register_after_ui_updates<InputAction>(systems);
  }

  // The size every script starts at. A script that resizes and does not
  // resize back otherwise hands its last size to every script after it, which
  // changes what fits on screen and so what counts as visible.
  const auto base_rez = afterhours::window_manager::fetch_current_resolution();

  // Reset callback for per-script cleanup
  auto reset_fn = [base_rez, navigator, profiler, profile, &clipboard_provider]() {
    clipboard_provider.reset();
    profiler->visible = false;
    profiler->show_launcher = profile;
    profiler->state = {};
    profiler->browser_was_open = false;
    profiler->refresh_rate_index = 0;
    navigator->visible = false;
    afterhours::profiling::default_collector().stop();
    afterhours::profiling::default_collector().reset();
    if (profile) afterhours::profiling::default_collector().start();
    // Clear input + visible text
    afterhours::testing::test_input::reset_all();
    afterhours::testing::VisibleTextRegistry::instance().clear();

    // Mirror what the `resize` command writes, since set_window_size alone is
    // a no-op headless and the singleton is what layout actually reads.
    auto *pcr = afterhours::EntityHelper::get_singleton_cmp<
        afterhours::window_manager::ProvidesCurrentResolution>();
    if (pcr) {
      pcr->current_resolution = base_rez;
      pcr->should_refetch = false;
    }
    afterhours::window_manager::set_window_size(base_rez.width,
                                                base_rez.height);

    // Reset UI focus state (also clears input_gates)
    auto *ui_context = afterhours::EntityHelper::get_singleton_cmp<
        afterhours::ui::UIContext<InputAction>>();
    if (ui_context) {
      ui_context->reset();
      ui_context->has_interacted = false;
      restore_ui_styling_defaults();
    }

    // Clear modal stack so stale modals don't block input in subsequent tests
    auto *modal_root = afterhours::EntityHelper::get_singleton_cmp<
        afterhours::modal::ModalRoot>();
    if (modal_root) {
      modal_root->modal_stack.clear();
    }
  };

  // Register E2E command handlers
  afterhours::testing::register_builtin_handlers(systems);
  afterhours::testing::audio_commands::register_audio_commands(systems);
  afterhours::testing::time_of_day_commands::register_time_of_day_commands(
      systems);
  afterhours::testing::ui_commands::register_ui_commands<InputAction>(
      systems, [](const std::string &name, const std::string &xml) {
        std::string path = "/tmp/e2e_dump_" + name + ".xml";
        std::ofstream out(path);
        out << xml;
        log_info("[E2E] UI dump written: {}", path);
      });
  systems.register_update_system(
      std::make_unique<afterhours::testing::HandleResetTestStateCommand>(
          reset_fn));
  runner.set_reset_callback(reset_fn);

  // Register 'action' command for semantic UI actions (WidgetNext, etc.)
  struct HandleActionCommand
      : afterhours::System<afterhours::testing::PendingE2ECommand> {
    void for_each_with(afterhours::Entity &,
                       afterhours::testing::PendingE2ECommand &cmd,
                       float) override {
      if (cmd.is_consumed() || !cmd.is("action"))
        return;
      if (!cmd.has_args(1)) {
        cmd.fail("action requires action name");
        return;
      }

      auto *ctx = afterhours::EntityHelper::get_singleton_cmp<
          afterhours::ui::UIContext<InputAction>>();
      if (!ctx) {
        cmd.fail("UIContext not found");
        return;
      }

      auto action = magic_enum::enum_cast<InputAction>(cmd.arg(0));
      if (!action) {
        cmd.fail("Unknown action: " + cmd.arg(0));
        return;
      }

      ctx->last_action = *action;
      cmd.consume();
    }
  };
  systems.register_update_system(std::make_unique<HandleActionCommand>());

  // Register 'focus_element' command to focus UI element by debug_name
  struct HandleFocusElementCommand
      : afterhours::System<afterhours::testing::PendingE2ECommand> {
    void for_each_with(afterhours::Entity &,
                       afterhours::testing::PendingE2ECommand &cmd,
                       float) override {
      if (cmd.is_consumed() || !cmd.is("focus_element"))
        return;
      if (!cmd.has_args(1)) {
        cmd.fail("focus_element requires element debug_name");
        return;
      }

      auto *ctx = afterhours::EntityHelper::get_singleton_cmp<
          afterhours::ui::UIContext<InputAction>>();
      if (!ctx) {
        cmd.fail("UIContext not found");
        return;
      }

      const std::string &target_name = cmd.arg(0);

      // Search for entity with matching debug_name in UI collection
      auto &ui_coll = afterhours::ui::UICollectionHolder::get().collection;
      ui_coll.merge_entity_arrays();
      auto opt =
          afterhours::EntityQuery(ui_coll, {.ignore_temp_warning = true})
              .whereComponentAndLambda<afterhours::ui::UIComponentDebug>(
                  [&](const afterhours::ui::UIComponentDebug &d) {
                    return d.name() == target_name;
                  })
              .gen_first();

      if (!opt) {
        cmd.fail("Element not found: " + target_name);
        return;
      }

      afterhours::Entity &target = opt.asE();
      int focus_target_id = target.id;

      // For text_input components, the HasTextInputState is on the parent
      // but focus should go to a child field entity. Check if this entity
      // has UIComponent with children and find the focusable field.
      if (target.has<afterhours::ui::UIComponent>()) {
        auto &ui_cmp = target.get<afterhours::ui::UIComponent>();
        // Look for a child entity that's in the focus cluster (the field)
        // Use the LAST matching child since text_input puts field after label
        for (int child_id : ui_cmp.children) {
          auto child_opt =
              afterhours::ui::UICollectionHolder::getEntityForID(child_id);
          if (child_opt.valid() &&
              child_opt.asE().has<afterhours::ui::InFocusCluster>()) {
            focus_target_id = child_id; // Keep updating to get the LAST one
          }
        }
      }

      // Clear any pending input before switching focus
      afterhours::testing::test_input::clear_queue();
      ctx->set_focus(focus_target_id);

      cmd.consume();
    }
  };
  systems.register_update_system(std::make_unique<HandleFocusElementCommand>());

  // Register goto_screen command with callback
  auto goto_screen_cmd =
      std::make_unique<e2e_commands::HandleGotoScreenCommand>();
  const auto goto_named_screen = [&](const std::string &name) {
    for (int i = 0; i < static_cast<int>(screen_names.size()); i++) {
      if (screen_names[i] == name) {
        current_screen_index = i;
        load_screen(i);
        return;
      }
    }
    log_error("[E2E] Screen not found: {}", name);
  };
  goto_screen_cmd->goto_screen_fn = goto_named_screen;
  systems.register_update_system(std::move(goto_screen_cmd));
  auto check_all_cmd =
      std::make_unique<e2e_commands::HandleCheckAllScreensCommand>();
  check_all_cmd->goto_screen_fn = goto_named_screen;
  systems.register_update_system(std::move(check_all_cmd));

  // Register next_screen and prev_screen commands
  systems.register_update_system(
      std::make_unique<e2e_commands::HandleNextScreenCommand>());
  systems.register_update_system(
      std::make_unique<e2e_commands::HandlePrevScreenCommand>());

  // Register screenshot command
  systems.register_update_system(
      std::make_unique<afterhours::testing::HandleScreenshotCommand>(
          [](const std::string &name) {
            std::string path = "/tmp/e2e_screenshot_" + name + ".png";
            if (!screenshot_validation::save_screenshot_to(path)) return;
            log_info("[E2E] Screenshot saved: {}", path);
          }));

  // Register validate_screen command for visual regression testing
  systems.register_update_system(
      std::make_unique<e2e_commands::HandleValidateScreenCommand>(
          screenshot_validation::validate_screen_against_baseline));

  // Register reset_test_state command to clear UI between scripts
  systems.register_update_system(
      std::make_unique<afterhours::testing::HandleResetTestStateCommand>(
          []() { reset_e2e_state(); }));

  focus_audit::register_systems(systems);
  afterhours::testing::register_unknown_handler(systems);
  afterhours::testing::register_cleanup(systems);

  afterhours::ui::validation::register_update_systems(systems);

  // Main E2E loop
  // In headless mode, skip WindowShouldClose check (no window exists)
  auto should_continue = []() {
    if (afterhours::graphics::is_headless()) {
      return running;
    }
    return running && !afterhours::graphics::window_should_close();
  };

  while (should_continue() && !runner.is_finished()) {
    // Use graphics API for delta time in headless mode, raylib otherwise
    float dt = afterhours::graphics::is_headless()
                   ? afterhours::graphics::get_delta_time()
                   : afterhours::graphics::get_frame_time();

    // Advance E2E runner (dispatches commands)
    runner.tick(dt);

    // Run game systems (input, UI, rendering, E2E command handlers)
    // Note: E2E handlers (update) run first, then rendering populates registry
    // The visible text registry accumulates text from render; expect_text
    // checks in the next frame after rendering has populated it
    navigator->current_index = current_screen_index;
    systems.run(dt);
#if AFTERHOURS_ENABLE_PROFILING
    afterhours::profiling::default_collector().end_frame();
#endif

    // Fail fast on first error (single-script mode) or skip to next script
    // (batch mode)
    if (afterhours::testing::get_command_error_count() > 0) {
      if (runner.is_batch_mode()) {
        runner.skip_current_script();
        afterhours::testing::reset_command_error_count();
      } else {
        log_warn("Stopping test early due to error");
        break;
      }
    }

    // Screen navigation via test input (AFTER E2E commands are processed)
    // Check the afterhours input_injector since E2E handlers use that
    namespace ah_input = afterhours::testing::input_injector;
    if (!navigator->visible && !afterhours::modal::is_active()) {
      const bool page_down =
          ah_input::consume_press(afterhours::keys::PAGE_DOWN) &&
          page_key_left_for_gallery(InputAction::ScrollPageDown);
      const bool page_up =
          ah_input::consume_press(afterhours::keys::PAGE_UP) &&
          page_key_left_for_gallery(InputAction::ScrollPageUp);
      // Page presses are consumed either way; only an untaken one cycles.
      const bool next =
          page_down || ah_input::consume_press(afterhours::keys::PERIOD);
      const bool prev =
          !next && (page_up || ah_input::consume_press(afterhours::keys::COMMA));
      if (next || prev) {
        const int count = static_cast<int>(screen_names.size());
        current_screen_index =
            (current_screen_index + (next ? 1 : count - 1)) % count;
        load_screen(current_screen_index);
      }
    }

    if (!afterhours::modal::is_active() && ah_input::consume_press(afterhours::keys::GRAVE)) {
      if (navigator->visible) navigator->visible = false;
      else navigator->open();
    }

    // Reset test input state for next frame
    afterhours::testing::test_input::reset_frame();
  }

  if (args.quiet) {
    reset_runtime_log_level();
    if (runner.has_failed()) {
      set_runtime_log_level(LogLevel::LOG_WARN);
      std::cout << "E2E FAILED\n";
      runner.print_results();
      reset_runtime_log_level();
    } else {
      const int total = args.script_path.empty()
                            ? e2e::count_e2e_scripts(args.script_dir)
                            : 1;
      std::cout << "E2E passed " << total << "/" << total << "\n";
    }
  } else {
    runner.print_results();
  }
  Settings::get().write_save_file();

  return runner.has_failed() ? 1 : 0;
}

void reset_e2e_state() {
  // Reset UI focus/input state and clear UI entities between scripts.
  if (auto *ui_context = afterhours::EntityHelper::get_singleton_cmp<
          afterhours::ui::UIContext<InputAction>>()) {
    ui_context->reset();
    ui_context->has_interacted = false;
    restore_ui_styling_defaults();
  }

  // Clear modal stack so stale modals don't block input
  if (auto *modal_root = afterhours::EntityHelper::get_singleton_cmp<
          afterhours::modal::ModalRoot>()) {
    modal_root->modal_stack.clear();
  }

  // Clear text registry and input queues
  afterhours::testing::VisibleTextRegistry::instance().clear();
  afterhours::testing::test_input::clear_queue();
  afterhours::testing::test_input::reset_frame();
  afterhours::testing::input_injector::reset_frame();

  // Mark all UI entities as not rendered to avoid stale focus/click handling.
  for (const auto &e : afterhours::EntityHelper::get_entities()) {
    if (!e)
      continue;
    if (e->has<afterhours::ui::UIComponent>()) {
      e->get<afterhours::ui::UIComponent>().was_rendered_to_screen = false;
    }
  }
  for (const auto &e :
       afterhours::ui::UICollectionHolder::get().collection.get_entities()) {
    if (!e)
      continue;
    if (e->has<afterhours::ui::UIComponent>()) {
      e->get<afterhours::ui::UIComponent>().was_rendered_to_screen = false;
    }
  }

  // Wipe UI component entities between scripts to avoid state leakage.
  for (const auto &e : afterhours::EntityHelper::get_entities()) {
    if (!e)
      continue;
    if (e->has<afterhours::ui::UIComponent>()) {
      e->cleanup = true;
    }
  }
  afterhours::EntityHelper::cleanup();

  // Also wipe non-permanent UI collection entities.
  for (const auto &e :
       afterhours::ui::UICollectionHolder::get().collection.get_entities()) {
    if (!e)
      continue;
    if (e->has<afterhours::ui::UIComponent>()) {
      e->cleanup = true;
    }
  }
  afterhours::ui::UICollectionHolder::get().collection.cleanup();
}
