#pragma once

#include "../../plugins/screen_kit/model_viewport.h"
#include <afterhours/src/plugins/animated_model.h>
#include <array>
#include <cstdint>
#include <format>
#include <fstream>
#include <random>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// WM has no skinned model anyone can vendor, so this lab writes the same
// eleven-bone figure the library test generates: a box per bone, with
// wave and bow clips. It's a simple block figure, and that's the honest
// trade for exercising real skinning rather than faking a pose with
// transforms.
namespace animated_model_lab {

using afterhours::Color;
using afterhours::Quat;
using afterhours::quat_axis_angle;
using afterhours::Vec3;
using afterhours::vector3_add;

struct Bone {
  const char *name;
  int parent;
  Vec3 local;
  Vec3 box_offset;
  Vec3 box_size;
  Color color;
};

inline std::vector<Bone> bones(const afterhours::ui::Theme &theme) {
  const Color shirt = afterhours::colors::mix(theme.error, theme.font, .18f);
  const Color skin = afterhours::colors::mix(theme.warning, theme.font, .62f);
  const Color trousers =
      afterhours::colors::mix(theme.secondary, theme.font, .12f);
  return {
      {"hips", -1, {0, 1.f, 0}, {0, .05f, 0}, {.36f, .24f, .2f}, trousers},
      {"torso", 0, {0, .25f, 0}, {0, .27f, 0}, {.42f, .55f, .22f}, shirt},
      {"head", 1, {0, .55f, 0}, {0, .18f, 0}, {.28f, .32f, .28f}, skin},
      {"arm_l", 1, {-.32f, .45f, 0}, {-.19f, 0, 0}, {.38f, .12f, .12f}, shirt},
      {"forearm_l", 3, {-.38f, 0, 0}, {-.17f, 0, 0}, {.34f, .1f, .1f}, skin},
      {"arm_r", 1, {.32f, .45f, 0}, {.19f, 0, 0}, {.38f, .12f, .12f}, shirt},
      {"forearm_r", 5, {.38f, 0, 0}, {.17f, 0, 0}, {.34f, .1f, .1f}, skin},
      {"leg_l",
       0,
       {-.14f, -.05f, 0},
       {0, -.22f, 0},
       {.14f, .45f, .14f},
       trousers},
      {"shin_l", 7, {0, -.45f, 0}, {0, -.22f, 0}, {.11f, .45f, .11f}, trousers},
      {"leg_r",
       0,
       {.14f, -.05f, 0},
       {0, -.22f, 0},
       {.14f, .45f, .14f},
       trousers},
      {"shin_r", 9, {0, -.45f, 0}, {0, -.22f, 0}, {.11f, .45f, .11f}, trousers},
  };
}

struct Builder {
  std::string buffer;
  std::vector<std::string> views;
  std::vector<std::string> accessors;

