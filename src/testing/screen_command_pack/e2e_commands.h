// App-specific E2E Command Handlers
// Screen navigation commands specific to this application
#pragma once

#include "../../settings.h"
#include "../../systems/ExampleScreenRegistry.h"

#include <afterhours/src/plugins/e2e_testing/e2e_testing.h>

namespace e2e_commands {

using namespace afterhours;

// Handle 'open_screen screen_name' - navigates to a specific screen
template <typename ScreenManager>
struct HandleOpenScreenCommand : System<testing::PendingE2ECommand> {
  ScreenManager *screen_manager = nullptr;

  virtual void for_each_with(Entity &, testing::PendingE2ECommand &cmd,
                             float) override {
    if (cmd.is_consumed() || !cmd.is("open_screen"))
      return;
    if (!cmd.has_args(1)) {
      cmd.fail("open_screen requires screen name");
      return;
    }
    if (!screen_manager) {
      cmd.fail("screen_manager not set");
      return;
    }

    // Try to find and open the screen by name
    const auto &name = cmd.arg(0);
    if (screen_manager->open_screen(name)) {
      cmd.consume();
    } else {
      cmd.fail("Screen not found: " + name);
    }
  }
};

// Handle 'next_screen' - goes to next screen in showcase
struct HandleNextScreenCommand : System<testing::PendingE2ECommand> {
  virtual void for_each_with(Entity &, testing::PendingE2ECommand &cmd,
                             float) override {
    if (cmd.is_consumed() || !cmd.is("next_screen"))
      return;

    testing::test_input::push_key(keys::PAGE_DOWN);
    cmd.consume();
  }
};

// Handle 'prev_screen' - goes to previous screen in showcase
struct HandlePrevScreenCommand : System<testing::PendingE2ECommand> {
  virtual void for_each_with(Entity &, testing::PendingE2ECommand &cmd,
                             float) override {
    if (cmd.is_consumed() || !cmd.is("prev_screen"))
      return;

    testing::test_input::push_key(keys::PAGE_UP);
    cmd.consume();
  }
};

// Handle 'goto_screen screen_name' - navigates to a specific screen by name
struct HandleGotoScreenCommand : System<testing::PendingE2ECommand> {
  std::function<void(const std::string &)> goto_screen_fn;

  virtual void for_each_with(Entity &, testing::PendingE2ECommand &cmd,
                             float) override {
    if (cmd.is_consumed() || !cmd.is("goto_screen"))
      return;
    if (!cmd.has_args(1)) {
      cmd.fail("goto_screen requires screen name");
      return;
    }
    if (!goto_screen_fn) {
      cmd.fail("goto_screen callback not set");
      return;
    }

    goto_screen_fn(cmd.arg(0));
    cmd.consume();
  }
};

// Handle 'check_all_screens' -- visit every registered screen and fail
// with the names of any that render nothing.
//
// This replaces a hand-written list in 99_check_all_screens.e2e, which
// only ever covered 81 of 175 screens and needed two lines added for
// every new one. The registry already drives the navigator, the tree
// categories and the screenshot baselines, so coverage shouldn't be the
// one place an author has to remember.
//
// Per-screen attribution is the point. A sweep that just says "something
// broke" is worse to debug than the list it replaced, so failures name
// the screen and progress reports where the sweep has got to. What this
// deliberately doesn't do is containment or geometry: the design scripts
// carry exact assertions at each size, and generating those away would
// be a coverage trade rather than a saving.
struct HandleCheckAllScreensCommand : System<testing::PendingE2ECommand> {
  std::function<void(const std::string &)> goto_screen_fn;
  // Frames to let a screen build, lay out and render before judging it.
  static constexpr int SETTLE_FRAMES = 4;

