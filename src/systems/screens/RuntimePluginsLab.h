#pragma once

#include "../../external.h"
#include "../../input_mapping.h"
#include "../../theme_presets.h"
#include "../ExampleScreenRegistry.h"
#include <afterhours/ah.h>
#include <afterhours/src/plugins/asset_pack.h>
#include <afterhours/src/plugins/deterministic_clock.h>
#include <afterhours/src/plugins/lambda_system.h>
#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <format>
#include <memory>
#include <string>
#include <utility>
#include <vector>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// The small runtime plugins that don't need a screen each:
// deterministic_clock, lambda_system and asset_pack. The e2e
// CommandRegistry isn't here. It's a System<PendingE2ECommand> that only
// does anything when a host registers it before the unknown-command
// handler, and screens never see the SystemManager, so anything this lab
// showed for it would be a hand-pumped imitation rather than the real
// registration path.
//
// Nothing advances on its own in the opening frame. The clock and the
// lambda counter move when a button steps them or when the reader turns a
// live toggle on, and the pack is only written on an explicit press.
struct RuntimePluginsLab : ScreenSystem<UIContext<InputAction>> {
  bool initialized = false;
  bool live_clock = false;
  bool live_lambda = false;

  int lambda_ticks = 0;
  int lambda_counter = 0;
  double lambda_seconds = 0.0;
  // Declared after the counter it captures, so it's destroyed first.
  std::unique_ptr<afterhours::SystemBase> lambda_system;

  bool pack_file = false;
  std::string pack_status;
  std::string pack_summary;
  std::vector<std::string> pack_rows;

  RuntimePluginsLab()
      : lambda_system(afterhours::make_update_system([this](float dt) {
          ++lambda_ticks;
          lambda_counter += 3;
          lambda_seconds += static_cast<double>(dt);
        })) {
    reset_pack_results();
  }

  // The cycler and the headless harness both destroy the screen they
  // replace, which makes this the cleanup point they share. A frozen
  // clock or a seed leaking out would quietly change every baseline
  // captured after this one in the same process.
  ~RuntimePluginsLab() override {
    afterhours::deterministic_clock::set_frozen(false);
    afterhours::deterministic_clock::clear_seed();
    afterhours::deterministic_clock::reset(0.0);
    if (pack_file) {
      std::error_code ec;
      std::filesystem::remove(pack_path(), ec);
    }
  }

  static std::filesystem::path pack_path() {
    std::error_code ec;
    std::filesystem::path dir = std::filesystem::temp_directory_path(ec);
    if (ec)
      dir = "/tmp";
    return dir / "wm_runtime_plugins_lab.pak";
  }

  void reset_pack_results() {
    pack_status = "pack: not written yet";
    pack_summary = "roundtrip: not run";
    pack_rows = {"greet.txt | not written",
                 "notes/config.txt | not written",
                 "bytes.bin | not written"};
  }

  void clear_pack() {
    if (pack_file) {
      std::error_code ec;
      std::filesystem::remove(pack_path(), ec);
      pack_file = false;
    }
    reset_pack_results();
  }

