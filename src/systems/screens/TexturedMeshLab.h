#pragma once

#include "../../plugins/artwork/artwork_atlas.h"
#include "../../plugins/artwork/artwork_frames.h"
#include "../../plugins/screen_kit/toss_rock_lab.h"
#include <afterhours/src/drawing_helpers_3d.h>
#include <afterhours/src/image.h>
#include <fmt/format.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

struct TexturedMeshLab : ScreenSystem<UIContext<InputAction>> {
  static constexpr afterhours::Color SKY = {176, 205, 224, 255};
  static constexpr afterhours::Color INK_ON_SKY = {30, 42, 58, 255};
  static constexpr afterhours::Color CUBE_BASE = {34, 82, 92, 255};
  static constexpr afterhours::Color EDGE = {22, 30, 42, 255};
  static constexpr afterhours::Color UNTINTED = {255, 255, 255, 255};

  struct CellMesh {
    afterhours::MeshType mesh{};
    bool mapped = false;
    Vector2Type uv_min{};
    Vector2Type uv_max{};
  };

  artwork::Atlas atlas;
  raylib::Texture2D atlas_texture{};
  std::array<CellMesh, artwork::cafe_frames.size()> cells{};
  afterhours::MeshType base_mesh{};
  afterhours::OwnedTexture patchwork{};
  afterhours::OwnedTexture floor_tile{};
  bool loaded = false;
  float cell_t = 0.5f;    // flower, the middle cell
  float repeats_t = 1.f / 3.f;

  void ensure_loaded() {
    if (loaded)
      return;
    loaded = true;
    base_mesh = afterhours::upload_mesh(afterhours::mesh_cube(2.5f, 2.5f, 2.5f));
    atlas.load("cafe.png");
    atlas_texture = atlas.sprite(artwork::cafe_frames[0]).texture;
    if (atlas_texture.id != 0) {
      for (size_t i = 0; i < cells.size(); ++i) {
        afterhours::CpuMesh cube = afterhours::mesh_cube(2.6f, 2.6f, 2.6f);
        cells[i].mapped = afterhours::remap_texcoords(
            cube, artwork::cafe_frames[i],
            {static_cast<float>(atlas_texture.width),
             static_cast<float>(atlas_texture.height)});
        cells[i].uv_min = cube.texcoords.front();
        cells[i].uv_max = cube.texcoords.front();
        for (const Vector2Type uv : cube.texcoords) {
          cells[i].uv_min.x = std::min(cells[i].uv_min.x, uv.x);
          cells[i].uv_min.y = std::min(cells[i].uv_min.y, uv.y);
          cells[i].uv_max.x = std::max(cells[i].uv_max.x, uv.x);
          cells[i].uv_max.y = std::max(cells[i].uv_max.y, uv.y);
        }
        cells[i].mesh = afterhours::upload_mesh(cube);
      }
    }
    constexpr int SIDE = 64;
    const std::array<afterhours::Color, 4> quadrants = {{
        {214, 92, 74, 255},
        {232, 184, 82, 255},
        {52, 128, 140, 255},
        {240, 232, 210, 255},
    }};
    std::vector<std::uint8_t> pixels(static_cast<size_t>(SIDE) * SIDE * 4);
    for (int y = 0; y < SIDE; ++y)
      for (int x = 0; x < SIDE; ++x) {
        const afterhours::Color c =
            quadrants[static_cast<size_t>((y >= SIDE / 2) * 2 +
                                          (x >= SIDE / 2))];
        const size_t at = (static_cast<size_t>(y) * SIDE + x) * 4;
        pixels[at] = c.r;
        pixels[at + 1] = c.g;
        pixels[at + 2] = c.b;
        pixels[at + 3] = c.a;
      }
    patchwork = afterhours::OwnedTexture::from_rgba(
        pixels, SIDE, SIDE, afterhours::graphics::TEXTURE_FILTER_POINT);
    if (auto checks = afterhours::gen_image_checked(
            64, 64, 2, 2, {226, 222, 206, 255}, {88, 104, 124, 255}))
      floor_tile = afterhours::texture_from_image(*checks);
    patchwork.set_wrap(afterhours::TEXTURE_WRAP_REPEAT);
    floor_tile.set_wrap(afterhours::TEXTURE_WRAP_REPEAT);
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{.bg_name = "textured_mesh_bg",
                      .root_name = "textured_mesh_root",
                      .centered_stage = true,
                      .stage_width = 1144,
                      .lab_defaults = true});
    const float s = frame.s;
    ensure_loaded();

    const size_t cell = toss_rock_lab::snap(cell_t, 5);
    const int repeats = static_cast<int>(toss_rock_lab::snap(repeats_t, 4)) + 1;
    const auto region = artwork::cafe_frames[cell];
    const std::string cell_name(artwork::cafe_frame_names[cell]);

