#pragma once

#include "../../plugins/screen_kit/model_viewport.h"
#include <afterhours/src/plugins/house_of_cards.h>
#include <cmath>
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;
namespace hoc = afterhours::house_of_cards;

// A village street of impostor cards, baked from the library's example
// models at load. The atlas draws all sixty cards in one instanced call;
// the toggle draws the same street from each model's own Cards, and the
// call count comes from capture::calls() either way, so the readout
// can't claim a saving the draw didn't make.
struct CardAtlasLab : ScreenSystem<UIContext<InputAction>> {
  hoc::Atlas atlas;
  std::vector<hoc::Cards> cards;
  std::vector<MatrixType> crowd;
  std::vector<std::vector<MatrixType>> per_model;
  raylib::Shader card_shader{};
  raylib::Shader atlas_shader{};
  model_lab::Viewport viewport;
  bool loaded = false;
  bool ready = false;
  bool use_atlas = true;
  int camera_step = 0;
  int draw_calls = 0;

  ~CardAtlasLab() override {
    if (!afterhours::graphics::is_window_ready())
      return;
    for (auto &entry : cards)
      hoc::unload(entry);
    hoc::unload(atlas);
    if (card_shader.id != 0)
      raylib::UnloadShader(card_shader);
    if (atlas_shader.id != 0)
      raylib::UnloadShader(atlas_shader);
  }

  void ensure_loaded() {
    if (loaded)
      return;
    loaded = true;
    const char *paths[] = {"tree-large.glb", "kaykit/arch_gate.gltf",
                           "kaykit/lantern.gltf", "kaykit/Tree_3_C_Color1.gltf",
                           "kaykit/drafting_compass.gltf"};
    std::vector<hoc::Baked> baked;
    std::vector<float> base_y;
    for (const char *path : paths) {
      raylib::Model model =
          raylib::LoadModel(model_lab::vendor_model(path).string().c_str());
      if (model.meshCount == 0)
        continue;
      baked.push_back(hoc::bake(model, 8, 64));
      base_y.push_back(afterhours::model_bounds(model).min.y);
      raylib::UnloadModel(model);
    }
    if (baked.size() != 5 || !hoc::pack_atlas(baked, atlas, 3)) {
      for (auto &entry : baked)
        hoc::unload(entry);
      return;
    }
    for (auto &entry : baked)
      cards.push_back(hoc::upload(entry));
    card_shader = hoc::load_shader();
    atlas_shader = hoc::load_atlas_shader();

    // Sixty cards in a deterministic scatter, each model scaled to a
    // chosen height so a lantern isn't the size of a tree.
    const float heights[5] = {7.f, 6.f, 3.2f, 6.f, 6.f};
    per_model.assign(5, {});
    for (int i = 0; i < 60; i++) {
      const int cell = i % 5;
      const int row = i / 12, col = i % 12;
      const float x = -19.f + static_cast<float>(col) * 3.5f +
                      std::sin(static_cast<float>(i) * 2.7f) * 1.1f;
      const float z = -22.f + static_cast<float>(row) * 5.5f +
                      std::cos(static_cast<float>(i) * 1.9f) * 1.4f;
      const float scale =
          heights[cell] / (2.f * baked[static_cast<size_t>(cell)].meta.radius);
      const MatrixType transform = afterhours::model_transform(
          {x, -base_y[static_cast<size_t>(cell)] * scale, z},
          static_cast<float>((i * 67) % 360), {scale, scale, scale});
      if (auto instance = hoc::atlas_transform(atlas, cell, transform))
        crowd.push_back(*instance);
      per_model[static_cast<size_t>(cell)].push_back(transform);
    }
    for (auto &entry : baked)
      hoc::unload(entry);
    ready = crowd.size() == 60;
  }

