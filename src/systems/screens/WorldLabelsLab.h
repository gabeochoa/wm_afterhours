#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/drawing_helpers_3d.h>
#include <afterhours/src/image.h>
#include <afterhours/src/plugins/progress.h>
#include <afterhours/src/plugins/trigger_volume.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// A bar with orders over it and dwell pads in front. The clock is a slider
// stop and the whole scene re-simulates from zero in fixed steps, so the
// pads, the floaters and the baseline can't disagree about what time it
// is. The customer at the right edge is the interesting one: his bubble
// clamps inside the margin and its tail still points at him.
struct WorldLabelsLab : ScreenSystem<UIContext<InputAction>> {
  using Dwell = afterhours::trigger_volume::DwellTrigger;
  using Phase = afterhours::trigger_volume::DwellPhase;

  struct Sim {
    std::array<Dwell, 3> pads;
    afterhours::world_labels::Floaters floaters;
  };
  std::optional<Sim> sim;
  afterhours::OwnedTexture atlas;
  float time_t = 2.f / 7.f;
  int labels_drawn = 0;
  int floaters_drawn = 0;
  int bars_drawn = 0;

  static constexpr std::array<afterhours::Vector3Type, 3> PAD_AT{{
      {-3.2f, 0.f, 1.3f},
      {0.f, 0.f, 1.5f},
      {3.2f, 0.f, 1.3f},
  }};

  static afterhours::Camera3D camera() {
    afterhours::Camera3D cam{};
    cam.position = {2.5f, 4.8f, 12.f};
    cam.target = {0.f, 1.1f, 0.f};
    cam.up = {0.f, 1.f, 0.f};
    cam.fovy = 40.f;
    cam.projection = afterhours::camera::PERSPECTIVE;
    return cam;
  }

  // Nobody stands in the left pad, the middle one takes two seconds, and
  // the right one fired long ago. That's what lets one still frame show
  // idle, filling and cooldown without posing any of them by hand.
  static Sim simulate(float seconds, float s) {
    Sim out;
    const std::array<afterhours::trigger_volume::DwellConfig, 3> configs{{
        {.fill_seconds = 2.f, .cooldown_seconds = 3.f},
        {.fill_seconds = 2.f, .cooldown_seconds = 3.f},
        {.fill_seconds = 0.8f, .cooldown_seconds = 4.f},
    }};
    for (size_t i = 0; i < out.pads.size(); ++i) {
      out.pads[i].volume.bounds = {PAD_AT[i].x - 0.85f, -0.5f, 1.7f, 1.f,
                                   PAD_AT[i].z - 0.85f, 1.7f};
      out.pads[i].config = configs[i];
    }
    const std::array<afterhours::Vector3Type, 3> people{{
        {-4.8f, 0.f, 1.3f}, // beside the idle pad, not in it
        PAD_AT[1],
        PAD_AT[2],
    }};
    constexpr float DT = 0.05f;
    const int steps = static_cast<int>(std::lround(seconds / DT));
    for (int step = 1; step <= steps; ++step) {
      const float now = static_cast<float>(step) * DT;
      const std::array<const char *, 3> prizes{{"+$12", "+$18", "+$12"}};
      for (size_t i = 0; i < out.pads.size(); ++i) {
        const std::vector<afterhours::trigger_volume::Candidate> candidates{
            {static_cast<afterhours::EntityID>(i + 1), people[i].x,
             people[i].y, people[i].z}};
        if (out.pads[i].update(candidates, DT))
          out.floaters.spawn({PAD_AT[i].x, 2.2f, PAD_AT[i].z}, prizes[i],
                             {255, 220, 120, 255}, 2.4f, 27.f * s);
      }
      if (std::abs(now - 0.9f) < DT / 2)
        out.floaters.spawn({-0.8f, 2.35f, -1.f}, "+$8", {140, 240, 170, 255},
                           2.4f, 27.f * s);
      if (std::abs(now - 3.4f) < DT / 2)
        out.floaters.spawn({2.f, 2.35f, -1.f}, "+$6", {140, 240, 170, 255},
                           2.4f, 27.f * s);
      out.floaters.update(DT);
    }
    return out;
  }

