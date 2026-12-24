#pragma once

#include "CartoTerrain.h"
#include <afterhours/src/plugins/surface_material.h>
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// One downward probe ray over the lake shore. The terrain answers
// grass, sand and its dirt path; the pier, boulder and water are
// tagged shapes, and raycast_surface() hands back whichever hit is
// nearest -- boards over water, not water through boards.
struct SurfaceMaterialLab : ScreenSystem<UIContext<InputAction>> {
  enum : afterhours::MaterialID { GRASS = 1, SAND, PATH, ROCK, WATER, BOARDS };
  static constexpr float DECK_Y = 0.65f;

  int probe = 2;
  std::optional<afterhours::HeightfieldSurface> ground;

  void ensure_ground() {
    if (ground)
      return;
    afterhours::HeightfieldSurface field;
    field.height = carto_terrain::height;
    field.bounds = {{-44.f, 0.f, -16.f}, {44.f, 0.f, 28.f}};
    field.default_material = GRASS;
    field.step = 0.25f;
    field.material_at = [](float x, float z) {
      return carto_terrain::height(x, z) < carto_terrain::WATER_LEVEL + 0.55f
                 ? afterhours::MaterialID(SAND)
                 : afterhours::NO_MATERIAL;
    };
    field.materials = afterhours::IndexedGrid<afterhours::MaterialID>(
        -44.f, -16.f, 1.f, 88, 44);
    for (int cx = 0; cx < 88; ++cx)
      for (int cz = 0; cz < 44; ++cz) {
        const float x = -43.5f + float(cx), z = -15.5f + float(cz);
        const float curve = 3.5f + 2.2f * std::sin((x + 14.f) * 0.22f);
        if (x > -17.f && x < 3.f && std::abs(z - curve) < 1.1f)
          field.materials.set(cx, cz, PATH);
      }
    ground = std::move(field);
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    ensure_ground();
    auto frame = begin_screen(context, entity, theme_presets::ocean_navy(),
                              ScreenOptions{.bg_name = "surface_bg",
                                            .centered_stage = true,
                                            .stage_width = 1144,
                                            .lab_defaults = true});
    const float s = frame.s;
    const auto colors = carto_terrain::palette(frame.theme);
    lab::header(frame, "What the ray landed on",
                "Move the probe. The hit names its material, not just its "
                "point.",
                {.title_name = "surface_title"});

    struct Spot {
      const char *button;
      const char *name;
      float x, z;
    };
    const Spot spots[] = {{"Grass", "surface_grass", -11.f, -2.f},
                          {"Boulder", "surface_rock", -3.5f, -5.f},
                          {"Pier boards", "surface_boards", 7.f, 3.5f},
                          {"Lake", "surface_water", 13.f, -3.f},
                          {"Off the map", "surface_off", 20.f, 44.f}};
    const float boulder_y = carto_terrain::height(-3.5f, -5.f) + 0.55f;
    const std::vector<afterhours::CollisionShape> shapes = {
        afterhours::CollisionShape::make_box(
            {{2.5f, DECK_Y - 0.16f, 2.75f}, {9.8f, DECK_Y, 4.25f}}, BOARDS),
        afterhours::CollisionShape::make_sphere({-3.5f, boulder_y, -5.f}, 1.25f,
                                                ROCK),
        afterhours::CollisionShape::make_box(
            {{1.f, carto_terrain::WATER_LEVEL - 0.3f, -16.f},
             {60.f, carto_terrain::WATER_LEVEL, 28.f}},
            WATER),
    };
    const auto cast = [&](const Spot &spot) {
      return afterhours::raycast_surface({{spot.x, 16.f, spot.z}, {0, -1, 0}},
                                         shapes, &*ground);
    };
    const auto hit = cast(spots[probe]);
    const auto material_name = [](afterhours::MaterialID m) {
      switch (m) {
      case GRASS:
        return "grass";
      case SAND:
        return "sand";
      case PATH:
        return "dirt path";
      case ROCK:
        return "rock";
      case WATER:
        return "water";
      case BOARDS:
        return "boards";
      default:
        return "nothing";
      }
    };

    std::vector<afterhours::SurfaceHit> spot_hits;
    for (const auto &spot : spots)
      spot_hits.push_back(cast(spot));
    div(context, mk(frame.root.ent(), 10),
        frame.layout(0, 140, 1144, 432)
            .with_custom_background(frame.theme.surface)
            .with_corner_radius(12 * s)
            .with_ignore_pointer_events()
            .with_debug_name("surface_viewport")
            .with_on_draw_fg([this, colors, hit, spot_hits,
                              boulder_y](RectangleType r) {
              const auto tint = [this, colors](float x, float z) {
                switch (ground->material(x, z)) {
                case PATH:
                  return colors.path;
                case SAND:
                  return colors.sand;
                default:
                  return colors.grass;
                }
              };
              carto_terrain::viewport(
                  r, colors, {3.f, 6.f, -20.f}, {0.f, 1.0f, 7.f}, 55.f, [&] {
                    carto_terrain::draw_world(colors,
                                              carto_terrain::WATER_LEVEL, tint);
                    carto_terrain::trees(colors);
                    carto_terrain::pier(colors, DECK_Y);
                    afterhours::draw_sphere({-3.5f, boulder_y, -5.f}, 1.25f,
                                            colors.rock);
                    afterhours::draw_sphere({-2.3f, boulder_y - 0.55f, -4.2f},
                                            0.55f, colors.rock);
                    for (int i = 0; i < 4; ++i) {
                      const auto spot_hit = spot_hits[i];
                      if (!spot_hit)
                        continue;
                      auto at = spot_hit.collision.point;
                      at.y += 0.12f;
                      afterhours::draw_circle_3d(
                          at, i == probe ? 1.0f : 0.7f, {0, 1, 0}, 0.f,
                          i == probe ? colors.marker : colors.paper);
                    }
                    if (hit) {
                      const auto point = hit.collision.point;
                      afterhours::draw_cylinder({point.x, point.y, point.z},
                                                0.05f, 0.05f, 6.0f, 8,
                                                colors.marker);
                      afterhours::draw_sphere(point, 0.30f, colors.marker);
                      afterhours::draw_sphere(
                          {point.x, point.y + 6.0f, point.z}, 0.24f,
                          colors.marker);
                      afterhours::draw_triangle_3d(
                          {point.x, point.y + 6.0f, point.z},
                          {point.x + 1.7f, point.y + 5.55f, point.z},
                          {point.x, point.y + 5.1f, point.z}, colors.marker);
                      afterhours::draw_triangle_3d(
                          {point.x, point.y + 6.0f, point.z},
                          {point.x, point.y + 5.1f, point.z},
                          {point.x + 1.7f, point.y + 5.55f, point.z},
                          colors.marker);
                    }
                  });
            }));

    frame.panel(0, 588, 1144, 104, "surface_controls");
    frame.text(hit ? std::format("Material: {}", material_name(hit.material))
                   : "Material: no hit",
               24, 606, 330, 38, 29,
               {.name = "surface_material", .bold = true});
    frame.text(
        hit ? std::format("{} · {:.2f} m up · ray ran {:.1f} m",
                          hit.from_heightfield ? "heightfield" : "tagged shape",
                          hit.collision.point.y, hit.collision.distance)
            : "Past the field's bounds, and no shape there either.",
        24, 650, 420, 26, 16, {.name = "surface_detail", .muted = true});
    float x = 470.f;
    for (int i = 0; i < 5; ++i) {
      const float w = i == 2 || i == 4 ? 138.f : 104.f;
      if (frame.button(
              spots[i].button, x, 620, w,
              {.name = spots[i].name, .primary = probe == i, .height = 44}))
        probe = i;
      x += w + 12.f;
    }
  }
};

REGISTER_EXAMPLE_SCREEN(surface_material_lab, "System Demos",
                        "a probe ray that names grass, rock, boards and "
                        "water",
                        SurfaceMaterialLab)
