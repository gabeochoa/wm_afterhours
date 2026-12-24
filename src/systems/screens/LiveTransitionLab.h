#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/drawing_helpers.h>
#include <afterhours/src/graphics.h>
#include <afterhours/src/plugins/screen_transition.h>
#include <cmath>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// LiveTransition, on its real render-target path rather than the alphas:
// draw_to() renders both scenes into their own targets and composites
// them into one this screen owns. That work happens here in
// for_each_with, because raylib targets don't nest and the batched UI
// already has the main target bound by the time on_draw_fg runs -- the
// panel below only blits the finished texture, Y-flipped.
//
// Both scenes carry their own clock, update count and a traveller that
// moves with it, so "keeps running" is something you can read off the
// picture instead of trusting the caption. A snapshot fade would leave
// the crawler where it started.
struct LiveTransitionLab : ScreenSystem<UIContext<InputAction>> {
  static constexpr int TARGET_W = 752;
  static constexpr int TARGET_H = 424;
  static constexpr float DURATION = 2.f;

  struct SceneState {
    float time = 0.f;
    int updates = 0;
    int draws = 0;
    void update(float dt) {
      time += dt;
      ++updates;
    }
  };

  float progress_t = 0.5f;
  afterhours::LiveTransition fade;
  afterhours::RenderTarget composite;
  SceneState boot;
  SceneState lab_scene;
  int built_stop = -1;
  bool drew = false;

  static float crawler_x(float time) { return 70.f + 180.f * time; }
  static float ball_x(float time) { return 620.f - 160.f * time; }

  void draw_boot() {
    ++boot.draws;
    static constexpr afterhours::Color SKY = {16, 28, 86, 255};
    static constexpr afterhours::Color GRID = {54, 86, 156, 255};
    static constexpr afterhours::Color INK = {198, 226, 255, 255};
    static constexpr afterhours::Color BODY = {255, 90, 40, 255};
    static constexpr afterhours::Color EYE = {255, 220, 120, 255};
    static constexpr afterhours::Color GROUND = {26, 42, 104, 255};
    afterhours::graphics::clear_background(SKY);
    for (int i = 0; i < 42; ++i)
      afterhours::draw_circle(14 + (i * 97) % 720, 12 + (i * 53) % 160,
                              i % 5 == 0 ? 2.4f : 1.4f, INK);
    for (float x = 64; x < TARGET_W; x += 64)
      afterhours::draw_line_ex({x, 210}, {x - 40, TARGET_H}, 2, GRID);
    afterhours::draw_rectangle({0, 208, TARGET_W, 3}, GRID);
    afterhours::draw_rectangle({0, 330, TARGET_W, 94}, GROUND);
    afterhours::draw_text("BOOT - CAMERA LIVE", 28, 24, 28, INK);
    afterhours::draw_text(
        fmt::format("boot t={:.2f}s  updates {}", boot.time, boot.updates)
            .c_str(),
        28, 62, 21, INK);
    const float x = crawler_x(boot.time);
    afterhours::draw_rectangle({40, 196, 672, 3}, GRID);
    afterhours::draw_rectangle_rounded_px({x, 138, 86, 48}, 8, BODY);
    afterhours::draw_rectangle({x + 58, 104, 8, 38}, INK);
    afterhours::draw_circle_v({x + 62, 98}, 13, EYE);
    afterhours::draw_circle_v({x + 18, 192}, 14, INK);
    afterhours::draw_circle_v({x + 68, 192}, 14, INK);
    afterhours::draw_triangle({x + 74, 96}, {x + 190, 150}, {x + 190, 204},
                              {255, 220, 120, 60});
  }

  void draw_lab() {
    ++lab_scene.draws;
    static constexpr afterhours::Color WALL = {18, 98, 88, 255};
    static constexpr afterhours::Color PANEL = {26, 128, 114, 255};
    static constexpr afterhours::Color FLOOR = {12, 72, 68, 255};
    static constexpr afterhours::Color INK = {178, 255, 226, 255};
    static constexpr afterhours::Color BALL = {40, 230, 150, 255};
    static constexpr afterhours::Color HUD = {250, 200, 70, 255};
    afterhours::graphics::clear_background(WALL);
    for (int i = 0; i < 4; ++i)
      afterhours::draw_rectangle_rounded_px(
          {36.f + static_cast<float>(i) * 180.f, 92, 148, 104}, 8, PANEL);
    afterhours::draw_rectangle({0, 318, TARGET_W, 106}, FLOOR);
    afterhours::draw_rectangle({0, 318, TARGET_W, 4}, INK);
    afterhours::draw_text("LAB - HUD LIVE", 504, 24, 28, INK);
    for (int i = 0; i < 3; ++i)
      afterhours::draw_rectangle(
          {560, 66.f + static_cast<float>(i) * 16.f,
           150.f - static_cast<float>(i) * 34.f, 8},
          i == 0 ? HUD : INK);
    const float x = ball_x(lab_scene.time);
    const float bounce =
        std::fabs(std::sin(lab_scene.time * 3.2f)) * 54.f;
    afterhours::draw_circle_v({x, 286 - bounce}, 30, BALL);
    afterhours::draw_circle_v({x - 9, 276 - bounce}, 9, {220, 255, 240, 255});
    afterhours::draw_rectangle({x - 34, 332, 68, 6}, {4, 24, 24, 180});
    afterhours::draw_text(
        fmt::format("lab t={:.2f}s  updates {}", lab_scene.time,
                    lab_scene.updates)
            .c_str(),
        28, 382, 21, INK);
  }

