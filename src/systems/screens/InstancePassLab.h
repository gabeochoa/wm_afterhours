#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/drawing_helpers_3d.h>
#include <afterhours/src/plugins/models.h>
#include <algorithm>
#include <array>
#include <cmath>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// One pine, drawn every way the model code offers: tinted instances in a
// pass that flushes itself, the same mesh plain in the middle of that
// pass, an unknown name as the magenta cube, and a registered model nobody
// has paid for yet. WM had no model files, so resources/models/pine.obj is
// a tiny authored trunk and three cones, not a borrowed binary.
struct InstancePassLab : ScreenSystem<UIContext<InputAction>> {
  afterhours::InstanceBatcher batcher;
  bool registered = false;
  afterhours::ModelType *ghost_model = nullptr;
  bool duplicate_refused = false;
  std::string load_next_answer = "not called yet";
  float lean_t = 1.f / 3.f;
  // The draw fills these in, so the next frame's readouts are what the
  // batcher actually held rather than what this file meant to add.
  size_t copies_before_flush = 0;
  size_t groups_before_flush = 0;
  size_t copies_after_scope = 0;

  static afterhours::Camera3D camera() {
    afterhours::Camera3D cam{};
    cam.position = {2.5f, 4.5f, 11.5f};
    cam.target = {0.f, 1.1f, 0.f};
    cam.up = {0.f, 1.f, 0.f};
    cam.fovy = 40.f;
    cam.projection = afterhours::camera::PERSPECTIVE;
    return cam;
  }

  // Registration names two models and loads neither. The pine loads on
  // its first ask below; the spare waits in the queue
  // until somebody presses the button, which is the whole point of lazy.
  void ensure_registered() {
    if (registered)
      return;
    registered = true;
    auto &models = afterhours::ModelLibrary::get();
    const std::string pine =
        afterhours::files::get_resource_path("models", "pine.obj").string();
    models.register_lazy(pine.c_str(), "instance_lab_pine");
    models.register_lazy(pine.c_str(), "instance_lab_spare");
    duplicate_refused =
        !models.register_lazy(pine.c_str(), "instance_lab_pine");
    (void)models.get_and_load_if_needed("instance_lab_pine");
    // The magenta cube comes from an unknown name, asked once because
    // every ask logs again. A registered missing file can't reach the
    // fallback here: ModelLibrary::load reports it with log_error, and
    // WM's logging asserts on errors, so the process aborts first.
    ghost_model = &models.get_and_load_if_needed("instance_lab_ghost");
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    ensure_registered();
    auto &models = afterhours::ModelLibrary::get();
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{.bg_name = "ip_bg", .lab_defaults = true});
    const float s = frame.s;
    lab::header(frame, "Instance pass",
                "A scoped 3D pass flushes its tinted pines itself, and a "
                "missing model shows up magenta.",
                {.title_name = "ip_title", .x = 48, .w = 1184});

    // Leaning one copy about X is what model_transform_ex is for; the
    // stops keep the baseline a value somebody chose.
    static constexpr std::array<float, 4> LEANS{{0.f, 14.f, 28.f, 42.f}};
    const int lean_i =
        std::clamp(static_cast<int>(std::lround(lean_t * 3.f)), 0, 3);
    lean_t = static_cast<float>(lean_i) / 3.f;
    const float lean = LEANS[static_cast<size_t>(lean_i)];

    // Controls first in code, so a press lands in this frame's scene and
    // readouts instead of the next one's.
    lab::section(frame, {48, 546, 430, 150}, "ScopedInstancePass",
                 {.name = "ip_pass_panel"});
    lab::section(frame, {494, 546, 360, 150}, "ModelLibrary",
                 {.name = "ip_library_panel"});
    lab::section(frame, {870, 546, 362, 150}, "Queue",
                 {.name = "ip_queue_panel"});
    slider(context, mk(frame.root.ent()), lean_t,
           frame.layout(252, 640, 202, 28)
               .with_corner_radius(8 * s)
               .with_debug_name("ip_lean"));
    const bool spare_loaded =
        models.state("instance_lab_spare") ==
        afterhours::ModelLibrary::State::Loaded;
    if (frame.button(spare_loaded ? "Queue drained" : "Load next registered",
                     646, 636, 184,
                     {.name = "ip_load_next", .primary = !spare_loaded}))
      load_next_answer = fmt::format("said {}", models.load_next_registered());

