#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/drawing_helpers.h>
#include <afterhours/src/drawing_helpers_3d.h>
#include <afterhours/src/noise.h>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// CpuMesh carrying a colour per vertex, in the two shapes a quarry needs.
// The heightfield is non-indexed and coloured by height, so the whole
// hillside is one upload and one draw instead of a mesh per tint; the stone
// pile orders its stones bottom first, which is what lets
// draw_mesh_triangles shrink it without re-uploading anything.
struct MeshColorsLab : ScreenSystem<UIContext<InputAction>> {
  static constexpr std::array<int, 4> STONES{{3, 8, 12, 15}};
  int triangles_a_stone = 0; // read off the stone mesh itself

  afterhours::CpuMesh hillside_cpu{};
  afterhours::CpuMesh pile_cpu{};
  afterhours::MeshType hillside{};
  afterhours::MeshType pile{};
  bool loaded = false;
  float stones_t = 2.f / 3.f;

  static afterhours::Color shaded(afterhours::Color c, Vector3Type normal) {
    // Raylib's default material has no light, so an unshaded hillside would
    // read as a flat gradient. The face normal does that work in the vertex
    // colours themselves, which is the stream this screen is about.
    const float light = std::max(
        0.f, normal.x * -0.38f + normal.y * 0.82f + normal.z * 0.43f);
    const float k = 0.66f + 0.40f * light;
    const auto channel = [&](unsigned char v) {
      return static_cast<unsigned char>(
          std::clamp(std::lround(static_cast<float>(v) * k), 0L, 255L));
    };
    return {channel(c.r), channel(c.g), channel(c.b), c.a};
  }

  static afterhours::Color terrain(float t) {
    static constexpr std::array<std::pair<float, afterhours::Color>, 6> STOPS{{
        {0.00f, {18, 110, 120, 255}},
        {0.34f, {58, 142, 132, 255}},
        {0.47f, {225, 200, 140, 255}},
        {0.60f, {96, 150, 84, 255}},
        {0.76f, {190, 96, 56, 255}},
        {1.00f, {244, 238, 228, 255}},
    }};
    t = std::clamp(t, 0.f, 1.f);
    for (size_t i = 1; i < STOPS.size(); ++i) {
      if (t > STOPS[i].first)
        continue;
      return afterhours::gradient_lerp(
          STOPS[i - 1].second, STOPS[i].second,
          (t - STOPS[i - 1].first) / (STOPS[i].first - STOPS[i - 1].first));
    }
    return STOPS.back().second;
  }

  static void push_triangle(afterhours::CpuMesh &mesh,
                            std::array<Vector3Type, 3> corners,
                            std::array<afterhours::Color, 3> colors) {
    using namespace afterhours::detail_3d;
    Vector3Type normal =
        v3_norm(v3_cross(v3_sub(corners[1], corners[0]),
                         v3_sub(corners[2], corners[0])));
    for (size_t i = 0; i < 3; ++i) {
      mesh.vertices.push_back(corners[i]);
      mesh.normals.push_back(normal);
      mesh.texcoords.push_back({0.f, 0.f});
      mesh.colors.push_back(shaded(colors[i], normal));
    }
  }

  void ensure_loaded() {
    if (loaded)
      return;
    loaded = true;
    const afterhours::noise::Noise world{42};
    constexpr int NX = 36, NZ = 20;
    // Height and colour come from the same sample, so a rust top is a top.
    const auto sample = [&](int i, int j) {
      const float x = -7.6f + 8.f * static_cast<float>(i) / NX;
      const float z = -3.2f + 6.4f * static_cast<float>(j) / NZ;
      const float h = world.height(x * 0.55f, z * 0.55f, 5);
      return std::pair{Vector3Type{x, -0.5f + h * 3.0f, z}, terrain(h)};
    };
    for (int j = 0; j < NZ; ++j)
      for (int i = 0; i < NX; ++i) {
        const auto a = sample(i, j), b = sample(i + 1, j);
        const auto c = sample(i, j + 1), d = sample(i + 1, j + 1);
        push_triangle(hillside_cpu, {a.first, c.first, b.first},
                      {a.second, c.second, b.second});
        push_triangle(hillside_cpu, {b.first, c.first, d.first},
                      {b.second, c.second, d.second});
      }

    // Bottom course first, capstones last: a prefix draw can only take
    // stones off the end, so the geometry has to be ordered for it.
    std::vector<Vector3Type> centres;
    for (const float z : {-1.1f, 0.f, 1.1f})
      for (const float x : {3.0f, 4.4f, 5.8f})
        centres.push_back({x, 0.35f, z});
    for (const float z : {-0.55f, 0.55f})
      for (const float x : {3.7f, 5.1f})
        centres.push_back({x, 1.05f, z});
    centres.push_back({3.95f, 1.75f, 0.f});
    centres.push_back({5.15f, 1.75f, 0.f});
    static constexpr std::array<afterhours::Color, 5> STONE{{
        {196, 112, 72, 255},
        {150, 150, 158, 255},
        {216, 186, 140, 255},
        {128, 132, 142, 255},
        {178, 84, 60, 255},
    }};
    const afterhours::CpuMesh cube = afterhours::mesh_sphere(0.68f, 6, 8);
    triangles_a_stone = cube.triangle_count();
    for (size_t stone = 0; stone < centres.size(); ++stone) {
      const float turn =
          static_cast<float>(static_cast<int>(stone * 37) % 5 - 2) * 0.07f;
      const auto place = [&](Vector3Type v) {
        return Vector3Type{
            centres[stone].x + v.x * std::cos(turn) - v.z * std::sin(turn),
            centres[stone].y + v.y * 0.62f,
            centres[stone].z + v.x * std::sin(turn) + v.z * std::cos(turn)};
      };
      // mesh_sphere is indexed; expanding its indices is what makes the pile
      // the non-indexed shape a shrinking range wants.
      for (size_t t = 0; t + 2 < cube.indices.size(); t += 3) {
        std::array<Vector3Type, 3> corners{};
        for (size_t i = 0; i < 3; ++i)
          corners[i] = place(cube.vertices[cube.indices[t + i]]);
        const afterhours::Color c = STONE[stone % STONE.size()];
        push_triangle(pile_cpu, corners, {c, c, c});
      }
    }
    hillside = afterhours::upload_mesh(hillside_cpu);
    pile = afterhours::upload_mesh(pile_cpu);
  }

