#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/drawing_helpers.h>
#include <afterhours/src/plugins/juice_2d.h>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// One court, one clock, and the three things juice_2d.h computes: the slime
// squashes where it lands, every ball keeps a shadow under itself that says
// how high it is, and the ball that leaves the top gets a marker pointing
// after it. The clock is a slider stop, so the baseline is the second
// landing, with the launched ball already gone.
struct Juice2DLab : ScreenSystem<UIContext<InputAction>> {
  static constexpr float PANEL_W = 760.f;
  static constexpr float PANEL_H = 430.f;
  static constexpr float GROUND = 370.f;
  static constexpr float LANDED_AGAIN = 1.2f;

  float time_t = 12.f / 16.f;

  struct Scene {
    RectangleType body{};
    Vector2Type scale{1.f, 1.f};
    bool airborne = false;
    afterhours::AltitudeShadow slime_shadow{};
    std::array<Vector2Type, 2> practice{};
    std::array<afterhours::AltitudeShadow, 2> practice_shadows{};
    Vector2Type ball{};
    afterhours::AltitudeShadow ball_shadow{};
    std::optional<afterhours::OffscreenMarker> marker;
    float k = 1.f;
  };

  // The whole scene solved for one rectangle. The readouts solve it for the
  // panel at its design size and the draw solves it for wherever the panel
  // landed, so both are reading the library's numbers.
  static Scene make_scene(float time, RectangleType view) {
    using namespace afterhours;
    Scene out;
    const float k = view.width / PANEL_W;
    out.k = k;
    const auto at = [&](float x, float y) {
      return Vector2Type{view.x + x * k, view.y + y * k};
    };
    const float ground = view.y + GROUND * k;
    AltitudeShadowConfig shadows{};
    shadows.max_altitude = 320.f * k;

    // Land, recover, jump between 0.7s and 1.2s, land again. A second
    // squash out of nowhere would look like the clock teleported it.
    float lift = 0.f;
    float since_impact = time;
    if (time > 0.7f && time < LANDED_AGAIN) {
      const float u = (time - 0.7f) / (LANDED_AGAIN - 0.7f);
      lift = 110.f * 4.f * u * (1.f - u);
      out.airborne = true;
    } else if (time >= LANDED_AGAIN) {
      since_impact = time - LANDED_AGAIN;
    }
    ImpactSquash squash;
    if (!out.airborne) {
      squash.trigger(0.34f, 0.8f);
      squash.tick(since_impact);
    }
    const Vector2Type corner = at(90.f, GROUND - 92.f - lift);
    out.body = squash.apply({corner.x, corner.y, 92.f * k, 92.f * k});
    out.scale = squash.scale();
    out.slime_shadow = compute_altitude_shadow_2d(
        {out.body.x + out.body.width * 0.5f, out.body.y + out.body.height},
        ground, 52.f * k, shadows);

    out.practice = {at(340.f, 286.f), at(450.f, 166.f)};
    for (size_t i = 0; i < out.practice.size(); ++i)
      out.practice_shadows[i] = compute_altitude_shadow_2d(
          out.practice[i], ground, 23.f * k, shadows);

    out.ball = at(560.f + 40.f * time, 300.f - 260.f * time);
    out.ball_shadow =
        compute_altitude_shadow_2d(out.ball, ground, 25.f * k, shadows);
    out.marker =
        compute_offscreen_edge_marker(out.ball, view, 24.f * k, 20.f * k);
    return out;
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{.bg_name = "juice_2d_bg",
                      .centered_stage = true,
                      .stage_width = 1144,
                      .lab_defaults = true});
    const float s = frame.s;
    lab::header(frame, "2D juice",
                "ImpactSquash, altitude shadows and an offscreen marker, "
                "all on one clock you can stop.",
                {.title_name = "juice_2d_title"});

    const int step = std::clamp(
        static_cast<int>(std::lround(time_t * 16.f)), 0, 16);
    time_t = static_cast<float>(step) / 16.f;
    const float time = static_cast<float>(step) * 0.1f;
    const Scene scene = make_scene(time, {0.f, 0.f, PANEL_W, PANEL_H});

