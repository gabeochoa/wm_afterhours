#pragma once

// One procedural village for the lighting labs, so sixteen lanterns, a
// shadow map and a clock are all judged on geometry a game would ship
// rather than on a box over a plane. It owns placement only: colours come
// from the caller's theme, and every screen draws the pieces through its
// own shader path (mesh and material, shadow receiver, or unlit glow).

#include <afterhours/ah.h>
#include <afterhours/src/drawing_helpers_3d.h>
#include <afterhours/src/plugins/effects.h>
#include <afterhours/src/plugins/files.h>
#include <afterhours/src/plugins/models.h>
#include <array>
#include <format>
#include <string>
#include <vector>

namespace village3d {

struct Palette {
  afterhours::Color ground{};
  afterhours::Color hill{};
  afterhours::Color road{};
  afterhours::Color walk{};
  std::array<afterhours::Color, 3> walls{};
  std::array<afterhours::Color, 2> roofs{};
  afterhours::Color trim{};
  afterhours::Color door{};
  afterhours::Color leaves{};
  afterhours::Color leaves_dark{};
  afterhours::Color trunk{};
  afterhours::Color post{};
  afterhours::Color window{};
};

enum class MeshKind { Plane, Cube, Roof, Cylinder, Cone, Sphere };

struct Piece {
  MeshKind mesh;
  afterhours::MatrixType transform;
  afterhours::Color color;
  bool casts = true;
};

struct Village {
  std::vector<Piece> lit;
  std::vector<Piece> windows;
  std::vector<afterhours::Vector3Type> lanterns;
};

struct Meshes {
  afterhours::MeshType plane{};
  afterhours::MeshType cube{};
  afterhours::MeshType roof{};
  afterhours::MeshType cylinder{};
  afterhours::MeshType cone{};
  afterhours::MeshType sphere{};
  bool loaded = false;

  void ensure() {
    if (loaded)
      return;
    loaded = true;
    plane = afterhours::upload_mesh(afterhours::mesh_plane(1.f, 1.f, 1, 1));
    cube = afterhours::upload_mesh(afterhours::mesh_cube(1.f, 1.f, 1.f));
    roof = afterhours::upload_mesh(gable_roof());
    cylinder =
        afterhours::upload_mesh(afterhours::mesh_cylinder(.5f, .5f, 1.f, 10));
    cone = afterhours::upload_mesh(afterhours::mesh_cone(.5f, 1.f, 12));
    sphere = afterhours::upload_mesh(afterhours::mesh_sphere(.5f, 12, 18));
  }

  afterhours::MeshType &get(MeshKind kind) {
    switch (kind) {
    case MeshKind::Plane:
      return plane;
    case MeshKind::Roof:
      return roof;
    case MeshKind::Cylinder:
      return cylinder;
    case MeshKind::Cone:
      return cone;
    case MeshKind::Sphere:
      return sphere;
    case MeshKind::Cube:
    default:
      return cube;
    }
  }