  // Four order icons in one texture, painted here because the icons are
  // the specimen and WM has no atlas of drinks.
  void ensure_atlas() {
    if (atlas.valid())
      return;
    auto image = afterhours::gen_image_color(128, 32, {0, 0, 0, 0});
    if (!image)
      return;
    // Mojito: a green glass with a straw.
    afterhours::draw_rectangle(*image, 7, 8, 18, 20, {90, 205, 140, 255});
    afterhours::draw_rectangle(*image, 7, 8, 18, 5, {190, 245, 205, 255});
    afterhours::draw_line_ex(*image, {20, 9}, {27, 1}, 3.f, {250, 240, 210, 255});
    // Soup: an orange bowl under a pale rim.
    afterhours::draw_circle(*image, 48, 17, 12.f, {240, 150, 70, 255});
    afterhours::draw_rectangle(*image, 34, 4, 28, 9, {0, 0, 0, 0});
    afterhours::draw_rectangle(*image, 35, 11, 26, 4, {250, 235, 215, 255});
    // Taco: a yellow half-moon with filling.
    afterhours::draw_circle(*image, 80, 20, 13.f, {245, 200, 90, 255});
    afterhours::draw_rectangle(*image, 66, 21, 28, 11, {0, 0, 0, 0});
    afterhours::draw_circle(*image, 73, 13, 4.f, {90, 180, 90, 255});
    afterhours::draw_circle(*image, 82, 10, 4.f, {220, 80, 70, 255});
    afterhours::draw_circle(*image, 89, 14, 4.f, {90, 180, 90, 255});
    // The edge customer's drink, pink.
    afterhours::draw_rectangle(*image, 103, 8, 18, 20, {240, 130, 180, 255});
    afterhours::draw_rectangle(*image, 103, 8, 18, 5, {250, 210, 230, 255});
    afterhours::draw_line_ex(*image, {116, 9}, {123, 1}, 3.f,
                             {250, 240, 210, 255});
    atlas = afterhours::texture_from_image(*image, 0);
  }

  static const char *phase_name(Phase phase) {
    return phase == Phase::Idle       ? "Idle"
           : phase == Phase::Filling   ? "Filling"
           : phase == Phase::Cooldown  ? "Cooldown"
                                       : "Latched";
  }
  static afterhours::Color phase_color(Phase phase) {
    if (phase == Phase::Filling)
      return {90, 200, 120, 255};
    if (phase == Phase::Cooldown)
      return {240, 180, 80, 255};
    if (phase == Phase::Latched)
      return {170, 130, 240, 255};
    return {130, 145, 170, 255};
  }
  // progress() is dwell over fill time, which is zero all through a
  // cooldown, so the draining bar has to come from the state instead.
  static float bar_pct(const Dwell &pad) {
    return pad.phase() == Phase::Cooldown
               ? pad.state.cooldown / pad.config.cooldown_seconds
               : pad.progress();
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    ensure_atlas();
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{.bg_name = "wl_bg", .lab_defaults = true});
    const float s = frame.s;
    lab::header(frame, "World labels",
                "Order bubbles with atlas icons, floaters, and dwell pads "
                "that fill, fire once, and cool down.",
                {.title_name = "wl_title", .x = 48, .w = 1184});
    lab::section(frame, {48, 546, 430, 150}, "Clock",
                 {.name = "wl_clock_panel"});
    lab::section(frame, {494, 546, 360, 150}, "Dwell pads",
                 {.name = "wl_pad_panel"});
    lab::section(frame, {870, 546, 362, 150}, "Edge policy",
                 {.name = "wl_edge_panel"});
    slider(context, mk(frame.root.ent()), time_t,
           frame.layout(180, 592, 274, 28)
               .with_corner_radius(8 * s)
               .with_debug_name("wl_time"));
    static constexpr std::array<float, 8> STOPS{
        {0.f, 0.7f, 1.4f, 2.1f, 2.8f, 3.6f, 4.4f, 5.2f}};
    const int stop_i =
        std::clamp(static_cast<int>(std::lround(time_t * 7.f)), 0, 7);
    time_t = static_cast<float>(stop_i) / 7.f;
    const float seconds = STOPS[static_cast<size_t>(stop_i)];
    sim = simulate(seconds, s);

