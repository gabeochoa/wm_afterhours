#pragma once

#include "../../plugins/screen_kit/model_panel.h"
#include <afterhours/src/drawing_helpers_3d.h>
#include <afterhours/src/plugins/lod_chain.h>
#include <cmath>
#include <format>
#include <string>
#include <vector>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// One chain at real distances, then a scene whose models arrive a frame at
// a time. The lens narrows as the camera pulls back so the tree stays
// readable, and each panel says so; the distance the chain routed on is
// the distance the camera really is.
struct ModelStreamingLab : ScreenSystem<UIContext<InputAction>> {
  bool loaded = false;
  bool ready = false;
  bool scene_dirty = true;
  model_panel::Panel levels[4], scene;
  std::string level_stats[4];
  float cards_distance = 0.f;
  std::string field_stats;
  afterhours::ModelLibrary models;
  float pending_height = 0.f;
  int pumps = 0;

  static constexpr const char *NAMES[] = {"arch", "lantern", "compass"};

  void reset_models() {
    models.unload_all();
    const std::string standin =
        model_panel::vendored_model("kaykit/Tree_3_C_Color1.gltf");
    models.load(standin.c_str(), "standin");
    models.register_lazy(model_panel::vendored_model("kaykit/arch_gate.gltf")
                             .c_str(),
                         "arch", "standin");
    models.register_lazy(
        model_panel::vendored_model("kaykit/lantern.gltf").c_str(), "lantern",
        "standin");
    // A chain of fallbacks: the compass leans on the lantern, which leans
    // on the tree, so it upgrades its stand-in before it arrives itself.
    models.register_lazy(
        model_panel::vendored_model("kaykit/drafting_compass.gltf").c_str(),
        "compass", "lantern");
    if (auto bounds = models.bounds("arch"))
      pending_height = bounds->size().y;
    pumps = 0;
    scene_dirty = true;
  }

  void render_scene(afterhours::Color sky, const Theme &theme) {
    scene.create(1520, 600);
    afterhours::Camera3D camera{};
    camera.position = {0.f, 3.2f, 10.5f};
    camera.target = {0, 1.4f, 0};
    camera.up = {0, 1, 0};
    camera.fovy = 42.f;
    camera.projection = raylib::CAMERA_PERSPECTIVE;
    raylib::BeginTextureMode(scene.target);
    raylib::ClearBackground(sky);
    raylib::BeginMode3D(camera);
    raylib::DrawPlane({0, 0, 0}, {30.f, 30.f},
                      afterhours::colors::mix(theme.success, theme.warning, 0.35f));
    for (int i = 0; i < 3; ++i) {
      const float x = -3.4f + static_cast<float>(i) * 3.4f;
      const auto *model = models.get_or_fallback(NAMES[i]);
      if (!model)
        continue;
      // Every exhibit ends up the same height, which a compass and an
      // arch otherwise wouldn't.
      const float drawn = afterhours::model_bounds(*model).size().y;
      const float scale = drawn > 0.f ? 2.7f / drawn : 1.f;
      const auto bounds = afterhours::model_bounds(*model);
      afterhours::draw_model(
          *model, {x, -bounds.min.y * scale, 0}, -18.f + static_cast<float>(i) * 14.f,
          {scale, scale, scale});
    }
    raylib::EndMode3D();
    raylib::EndTextureMode();
    scene_dirty = false;
  }