    const bool spare_now_loaded =
        models.state("instance_lab_spare") ==
        afterhours::ModelLibrary::State::Loaded;
    afterhours::Camera3D cam = camera();
    const float viewport_w = context.screen_width;
    const float viewport_h = context.screen_height;

    div(context, mk(frame.root.ent()),
        frame.layout(48, 138, 1184, 392)
            .with_custom_background(frame.theme.surface)
            .with_corner_radius(12 * s)
            .with_ignore_pointer_events()
            .with_debug_name("ip_viewport")
            .with_on_draw_fg([this, cam, lean, spare_now_loaded](
                                 RectangleType r) mutable {
              auto &lib = afterhours::ModelLibrary::get();
              const auto &pine = lib.get_and_load_if_needed("instance_lab_pine");
              const auto &ghost = *ghost_model;
              // The scissor clips; the camera still sees the full screen,
              // so the scene is posed around screen centre, not panel
              // centre.
              afterhours::ScopedScissor clip(
                  static_cast<int>(r.x), static_cast<int>(r.y),
                  static_cast<int>(r.width), static_cast<int>(r.height));
              struct Copy {
                afterhours::Vector3Type at;
                float yaw;
                float scale;
                afterhours::Color tint;
              };
              static constexpr std::array<Copy, 5> COPIES{{
                  {{-4.9f, 0.f, -0.6f}, 15.f, 1.05f, {255, 165, 105, 255}},
                  {{-3.7f, 0.f, 0.4f}, 70.f, 0.9f, {105, 185, 255, 255}},
                  {{-2.5f, 0.f, -0.6f}, 0.f, 1.15f, {255, 255, 255, 255}},
                  {{-1.3f, 0.f, 0.4f}, 40.f, 0.95f, {175, 255, 190, 255}},
                  {{-0.1f, 0.f, -0.6f}, 100.f, 1.0f, {185, 155, 255, 255}},
              }};
              {
                afterhours::ScopedInstancePass pass(cam, batcher);
                afterhours::draw_grid(14, 1.f);
                for (const Copy &copy : COPIES)
                  batcher.add(
                      pine,
                      afterhours::model_transform_ex(
                          pine, copy.at, {0.f, 1.f, 0.f}, copy.yaw,
                          {copy.scale, copy.scale, copy.scale}),
                      0, copy.tint);
                // One copy leans about X, which model_transform couldn't say.
                batcher.add(pine,
                            afterhours::model_transform_ex(
                                pine, {0.7f, 0.f, 0.7f}, {1.f, 0.f, 0.f},
                                lean, {0.85f, 0.85f, 0.85f}),
                            0, {255, 125, 175, 255});
                copies_before_flush = batcher.copies();
                groups_before_flush = batcher.group_count();
                pass.flush_now();
                // The same mesh, plain, straight after the instanced draw:
                // a VAO left with its instance attributes on would eat it.
                afterhours::draw_model(pine, {1.9f, 0.f, -0.2f}, 25.f,
                                       {1.f, 1.f, 1.f});
                afterhours::draw_model(ghost, {3.3f, 0.55f, 0.2f}, 30.f,
                                       {1.1f, 1.1f, 1.1f});
                if (spare_now_loaded)
                  afterhours::draw_model(
                      lib.get_and_load_if_needed("instance_lab_spare"),
                      {4.8f, 0.f, 0.f}, 55.f, {1.f, 1.f, 1.f});
                else
                  afterhours::draw_circle_3d({4.8f, 0.02f, 0.f}, 0.75f,
                                             {0.f, 1.f, 0.f}, 0.f,
                                             {150, 170, 200, 255});
                // Added after flush_now, so only the scope exit draws it.
                batcher.add(pine, {-1.0f, 0.f, 1.7f}, 20.f,
                            {0.8f, 0.8f, 0.8f}, 0, {255, 230, 170, 255});
              }
              copies_after_scope = batcher.copies();
            }));