    lab::header(frame, "Textured meshes",
                "An uploaded cube wears one cell of the cafe atlas. The "
                "library borrows the material, so this screen never owns one.",
                {.title_name = "textured_mesh_title"});

    toss_rock_lab::viewport(frame, SKY, "textured_mesh_viewport",
        [this, cell, repeats] {
              auto cam = toss_rock_lab::camera(
                                  {5.f, 4.8f, 10.5f}, {-0.2f, 1.1f, 0.f}, 46.f);
              afterhours::ScopedMode3D scope(cam);
              if (floor_tile.valid())
                afterhours::draw_textured_quad_3d(
                    floor_tile.handle, {-6.5f, 0.f, 3.8f}, {6.5f, 0.f, 3.8f},
                    {6.5f, 0.f, -3.8f}, {-6.5f, 0.f, -3.8f}, UNTINTED,
                    {static_cast<float>(repeats * 3),
                     static_cast<float>(repeats * 2)});
              // Mesh, not immediate: draw_mesh_textured won't flush the batch.
              afterhours::draw_mesh(
                  base_mesh, afterhours::matrix_translate(-2.7f, 1.3f, 0.f),
                  CUBE_BASE);
              if (cells[cell].mapped)
                afterhours::draw_mesh_textured(
                    cells[cell].mesh, atlas_texture,
                    afterhours::matrix_translate(-2.7f, 1.3f, 0.f), UNTINTED);
              afterhours::draw_cube_wires({-2.7f, 1.3f, 0.f}, 2.62f, 2.62f,
                                          2.62f, EDGE);
              if (patchwork.valid())
                afterhours::draw_textured_cube(
                    patchwork.handle, {2.5f, 1.1f, 0.2f}, 2.2f, 2.2f, 2.2f,
                    UNTINTED,
                    {static_cast<float>(repeats),
                     static_cast<float>(repeats)});
              afterhours::draw_cube_wires({2.5f, 1.1f, 0.2f}, 2.22f, 2.22f,
                                          2.22f, EDGE);
        });
    frame.text("draw_mesh_textured", 300, 160, 260, 24, 17,
               {.name = "textured_mesh_label_atlas",
                .bold = true,
                .color = INK_ON_SKY});
    frame.text("draw_textured_cube", 716, 160, 260, 24, 17,
               {.name = "textured_mesh_label_cube",
                .bold = true,
                .color = INK_ON_SKY});

    frame.text(fmt::format("Atlas cell · {}", cell_name), 0, 574, 320, 24, 17,
               {.name = "textured_mesh_cell_value", .muted = true});
    slider(context, mk(frame.root.ent(), 21), cell_t,
           frame.layout(0, 598, 320, 28)
               .with_corner_radius(8 * s)
               .with_debug_name("textured_mesh_cell"));
    frame.text(fmt::format("Tile repeats · {}", repeats), 0, 634, 320, 24, 17,
               {.name = "textured_mesh_repeats_value", .muted = true});
    slider(context, mk(frame.root.ent(), 23), repeats_t,
           frame.layout(0, 658, 320, 28)
               .with_corner_radius(8 * s)
               .with_debug_name("textured_mesh_repeats"));

    toss_rock_lab::readout_column(frame, "Atlas mesh", 360, 380, 400,
        "textured_mesh_atlas", {
        {"", fmt::format("cafe.png {}x{} · {} at {:.0f},{:.0f} {:.0f}x{:.0f}",
                         atlas_texture.width, atlas_texture.height, cell_name,
                         region.x, region.y, region.width, region.height)},
        {"", fmt::format("remapped UV {:.3f},{:.3f} to {:.3f},{:.3f}",
                         cells[cell].uv_min.x, cells[cell].uv_min.y,
                         cells[cell].uv_max.x, cells[cell].uv_max.y)},
        {"", cells[cell].mapped
                 ? "remap_texcoords accepted the region before upload"
                 : "remap_texcoords refused the region"},
        });

    toss_rock_lab::readout_column(frame, "Tiling", 792, 352, 352,
        "textured_mesh_tiling", {
        {"", fmt::format("draw_textured_cube · {}x{} repeats", repeats,
                         repeats)},
        {"", fmt::format("draw_textured_quad_3d · floor {}x{}", repeats * 3,
                         repeats * 2)},
        {"", "TEXTURE_WRAP_REPEAT is this screen's choice"},
        });
  }
};

REGISTER_EXAMPLE_SCREEN(textured_mesh_lab, "System Demos",
                        "textured meshes from an atlas cell, with a tiled "
                        "cube and floor",
                        TexturedMeshLab)