    const float viewport_w = context.screen_width;
    const float viewport_h = context.screen_height;
    afterhours::Camera3D cam = camera();
    struct Customer {
      afterhours::Vector3Type at;
      const char *order;
      float cell;
      afterhours::Color body;
    };
    static constexpr std::array<Customer, 4> CUSTOMERS{{
        {{-3.6f, 0.f, -1.f}, "2x Mojito", 0.f, {80, 140, 230, 255}},
        {{-0.8f, 0.f, -1.f}, "Soup!", 32.f, {240, 170, 90, 255}},
        {{2.f, 0.f, -1.f}, "Tacos", 64.f, {90, 190, 150, 255}},
        {{7.2f, 0.f, -0.6f}, "Me too", 96.f, {200, 130, 230, 255}},
    }};
    const auto make_label = [this, s](const Customer &customer) {
      afterhours::WorldLabel label;
      label.text = customer.order;
      label.anchor = customer.at;
      label.rise = 2.05f;
      label.font_size = 20.f * s;
      label.bubble = true;
      label.bubble_padding = 10.f * s;
      // Pale bubbles, so the tail reads against the dark scene.
      label.bubble_color = {238, 240, 248, 245};
      label.color = {24, 30, 44, 255};
      label.icon = atlas.handle;
      label.icon_source = {customer.cell, 0.f, 32.f, 32.f};
      label.icon_size = 28.f * s;
      label.edge = afterhours::LabelEdge::Clamp;
      label.margin = 64.f * s;
      label.cull_margin = 160.f * s;
      return label;
    };

    div(context, mk(frame.root.ent()),
        frame.layout(48, 138, 1184, 392)
            .with_custom_background(frame.theme.surface)
            .with_corner_radius(12 * s)
            .with_ignore_pointer_events()
            .with_debug_name("wl_viewport")
            .with_on_draw_fg([this, cam, make_label, viewport_w,
                              viewport_h, s](RectangleType r) mutable {
              // One projection for everything: the scene draws with the
              // full-screen camera and the scissor only clips it, so the
              // labels and bars take that same camera and the full
              // viewport. Handing them the panel instead would put every
              // bubble somewhere its customer isn't.
              const auto figure = [](afterhours::Vector3Type at,
                                     afterhours::Color body) {
                afterhours::draw_cube_v({at.x, 0.75f, at.z},
                                        {0.55f, 1.5f, 0.38f}, body);
                afterhours::draw_sphere({at.x, 1.75f, at.z}, 0.25f,
                                        {240, 205, 170, 255});
              };
              {
                afterhours::ScopedScissor clip(
                    static_cast<int>(r.x), static_cast<int>(r.y),
                    static_cast<int>(r.width), static_cast<int>(r.height));
                afterhours::ScopedMode3D scope(cam);
                afterhours::draw_grid(16, 1.f);
                afterhours::draw_cube_v({-0.6f, 0.45f, -0.25f},
                                        {8.4f, 0.9f, 0.65f}, {130, 95, 65, 255});
                afterhours::draw_cube_v({-0.6f, 0.95f, -0.25f},
                                        {8.7f, 0.1f, 0.85f}, {175, 135, 95, 255});
                for (const Customer &customer : CUSTOMERS)
                  figure(customer.at, customer.body);
                for (size_t i = 0; i < PAD_AT.size(); ++i) {
                  const Phase phase = sim->pads[i].phase();
                  const afterhours::Color color = phase_color(phase);
                  afterhours::draw_cylinder_ex(
                      {PAD_AT[i].x, 0.f, PAD_AT[i].z},
                      {PAD_AT[i].x, 0.07f, PAD_AT[i].z}, 0.92f, 0.92f, 28,
                      {38, 46, 66, 255});
                  afterhours::draw_circle_3d(
                      {PAD_AT[i].x, 0.09f, PAD_AT[i].z}, 0.92f, {0.f, 1.f, 0.f},
                      0.f, color);
                  afterhours::draw_circle_3d(
                      {PAD_AT[i].x, 0.09f, PAD_AT[i].z}, 0.68f, {0.f, 1.f, 0.f},
                      0.f, color);
                }
                figure({-4.8f, 0.f, 1.3f}, {150, 160, 190, 255});
                figure(PAD_AT[1], {90, 200, 150, 255});
                figure(PAD_AT[2], {240, 190, 90, 255});
              }
              // Bars and labels clip to the panel too, or a floater
              // that's risen far enough ends up in the header.
              afterhours::ScopedScissor panel_clip(
                  static_cast<int>(r.x), static_cast<int>(r.y),
                  static_cast<int>(r.width), static_cast<int>(r.height));
              bars_drawn = 0;
              for (size_t i = 0; i < PAD_AT.size(); ++i) {
                afterhours::progress::BarConfig bar;
                bar.fill = phase_color(sim->pads[i].phase());
                bars_drawn += afterhours::progress::bar_3d(
                                  cam, {PAD_AT[i].x, 0.12f, PAD_AT[i].z},
                                  {136.f * s, 18.f * s}, bar_pct(sim->pads[i]),
                                  viewport_w, viewport_h, bar)
                                  .has_value();
              }
              labels_drawn = 0;
              for (const Customer &customer : CUSTOMERS)
                labels_drawn += afterhours::draw_world_label(
                    afterhours::get_default_font(), cam, make_label(customer),
                    viewport_w, viewport_h);
              floaters_drawn = sim->floaters.draw(
                  afterhours::get_default_font(), cam, viewport_w, viewport_h);
            }));

