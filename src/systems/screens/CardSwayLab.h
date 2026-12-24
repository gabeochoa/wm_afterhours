#pragma once

#include "../../plugins/screen_kit/model_viewport.h"
#include <afterhours/src/plugins/house_of_cards.h>
#include <cmath>
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;
namespace hoc = afterhours::house_of_cards;

// The same grove of tree cards at two stated sway times. Phase comes
// from where each card stands, so stepping the clock is the only thing
// that moves the crowns and a capture at the stated phase repeats
// exactly. Shadows are blobs, and the lab says so.
struct CardSwayLab : ScreenSystem<UIContext<InputAction>> {
  hoc::Cards cards;
  std::vector<MatrixType> left;
  std::vector<MatrixType> right;
  raylib::Shader shader{};
  model_lab::Viewport viewport;
  bool loaded = false;
  bool ready = false;
  bool shadows = true;
  bool windy = true;
  int stepped_seconds = 0;

  ~CardSwayLab() override {
    if (!afterhours::graphics::is_window_ready())
      return;
    hoc::unload(cards);
    if (shader.id != 0)
      raylib::UnloadShader(shader);
  }

  static std::vector<MatrixType> grove(float offset) {
    std::vector<MatrixType> out;
    for (int i = 0; i < 14; i++) {
      const float x = offset + -7.5f + static_cast<float>(i % 5) * 3.6f +
                      std::sin(static_cast<float>(i) * 2.3f);
      const float z = -2.f - static_cast<float>(i / 5) * 5.f;
      const float scale = 2.6f + static_cast<float>(i % 3) * .5f;
      out.push_back(afterhours::model_transform(
          {x, 0.f, z}, static_cast<float>((i * 53) % 360),
          {scale, scale, scale}));
    }
    return out;
  }

  void ensure_loaded() {
    if (loaded)
      return;
    loaded = true;
    raylib::Model model = raylib::LoadModel(
        model_lab::vendor_model("tree-large.glb").string().c_str());
    if (model.meshCount == 0)
      return;
    hoc::Baked baked = hoc::bake(model, 8, 64);
    cards = hoc::upload(baked);
    hoc::unload(baked);
    raylib::UnloadModel(model);
    shader = hoc::load_shader(nullptr, hoc::SWAY);
    left = grove(-8.f);
    right = grove(8.f);
    ready = true;
  }

  float left_time() const { return 1.3f + static_cast<float>(stepped_seconds); }

  float right_time() const {
    return 3.9f + static_cast<float>(stepped_seconds);
  }

  void render_scene(const Theme &theme) {
    afterhours::Camera3D camera{};
    camera.position = {0.f, 6.f, 19.f};
    camera.target = {0.f, 2.5f, -4.f};
    camera.up = {0.f, 1.f, 0.f};
    camera.fovy = 50.f;
    camera.projection = raylib::CAMERA_PERSPECTIVE;
    viewport.render(camera, model_lab::sky(theme), [&] {
      afterhours::draw_plane({0.f, 0.f, -4.f}, {80.f, 60.f},
                             model_lab::ground(theme));
      if (!ready)
        return;
      const auto draw_grove = [&](const std::vector<MatrixType> &transforms,
                                  float time) {
        std::vector<hoc::Instance> instances;
        for (const auto &transform : transforms)
          instances.push_back({transform, shadows, shadows});
        const auto blobs = shadows ? hoc::blob_shadows(cards, instances, 0.f)
                                   : std::vector<afterhours::BlobShadow>{};
        hoc::Shadows shadow_options;
        shadow_options.blobs = blobs;
        hoc::apply_sway(
            shader,
            {.time = time, .strength = windy ? 1.f : 0.f, .amplitude = .45f});
        hoc::draw_instanced(cards, shader, instances, camera, shadow_options);
      };
      draw_grove(left, left_time());
      draw_grove(right, right_time());
    });
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(context, entity, theme_presets::neon_dark(),
                              ScreenOptions{.bg_name = "card_sway_bg",
                                            .centered_stage = true,
                                            .stage_width = 1144,
                                            .lab_defaults = true});
    ensure_loaded();
    lab::header(frame, "Card sway and shadows",
                "One grove at two sway times, with blob shadows under "
                "the casting cards.",
                {.title_name = "card_sway_title"});
    model_lab::side_panel(frame, "card_sway_side");

    const float x = model_lab::SIDE_X + 20;
    if (model_lab::button(frame, "Step 1 s", x, 164, 280, "card_sway_step",
                          !ready, true))
      stepped_seconds++;
    if (model_lab::button(frame, shadows ? "Shadows off" : "Shadows on", x, 218,
                          136, "card_sway_shadows", !ready))
      shadows = !shadows;
    if (model_lab::button(frame, windy ? "Calm" : "Wind", x + 144, 218, 136,
                          "card_sway_wind", !ready))
      windy = !windy;

    render_scene(frame.theme);
    model_lab::show(frame, viewport, "card_sway_viewport");
    if (!ready) {
      frame.text("The vendored tree model isn't on disk here, so there's "
                 "nothing to bake.",
                 24, model_lab::CONTENT_Y + 24, 700, 56, 18,
                 {.name = "card_sway_missing"});
      return;
    }
    div(context,
        mk(frame.root.ent(), ScreenFrame::identity("card_sway_divider", {})),
        frame
            .layout(model_lab::VIEWPORT_W / 2 - 1, model_lab::CONTENT_Y, 2,
                    model_lab::VIEWPORT_H)
            .with_custom_background(frame.theme.surface)
            .with_ignore_pointer_events()
            .with_debug_name("card_sway_divider"));
    frame.text(std::format("t = {:.1f} s", left_time()), 120,
               model_lab::CONTENT_Y + 14, 160, 26, 18,
               {.name = "card_sway_left_label",
                .bold = true,
                .color = frame.theme.darkfont,
                .alignment = TextAlignment::Center});
    frame.text(std::format("t = {:.1f} s", right_time()), 520,
               model_lab::CONTENT_Y + 14, 160, 26, 18,
               {.name = "card_sway_right_label",
                .bold = true,
                .color = frame.theme.darkfont,
                .alignment = TextAlignment::Center});

    frame.text(
        std::format("Phase: {:.1f} s / {:.1f} s", left_time(), right_time()), x,
        292, 280, 36, 24, {.name = "card_sway_phase", .bold = true});
    const std::string rows[] = {
        std::format("Cards: {}", left.size() + right.size()),
        "Amplitude: 0.45, turned up",
        std::format("Wind: {}", windy ? "on" : "calm"),
        std::format("Blob shadows: {}", shadows ? "cast and receive" : "off"),
        "Bases stay planted by design",
    };
    for (size_t i = 0; i < std::size(rows); i++)
      frame.text(rows[i], x, 352 + static_cast<float>(i) * 32, 280, 26, 17,
                 {.name = std::format("card_sway_row_{}", i)});
    frame.text("Blobs aren't a shadow map. The flags are shaped so one "
               "can take the casters as they are.",
               x, 540, 280, 80, 16, {.muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(card_sway_lab, "System Demos",
                        "a grove of tree cards swaying at two stated "
                        "times, with blob shadows",
                        CardSwayLab)