  void ensure_loaded(afterhours::Color sky, const Theme &theme) {
    if (!loaded) {
      loaded = true;
      namespace hoc = afterhours::house_of_cards;
      const std::string path = model_panel::vendored_model("tree-large.glb");
      if (path.empty() ||
          model_panel::vendored_model("kaykit/arch_gate.gltf").empty())
        return;
      auto tree = raylib::LoadModel(path.c_str());
      if (tree.meshCount == 0)
        return;
      auto baked = hoc::bake(tree);
      auto cards = hoc::upload(baked);
      hoc::unload(baked);
      cards_distance = afterhours::lod_cards_distance(cards);
      afterhours::LodChain chain{
          {afterhours::LodLevel::model(tree),
           afterhours::LodLevel::cards(cards),
           afterhours::LodLevel::nothing()},
          {{cards_distance, 0.1f, afterhours::LodSwap::Dither, 0.25f},
           {60.f, 0.05f, afterhours::LodSwap::CrossFade, 0.25f}}};
      auto instancing = afterhours::load_instancing_shader();
      auto card_shader = hoc::load_shader();
      afterhours::LodChainBatcher batcher;

      // A whole field in one flush, counted rather than drawn: nine copies
      // at nine distances sort themselves across the chain.
      {
        std::vector<afterhours::LodState> states;
        const float distances[] = {4.f, 8.f, 14.f, 24.f, 34.f,
                                   44.f, 54.f, 90.f, 160.f};
        for (float d : distances) {
          afterhours::LodState state;
          state.update(d, chain.thresholds, 0.f);
          states.push_back(state);
        }
        for (size_t i = 0; i < states.size(); ++i)
          batcher.add(chain, states[i], distances[i], 0.016f,
                      afterhours::model_transform(
                          {static_cast<float>(i) - 4.f, 0, 0}, 0.f, {1, 1, 1}));
        const auto stats = batcher.stats();
        field_stats = std::format("{} models, {} cards, {} nothing",
                                  stats.models, stats.cards, stats.nothing);
        batcher.clear();
      }

      struct Shot {
        float distance;
        float settled; // where the copy lived before this frame
        float dt;
      };
      const Shot shots[] = {{4.f, 4.f, 0.016f},
                            {24.f, 4.f, 0.125f}, // crossing, halfway
                            {40.f, 40.f, 0.016f},
                            {120.f, 120.f, 0.016f}};
      for (int i = 0; i < 4; ++i) {
        levels[i].create(584, 440);
        const float d = shots[i].distance;
        afterhours::Camera3D camera{};
        // Exactly d from the target, so the label is the measurement.
        const Vector3Type dir{0.42f, 0.16f, 0.82f};
        const float len = std::sqrt(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
        camera.position = {dir.x / len * d, 1.f + dir.y / len * d,
                           dir.z / len * d};
        camera.target = {0, 1.f, 0};
        camera.up = {0, 1, 0};
        // Keep the tree the same size on screen at every distance.
        camera.fovy = 2.f * std::atan(std::tan(21.f * DEG2RAD) * 4.f / d) /
                      DEG2RAD;
        camera.projection = raylib::CAMERA_PERSPECTIVE;
        afterhours::LodState state;
        state.update(shots[i].settled, chain.thresholds, 0.f);
        batcher.add(chain, state, camera.position, Vector3Type{0, 1.f, 0},
                    shots[i].dt,
                    afterhours::model_transform({0, 0, 0}, 20.f, {1, 1, 1}));
        const auto stats = batcher.stats();
        level_stats[i] = stats.transitioning
                             ? "both, dithered"
                             : stats.models ? "the real model"
                             : stats.cards  ? "baked cards"
                                            : "nothing";
        raylib::BeginTextureMode(levels[i].target);
        raylib::ClearBackground(sky);
        raylib::BeginMode3D(camera);
        raylib::DrawPlane({0, 0, 0}, {26.f, 26.f},
                          afterhours::colors::mix(
                              theme.success, theme.warning, 0.35f));
        batcher.flush(instancing, card_shader, camera);
        raylib::EndMode3D();
        raylib::EndTextureMode();
      }
      hoc::unload(cards);
      raylib::UnloadModel(tree);
      reset_models();
      // One pump before the baseline, so the picture holds a real model
      // and two stand-ins rather than three trees.
      models.pump_lazy(0.0);
      pumps = 1;
      ready = true;
    }
    if (ready && scene_dirty)
      render_scene(sky, theme);
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto theme = Theme{};
    apply_wm_defaults(theme);
    const auto sky = afterhours::colors::mix(theme.accent, theme.font, 0.35f);
    ensure_loaded(sky, theme);
    auto frame = begin_screen(
        context, entity, theme,
        ScreenOptions{.bg_name = "model_streaming_bg", .lab_defaults = true});

    frame.text("Models near, cards far, arrivals by the frame", 40, 16, 900,
               38, 30, {.name = "ms_title", .bold = true});
    frame.text("WM ships no models of its own, so these are the example "
               "models the submodule already carries.",
               40, 56, 900, 26, 17, {.muted = true});
    if (!ready) {
      frame.text("The vendored example models aren't in this bundle, so "
                 "there's nothing honest to draw.",
                 40, 140, 1000, 30, 18, {.name = "ms_missing"});
      return;
    }
    const bool drained = models.pending_lazy() == 0;
    if (frame.button(drained ? "Start over" : "Pump one frame", 1000, 20, 240,
                     {.name = "ms_pump"})) {
      if (drained) {
        reset_models();
      } else {
        // A budget of zero still loads one model: a model can't be split,
        // and a pump free to make no progress can stall a scene forever.
        models.pump_lazy(0.0);
        ++pumps;
        scene_dirty = true;
      }
    }

    auto panel = [&](float x, float y, float w, float h,
                     const model_panel::Panel &value, const std::string &name) {
      const auto copy = value;
      return div(context, mk(frame.root.ent(), ScreenFrame::identity(name, {})),
                 frame.layout(x, y, w, h)
                     .with_custom_background(theme.background)
                     .with_ignore_pointer_events()
                     .with_debug_name(name)
                     .with_on_draw_fg(
                         [copy](RectangleType r) { copy.blit(r); }));
    };

    const char *distances[] = {"4m", "24m, crossing", "40m", "120m"};
    for (int i = 0; i < 4; ++i) {
      const float x = 40.f + static_cast<float>(i) * 304.f;
      panel(x, 96, 292, 220, levels[i], std::format("ms_level_{}", i));
      frame.text(std::format("{}  |  {}", distances[i], level_stats[i]), x,
                 320, 292, 22, 15,
                 {.name = std::format("ms_level_label_{}", i),
                  .muted = true,
                  .key = 10 + i});
    }
    frame.text(std::format("Cards take over at {:.1f}m, 16 bounding radii of "
                           "this bake. Nine copies sort into {}. The lens "
                           "narrows as the camera backs up.",
                           cards_distance, field_stats),
               40, 348, 1200, 24, 16,
               {.name = "ms_chain_readout", .muted = true});

    frame.text("Lazy models under a per-frame budget", 40, 386, 700, 24, 17,
               {.bold = true});
    panel(40, 416, 760, 300, scene, "ms_scene");
    std::string states;
    for (const char *name : NAMES) {
      const auto state = models.load_state(name);
      states += std::format(
          "{}{}: {}", states.empty() ? "" : "\n", name,
          state == afterhours::ModelLoadState::Loaded  ? "loaded"
          : state == afterhours::ModelLoadState::Failed ? "failed, stand-in kept"
                                                         : "pending, stand-in drawn");
    }
    frame.text(states, 824, 416, 416, 84, 17, {.name = "ms_states"});
    frame.text(std::format("After {} pump{} at a zero-millisecond budget, "
                           "{} model{} still pending. One always loads, so "
                           "the budget bounds how many a frame starts "
                           "rather than how long one takes.",
                           pumps, pumps == 1 ? "" : "s", models.pending_lazy(),
                           models.pending_lazy() == 1 ? " is" : "s are"),
               824, 508, 416, 96, 16,
               {.name = "ms_pump_readout", .muted = true});
    frame.text(std::format("The arch's file promised {:.2f}m before any mesh "
                           "existed, so a scene can space copies while it streams. "
                           "Generation {}.",
                           pending_height, models.generation()),
               824, 616, 416, 72, 16,
               {.name = "ms_bounds_readout", .muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(model_streaming_lab, "System Demos",
                        "LOD chains at real distances and lazy models "
                        "arriving under a budget",
                        ModelStreamingLab)