    div(context, mk(frame.root.ent(), 10),
        frame.layout(0, 140, PANEL_W, PANEL_H)
            .with_custom_background(frame.theme.surface)
            .with_ignore_pointer_events()
            .with_debug_name("juice_2d_court")
            .with_on_draw_fg([time](RectangleType r) {
              using namespace afterhours;
              const Scene sc = make_scene(time, r);
              const float k = sc.k;
              ScopedScissor clip(static_cast<int>(r.x),
                                 static_cast<int>(r.y),
                                 static_cast<int>(r.width),
                                 static_cast<int>(r.height));
              draw_rectangle_gradient_v(r, {112, 197, 232, 255},
                                        {205, 238, 250, 255});
              draw_circle_v({r.x + 72.f * k, r.y + 62.f * k}, 34.f * k,
                            {255, 240, 190, 255});
              draw_rectangle({r.x, r.y + 352.f * k, r.width, 78.f * k},
                             {238, 214, 160, 255});
              draw_rectangle({r.x, r.y + 352.f * k, r.width, 5.f * k},
                             {206, 176, 120, 255});
              // The line the feet answer to.
              draw_line_ex({r.x, r.y + GROUND * k},
                           {r.x + r.width, r.y + GROUND * k}, 2.f * k,
                           {160, 128, 84, 255});
              const float net_x = r.x + 398.f * k;
              draw_rectangle({net_x, r.y + 238.f * k, 6.f * k, 132.f * k},
                             {70, 80, 96, 255});
              draw_rectangle({net_x - 4.f * k, r.y + 238.f * k, 14.f * k,
                              66.f * k},
                             {240, 246, 250, 220});
              draw_rectangle({net_x - 4.f * k, r.y + 238.f * k, 14.f * k,
                              10.f * k},
                             {224, 58, 48, 255});

              AltitudeShadowConfig shadows{};
              shadows.max_altitude = 320.f * k;
              draw_altitude_shadow_2d(sc.slime_shadow, shadows);
              for (const auto &shadow : sc.practice_shadows)
                draw_altitude_shadow_2d(shadow, shadows);
              draw_altitude_shadow_2d(sc.ball_shadow, shadows);

              const RectangleType &body = sc.body;
              draw_rectangle_rounded_px(body, body.height * 0.48f,
                                        {64, 184, 110, 255});
              draw_circle_v({body.x + body.width * 0.70f,
                             body.y + body.height * 0.36f},
                            11.f * k, {255, 255, 255, 255});
              draw_circle_v({body.x + body.width * 0.74f,
                             body.y + body.height * 0.33f},
                            5.5f * k, {24, 34, 42, 255});
              const auto ball = [&](Vector2Type c, float radius) {
                draw_circle_v(c, radius * k, {250, 128, 54, 255});
                draw_circle_v({c.x - radius * 0.32f * k,
                               c.y - radius * 0.32f * k},
                              radius * 0.32f * k, {255, 196, 130, 255});
              };
              for (const auto &c : sc.practice)
                ball(c, 23.f);
              ball(sc.ball, 25.f);
              if (sc.marker) {
                draw_offscreen_edge_marker(*sc.marker, {224, 58, 48, 255});
                const std::string label =
                    fmt::format("{:.0f}px", sc.marker->distance / k);
                draw_text(label.c_str(), sc.marker->position.x + 16.f * k,
                          sc.marker->position.y - 8.f * k, 20.f * k,
                          {176, 36, 28, 255});
              }
              draw_rectangle_outline(r, {40, 58, 74, 255}, 2.f);
            }));

    lab::section(frame, {784, 140, 360, 540}, "What the maths returned",
                 {.name = "juice_2d_readouts"});
    const auto &low = scene.practice_shadows[0];
    const auto &high = scene.practice_shadows[1];
    const std::array<std::pair<std::string, bool>, 11> lines{{
        {fmt::format("ImpactSquash · {:.3f} x {:.3f}", scene.scale.x,
                     scene.scale.y),
         false},
        {fmt::format("apply() body {:.0f}x{:.0f} · feet y {:.0f}",
                     scene.body.width, scene.body.height,
                     scene.body.y + scene.body.height),
         true},
        {scene.airborne ? "airborne between landings"
                        : fmt::format("feet planted on the ground, y {:.0f}",
                                      GROUND),
         true},
        {"Altitude shadows", false},
        {fmt::format("low ball · altitude {:.0f}, radius {:.1f}, alpha {:.3f}",
                     low.altitude, low.radius_x, low.alpha),
         true},
        {fmt::format("high ball · altitude {:.0f}, radius {:.1f}, alpha {:.3f}",
                     high.altitude, high.radius_x, high.alpha),
         true},
        {scene.ball_shadow.visible()
             ? fmt::format("launched · altitude {:.0f}, alpha {:.3f}",
                           scene.ball_shadow.altitude,
                           scene.ball_shadow.alpha)
             : fmt::format("launched · shadow gone at altitude {:.0f}",
                           scene.ball_shadow.altitude),
         true},
        {"Offscreen marker", false},
        {fmt::format("ball ({:.0f}, {:.0f})", scene.ball.x, scene.ball.y),
         true},
        {scene.marker
             ? fmt::format("marker ({:.0f}, {:.0f}) · {:.0f}px out",
                           scene.marker->position.x,
                           scene.marker->position.y, scene.marker->distance)
             : "on screen, so no marker at all",
         true},
        {scene.marker
             ? fmt::format("direction ({:.2f}, {:.2f}), the real way there",
                           scene.marker->direction.x,
                           scene.marker->direction.y)
             : "compute_offscreen_edge_marker: nullopt",
         true},
    }};
    float y = 196.f;
    for (size_t i = 0; i < lines.size(); ++i) {
      if (i == 3 || i == 7)
        y += 22.f;
      frame.text(lines[i].first, 804, y, 324, 26, lines[i].second ? 16 : 18,
                 {.name = fmt::format("juice_2d_line_{}", i),
                  .muted = lines[i].second,
                  .bold = !lines[i].second});
      y += 30.f;
    }

    lab::section(frame, {0, 586, 760, 94}, "",
                 {.name = "juice_2d_controls"});
    frame.text(fmt::format("Clock · {:.1f}s", time), 24, 602, 240, 26, 18,
               {.name = "juice_2d_time"});
    slider(context, mk(frame.root.ent(), 201), time_t,
           frame.layout(24, 636, 460, 28)
               .with_corner_radius(8 * s)
               .with_debug_name("juice_2d_clock"));
    frame.text("0.0s first landing · 0.7s jump · 1.2s second landing", 512,
               606, 224, 52, 16,
               {.name = "juice_2d_caption", .muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(juice_2d_lab, "System Demos",
                        "impact squash, altitude shadows and an offscreen "
                        "marker on a stopped clock",
                        Juice2DLab)