  template <typename T>
  int add(const std::vector<T> &data, const char *type, int component,
          const std::string &extra = "") {
    const std::size_t offset = buffer.size();
    buffer.append(reinterpret_cast<const char *>(data.data()),
                  data.size() * sizeof(T));
    while (buffer.size() % 4)
      buffer.push_back('\0');
    views.push_back(
        std::format(R"({{"buffer":0,"byteOffset":{},"byteLength":{}}})", offset,
                    data.size() * sizeof(T)));
    const std::size_t per =
        type[0] == 'S' ? 1 : static_cast<std::size_t>(type[3] - '0');
    const std::size_t count =
        std::string_view(type) == "MAT4" ? data.size() / 16 : data.size() / per;
    accessors.push_back(std::format(
        R"({{"bufferView":{},"componentType":{},"count":{},"type":"{}"{}}})",
        views.size() - 1, component, count, type, extra));
    return static_cast<int>(accessors.size()) - 1;
  }
};

inline std::string join(const std::vector<std::string> &parts) {
  std::string out;
  for (const auto &part : parts)
    out += (out.empty() ? "" : ",") + part;
  return out;
}

inline std::vector<float> quat(Vec3 axis, float degrees) {
  const Quat q = quat_axis_angle(axis, degrees * DEG2RAD);
  return {q.x, q.y, q.z, q.w};
}

// Rotation-only tracks are all this figure needs: (bone, axis, degrees at
// start/middle/end).
inline std::string
clip(Builder &b, const char *name, float duration,
     const std::vector<std::tuple<int, Vec3, float>> &tracks) {
  std::vector<std::string> channels, samplers;
  for (auto [bone, axis, degrees] : tracks) {
    const int times =
        b.add<float>({0.f, duration / 2, duration}, "SCALAR", 5126,
                     std::format(R"(,"min":[0],"max":[{}])", duration));
    std::vector<float> rotations;
    for (float d : {0.f, degrees, 0.f}) {
      auto q = quat(axis, d);
      rotations.insert(rotations.end(), q.begin(), q.end());
    }
    const int values = b.add(rotations, "VEC4", 5126);
    samplers.push_back(
        std::format(R"({{"input":{},"output":{},"interpolation":"LINEAR"}})",
                    times, values));
    channels.push_back(std::format(
        R"({{"sampler":{},"target":{{"node":{},"path":"rotation"}}}})",
        samplers.size() - 1, bone));
  }
  return std::format(R"({{"name":"{}","channels":[{}],"samplers":[{}]}})", name,
                     join(channels), join(samplers));
}

inline std::filesystem::path write_figure(const afterhours::ui::Theme &theme) {
  const auto all = bones(theme);
  std::vector<Vec3> world(all.size());
  for (std::size_t i = 0; i < all.size(); i++)
    world[i] = all[i].parent < 0
                   ? all[i].local
                   : vector3_add(world[all[i].parent], all[i].local);

  std::vector<float> positions, normals, weights, colors;
  std::vector<std::uint8_t> joints;
  std::vector<std::uint16_t> indices;
  const Vec3 face_normals[] = {{0, 0, 1},  {0, 0, -1}, {1, 0, 0},
                               {-1, 0, 0}, {0, 1, 0},  {0, -1, 0}};
  const int corners[6][4][3] = {
      {{-1, -1, 1}, {1, -1, 1}, {1, 1, 1}, {-1, 1, 1}},
      {{1, -1, -1}, {-1, -1, -1}, {-1, 1, -1}, {1, 1, -1}},
      {{1, -1, 1}, {1, -1, -1}, {1, 1, -1}, {1, 1, 1}},
      {{-1, -1, -1}, {-1, -1, 1}, {-1, 1, 1}, {-1, 1, -1}},
      {{-1, 1, 1}, {1, 1, 1}, {1, 1, -1}, {-1, 1, -1}},
      {{-1, -1, -1}, {1, -1, -1}, {1, -1, 1}, {-1, -1, 1}}};
  for (std::size_t i = 0; i < all.size(); i++) {
    const Vec3 c = vector3_add(world[i], all[i].box_offset);
    for (int face = 0; face < 6; face++) {
      const auto base = static_cast<std::uint16_t>(positions.size() / 3);
      for (auto &q : corners[face]) {
        positions.insert(positions.end(), {c.x + q[0] * all[i].box_size.x / 2,
                                           c.y + q[1] * all[i].box_size.y / 2,
                                           c.z + q[2] * all[i].box_size.z / 2});
        normals.insert(
            normals.end(),
            {face_normals[face].x, face_normals[face].y, face_normals[face].z});
        joints.insert(joints.end(), {static_cast<std::uint8_t>(i), 0, 0, 0});
        weights.insert(weights.end(), {1.f, 0.f, 0.f, 0.f});
        colors.insert(colors.end(),
                      {all[i].color.r / 255.f, all[i].color.g / 255.f,
                       all[i].color.b / 255.f, 1.f});
      }
      indices.insert(indices.end(),
                     {base, std::uint16_t(base + 1), std::uint16_t(base + 2),
                      base, std::uint16_t(base + 2), std::uint16_t(base + 3)});
    }
  }

  Builder b;
  const int pos =
      b.add(positions, "VEC3", 5126, R"(,"min":[-2,0,-1],"max":[2,3,1])");
  const int nor = b.add(normals, "VEC3", 5126);
  const int jnt = b.add(joints, "VEC4", 5121);
  const int wgt = b.add(weights, "VEC4", 5126);
  const int col = b.add(colors, "VEC4", 5126);
  const int idx = b.add(indices, "SCALAR", 5123);
  std::vector<float> inverse_bind;
  for (Vec3 w : world)
    inverse_bind.insert(inverse_bind.end(), {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0,
                                             -w.x, -w.y, -w.z, 1});
  const int ibm = b.add(inverse_bind, "MAT4", 5126);
  const std::string wave = clip(
      b, "wave", 1.f,
      {{5, {0, 0, 1}, 115.f}, {6, {0, 0, 1}, 35.f}, {3, {0, 0, 1}, -15.f}});
  const std::string bow = clip(b, "bow", 1.2f,
                               {{1, {1, 0, 0}, 55.f},
                                {2, {1, 0, 0}, -20.f},
                                {5, {1, 0, 0}, -40.f},
                                {3, {1, 0, 0}, -40.f}});

  std::vector<std::string> nodes;
  for (std::size_t i = 0; i < all.size(); i++) {
    std::vector<std::string> children;
    for (std::size_t j = 0; j < all.size(); j++)
      if (all[j].parent == static_cast<int>(i))
        children.push_back(std::to_string(j));
    nodes.push_back(std::format(
        R"({{"name":"{}","translation":[{},{},{}]{}}})", all[i].name,
        all[i].local.x, all[i].local.y, all[i].local.z,
        children.empty() ? ""
                         : std::format(R"(,"children":[{}])", join(children))));
  }
  nodes.push_back(R"({"name":"body","mesh":0,"skin":0})");
  std::string json = std::format(
      R"({{"asset":{{"version":"2.0"}},"scene":0,"scenes":[{{"nodes":[0,{}]}}],"nodes":[{}],)"
      R"("meshes":[{{"primitives":[{{"attributes":{{"POSITION":{},"NORMAL":{},"JOINTS_0":{},"WEIGHTS_0":{},"COLOR_0":{}}},"indices":{}}}]}}],)"
      R"("skins":[{{"joints":[0,1,2,3,4,5,6,7,8,9,10],"inverseBindMatrices":{},"skeleton":0}}],)"
      R"("animations":[{},{}],"buffers":[{{"byteLength":{}}}],"bufferViews":[{}],"accessors":[{}]}})",
      all.size(), join(nodes), pos, nor, jnt, wgt, col, idx, ibm, wave, bow,
      b.buffer.size(), join(b.views), join(b.accessors));
  while (json.size() % 4)
    json.push_back(' ');

  // A unique name, since screenshot runs can overlap; the bytes don't vary.
  const auto path =
      std::filesystem::temp_directory_path() /
      std::format("wm_animated_model_lab_{}.glb", std::random_device{}());
  std::ofstream out(path, std::ios::binary);
  auto word = [&](std::uint32_t v) {
    out.write(reinterpret_cast<const char *>(&v), 4);
  };
  out << "glTF";
  word(2);
  word(static_cast<std::uint32_t>(12 + 8 + json.size() + 8 + b.buffer.size()));
  word(static_cast<std::uint32_t>(json.size()));
  out << "JSON" << json;
  word(static_cast<std::uint32_t>(b.buffer.size()));
  out.write("BIN\0", 4);
  out << b.buffer;
  return path;
}

} // namespace animated_model_lab