  void render_scene(const Theme &theme) {
    const float yaw = static_cast<float>(camera_step) * 30.f * DEG2RAD;
    afterhours::Camera3D camera{};
    camera.position = {std::sin(yaw) * 27.f, 8.f, -11.f + std::cos(yaw) * 27.f};
    camera.target = {0.f, 2.5f, -11.f};
    camera.up = {0.f, 1.f, 0.f};
    camera.fovy = 50.f;
    camera.projection = raylib::CAMERA_PERSPECTIVE;

    const bool was_capturing = afterhours::capture::enabled();
    const size_t before = afterhours::capture::frame_clear_pending()
                              ? 0
                              : afterhours::capture::calls().size();
    afterhours::capture::enable();
    viewport.render(camera, model_lab::sky(theme), [&] {
      afterhours::draw_plane({0.f, 0.f, -10.f}, {90.f, 70.f},
                             model_lab::ground(theme));
      if (!ready)
        return;
      if (use_atlas) {
        hoc::draw_atlas(atlas, atlas_shader, crowd.data(),
                        static_cast<int>(crowd.size()), camera);
      } else {
        for (size_t i = 0; i < cards.size(); i++)
          hoc::draw_instanced(cards[i], card_shader, per_model[i].data(),
                              static_cast<int>(per_model[i].size()), camera);
      }
    });
    draw_calls = 0;
    const auto &calls = afterhours::capture::calls();
    for (size_t i = before; i < calls.size(); i++)
      if (calls[i].op == "house_of_cards_atlas" ||
          calls[i].op == "house_of_cards")
        draw_calls++;
    if (!was_capturing) {
      afterhours::capture::disable();
      afterhours::capture::calls().resize(
          std::min(before, afterhours::capture::calls().size()));
    }
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(context, entity, theme_presets::neon_dark(),
                              ScreenOptions{.bg_name = "card_atlas_bg",
                                            .centered_stage = true,
                                            .stage_width = 1144,
                                            .lab_defaults = true});
    ensure_loaded();
    lab::header(frame, "Card atlas",
                "Five baked models packed into one atlas, drawn as one "
                "instanced call.",
                {.title_name = "card_atlas_title"});
    model_lab::side_panel(frame, "card_atlas_side");

    const float x = model_lab::SIDE_X + 20;
    if (model_lab::button(frame,
                          use_atlas ? "Draw per model" : "Draw the atlas", x,
                          164, 280, "card_atlas_toggle", !ready, true))
      use_atlas = !use_atlas;
    if (model_lab::button(frame, "Turn the camera", x, 218, 280,
                          "card_atlas_orbit", !ready))
      camera_step = (camera_step + 1) % 12;

    render_scene(frame.theme);
    model_lab::show(frame, viewport, "card_atlas_viewport");
    if (!ready) {
      frame.text("The vendored example models aren't on disk here, so "
                 "there's nothing to bake.",
                 24, model_lab::CONTENT_Y + 24, 700, 56, 18,
                 {.name = "card_atlas_missing"});
      return;
    }

    frame.text(std::format("Draw calls: {}", draw_calls), x, 292, 280, 36, 26,
               {.name = "card_atlas_calls", .bold = true});
    frame.text(use_atlas ? "One atlas, any mix of cells"
                         : "Each model from its own Cards",
               x, 332, 280, 28, 17, {.name = "card_atlas_mode", .muted = true});
    const std::string rows[] = {
        std::format("Cards: {}", crowd.size()),
        std::format("Models: {}", atlas.cell_count()),
        std::format("Atlas: {}x{} cells, {}x{} px", atlas.columns, atlas.rows,
                    atlas.color.width, atlas.color.height),
        std::format("Bake: {}x{} views, {} px tiles", atlas.grid, atlas.grid,
                    atlas.tile),
        std::format("Camera: {} degrees", camera_step * 30),
    };
    for (size_t i = 0; i < std::size(rows); i++)
      frame.text(rows[i], x, 382 + static_cast<float>(i) * 32, 280, 26, 17,
                 {.name = std::format("card_atlas_row_{}", i)});
    frame.text("The count comes from capture::calls(), not from which "
               "button you pressed.",
               x, 556, 280, 64, 16, {.muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(card_atlas_lab, "System Demos",
                        "sixty impostor cards of five models in one atlas "
                        "draw call",
                        CardAtlasLab)