  // Eaves at y=0 and the ridge along z at y=1, so scale is width, rise and
  // length and the transform sits on top of the walls.
  static afterhours::CpuMesh gable_roof() {
    using afterhours::detail_3d::push_quad;
    afterhours::CpuMesh mesh;
    const afterhours::Vector3Type lf{-.5f, 0.f, .5f}, lb{-.5f, 0.f, -.5f},
        rb{.5f, 0.f, -.5f}, rf{.5f, 0.f, .5f}, tf{0.f, 1.f, .5f},
        tb{0.f, 1.f, -.5f};
    push_quad(mesh, lb, lf, tf, tb);
    push_quad(mesh, rf, rb, tb, tf);
    push_quad(mesh, lf, rf, tf, tf);
    push_quad(mesh, rb, lb, tb, tb);
    return mesh;
  }
};

inline Village build(const Palette &p) {
  Village v;
  const auto add = [&](MeshKind mesh, afterhours::Vector3Type pos,
                       afterhours::Vector3Type scale, afterhours::Color color,
                       float yaw = 0.f, bool casts = true) {
    v.lit.push_back(
        {mesh, afterhours::model_transform(pos, yaw, scale), color, casts});
  };

  add(MeshKind::Plane, {0.f, 0.f, -6.f}, {62.f, 1.f, 70.f}, p.ground);
  add(MeshKind::Plane, {0.f, .02f, -4.f}, {5.6f, 1.f, 50.f}, p.road, 0.f,
      false);
  for (const float x : {-3.55f, 3.55f})
    add(MeshKind::Plane, {x, .04f, -4.f}, {1.5f, 1.f, 50.f}, p.walk, 0.f,
        false);
  // Hills close the horizon instead of leaving the ground plane's edge
  // hanging against the sky.
  add(MeshKind::Sphere, {-19.f, -1.2f, -34.f}, {30.f, 8.f, 16.f}, p.hill, 0.f,
      false);
  add(MeshKind::Sphere, {17.f, -1.6f, -36.f}, {34.f, 9.f, 18.f}, p.hill, 0.f,
      false);
  add(MeshKind::Sphere, {-27.f, -2.f, -8.f}, {20.f, 7.f, 26.f}, p.hill, 0.f,
      false);
  add(MeshKind::Sphere, {28.f, -2.2f, -2.f}, {20.f, 7.f, 28.f}, p.hill, 0.f,
      false);

  struct House {
    float x, z, w, h, d, rise;
    int wall, roof;
  };
  const House houses[] = {
      {-8.0f, 11.5f, 5.2f, 3.4f, 4.6f, 1.7f, 0, 0},
      {-8.3f, 5.0f, 5.8f, 4.4f, 5.0f, 2.0f, 1, 1},
      {-7.9f, -1.5f, 5.0f, 3.0f, 4.4f, 1.5f, 2, 0},
      {-8.4f, -8.0f, 6.0f, 4.8f, 5.2f, 2.1f, 0, 1},
      {-8.0f, -14.5f, 5.2f, 3.6f, 4.8f, 1.7f, 2, 1},
      {-8.2f, -20.5f, 5.6f, 4.2f, 4.6f, 1.9f, 1, 0},
      {8.1f, 8.5f, 5.4f, 4.6f, 5.0f, 2.0f, 2, 1},
      {7.9f, 2.0f, 5.0f, 3.2f, 4.4f, 1.6f, 0, 0},
      {8.4f, -4.5f, 6.0f, 4.4f, 5.2f, 2.1f, 1, 0},
      {8.0f, -11.0f, 5.2f, 3.4f, 4.6f, 1.6f, 2, 1},
      {8.3f, -17.5f, 5.8f, 4.8f, 5.0f, 2.0f, 0, 1},
      {8.0f, -23.0f, 5.2f, 3.6f, 4.4f, 1.7f, 1, 0},
  };
  for (const House &h : houses) {
    const float facing = h.x < 0.f ? 1.f : -1.f;
    add(MeshKind::Cube, {h.x, h.h / 2, h.z}, {h.w, h.h, h.d},
        p.walls[static_cast<size_t>(h.wall)]);
    add(MeshKind::Roof, {h.x, h.h, h.z}, {h.w + .7f, h.rise, h.d + .7f},
        p.roofs[static_cast<size_t>(h.roof)]);
    add(MeshKind::Cube, {h.x + facing * (h.w / 2 + .05f), .95f, h.z},
        {.12f, 1.9f, .95f}, p.door);
    add(MeshKind::Cube, {h.x + facing * (h.w / 2 + .35f), 2.15f, h.z},
        {.8f, .12f, 1.5f}, p.trim);
    add(MeshKind::Cube, {h.x - facing * 1.f, h.h + h.rise - .2f, h.z - 1.2f},
        {.55f, 1.3f, .55f}, p.trim);
    for (const float dz : {-1.45f, 1.45f}) {
      v.windows.push_back(
          {MeshKind::Cube,
           afterhours::model_transform(
               {h.x + facing * (h.w / 2 + .06f), 1.55f, h.z + dz}, 0.f,
               {.1f, .95f, .8f}),
           p.window, false});
      if (h.h > 3.8f)
        v.windows.push_back(
            {MeshKind::Cube,
             afterhours::model_transform(
                 {h.x + facing * (h.w / 2 + .06f), 3.35f, h.z + dz * .7f}, 0.f,
                 {.1f, .8f, .7f}),
             p.window, false});
    }
  }

  // The clock tower at the end of the street.
  add(MeshKind::Cube, {0.f, 4.4f, -28.f}, {4.2f, 8.8f, 4.2f}, p.walls[1]);
  add(MeshKind::Cone, {0.f, 10.6f, -28.f}, {6.4f, 3.6f, 6.4f}, p.roofs[1],
      45.f);
  add(MeshKind::Cube, {0.f, 1.5f, -25.85f}, {1.3f, 3.f, .14f}, p.door);
  add(MeshKind::Cube, {0.f, 7.3f, -25.82f}, {2.f, 2.f, .12f}, p.trim);
  v.windows.push_back({MeshKind::Cube,
                       afterhours::model_transform({0.f, 7.3f, -25.74f}, 0.f,
                                                   {1.65f, 1.65f, .08f}),
                       p.window, false});
  v.windows.push_back({MeshKind::Cube,
                       afterhours::model_transform({0.f, 4.6f, -25.82f}, 0.f,
                                                   {.8f, 1.6f, .08f}),
                       p.window, false});

  const auto tree = [&](float x, float z, float height, bool dark) {
    add(MeshKind::Cylinder, {x, .7f, z}, {.35f, 1.4f, .35f}, p.trunk);
    add(MeshKind::Cone, {x, 1.2f + height / 2, z},
        {height * .72f, height, height * .72f},
        dark ? p.leaves_dark : p.leaves);
    add(MeshKind::Cone, {x, 1.7f + height * .72f, z},
        {height * .5f, height * .8f, height * .5f},
        dark ? p.leaves : p.leaves_dark);
  };
  const float trees[][3] = {
      {-5.6f, 8.2f, 3.4f},  {5.7f, 5.2f, 3.0f},    {-5.7f, -4.8f, 3.8f},
      {5.6f, -7.8f, 3.2f},  {-5.6f, -17.6f, 3.4f}, {5.7f, -20.4f, 3.6f},
      {-13.5f, 13.f, 5.f},  {14.f, 11.f, 5.6f},    {-14.5f, 2.f, 6.f},
      {14.5f, -1.f, 5.2f},  {-13.5f, -10.f, 5.4f}, {14.f, -13.f, 6.2f},
      {-15.f, -20.f, 5.6f}, {15.f, -22.f, 5.2f},   {-7.5f, -27.f, 5.f},
      {7.5f, -27.f, 5.4f},  {-18.f, -26.f, 6.4f},  {18.5f, -27.f, 6.f},
  };
  for (size_t i = 0; i < std::size(trees); ++i)
    tree(trees[i][0], trees[i][1], trees[i][2], i % 2 != 0);

  // Crates and barrels give the ground something small to catch light and
  // shadow between the houses.
  const float crates[][2] = {{4.6f, 10.6f},
                             {-4.7f, 2.4f},
                             {4.7f, -2.6f},
                             {-4.6f, -10.8f},
                             {4.6f, -15.2f}};
  for (const auto &c : crates) {
    add(MeshKind::Cube, {c[0], .45f, c[1]}, {.9f, .9f, .9f}, p.trunk, 18.f);
    add(MeshKind::Cube, {c[0] + .25f, 1.25f, c[1] - .1f}, {.7f, .7f, .7f},
        p.trim, -12.f);
    add(MeshKind::Cylinder, {c[0] - .85f, .5f, c[1] + .55f}, {.72f, 1.f, .72f},
        p.door);
  }

  for (int i = 0; i < 7; ++i) {
    const float z = 13.f - static_cast<float>(i) * 5.4f;
    for (const float x : {-3.55f, 3.55f}) {
      const float lz = z + (x > 0.f ? -2.7f : 0.f);
      add(MeshKind::Cylinder, {x, 1.5f, lz}, {.14f, 3.f, .14f}, p.post);
      add(MeshKind::Cone, {x, 3.62f, lz}, {.85f, .5f, .85f}, p.post);
      v.lanterns.push_back({x, 3.18f, lz});
    }
  }
  return v;
}

inline void draw_glow(Meshes &meshes, const std::vector<Piece> &pieces) {
  for (const Piece &piece : pieces)
    afterhours::draw_mesh(meshes.get(piece.mesh), piece.transform, piece.color);
}

inline void draw_orbs(Meshes &meshes,
                      const std::vector<afterhours::Vector3Type> &positions,
                      const std::vector<afterhours::Color> &colors,
                      size_t count) {
  for (size_t i = 0; i < count && i < positions.size(); ++i)
    afterhours::draw_mesh(
        meshes.sphere,
        afterhours::model_transform(positions[i], 0.f, {.62f, .62f, .62f}),
        colors[i % colors.size()]);
}

// The SceneLights chunk is a C++ string in the library, so a file shader
// would have to copy it. Holding the shader in memory lets the chunk stay
// where it lives while WM's own finish still arrives through a real,
// nested #include from resources/shaders/common.
struct SceneShader {
  afterhours::effects::Effect effect;
  std::string error;
  int files = 0;
  bool tried = false;

