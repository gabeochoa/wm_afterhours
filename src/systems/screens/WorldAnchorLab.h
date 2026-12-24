#pragma once

#include "CartoTerrain.h"
#include <afterhours/src/plugins/world_anchor.h>
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// The village is placed, not positioned. The cottage takes its lowest
// footprint corner and gets library-sized door steps, the boat rides
// the water surface while its mooring posts stand on the bed, and the
// bird sits on the nearest canopy point. Raising the lake re-anchors
// the boat and leaves everything else where it was.
struct WorldAnchorLab : ScreenSystem<UIContext<InputAction>> {
  bool high_water = false;

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    namespace wa = afterhours::world_anchor;
    auto frame = begin_screen(context, entity, theme_presets::ocean_navy(),
                              ScreenOptions{.bg_name = "anchor_bg",
                                            .centered_stage = true,
                                            .stage_width = 1144,
                                            .lab_defaults = true});
    const float s = frame.s;
    const auto colors = carto_terrain::palette(frame.theme);
    lab::header(frame, "Placed by the world",
                "Cottage, steps, boat and bird, each anchored to the "
                "surface it belongs on.",
                {.title_name = "anchor_title"});

    const float water = high_water ? 0.15f : carto_terrain::WATER_LEVEL;
    const std::vector<afterhours::Vec3> canopy = {
        {-1.5f, 7.0f, 8.f}, {-13.f, 6.4f, 11.f}, {3.f, 5.6f, 13.f}};
    wa::Surfaces surfaces;
    surfaces.terrain_height = carto_terrain::sample;
    surfaces.water_height = [water](float x, float z) -> std::optional<float> {
      return carto_terrain::height(x, z) < water ? std::optional<float>(water)
                                                 : std::nullopt;
    };
    surfaces.canopy_points = [canopy](afterhours::Vec3, float) {
      return canopy;
    };

    const auto cottage =
        wa::anchor(surfaces, wa::Anchor::TerrainMinFootprint, {-8.f, 0.f, 1.f},
                   {.half_extents = {2.3f, 1.8f}});
    const float base = cottage->position.y;
    const float sill = base + 1.25f;
    const auto steps =
        wa::auto_steps(surfaces, {{-8.f, sill, -0.85f}, 0.f, 1.4f},
                       {.max_rise = 0.18f, .run = 0.34f});
    const auto boat =
        wa::anchor(surfaces, wa::Anchor::WaterSurface, {12.f, 0.f, 0.f});
    const auto post =
        wa::anchor(surfaces, wa::Anchor::WaterBed, {8.f, 0.f, -1.5f});
    const auto bird =
        wa::anchor(surfaces, wa::Anchor::NearestCanopy, {0.f, 5.f, 6.f});
    const bool dry_boat =
        wa::anchor(surfaces, wa::Anchor::WaterSurface, {-8.f, 0.f, 1.f})
            .has_value();
    const auto step_boxes = steps->steps;

