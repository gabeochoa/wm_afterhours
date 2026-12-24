#pragma once

#include "CartoTerrain.h"
#include <afterhours/src/plugins/horizon_culler.h>
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// The culler's own answers, drawn top-down: every prop on the map is
// coloured by is_occluded(), and the chart is bin_elevations() itself,
// saddle dip and all. Raising the camera rebuilds the horizon.
struct HorizonCullerLab : ScreenSystem<UIContext<InputAction>> {
  bool high_camera = false;

  struct Prop {
    float x, z, top;
    bool tower = false;
  };

  static std::vector<Prop> props() {
    std::vector<Prop> out;
    int i = 0;
    const auto jitter = [&](float seed) { return std::sin(float(i) * seed); };
    const auto add = [&](float x, float z, float top) {
      ++i;
      const float px = x + jitter(12.9898f) * 4.f;
      const float pz = z + jitter(78.233f) * 3.f;
      if (carto_terrain::height(px, pz) > carto_terrain::WATER_LEVEL)
        out.push_back({px, pz, top < 0.f ? (i % 5 ? 7.f : 11.f) : top});
    };
    for (float z = 135.f; z <= 215.f; z += 13.f)
      for (float x = -150.f; x <= 150.f; x += 15.f)
        add(x, z, -1.f);
    for (float z = 18.f; z <= 75.f; z += 14.f)
      for (float x = -90.f; x <= 90.f; x += 18.f)
        add(x, z, 7.f);
    out.push_back({-55.f, 175.f, 62.f, true});
    return out;
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(context, entity, theme_presets::ocean_navy(),
                              ScreenOptions{.bg_name = "horizon_bg",
                                            .centered_stage = true,
                                            .stage_width = 1144,
                                            .lab_defaults = true});
    const float s = frame.s;
    const auto colors = carto_terrain::palette(frame.theme);
    lab::header(frame, "Horizon culler",
                "Cull what the ridge hides. The props showing through the "
                "saddle stay.",
                {.title_name = "horizon_title"});

    const float camera_y = high_camera ? 55.f : 6.f;
    afterhours::HorizonOptions options;
    options.near_metres = 10.f;
    options.far_metres = 300.f;
    afterhours::HorizonCuller culler(options);
    culler.build(carto_terrain::sample, {0.f, camera_y, 0.f}, 0.f);
    const auto all = props();
    std::vector<bool> culled;
    int culled_count = 0;
    for (const auto &p : all) {
      const float ground = carto_terrain::height(p.x, p.z);
      const bool hidden =
          culler.is_occluded({p.x - 3.f, ground, p.z - 3.f},
                             {p.x + 3.f, ground + p.top, p.z + 3.f});
      culled.push_back(hidden);
      culled_count += hidden;
    }
    const auto elevations = culler.bin_elevations();

    // Map: x -175..175 across, z -28..220 up the page.
    div(context, mk(frame.root.ent(), 10),
        frame.layout(0, 140, 760, 540)
            .with_custom_background(frame.theme.surface)
            .with_corner_radius(12 * s)
            .with_ignore_pointer_events()
            .with_debug_name("horizon_map")
            .with_on_draw_fg([colors, all, culled,
                              theme = frame.theme](RectangleType r) {
              afterhours::ScopedScissor clip(
                  static_cast<int>(r.x), static_cast<int>(r.y),
                  static_cast<int>(r.width), static_cast<int>(r.height));
              const auto px = [&](float x) {
                return r.x + (x + 175.f) / 350.f * r.width;
              };
              const auto py = [&](float z) {
                return r.y + r.height - (z + 28.f) / 248.f * r.height;
              };
              for (float x = -175.f; x < 175.f; x += 3.5f)
                for (float z = -28.f; z < 220.f; z += 3.5f) {
                  const float h = carto_terrain::height(x + 1.75f, z + 1.75f);
                  auto color =
                      carto_terrain::ground_color(colors, x + 1.75f, z + 1.75f);
                  if (h < carto_terrain::WATER_LEVEL)
                    color = colors.water;
                  if (h >= carto_terrain::WATER_LEVEL)
                    color = carto_terrain::shade(color, x + 1.75f, z + 1.75f);
                  afterhours::draw_rectangle({px(x), py(z + 3.5f),
                                              r.width * 3.5f / 350.f + 1.f,
                                              r.height * 3.5f / 248.f + 1.f},
                                             color);
                }
              const float fov = 65.f * 3.14159265f / 180.f;
              const Vector2Type eye{px(0), py(0)};
              const Vector2Type left{px(-300.f * std::sin(fov)),
                                     py(300.f * std::cos(fov))};
              const Vector2Type right{px(300.f * std::sin(fov)),
                                      py(300.f * std::cos(fov))};
              afterhours::draw_triangle(
                  eye, left, right,
                  afterhours::colors::opacity_pct(theme.font, 0.10f));
              for (Vector2Type end : {left, right})
                afterhours::draw_line_ex(
                    eye, end, 1.5f,
                    afterhours::colors::opacity_pct(theme.font, 0.55f));
              for (size_t i = 0; i < all.size(); ++i) {
                const Vector2Type at{px(all[i].x), py(all[i].z)};
                if (all[i].tower) {
                  afterhours::draw_circle_v(at, 8.f, colors.ink);
                  afterhours::draw_circle_v(at, 6.f, colors.marker);
                  afterhours::draw_circle_v(at, 2.5f, colors.paper);
                } else if (culled[i]) {
                  afterhours::draw_circle_v(
                      at, 3.4f,
                      afterhours::colors::mix(theme.font_muted, theme.surface,
                                              0.45f));
                } else {
                  afterhours::draw_circle_v(at, 5.f, colors.ink);
                  afterhours::draw_circle_v(at, 3.8f, colors.amber);
                }
              }
              afterhours::draw_circle_v(eye, 9.f, colors.paper);
              afterhours::draw_circle_v(eye, 6.f, colors.ink);
              afterhours::draw_circle_v(eye, 2.5f, colors.paper);
            }));
    const auto map_text = [&](const std::string &label, float x, float z,
                              const std::string &name) {
      frame.text(label, (x + 175.f) / 350.f * 760.f + 8.f,
                 140.f + 540.f - (z + 28.f) / 248.f * 540.f - 10.f, 120, 24, 17,
                 {.name = name, .bold = true, .color = colors.ink});
    };
    map_text("ridge", -112.f, 112.f, "horizon_ridge_label");
    map_text("saddle", 36.f, 98.f, "horizon_saddle_label");
    map_text("tower", -50.f, 178.f, "horizon_tower_label");
    map_text("camera", 4.f, 2.f, "horizon_camera_label");
    frame.text(
        "lake", 520, 640, 80, 24, 17,
        {.name = "horizon_lake_label", .bold = true, .color = colors.ink});

    auto panel = frame.panel(784, 140, 360, 540, "horizon_panel");
    (void)panel;
    frame.text(std::format("{} of {} props culled", culled_count, all.size()),
               808, 164, 320, 38, 28, {.name = "horizon_culled", .bold = true});
    frame.text(std::format("Camera {} m up, looking north. {} azimuth bins.",
                           int(camera_y), elevations.size()),
               808, 206, 320, 52, 17,
               {.name = "horizon_camera", .muted = true});
    div(context, mk(frame.root.ent(), 20),
        frame.layout(808, 272, 312, 170)
            .with_custom_background(frame.theme.background)
            .with_corner_radius(8 * s)
            .with_ignore_pointer_events()
            .with_debug_name("horizon_bins")
            .with_on_draw_fg(
                [elevations, colors, theme = frame.theme](RectangleType r) {
                  const float zero = r.y + r.height * 0.80f;
                  afterhours::draw_line_ex({r.x + 6, zero},
                                           {r.x + r.width - 6, zero}, 1.f,
                                           theme.font_muted);
                  const float w = (r.width - 16.f) / float(elevations.size());
                  for (size_t i = 0; i < elevations.size(); ++i) {
                    if (!std::isfinite(elevations[i]))
                      continue;
                    const float degrees = elevations[i] * 180.f / 3.14159265f;
                    const float h = degrees / 17.f * r.height * 0.72f;
                    afterhours::draw_rectangle(
                        {r.x + 8.f + float(i) * w, std::min(zero, zero - h),
                         std::max(1.f, w - 0.5f), std::max(2.f, std::abs(h))},
                        colors.water_light);
                  }
                }));
    frame.text("Horizon elevation by azimuth", 808, 450, 320, 24, 16,
               {.name = "horizon_bins_label", .muted = true});
    div(context, mk(frame.root.ent(), 21),
        frame.layout(808, 492, 312, 64)
            .with_ignore_pointer_events()
            .with_debug_name("horizon_legend")
            .with_on_draw_fg([colors, theme = frame.theme, s](RectangleType r) {
              afterhours::draw_circle_v({r.x + 8 * s, r.y + 12 * s}, 6 * s,
                                        colors.amber);
              afterhours::draw_circle_v(
                  {r.x + 8 * s, r.y + 42 * s}, 5 * s,
                  afterhours::colors::mix(theme.font_muted, theme.surface,
                                          0.45f));
            }));
    frame.text(std::format("Kept ({})", all.size() - culled_count), 832, 490,
               200, 26, 17, {.name = "horizon_kept"});
    frame.text(std::format("Behind the ridge ({})", culled_count), 832, 520,
               260, 26, 17, {.name = "horizon_hidden"});
    if (frame.button(high_camera ? "Lower the camera" : "Raise the camera", 808,
                     592, 220,
                     {.name = "horizon_raise", .primary = true, .height = 44}))
      high_camera = !high_camera;
  }
};

REGISTER_EXAMPLE_SCREEN(horizon_culler_lab, "System Demos",
                        "CPU horizon culling over a ridged map, saddle and "
                        "all",
                        HorizonCullerLab)
