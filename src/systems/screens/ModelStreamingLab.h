#pragma once

#include "../../plugins/screen_kit/model_viewport.h"
#include <afterhours/src/plugins/models.h>
#include <array>
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// Five models stream in through ModelLibrary's deferred queue. Every
// slice is a button with a stated budget and the grace clock only moves
// when you tick it, so the screen never depends on how fast the machine
// happened to load a file. Pending models draw as the box their glTF
// header already describes.
struct ModelStreamingLab : ScreenSystem<UIContext<InputAction>> {
  struct Entry {
    const char *key;
    const char *label;
    const char *path;
    float height;
  };

  static constexpr std::array<Entry, 5> ENTRIES{{
      {"carto_stream_tree", "Large tree", "tree-large.glb", 3.6f},
      {"carto_stream_gate", "Arch gate", "kaykit/arch_gate.gltf", 3.2f},
      {"carto_stream_lantern", "Lantern", "kaykit/lantern.gltf", 2.f},
      {"carto_stream_kaykit_tree", "KayKit tree", "kaykit/Tree_3_C_Color1.gltf",
       3.4f},
      {"carto_stream_compass", "Compass", "kaykit/drafting_compass.gltf", 1.8f},
  }};

  model_lab::Viewport viewport;
  bool loaded = false;
  bool ready = false;
  std::string status;

  // The library keeps this shader on its models, so the lab doesn't own
  // its lifetime and unloading it on a screen switch would dangle.
  static raylib::Shader lit_shader() {
    static raylib::Shader shader = afterhours::load_lit_shader();
    return shader;
  }

  static const char *state_name(afterhours::ModelLibrary::ModelState state) {
    using State = afterhours::ModelLibrary::ModelState;
    switch (state) {
    case State::PENDING:
      return "pending";
    case State::RESIDENT:
      return "resident";
    case State::FAILED:
      return "failed";
    case State::EVICTED:
      return "evicted";
    case State::UNKNOWN:
      return "unknown";
    default:
      return "unknown";
    }
  }

  void describe_slice(const afterhours::ModelLibrary::PumpResult &slice) {
    status = std::format("Slice: {} loaded, {} bytes, {} pending.",
                         slice.loaded, slice.bytes, slice.remaining);
  }

  void ensure_loaded() {
    if (loaded)
      return;
    loaded = true;
    auto &models = afterhours::ModelLibrary::get();
    if (models.state(ENTRIES[0].key) !=
        afterhours::ModelLibrary::ModelState::UNKNOWN) {
      ready = true;
      status = "The library already holds these models.";
      return;
    }
    for (const auto &entry : ENTRIES)
      if (!std::filesystem::exists(model_lab::vendor_model(entry.path)))
        return;
    models.release_grace_seconds = .5f;
    for (const auto &entry : ENTRIES)
      models.load_deferred(model_lab::vendor_model(entry.path).string().c_str(),
                           entry.key, lit_shader());
    // Start mid-stream, with real models and header boxes side by side.
    describe_slice(models.pump(
        afterhours::ModelLibrary::PumpBudget{.ms = 1000.0, .max_models = 2}));
    ready = true;
  }