    frame.text(fmt::format("Time · {:.1f}s", seconds), 68, 594, 112, 24, 17,
               {.name = "wl_time_value"});
    // The HUD door of the same bar, under the clock: continuous for the
    // middle pad, and counted segments for how often it has fired.
    const Dwell &middle = sim->pads[1];
    const float middle_pct = bar_pct(middle);
    const int middle_fired = middle.state.times_fired;
    const afterhours::Color middle_color = phase_color(middle.phase());
    div(context, mk(frame.root.ent()),
        frame.layout(68, 640, 390, 40)
            .with_ignore_pointer_events()
            .with_debug_name("wl_hud_bars")
            .with_on_draw_fg([middle_pct, middle_fired, middle_color,
                              s](RectangleType r) {
              afterhours::progress::BarConfig bar;
              bar.fill = middle_color;
              afterhours::progress::bar_2d(
                  {r.x, r.y, 240.f * s, 20.f * s}, middle_pct, bar);
              afterhours::progress::BarConfig counted;
              counted.fill = {170, 130, 240, 255};
              counted.segments = 3;
              afterhours::progress::bar_2d(
                  {r.x + 262.f * s, r.y, 128.f * s, 20.f * s},
                  static_cast<float>(middle_fired) / 3.f, counted);
            }));
    frame.text("bar_2d: the middle pad, and its firings counted", 68, 668,
               390, 22, 15, {.muted = true});

    const std::array<const char *, 3> pad_names{{"Left", "Middle", "Right"}};
    std::array<std::pair<std::string, std::string>, 3> pad_rows;
    for (size_t i = 0; i < pad_rows.size(); ++i) {
      const Dwell &pad = sim->pads[i];
      pad_rows[i] = {
          pad_names[i],
          fmt::format("{} · {:.0f}% · fired {} · {} in it",
                      phase_name(pad.phase()), bar_pct(pad) * 100.f,
                      pad.state.times_fired, pad.volume.count())};
    }
    lab::readouts(frame, 514, 590, 320, pad_rows,
                  {.name_prefix = "wl_pad_row", .label_w = 72});

    // draw_world_label only says whether it drew, so the clamp readout
    // re-projects the edge label at the size the draw will use.
    const auto edge = make_label(CUSTOMERS[3]);
    const auto text_size = afterhours::measure_text(
        afterhours::get_default_font(), edge.text.c_str(), edge.font_size, 1.f);
    const afterhours::Vector2Type label_size{
        text_size.x + edge.icon_size + 8.f + edge.bubble_padding * 2,
        std::max(text_size.y, edge.icon_size) + edge.bubble_padding * 2};
    const auto projection = afterhours::project_world_label(
        cam, {edge.anchor.x, edge.anchor.y + edge.rise, edge.anchor.z},
        viewport_w, viewport_h, label_size,
        {edge.edge, edge.margin, edge.cull_margin});
    const std::array<std::pair<std::string, std::string>, 3> edge_rows{{
        {"True anchor",
         fmt::format("x {:.0f} · y {:.0f}", projection.screen.x / s,
                     projection.screen.y / s)},
        {"Clamped to",
         fmt::format("x {:.0f} to {:.0f}", projection.rect.x / s,
                     (projection.rect.x + projection.rect.width) / s)},
        {"Drawn",
         fmt::format("{} bubbles · {} floaters · {} bars", labels_drawn,
                     floaters_drawn, bars_drawn)},
    }};
    lab::readouts(frame, 890, 590, 322, edge_rows,
                  {.name_prefix = "wl_edge_row", .label_w = 105});
  }
};

REGISTER_EXAMPLE_SCREEN(world_labels_lab, "System Demos",
                        "order bubbles, a clamped edge label, floaters, and "
                        "dwell pads",
                        WorldLabelsLab)