  virtual void for_each_with(Entity &, testing::PendingE2ECommand &cmd,
                             float) override {
    if (cmd.is_consumed() || !cmd.is("check_all_screens"))
      return;
    if (!goto_screen_fn) {
      cmd.fail("check_all_screens callback not set");
      return;
    }
    if (cmd.start_running(300.f)) {
      // Optional shard: `check_all_screens 1 4` visits the first quarter.
      // 176 screens in one script outlives the runner's 30s budget, the
      // same reason the containment scripts are split four ways.
      const auto all = ExampleScreenRegistry::get().get_screen_names();
      const int shards = cmd.has_args(2) ? std::max(1, cmd.arg_as<int>(1)) : 1;
      const int shard =
          cmd.has_args(2) ? std::clamp(cmd.arg_as<int>(0), 1, shards) : 1;
      const size_t per = (all.size() + shards - 1) / shards;
      const size_t first = static_cast<size_t>(shard - 1) * per;
      names_.assign(all.begin() + std::min(first, all.size()),
                    all.begin() + std::min(first + per, all.size()));
      index_ = 0;
      frames_ = 0;
      blank_.clear();
      if (names_.empty()) {
        cmd.fail("check_all_screens: the registry has no screens");
        return;
      }
      goto_screen_fn(names_[0]);
      return;
    }
    if (++frames_ < SETTLE_FRAMES)
      return;
    frames_ = 0;
    if (rendered_count() == 0)
      blank_.push_back(names_[index_]);
    ++index_;
    cmd.report_progress(std::to_string(index_) + " of " +
                        std::to_string(names_.size()) + " screens");
    if (index_ < names_.size()) {
      goto_screen_fn(names_[index_]);
      return;
    }
    if (!blank_.empty()) {
      std::string list;
      for (const auto &name : blank_)
        list += (list.empty() ? "" : ", ") + name;
      cmd.fail(std::to_string(blank_.size()) + " of " +
               std::to_string(names_.size()) +
               " screens rendered nothing: " + list);
      return;
    }
    log_info("[E2E] check_all_screens visited {} screens", names_.size());
    cmd.consume();
  }

private:
  static size_t rendered_count() {
    auto &collection = ui::UICollectionHolder::get().collection;
    size_t count = 0;
    for (Entity &entity :
         EntityQuery(collection).whereHasComponent<ui::UIComponent>().gen())
      if (entity.get<ui::UIComponent>().was_rendered_to_screen)
        ++count;
    return count;
  }

  std::vector<std::string> names_;
  std::vector<std::string> blank_;
  size_t index_ = 0;
  int frames_ = 0;
};

// Handle 'validate_screen name' - screenshots and validates against baseline
// Fails if the screenshot differs from baseline by more than 1%
struct HandleValidateScreenCommand : System<testing::PendingE2ECommand> {
  using ValidateFn = std::function<bool(const std::string &)>;

  explicit HandleValidateScreenCommand(ValidateFn fn)
      : validate_fn_(std::move(fn)) {}

  virtual void for_each_with(Entity &, testing::PendingE2ECommand &cmd,
                             float) override {
    if (cmd.is_consumed() || !cmd.is("validate_screen"))
      return;
    if (!cmd.has_args(1)) {
      cmd.fail("validate_screen requires screen name");
      return;
    }
    if (!validate_fn_) {
      cmd.fail("validate_screen callback not set");
      return;
    }

    if (!validate_fn_(cmd.arg(0))) {
      cmd.fail("Screenshot differs from baseline by more than 1%: " +
               cmd.arg(0));
      return;
    }
    cmd.consume();
  }

private:
  ValidateFn validate_fn_;
};

// Handle 'resize w h' — extend vendor resize to also update game Settings
struct HandleResizeWithSettingsCommand : System<testing::PendingE2ECommand> {
  virtual void for_each_with(Entity &, testing::PendingE2ECommand &cmd,
                             float) override {
    if (cmd.is_consumed() || !cmd.is("resize"))
      return;
    if (!cmd.has_args(2)) {
      // Let the vendor handler report the error
      return;
    }

    int w = cmd.arg_as<int>(0);
    int h = cmd.arg_as<int>(1);
    if (w > 0 && h > 0) {
      Settings::get().update_resolution(
          afterhours::window_manager::Resolution{.width = w, .height = h});
    }
    // Don't consume — let the vendor HandleResizeCommand do the ECS update
  }
};

// Register app-specific commands
template <typename ScreenManager>
inline void register_app_commands(SystemManager &sm) {
  // App-level resize hook runs before vendor handler to sync Settings
  sm.register_update_system(
      std::make_unique<HandleResizeWithSettingsCommand>());
  sm.register_update_system(std::make_unique<HandleNextScreenCommand>());
  sm.register_update_system(std::make_unique<HandlePrevScreenCommand>());
}

} // namespace e2e_commands