    div(context, mk(frame.root.ent(), 10),
        frame.layout(0, 140, 1144, 432)
            .with_custom_background(frame.theme.surface)
            .with_corner_radius(12 * s)
            .with_ignore_pointer_events()
            .with_debug_name("anchor_viewport")
            .with_on_draw_fg([colors, water, base, sill, step_boxes,
                              boat = *boat, post = *post, bird = *bird,
                              canopy](RectangleType r) {
              carto_terrain::viewport(
                  r, colors, {4.f, 7.f, -23.f}, {-1.f, 1.0f, 7.f}, 54.f, [&] {
                    carto_terrain::draw_world(colors, water);
                    carto_terrain::trees(colors);
                    carto_terrain::pier(colors, 0.65f);
                    carto_terrain::house(colors, -8.f, 1.f, base, sill);
                    for (const auto &step : step_boxes) {
                      afterhours::draw_cube(step.center, step.size.x,
                                            step.size.y, step.size.z,
                                            colors.rock);
                      afterhours::draw_cube_wires(step.center, step.size.x,
                                                  step.size.y, step.size.z,
                                                  colors.ink);
                    }
                    // The deciduous trees whose crowns the canopy
                    // points name.
                    for (const auto &top : canopy) {
                      const float ground = carto_terrain::height(top.x, top.z);
                      afterhours::draw_cylinder({top.x, ground, top.z}, 0.14f,
                                                0.20f, top.y - ground - 1.2f, 7,
                                                colors.wood);
                      afterhours::draw_sphere({top.x, top.y - 1.0f, top.z},
                                              1.55f, colors.leaf_light);
                      afterhours::draw_sphere(
                          {top.x - 1.1f, top.y - 1.5f, top.z + 0.4f}, 1.0f,
                          colors.leaf);
                      afterhours::draw_sphere(
                          {top.x + 1.0f, top.y - 1.4f, top.z - 0.3f}, 1.05f,
                          colors.leaf_light);
                    }
                    afterhours::draw_sphere({bird.position.x,
                                             bird.position.y + 0.55f,
                                             bird.position.z},
                                            0.46f, colors.marker);
                    afterhours::draw_sphere({bird.position.x - 0.28f,
                                             bird.position.y + 0.88f,
                                             bird.position.z},
                                            0.28f, colors.marker);
                    afterhours::draw_cylinder(
                        {bird.position.x - 0.55f, bird.position.y + 0.82f,
                         bird.position.z},
                        0.02f, 0.09f, 0.12f, 6, colors.amber);
                    // Mooring posts, each standing on its own bed.
                    for (float x : {8.f, 10.5f, 15.5f}) {
                      const float bed = x == 8.f
                                            ? post.position.y
                                            : carto_terrain::height(x, -1.5f);
                      afterhours::draw_cube({x, (bed + 0.75f) / 2.f, -1.5f},
                                            0.20f, 0.75f - bed, 0.20f,
                                            colors.wood);
                    }
                    // Sailboat, hull built from its anchored waterline.
                    const float bx = boat.position.x, by = boat.position.y;
                    const float ring[][2] = {{-2.0f, 0.f},    {-1.25f, -0.60f},
                                             {1.25f, -0.60f}, {2.0f, 0.f},
                                             {1.25f, 0.60f},  {-1.25f, 0.60f}};
                    for (int i = 0; i < 6; ++i) {
                      const auto &a = ring[i];
                      const auto &b = ring[(i + 1) % 6];
                      carto_terrain::quad(
                          {bx + a[0], by + 0.55f, a[1]},
                          {bx + b[0], by + 0.55f, b[1]},
                          {bx + b[0] * 0.72f, by - 0.05f, b[1] * 0.55f},
                          {bx + a[0] * 0.72f, by - 0.05f, a[1] * 0.55f},
                          colors.wood);
                      afterhours::draw_triangle_3d(
                          {bx, by + 0.55f, 0.f}, {bx + a[0], by + 0.55f, a[1]},
                          {bx + b[0], by + 0.55f, b[1]}, colors.wood_light);
                      afterhours::draw_triangle_3d(
                          {bx, by + 0.55f, 0.f}, {bx + b[0], by + 0.55f, b[1]},
                          {bx + a[0], by + 0.55f, a[1]}, colors.wood_light);
                    }
                    afterhours::draw_cylinder({bx - 0.2f, by + 0.5f, 0.f},
                                              0.06f, 0.08f, 4.4f, 7,
                                              colors.wood);
                    const afterhours::Vector3Type sail_top{bx - 0.2f,
                                                           by + 4.75f, 0.f};
                    const afterhours::Vector3Type sail_back{bx + 1.65f,
                                                            by + 0.85f, 0.f};
                    const afterhours::Vector3Type sail_foot{bx - 0.2f,
                                                            by + 0.85f, 0.f};
                    afterhours::draw_triangle_3d(sail_top, sail_back, sail_foot,
                                                 colors.cream);
                    afterhours::draw_triangle_3d(sail_top, sail_foot, sail_back,
                                                 colors.cream);
                    const afterhours::Vector3Type jib{bx - 1.8f, by + 0.85f,
                                                      0.f};
                    afterhours::draw_triangle_3d(sail_top, sail_foot, jib,
                                                 colors.paper);
                    afterhours::draw_triangle_3d(sail_top, jib, sail_foot,
                                                 colors.paper);
                  });
            }));

    frame.panel(0, 588, 1144, 104, "anchor_controls");
    frame.text(std::format("Cottage base {:.2f} m · {} steps", base,
                           step_boxes.size()),
               24, 606, 360, 32, 22, {.name = "anchor_cottage", .bold = true});
    frame.text("Lowest footprint corner, even rises to the door", 24, 646, 380,
               26, 15, {.name = "anchor_cottage_detail", .muted = true});
    frame.text(std::format("Boat {:.2f} m · bed post {:.2f} m",
                           boat->position.y, post->position.y),
               420, 606, 360, 32, 22, {.name = "anchor_boat", .bold = true});
    frame.text(dry_boat ? "A boat anchor inland answered, wrongly"
                        : "A boat anchor inland answers nothing",
               420, 646, 380, 26, 15,
               {.name = "anchor_boat_detail", .muted = true});
    frame.text(std::format("Bird {:.1f} m up", bird->position.y), 800, 606, 200,
               32, 22, {.name = "anchor_bird", .bold = true});
    if (frame.button(high_water ? "Lower the lake" : "Raise the lake", 800, 640,
                     190,
                     {.name = "anchor_water", .primary = true, .height = 40}))
      high_water = !high_water;
  }
};

REGISTER_EXAMPLE_SCREEN(world_anchor_lab, "System Demos",
                        "a cottage, door steps, boat and bird anchored to "
                        "their surfaces",
                        WorldAnchorLab)
