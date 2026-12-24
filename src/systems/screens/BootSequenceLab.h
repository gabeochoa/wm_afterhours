#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/drawing_helpers.h>
#include <afterhours/src/plugins/sequence.h>
#include <array>
#include <cmath>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

struct BootSequenceLab : ScreenSystem<UIContext<InputAction>> {
  enum class Module { Crt, Camera, Hands, Comms, Scanner };

  float time_t = 0.5f;
  bool carry = false;

  static const char *name_of(Module module) {
    static constexpr const char *NAMES[] = {"CRT warmup", "Camera feed",
                                            "Hands", "Comms", "Scanner"};
    return NAMES[static_cast<size_t>(module)];
  }
  static const char *short_name(Module module) {
    static constexpr const char *NAMES[] = {"CRT", "Camera", "Hands",
                                            "Comms", "Scanner"};
    return NAMES[static_cast<size_t>(module)];
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    namespace seq = afterhours::sequence;
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{.bg_name = "boot_sequence_bg",
                      .centered_stage = true,
                      .stage_width = 1144,
                      .lab_defaults = true});
    const float s = frame.s;
    lab::header(frame, "Boot sequence",
                "Sequence tracks the modules; this screen draws the list "
                "that stays up.",
                {.title_name = "boot_sequence_title"});

    static constexpr std::array<float, 5> STOPS{{1.f, 3.f, 5.f, 7.f, 10.f}};
    const int stop =
        std::clamp(static_cast<int>(std::lround(time_t * 4.f)), 0, 4);
    time_t = static_cast<float>(stop) / 4.f;
    const float fed_seconds = STOPS[static_cast<size_t>(stop)];

    bool feed_ready = false;
    std::vector<std::string> completed;
    seq::Sequence<Module> boot(
        {{Module::Crt, 1.2f},
         {Module::Camera, 2.4f, [&] { return feed_ready; }},
         {Module::Hands, 1.0f},
         {Module::Comms, 1.6f},
         {Module::Scanner, 0.8f}},
        carry ? seq::Overshoot::Carry : seq::Overshoot::Discard);
    boot.on_complete(
        [&](Module module) { completed.push_back(short_name(module)); });
    for (float fed = 0.f; fed < fed_seconds; fed += 0.5f) {
      feed_ready = fed >= 6.f;
      boot.update(0.5f);
    }
    feed_ready = fed_seconds >= 6.f;

    lab::section(frame, {0, 140, 760, 536}, "Modules",
                 {.name = "boot_modules_panel"});
    frame.text("is_complete(id) · progress(id)", 468, 159, 268, 24, 17,
               {.muted = true});
    lab::section(frame, {784, 140, 360, 536}, "Clock",
                 {.name = "boot_clock_panel"});

    struct Row {
      float progress;
      bool complete;
      bool current;
    };
    std::vector<Row> rows;
    const std::array<const char *, 5> details{
        "1.20 s", "2.40 s + done_when", "1.00 s", "1.60 s", "0.80 s"};
    for (size_t i = 0; i < boot.steps().size(); ++i) {
      const Module id = boot.steps()[i].id;
      rows.push_back({boot.progress(id), boot.is_complete(id),
                      boot.is_current(id)});
    }
    const float overall = boot.overall_progress();
    div(context, mk(frame.root.ent(), 40),
        frame.layout(0, 196, 760, 440)
            .with_ignore_pointer_events()
            .with_debug_name("boot_bars")
            .with_on_draw_fg([rows, overall, s](RectangleType r) {
              static constexpr afterhours::Color DONE = {52, 211, 153, 255};
              static constexpr afterhours::Color NOW = {251, 191, 36, 255};
              static constexpr afterhours::Color TRACK = {51, 65, 85, 255};
              static constexpr afterhours::Color OVERALL = {45, 212, 191,
                                                            255};
              const auto bar = [&](float x, float y, float w, float h,
                                   float fill, afterhours::Color color) {
                afterhours::draw_rectangle_rounded_px(
                    {r.x + x * s, r.y + y * s, w * s, h * s}, 6 * s, TRACK);
                if (fill > 0.f)
                  afterhours::draw_rectangle_rounded_px(
                      {r.x + x * s, r.y + y * s, w * s * fill, h * s}, 6 * s,
                      color);
              };
              for (size_t i = 0; i < rows.size(); ++i)
                bar(224, 10.f + static_cast<float>(i) * 70.f, 368, 20,
                    rows[i].progress, rows[i].complete ? DONE : NOW);
              bar(24, 396, 712, 14, overall, OVERALL);
            }));