  static size_t distinct_colors(const afterhours::CpuMesh &mesh) {
    std::set<std::uint32_t> seen;
    for (const auto c : mesh.colors)
      seen.insert((static_cast<std::uint32_t>(c.r) << 16) |
                  (static_cast<std::uint32_t>(c.g) << 8) | c.b);
    return seen.size();
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{.bg_name = "mesh_colors_bg",
                      .centered_stage = true,
                      .stage_width = 1144,
                      .lab_defaults = true});
    const float s = frame.s;
    lab::header(frame, "Vertex colours",
                "A hillside in one draw, and a stone pile that loses stones "
                "without a new upload.",
                {.title_name = "mesh_colors_title"});
    ensure_loaded();
    const int index = std::clamp(
        static_cast<int>(std::lround(stones_t * 3.f)), 0, 3);
    stones_t = static_cast<float>(index) / 3.f;
    const int stones = STONES[static_cast<size_t>(index)];

    // Full width on purpose: the 3D projection is the whole screen and the
    // scissor only clips, so a viewport centred on the screen is the one
    // place the camera looks where you'd expect.
    div(context, mk(frame.root.ent(), 10),
        frame.layout(0, 140, 1144, 420)
            .with_custom_background(frame.theme.surface)
            .with_ignore_pointer_events()
            .with_debug_name("mesh_colors_viewport")
            .with_on_draw_fg([this, stones](RectangleType r) {
              using namespace afterhours;
              ScopedScissor clip(static_cast<int>(r.x),
                                 static_cast<int>(r.y),
                                 static_cast<int>(r.width),
                                 static_cast<int>(r.height));
              draw_rectangle_gradient_v(r, {64, 92, 128, 255},
                                        {168, 188, 204, 255});
              Camera3D cam{};
              cam.position = {0.f, 7.5f, 11.5f};
              cam.target = {0.f, 0.3f, -0.3f};
              cam.up = {0.f, 1.f, 0.f};
              cam.fovy = 46.f;
              cam.projection = camera::PERSPECTIVE;
              ScopedMode3D scope(cam);
              draw_plane({0.f, -0.52f, 0.f}, {20.f, 10.f},
                         {104, 96, 84, 255});
              draw_mesh(hillside, matrix_identity(), {255, 255, 255, 255});
              draw_mesh_triangles(pile, matrix_identity(),
                                  {255, 255, 255, 255},
                                  stones * triangles_a_stone);
            }));

    lab::section(frame, {0, 576, 1144, 104}, "",
                 {.name = "mesh_colors_controls"});
    frame.text(fmt::format("Stones left · {}", stones), 24, 594, 280, 26, 18,
               {.name = "mesh_colors_stones"});
    slider(context, mk(frame.root.ent(), 201), stones_t,
           frame.layout(24, 630, 280, 28)
               .with_corner_radius(8 * s)
               .with_debug_name("mesh_colors_slider"));
    // Every number here is read off the meshes that were uploaded.
    frame.text(fmt::format("Hillside · {} vertices, {} triangles, {} "
                           "colours, no indices",
                           hillside_cpu.vertices.size(),
                           hillside_cpu.triangle_count(),
                           distinct_colors(hillside_cpu)),
               344, 590, 760, 26, 17, {.name = "mesh_colors_hillside"});
    frame.text(fmt::format("Pile · {} vertices, {} triangles, drawing the "
                           "first {}",
                           pile_cpu.vertices.size(),
                           pile_cpu.triangle_count(),
                           stones * triangles_a_stone),
               344, 618, 760, 26, 17,
               {.name = "mesh_colors_pile", .muted = true});
    frame.text("The tint multiplies the vertex colours, so both draws pass "
               "white.",
               344, 646, 760, 24, 16,
               {.name = "mesh_colors_caption", .muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(mesh_colors_lab, "System Demos",
    "a vertex-coloured heightfield and a pile drawn as a prefix",
    MeshColorsLab)