  // Only ever called from the button. Headless screenshots visit this
  // screen without pressing anything, and a lab shouldn't write to disk
  // just because someone looked at it.
  void write_and_read_pack() {
    const auto bytes_of = [](const std::string &text) {
      return std::vector<uint8_t>(text.begin(), text.end());
    };
    const std::vector<std::pair<std::string, std::vector<uint8_t>>> files = {
        {"greet.txt", bytes_of("hello, pack!")},
        {"notes/config.txt", bytes_of("sky=c\nwater=b\n")},
        {"bytes.bin", {0, 1, 2, 3, 250, 251, 252, 255}},
    };
    const std::filesystem::path path = pack_path();
    reset_pack_results();
    if (!afterhours::AssetPack::write(path.string(), files)) {
      pack_status = "pack: write failed for temp/wm_runtime_plugins_lab.pak";
      return;
    }
    pack_file = true;
    afterhours::AssetPack pack;
    if (!pack.open(path.string())) {
      pack_status = "pack: written, but open() rejected it";
      return;
    }

    int exact = 0;
    for (const auto &[name, expected] : files) {
      const auto got = pack.read(name);
      exact += got.has_value() && *got == expected ? 1 : 0;
    }
    const auto greet = pack.read("greet.txt");
    const auto config = pack.read("notes/config.txt");
    const auto raw = pack.read("bytes.bin");
    pack_status = std::format(
        "pack: {} entries in temp/wm_runtime_plugins_lab.pak", pack.size());
    pack_rows = {
        std::format("greet.txt | {} bytes | read back: {}",
                    greet ? greet->size() : 0,
                    greet ? std::string(greet->begin(), greet->end())
                          : "missing"),
        std::format("notes/config.txt | {} bytes | contains: {}",
                    config ? config->size() : 0,
                    pack.contains("notes/config.txt") ? "yes" : "no"),
        std::format("bytes.bin | {} bytes | first {}, last {}",
                    raw ? raw->size() : 0,
                    raw && !raw->empty() ? static_cast<int>(raw->front()) : -1,
                    raw && !raw->empty() ? static_cast<int>(raw->back()) : -1),
    };
    pack_summary =
        std::format("roundtrip: exact match for {} of 3 | missing.txt: {}",
                    exact, pack.contains("missing.txt") ? "present" : "absent");
    pack.close();
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float dt) override {
    namespace clock = afterhours::deterministic_clock;
    if (!initialized) {
      // First frame rather than the constructor: on a same-screen revisit
      // the host creates the replacement before destroying the old one,
      // whose destructor would otherwise clear what this just set.
      clock::reset(0.0);
      clock::set_frozen(false);
      clock::set_seed(1337ULL);
      initialized = true;
    }
    if (live_clock)
      clock::advance(dt);
    if (live_lambda)
      lambda_system->once(dt);

    auto theme = afterhours::ui::theme_presets::neon_dark();
    context.theme = theme;
    context.scaling_mode = ScalingMode::Proportional;
    UIStylingDefaults::get().set_grid_snapping(false);
    const float s = std::min(context.screen_width / 1280.f,
                             context.screen_height / 720.f);
    UIStylingDefaults::get().set_default_font("AtkinsonMock", pixels(20 * s));

    auto root = div(context, mk(entity), ComponentConfig{}
        .with_size({screen_pct(1), screen_pct(1)})
        .with_background(Theme::Usage::Background)
        .with_corner_radius(0).with_padding(Padding::all(w1280(16)))
        .with_debug_name("rpl_root"));
    auto box = [s](float x, float y, float w, float h) {
      return ComponentConfig{}.with_size({pixels(w * s), pixels(h * s)})
          .with_absolute_position(x * s, y * s).with_corner_radius(0)
          .with_background(Theme::Usage::None);
    };
    auto text = [&](int id, const std::string &label, float x, float y,
                    float w, float h, float size, afterhours::Color color,
                    const std::string &name = "") {
      return div(context, mk(root.ent(), id), box(x, y, w, h).with_label(label)
          .with_font("AtkinsonMock", pixels(size * s))
          .with_custom_text_color(color)
          .with_text_overflow(TextOverflow::Wrap)
          .with_ignore_pointer_events().with_debug_name(name));
    };
    auto btn = [&](int id, const std::string &label, float x, float y,
                   float w, float h, bool primary,
                   const std::string &name) {
      return button(context, mk(root.ent(), id), box(x, y, w, h)
          .with_label(label).with_font("AtkinsonMock", pixels(17 * s))
          .with_custom_background(primary ? theme.primary
                                          : theme.raised_surface())
          .with_custom_text_color(theme.font)
          .with_border(theme.control_border(), s)
          .with_corner_radius(6 * s).with_debug_name(name));
    };
    auto panel = [&](int id, float x, float y, float w, float h,
                     const std::string &name) {
      div(context, mk(root.ent(), id), box(x, y, w, h)
          .with_background(Theme::Usage::Surface).with_corner_radius(6 * s)
          .with_ignore_pointer_events().with_debug_name(name));
    };

    text(0, "Runtime plugins lab", 24, 4, 700, 40, 30, theme.font,
         "rpl_title");
    text(1, "deterministic_clock, lambda_system and asset_pack. Nothing "
            "moves or writes until a button says so.",
         24, 48, 1180, 28, 18, theme.font_muted);

    // ---- deterministic_clock -------------------------------------------
    panel(100, 24, 88, 696, 304, "rpl_clock_panel");
    text(101, "deterministic_clock", 48, 104, 500, 28, 21, theme.font);
    if (btn(120, "Advance +0.50s", 48, 284, 208, 40, true, "rpl_advance"))
      clock::advance(0.5f);
    if (btn(121, clock::is_frozen() ? "Unfreeze" : "Freeze", 268, 284, 208,
            40, false, "rpl_freeze"))
      clock::set_frozen(!clock::is_frozen());
    if (btn(122, live_clock ? "Live clock: on" : "Live clock: off", 488, 284,
            208, 40, false, "rpl_live_clock"))
      live_clock = !live_clock;
    if (btn(123, "Seed 42", 48, 332, 208, 40, false, "rpl_seed_42"))
      clock::set_seed(42ULL);
    if (btn(124, "Clear seed", 268, 332, 208, 40, false, "rpl_clear_seed"))
      clock::clear_seed();
    if (btn(125, "Reset clock", 488, 332, 208, 40, false, "rpl_reset_clock")) {
      live_clock = false;
      clock::reset(0.0);
      clock::set_frozen(false);
      clock::set_seed(1337ULL);
    }

    const uint64_t wind = clock::seed_for("wind");
    const uint64_t rain = clock::seed_for("rain");
    const auto hex = [](uint64_t value) {
      return std::format("0x{:08x}", value & 0xffffffffULL);
    };
    text(102, std::format("elapsed: {:.2f} s", clock::seconds()), 48, 138,
         648, 34, 26, theme.font, "rpl_elapsed");
    text(103, std::format("frozen: {} | sim_dt(0.50): {:.2f} | live: {}",
                          clock::is_frozen() ? "yes" : "no",
                          clock::sim_dt(0.5f), live_clock ? "on" : "off"),
         48, 182, 648, 26, 17, theme.font, "rpl_clock_status");
    text(104, std::format("seed: {} | seed_for(wind): {}",
                          clock::has_seed()
                              ? std::to_string(clock::seed())
                              : "none (seed_for falls back to 1337)",
                          hex(wind)),
         48, 212, 648, 26, 17, theme.font, "rpl_seed");
    text(105, std::format("seed_for(rain): {} | wind repeats: {} | wind "
                          "differs from rain: {}",
                          hex(rain),
                          clock::seed_for("wind") == wind ? "yes" : "no",
                          wind != rain ? "yes" : "no"),
         48, 242, 648, 26, 17, theme.font, "rpl_seed_check");

    // ---- lambda_system ---------------------------------------------------
    panel(200, 744, 88, 480, 304, "rpl_lambda_panel");
    text(201, "lambda_system", 768, 104, 432, 28, 21, theme.font);
    if (btn(220, "Step 10 ticks", 768, 284, 212, 40, true, "rpl_step"))
      for (int i = 0; i < 10; ++i)
        lambda_system->once(0.1f);
    if (btn(221, live_lambda ? "Live lambda: on" : "Live lambda: off", 988,
            284, 212, 40, false, "rpl_live_lambda"))
      live_lambda = !live_lambda;
    if (btn(222, "Reset counter", 768, 332, 432, 40, false,
            "rpl_reset_lambda")) {
      live_lambda = false;
      lambda_ticks = 0;
      lambda_counter = 0;
      lambda_seconds = 0.0;
    }
    text(202, std::format("ticks: {}", lambda_ticks), 768, 138, 432, 34, 26,
         theme.font, "rpl_ticks");
    text(203, std::format("counter: {} | lambda time: {:.2f} s",
                          lambda_counter, lambda_seconds),
         768, 182, 432, 26, 17, theme.font, "rpl_counter");
    div(context, mk(root.ent(), 204), box(768, 216, 432, 24)
        .with_custom_background(
            afterhours::colors::mix(theme.surface, theme.background, 0.5f))
        .with_corner_radius(4 * s).with_ignore_pointer_events()
        .with_debug_name("rpl_bar_track"));
    const float fill = static_cast<float>(lambda_ticks % 21) / 20.f * 432.f;
    if (fill > 0.f)
      div(context, mk(root.ent(), 205), box(768, 216, fill, 24)
          .with_custom_background(theme.success)
          .with_corner_radius(4 * s).with_ignore_pointer_events()
          .with_debug_name("rpl_bar_fill"));
    text(206, "A real SystemBase, but screens get no SystemManager, so "
              "the lab calls once(dt).",
         768, 248, 432, 32, 15, theme.font_muted);

    // ---- asset_pack --------------------------------------------------------
    panel(300, 24, 408, 1200, 280, "rpl_pack_panel");
    text(301, "asset_pack", 48, 424, 500, 28, 21, theme.font);
    if (btn(320, "Write and read pack", 748, 418, 252, 44, true,
            "rpl_pack_write"))
      write_and_read_pack();
    if (btn(321, "Clear results", 1012, 418, 188, 44, false, "rpl_pack_clear"))
      clear_pack();

    text(302, pack_status, 48, 470, 1152, 26, 17, theme.font,
         "rpl_pack_status");
    for (int i = 0; i < 3; ++i)
      div(context, mk(root.ent(), 310 + i),
          box(48, 502 + static_cast<float>(i) * 44, 1152, 36)
              .with_label(pack_rows[static_cast<size_t>(i)])
              .with_font("AtkinsonMock", pixels(17 * s))
              .with_custom_text_color(theme.font)
              .with_text_overflow(TextOverflow::Wrap)
              .with_custom_background(theme.raised_surface())
              .with_text_inset(16 * s, 0)
              .with_corner_radius(4 * s).with_ignore_pointer_events()
              .with_debug_name(std::format("rpl_pack_row_{}", i)));
    text(303, pack_summary, 48, 636, 1152, 24, 17, theme.font,
         "rpl_pack_summary");
    text(304, "AssetPack offers size(), contains() and read(), but no way "
              "to list keys, so the names above are the ones the lab wrote.",
         48, 662, 1152, 22, 15, theme.font_muted);
  }
};

REGISTER_EXAMPLE_SCREEN(runtime_plugins_lab, "System Demos",
                        "deterministic clock, lambda system, asset pack",
                        RuntimePluginsLab)