    for (size_t i = 0; i < boot.steps().size(); ++i) {
      const Module id = boot.steps()[i].id;
      const float y = 200.f + static_cast<float>(i) * 70.f;
      const int key = 100 + static_cast<int>(i) * 3;
      frame.text(name_of(id), 24, y, 188, 26, 19,
                 {.muted = !rows[i].complete && !rows[i].current, .key = key});
      frame.text(details[i], 24, y + 29, 188, 22, 15,
                 {.muted = true, .key = key + 1});
      const bool held = rows[i].current &&
                        boot.step_elapsed() > boot.steps()[i].duration;
      frame.text(
          rows[i].complete
              ? "OK · 100%"
              : held ? "HELD · 100%"
                     : rows[i].current
                           ? fmt::format("{:.0f}%", rows[i].progress * 100.f)
                           : "--",
          616, y, 124, 26, 18,
          {.name = fmt::format("boot_status_{}", i),
           .muted = !rows[i].current,
           .key = key + 2});
    }
    frame.text(fmt::format("overall_progress() {:.0f}% · elapsed() {:.2f} / "
                           "total() {:.2f} s",
                           overall * 100.f, boot.elapsed(), boot.total()),
               24, 556, 712, 26, 18, {.name = "boot_overall"});
    frame.text("The camera bar is full while its predicate holds it: "
               "progress clamps, completion doesn't.",
               24, 622, 712, 26, 16, {.muted = true});

    frame.text(fmt::format("Time fed · {:.2f} s", fed_seconds), 808, 196, 312,
               26, 18, {.name = "boot_time_value"});
    slider(context, mk(frame.root.ent(), 200), time_t,
           frame.layout(808, 230, 312, 28)
               .with_corner_radius(8 * s)
               .with_debug_name("boot_time"));
    frame.text("Stops at 1, 3, 5, 7 and 10 s, fed in 0.50 s frames.", 808,
               268, 312, 44, 16, {.muted = true});
    if (frame.button(carry ? "Use Discard overshoot" : "Use Carry overshoot",
                     808, 322, 312,
                     {.name = "boot_policy", .height = 42}))
      carry = !carry;

    const std::string current =
        boot.current() ? name_of(*boot.current()) : "finished";
    const std::vector<std::pair<std::string, std::string>> readouts{
        {"Overshoot",
         boot.overshoot() == seq::Overshoot::Discard ? "Discard" : "Carry"},
        {"Current", current},
        {"elapsed()", fmt::format("{:.2f} s", boot.elapsed())},
        {"total()", fmt::format("{:.2f} s", boot.total())},
        {"Fed - elapsed", fmt::format("{:.2f} s", fed_seconds - boot.elapsed())},
        {"done_when", feed_ready ? "true, feed up" : "false"}};
    lab::readouts(frame, 808, 392, 312, readouts,
                  {.row_h = 30,
                   .size = 17,
                   .label_w = 150,
                   .name_prefix = "boot_readout",
                   .key = 220});
    std::string log = "none yet";
    for (size_t i = 0; i < completed.size(); ++i)
      log = i == 0 ? completed[i] : fmt::format("{}, {}", log, completed[i]);
    frame.text(fmt::format("on_complete: {}", log), 808, 582, 312, 48, 16,
               {.name = "boot_completed", .muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(boot_sequence_lab, "System Demos",
                        "a caller-drawn boot list with a predicate hold",
                        BootSequenceLab)