  void ensure(std::string_view name) {
    if (tried)
      return;
    tried = true;
    const std::string source =
        std::format("#version 330\n"
                    "in vec3 fragPos;\n"
                    "in vec3 fragNormal;\n"
                    "uniform vec4 colDiffuse;\n"
                    "out vec4 finalColor;\n"
                    "{}\n"
                    "#include \"common/village_finish.glsl\"\n"
                    "void main() {{\n"
                    "  finalColor = vec4(village_finish(ah_apply_scene_lights("
                    "colDiffuse.rgb, fragPos, fragNormal)), colDiffuse.a);\n"
                    "}}\n",
                    afterhours::effects::SCENE_LIGHTS_GLSL);
    const std::string dir =
        afterhours::files::get_resource_path("shaders", "").string();
    const auto resolved = afterhours::effects::resolve_shader_includes_from(
        source, dir, std::format("{}.fs", name));
    files = static_cast<int>(resolved.files.size());
    if (!resolved.ok) {
      error = resolved.error;
      return;
    }
    const char *vertex = R"(#version 330
in vec3 vertexPosition;
in vec2 vertexTexCoord;
in vec3 vertexNormal;
uniform mat4 mvp;
uniform mat4 matModel;
uniform mat4 matNormal;
out vec3 fragPos;
out vec3 fragNormal;
void main() {
  fragPos = (matModel * vec4(vertexPosition, 1.0)).xyz;
  fragNormal = normalize(mat3(matNormal) * vertexNormal);
  gl_Position = mvp * vec4(vertexPosition, 1.0);
})";
    effect.name = name;
    effect.shader = afterhours::graphics::load_shader_from_memory_named(
        std::string(name), vertex, resolved.source.c_str());
    effect.loaded = afterhours::graphics::is_shader_valid(effect.shader);
    if (!effect.loaded)
      error = std::format("{} didn't compile", name);
  }
};

inline void draw_lit(Meshes &meshes, const std::vector<Piece> &pieces,
                     afterhours::MaterialType &material,
                     afterhours::graphics::ShaderType shader) {
  material.shader = shader;
  for (const Piece &piece : pieces) {
    material.maps[raylib::MATERIAL_MAP_DIFFUSE].color = piece.color;
    afterhours::draw_mesh_material(meshes.get(piece.mesh), material,
                                   piece.transform);
  }
}

inline void blit(afterhours::RenderTarget &target,
                 afterhours::RectangleType dest) {
  if (!target.valid())
    return;
  afterhours::draw_texture_pro(target.texture(),
                               {0.f, 0.f, static_cast<float>(target.width()),
                                -static_cast<float>(target.height())},
                               dest, {0.f, 0.f}, 0.f,
                               afterhours::colors::WHITE);
}

} // namespace village3d