  void render_scene(const Theme &theme) {
    auto &models = afterhours::ModelLibrary::get();
    afterhours::Camera3D camera{};
    camera.position = {0.f, 4.6f, 12.5f};
    camera.target = {0.f, 1.4f, 0.f};
    camera.up = {0.f, 1.f, 0.f};
    camera.fovy = 45.f;
    camera.projection = raylib::CAMERA_PERSPECTIVE;
    viewport.render(camera, model_lab::sky(theme), [&] {
      afterhours::draw_plane({0.f, 0.f, -2.f}, {34.f, 20.f},
                             model_lab::ground(theme));
      if (!ready)
        return;
      afterhours::apply_lighting(lit_shader(), afterhours::Lighting{},
                                 camera.position);
      for (size_t i = 0; i < ENTRIES.size(); i++) {
        const auto &entry = ENTRIES[i];
        const float x = -6.f + static_cast<float>(i) * 3.f;
        if (models.state(entry.key) ==
            afterhours::ModelLibrary::ModelState::RESIDENT) {
          const afterhours::Bounds bounds =
              afterhours::model_bounds(models.get(entry.key));
          const float scale =
              bounds.size().y > 0.f ? entry.height / bounds.size().y : 1.f;
          afterhours::draw_model(models.get(entry.key),
                                 {x, -bounds.min.y * scale, 0.f}, 25.f,
                                 {scale, scale, scale});
          continue;
        }
        // Pending, evicted and failed models still know their size.
        const auto header = models.header_bounds(entry.key);
        if (!header || header->size().y <= 0.f)
          continue;
        const float scale = entry.height / header->size().y;
        const Vector3Type size = header->size();
        afterhours::draw_cube_wires(
            {x + header->center().x * scale,
             (header->center().y - header->min.y) * scale,
             header->center().z * scale},
            size.x * scale, size.y * scale, size.z * scale,
            models.state(entry.key) ==
                    afterhours::ModelLibrary::ModelState::EVICTED
                ? theme.error
                : theme.darkfont);
      }
    });
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(context, entity, theme_presets::neon_dark(),
                              ScreenOptions{.bg_name = "model_streaming_bg",
                                            .centered_stage = true,
                                            .stage_width = 1144,
                                            .lab_defaults = true});
    ensure_loaded();
    auto &models = afterhours::ModelLibrary::get();
    lab::header(frame, "Model streaming",
                "A deferred queue with budgeted slices, pins, and a "
                "release grace you tick yourself.",
                {.title_name = "model_streaming_title"});
    model_lab::side_panel(frame, "model_streaming_side");

    const float x = model_lab::SIDE_X + 20;
    const bool queue_empty = !ready || models.pending_count() == 0;
    if (model_lab::button(frame, "Pump one", x, 438, 136,
                          "model_streaming_pump_one", queue_empty, true))
      describe_slice(models.pump(
          afterhours::ModelLibrary::PumpBudget{.ms = 1000.0, .max_models = 1}));
    if (model_lab::button(frame, "Pump 8 KB", x + 144, 438, 136,
                          "model_streaming_pump_bytes",
                          !ready || models.pending_count() == 0))
      describe_slice(models.pump(
          afterhours::ModelLibrary::PumpBudget{.ms = 1000.0, .bytes = 8000}));

    const bool evicted = models.state(ENTRIES[0].key) ==
                         afterhours::ModelLibrary::ModelState::EVICTED;
    const std::string pin_label = models.pins(ENTRIES[0].key) > 0
                                      ? "Release tree"
                                  : evicted ? "Pin tree again"
                                            : "Pin tree";
    if (model_lab::button(frame, pin_label, x, 490, 136, "model_streaming_pin",
                          !ready)) {
      if (models.pins(ENTRIES[0].key) > 0) {
        models.release(ENTRIES[0].key);
        status = "Released the large tree. Grace: 0.50 s.";
      } else {
        models.pin(ENTRIES[0].key);
        status = evicted ? "Pinned the evicted tree, so it's queued again."
                         : "Pinned the large tree.";
      }
    }
    if (model_lab::button(frame, "Tick 0.25 s", x + 144, 490, 136,
                          "model_streaming_tick", !ready))
      status = std::format("Ticked 0.25 s. Evicted: {}.", models.tick(.25f));

    render_scene(frame.theme);
    model_lab::show(frame, viewport, "model_streaming_viewport");
    if (!ready) {
      frame.text("The vendored example models aren't on disk here, so "
                 "the queue has nothing to hold.",
                 24, model_lab::CONTENT_Y + 24, 700, 56, 18,
                 {.name = "model_streaming_missing"});
      return;
    }

    frame.text("Village models", x, 158, 280, 30, 22, {.bold = true});
    int resident = 0, pending = 0;
    for (size_t i = 0; i < ENTRIES.size(); i++) {
      const auto state = models.state(ENTRIES[i].key);
      resident += state == afterhours::ModelLibrary::ModelState::RESIDENT;
      pending += state == afterhours::ModelLibrary::ModelState::PENDING;
      std::string row =
          std::format("{} · {}", ENTRIES[i].label, state_name(state));
      if (i == 0 && models.pins(ENTRIES[i].key) > 0)
        row += std::format(" · {} pin", models.pins(ENTRIES[i].key));
      frame.text(row, x, 202 + static_cast<float>(i) * 32, 280, 26, 17,
                 {.name = std::format("model_streaming_row_{}", i)});
    }
    frame.text(std::format("Resident: {}   Pending: {}", resident, pending), x,
               374, 280, 28, 18,
               {.name = "model_streaming_counts", .bold = true});
    frame.text(status, x, 556, 280, 64, 16,
               {.name = "model_streaming_status", .muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(model_streaming_lab, "System Demos",
                        "models streaming in through budgeted slices, with "
                        "pins and a release grace",
                        ModelStreamingLab)