struct AnimatedModelLab : ScreenSystem<UIContext<InputAction>> {
  afterhours::AnimatedModel figure;
  model_lab::Viewport viewport;
  std::array<Vector2Type, 3> label_at{};
  Vector3Type blend_forearm{};
  float blend_weight = .5f;
  bool loaded = false;
  bool ready = false;
  int fade_percent = 50;

  void ensure_loaded(const Theme &theme) {
    if (loaded)
      return;
    loaded = true;
    ready = figure.load(animated_model_lab::write_figure(theme).string());
  }

  // The two reference figures sit at the times their clips had reached
  // during the fade, because the old clip keeps playing while it fades
  // out. Comparing against frozen poses would flatter the blend.
  void render_scene(const Theme &theme) {
    afterhours::Camera3D camera{};
    camera.position = {0.f, 2.3f, 7.4f};
    camera.target = {0.f, 1.25f, 0.f};
    camera.up = {0.f, 1.f, 0.f};
    camera.fovy = 42.f;
    camera.projection = raylib::CAMERA_PERSPECTIVE;
    const float elapsed = static_cast<float>(fade_percent) / 100.f * .4f;
    const std::array<float, 3> places{-2.3f, 0.f, 2.3f};
    viewport.render(camera, model_lab::sky(theme), [&] {
      afterhours::draw_plane({0.f, 0.f, 0.f}, {16.f, 9.f},
                             model_lab::ground(theme));
      afterhours::draw_grid(16, 1.f);
      if (!ready)
        return;
      const auto draw = [&](size_t i) {
        figure.draw({places[i], 0.f, 0.f}, -35.f, {1.35f, 1.35f, 1.35f});
        label_at[i] =
            raylib::GetWorldToScreenEx({places[i], -0.12f, 0.f}, camera,
                                       static_cast<int>(model_lab::VIEWPORT_W),
                                       static_cast<int>(model_lab::VIEWPORT_H));
      };
      figure.play("wave");
      figure.seek(.5f + elapsed);
      draw(0);
      figure.play("wave");
      figure.seek(.5f);
      figure.play("bow", {.start_time = .4f, .crossfade = .4f});
      if (elapsed > 0.f)
        figure.update(elapsed);
      blend_weight = figure.crossfade_weight();
      blend_forearm = figure.posed_bones().local[6].pos;
      draw(1);
      figure.play("bow");
      figure.seek(.4f + elapsed);
      draw(2);
    });
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(context, entity, theme_presets::neon_dark(),
                              ScreenOptions{.bg_name = "animated_model_bg",
                                            .centered_stage = true,
                                            .stage_width = 1144,
                                            .lab_defaults = true});
    ensure_loaded(frame.theme);
    lab::header(frame, "Animated models",
                "Wave crossfading into bow, blended bone by bone between "
                "the clips on either side.",
                {.title_name = "animated_model_title"});
    model_lab::side_panel(frame, "animated_model_side");

    const float x = model_lab::SIDE_X + 20;
    if (model_lab::button(frame, "Fade -25%", x, 164, 136,
                          "animated_model_fade_back",
                          !ready || fade_percent == 0))
      fade_percent -= 25;
    if (model_lab::button(frame, "Fade +25%", x + 144, 164, 136,
                          "animated_model_fade_forward",
                          !ready || fade_percent == 100, true))
      fade_percent += 25;
    if (model_lab::button(frame, "Back to the midpoint", x, 218, 280,
                          "animated_model_reset", !ready || fade_percent == 50))
      fade_percent = 50;

    render_scene(frame.theme);
    model_lab::show(frame, viewport, "animated_model_viewport");
    if (!ready) {
      frame.text("The generated figure didn't load with clips, so there's "
                 "nothing to skin.",
                 24, model_lab::CONTENT_Y + 24, 700, 56, 18,
                 {.name = "animated_model_missing"});
      return;
    }

    const float elapsed = static_cast<float>(fade_percent) / 100.f * .4f;
    const std::array<std::string, 3> labels{
        std::format("Wave {:.1f} s", .5f + elapsed),
        std::format("Crossfade {}%", fade_percent),
        std::format("Bow {:.1f} s", .4f + elapsed)};
    for (size_t i = 0; i < labels.size(); i++)
      frame.text(labels[i], label_at[i].x - 80,
                 model_lab::CONTENT_Y + label_at[i].y + 8, 160, 24, 16,
                 {.name = std::format("animated_model_label_{}", i),
                  .color = frame.theme.darkfont,
                  .alignment = TextAlignment::Center});

    frame.text(std::format("Crossfade: {:.0f}%", blend_weight * 100.f), x, 292,
               280, 36, 26, {.name = "animated_model_fade", .bold = true});
    const auto names = figure.clip_names();
    const std::string rows[] = {
        std::format("Clips: {}, {}", names.size() > 0 ? names[0] : "-",
                    names.size() > 1 ? names[1] : "-"),
        std::format("Bones: {}", figure.bone_names().size()),
        std::format("Wave time: {:.2f} s", .5f + elapsed),
        std::format("Bow time: {:.2f} s", .4f + elapsed),
        std::format("Blended forearm y: {:.2f}", blend_forearm.y),
    };
    for (size_t i = 0; i < std::size(rows); i++)
      frame.text(rows[i], x, 352 + static_cast<float>(i) * 32, 280, 26, 17,
                 {.name = std::format("animated_model_row_{}", i)});
    frame.text("A generated eleven-bone GLB, written at load and skinned "
               "by raylib. Nothing here is a transform trick.",
               x, 540, 280, 80, 16, {.muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(animated_model_lab, "System Demos",
                        "a skinned figure crossfading from wave to bow",
                        AnimatedModelLab)