  void rebuild(int stop) {
    if (!composite.valid()) {
      fade.init(TARGET_W, TARGET_H);
      composite.ensure(TARGET_W, TARGET_H);
    }
    if (stop == built_stop)
      return;
    built_stop = stop;
    boot = {};
    lab_scene = {};
    if (fade.active())
      fade.finish();
    fade.begin({[this](float dt) { boot.update(dt); },
                [this] { draw_boot(); }},
               {[this](float dt) { lab_scene.update(dt); },
                [this] { draw_lab(); }},
               DURATION);
    const float elapsed = static_cast<float>(stop) / 4.f * DURATION;
    for (float fed = 0.f; fed < elapsed; fed += 0.125f)
      fade.update(0.125f);
    // At the last stop the transition has finished and draw_to refuses,
    // which is the API telling the caller to draw its own scene. This
    // screen takes the hint instead of showing a black panel.
    drew = fade.draw_to(composite.rt, {0, 0, TARGET_W, TARGET_H});
    if (!drew) {
      afterhours::begin_texture_mode(composite.rt);
      draw_lab();
      afterhours::end_texture_mode();
    }
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{.bg_name = "live_transition_bg",
                      .centered_stage = true,
                      .stage_width = 1144,
                      .lab_defaults = true});
    const float s = frame.s;
    lab::header(frame, "Live transition",
                "Both scenes keep running while the cross-fade renders "
                "each of them fresh.",
                {.title_name = "live_transition_title"});

    const int stop =
        std::clamp(static_cast<int>(std::lround(progress_t * 4.f)), 0, 4);
    progress_t = static_cast<float>(stop) / 4.f;
    rebuild(stop);

    lab::section(frame, {0, 140, 800, 536}, "Composite",
                 {.name = "live_transition_panel"});
    frame.text("LiveTransition::draw_to(), blitted Y-flipped", 420, 159, 356,
               24, 16, {.muted = true});
    lab::section(frame, {824, 140, 320, 536}, "Progress",
                 {.name = "live_transition_clock_panel"});

    const auto texture = composite.texture();
    div(context, mk(frame.root.ent(), 40),
        frame.layout(24, 196, TARGET_W, TARGET_H)
            .with_ignore_pointer_events()
            .with_debug_name("live_transition_viewport")
            .with_on_draw_fg([texture](RectangleType r) {
              afterhours::draw_texture_pro(
                  texture, {0, 0, TARGET_W, -static_cast<float>(TARGET_H)}, r,
                  {0, 0}, 0, {255, 255, 255, 255});
            }));
    frame.text(drew ? "The targets render in update; this panel only blits "
                      "the composite they produced."
                    : "Finished: draw_to() refused, so the caller drew the "
                      "lab scene itself.",
               24, 634, 752, 26, 16,
               {.name = "live_transition_caption", .muted = true});

    frame.text(fmt::format("Progress · {:.2f}", fade.progress()), 848, 196,
               272, 26, 18, {.name = "live_transition_value"});
    slider(context, mk(frame.root.ent(), 200), progress_t,
           frame.layout(848, 230, 272, 28)
               .with_corner_radius(8 * s)
               .with_debug_name("live_transition_progress"));
    frame.text("Five stops over a 2.00 s fade, fed in 0.125 s updates.", 848,
               268, 272, 44, 16, {.muted = true});

    const std::vector<std::pair<std::string, std::string>> readouts{
        {"elapsed()", fmt::format("{:.2f} s", fade.elapsed())},
        {"Outgoing alpha", fmt::format("{:.2f}", fade.outgoing_alpha())},
        {"Incoming alpha", fmt::format("{:.2f}", fade.incoming_alpha())},
        {"draw_to()", drew ? "true" : "false"},
        {"Boot clock", fmt::format("{:.2f} s", boot.time)},
        {"Crawler x", fmt::format("{:.0f} px", crawler_x(boot.time))},
        {"Lab clock", fmt::format("{:.2f} s", lab_scene.time)},
        {"Ball x", fmt::format("{:.0f} px", ball_x(lab_scene.time))},
        {"Updates",
         fmt::format("{} / {}", boot.updates, lab_scene.updates)},
        {"Scene draws", fmt::format("{} / {}", boot.draws, lab_scene.draws)}};
    lab::readouts(frame, 848, 336, 272, readouts,
                  {.row_h = 30,
                   .size = 16,
                   .label_w = 146,
                   .name_prefix = "live_transition_readout",
                   .key = 220});
  }
};

REGISTER_EXAMPLE_SCREEN(live_transition_lab, "System Demos",
                        "a cross-fade of two scenes that keep running",
                        LiveTransitionLab)