    // Labels sit where the same projection puts their models, so they
    // can't drift away from the scene they name.
    const auto label = [&](const std::string &text,
                           afterhours::Vector3Type at, float w,
                           const std::string &name) {
      const auto p = afterhours::get_world_to_screen(
          at, cam, static_cast<int>(viewport_w),
          static_cast<int>(viewport_h));
      frame.text(text, p.x / s - w / 2, p.y / s - 12, w, 24,
                 16,
                 {.name = name,
                  .muted = true,
                  .alignment = TextAlignment::Center});
    };
    label("instanced, one tint each", {-2.5f, 3.1f, -0.6f}, 220, "ip_label_copies");
    label("plain, same mesh", {1.9f, 2.9f, -0.2f}, 180, "ip_label_plain");
    label("unknown name: magenta cube", {3.3f, 2.4f, 0.2f}, 230,
          "ip_label_ghost");
    label(spare_now_loaded ? "spare, loaded from the queue"
                           : "spare: registered, not loaded",
          {4.9f, 1.25f, 0.f}, 250, "ip_label_spare");

    const std::array<std::pair<std::string, std::string>, 2> pass_rows{{
        {"Before flush_now",
         fmt::format("{} copies · {} group", copies_before_flush,
                     groups_before_flush)},
        {"After the scope",
         fmt::format("{} copies left for another pass", copies_after_scope)},
    }};
    lab::readouts(frame, 68, 590, 390, pass_rows,
                  {.name_prefix = "ip_pass_row", .label_w = 150});
    frame.text(fmt::format("Lean about X · {:.0f}°", lean), 68, 642, 180, 24,
               17, {.name = "ip_lean_value"});

    const auto &pine = models.get_and_load_if_needed("instance_lab_pine");
    const auto &ghost = *ghost_model;
    const std::array<std::pair<std::string, std::string>, 2> library_rows{{
        {"load_progress",
         fmt::format("{:.0f}% of {} registered", models.load_progress() * 100.f,
                     models.registered_count())},
        {"Duplicate name",
         duplicate_refused ? "refused" : "ACCEPTED, which is a bug"},
    }};
    lab::readouts(frame, 514, 590, 320, library_rows,
                  {.name_prefix = "ip_library_row", .label_w = 130});
    frame.text(load_next_answer,
               514, 642, 128, 24, 16, {.name = "ip_load_next_value", .muted = true});

    const auto state_name = [](afterhours::ModelLibrary::State state) {
      using State = afterhours::ModelLibrary::State;
      return state == State::Loaded      ? "Loaded"
             : state == State::Failed     ? "Failed"
             : state == State::Registered ? "Registered"
                                          : "Unknown";
    };
    const std::array<std::pair<std::string, std::string>, 3> queue_rows{{
        {"pine",
         fmt::format("{} · {} meshes · {} triangles",
                     state_name(models.state("instance_lab_pine")),
                     pine.meshCount, afterhours::model_triangle_count(pine))},
        {"ghost", fmt::format("{} · the fallback cube: {}",
                              state_name(models.state("instance_lab_ghost")),
                              &ghost == &models.fallback_model())},
        {"spare", state_name(models.state("instance_lab_spare"))},
    }};
    lab::readouts(frame, 890, 590, 322, queue_rows,
                  {.name_prefix = "ip_queue_row", .label_w = 62});
    frame.text("Missing file: load() errors, and WM asserts.", 890, 668, 322,
               22, 14, {.name = "ip_missing_note", .muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(instance_pass_lab, "System Demos",
                        "a scoped instance pass, lazy models, and the magenta "
                        "fallback",
                        InstancePassLab)
