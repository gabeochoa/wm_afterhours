#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/plugins/debug_overlays.h>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// draw_console and draw_profiler: the second, dumber renderer those panels
// needed, over raw drawing and the default font. The console really ran
// its commands, unknown one and clipped path included. The snapshot came
// from a real Collector fed fixed end_frame(ms) samples, because a live
// frame time in a baseline would just be a picture of this laptop's mood.
// Its system rows are known numbers, since the Collector only records
// systems through timed zones and has no fixed-sample door for them.
struct DebugOverlaysLab : ScreenSystem<UIContext<InputAction>> {
  afterhours::terminal::Console console;
  afterhours::profiling::Snapshot snapshot;
  int plants = 3;
  bool ready = false;
  bool empty_states = false;

  void ensure_ready() {
    if (ready)
      return;
    ready = true;
    console.add_command({"spawn", "Plant some shoots",
                         [this](afterhours::terminal::Arguments args) {
                           plants += args.empty() ? 1 : std::stoi(args[0]);
                           return afterhours::terminal::Result{
                               fmt::format("planted, {} shoots in the salt "
                                           "now",
                                           plants)};
                         }});
    console.add_command({"water", "Check the cistern",
                         [](afterhours::terminal::Arguments) {
                           return afterhours::terminal::Result{
                               "cistern has 3 days left"};
                         }});
    console.add_command({"scan", "Sweep the flat",
                         [](afterhours::terminal::Arguments) {
                           return afterhours::terminal::Result{
                               "4 contacts, nearest 18 m"};
                         }});
    console.add_command({"where", "Print a very long path",
                         [](afterhours::terminal::Arguments) {
                           return afterhours::terminal::Result{
                               "/Users/somebody/Library/Application Support/"
                               "plant-the-wasteland/saves/slot-very-long-name/"
                               "world.json.and.then.some.more.of.it"};
                         }});
    console.add_command({"seal", "Seal the lab door",
                         [](afterhours::terminal::Arguments) {
                           return afterhours::terminal::Result{
                               "door sealed, ball still loose"};
                         }});
    for (const char *line : {"water", "scan", "spawn 4", "where",
                             "nonsense", "help spawn", "seal"})
      console.execute(line);
    console.input = "spawn ";

    afterhours::profiling::Collector collector({60, 16, 4, false});
    collector.start();
    for (int frame = 0; frame < 36; ++frame) {
      collector.counter("plants", "", plants * 137);
      collector.counter("draw calls", "", 128);
      collector.end_frame(frame % 9 == 8 ? 21.5 : 11.0 + (frame % 5));
    }
    snapshot = collector.snapshot();
    collector.stop();
    namespace p = afterhours::profiling;
    const auto system = [](const char *name, afterhours::SystemPhase phase,
                           double ms, double peak, int entities) {
      p::SystemSample sample;
      sample.name = name;
      sample.phase = phase;
      sample.last_frame_ms = ms;
      sample.average_frame_ms = ms;
      sample.recent_average_frame_ms = ms;
      sample.peak_frame_ms = peak;
      sample.calls = 36;
      sample.entity_count = entities;
      return sample;
    };
    snapshot.systems = {
        system("draw_world", afterhours::SystemPhase::Render, 2.5, 3.1, 0),
        system("growth", afterhours::SystemPhase::Update, 1.4, 1.9, 959),
        system("water_flow", afterhours::SystemPhase::Update, 0.7, 1.1, 959),
        system("ui::layout", afterhours::SystemPhase::Update, 0.3, 0.6, 0),
        system("audio", afterhours::SystemPhase::Update, 0.1, 0.2, 0)};
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{.bg_name = "debug_overlays_bg",
                      .centered_stage = true,
                      .stage_width = 1144,
                      .lab_defaults = true});
    const float s = frame.s;
    ensure_ready();
    lab::header(frame, "Debug overlays",
                "A console and a profiler drawn without standing up the UI "
                "plugin.",
                {.title_name = "debug_overlays_title"});

    frame.text("terminal::draw_console", 0, 144, 560, 28, 20,
               {.name = "debug_console_label", .bold = true});
    frame.text("profiling::draw_profiler", 584, 144, 560, 28, 20,
               {.name = "debug_profiler_label", .bold = true});

    // The empty stage swaps in genuinely empty values rather than hiding
    // rows, so what you see is each helper's own empty state.
    div(context, mk(frame.root.ent(), 40),
        frame.layout(0, 184, 560, 372)
            .with_ignore_pointer_events()
            .with_debug_name("debug_console_panel")
            .with_on_draw_fg([this, s](RectangleType r) {
              afterhours::debug_overlay::Style style;
              style.font_size = 18.f * s;
              style.padding = 12.f * s;
              if (empty_states)
                afterhours::terminal::draw_console(
                    afterhours::terminal::Console{}, r, style);
              else
                afterhours::terminal::draw_console(console, r, style);
            }));
    div(context, mk(frame.root.ent(), 41),
        frame.layout(584, 184, 560, 372)
            .with_ignore_pointer_events()
            .with_debug_name("debug_profiler_panel")
            .with_on_draw_fg([this, s](RectangleType r) {
              afterhours::debug_overlay::Style style;
              style.font_size = 18.f * s;
              style.padding = 12.f * s;
              afterhours::profiling::draw_profiler(
                  empty_states ? afterhours::profiling::Snapshot{} : snapshot,
                  r, style);
            }));

    if (frame.button("Run spawn 2", 0, 584, 220,
                     {.name = "debug_spawn", .height = 42})) {
      empty_states = false;
      console.execute("spawn 2");
      console.input = "spawn ";
    }
    if (frame.button(empty_states ? "Show filled panels" : "Show empty states",
                     236, 584, 240,
                     {.name = "debug_empty", .height = 42}))
      empty_states = !empty_states;
    frame.text(fmt::format("Console: {} output lines · {} shoots",
                           console.output().size(), plants),
               492, 592, 284, 26, 16, {.name = "debug_console_readout"});
    frame.text(fmt::format("Snapshot: {} fixed frames · {:.0f} FPS · avg "
                           "{:.2f} ms",
                           snapshot.frame_ms.size(), snapshot.fps,
                           snapshot.average_frame_ms),
               784, 592, 360, 26, 16, {.name = "debug_profiler_readout"});
    frame.text(afterhours::profiling::available
                   ? "Long lines clip at the panel edge, and over-budget "
                     "frames are red against the 16.7 ms line. The Collector "
                     "took the fixed samples."
                   : "Long lines clip at the panel edge. Profiling isn't "
                     "compiled into this build, so the Collector took no "
                     "samples.",
               0, 642, 1144, 26, 16, {.muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(debug_overlays_lab, "System Demos",
                        "raw console and profiler overlays over real state",
                        DebugOverlaysLab)
