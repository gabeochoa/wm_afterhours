#pragma once

#include "../../plugins/screen_kit/model_panel.h"
#include <afterhours/src/drawing_helpers_3d.h>
#include <afterhours/src/plugins/house_of_cards.h>
#include <cmath>
#include <format>
#include <string>
#include <vector>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;


extern "C" {
void glGenFramebuffers(int, unsigned int *);
void glGenRenderbuffers(int, unsigned int *);
void glBindFramebuffer(unsigned int, unsigned int);
void glBindRenderbuffer(unsigned int, unsigned int);
void glRenderbufferStorageMultisample(unsigned int, int, unsigned int,
                                             int, int);
void glFramebufferRenderbuffer(unsigned int, unsigned int,
                                      unsigned int, unsigned int);
unsigned int glCheckFramebufferStatus(unsigned int);
void glBlitFramebuffer(int, int, int, int, int, int, int, int,
                              unsigned int, unsigned int);
void glDeleteFramebuffers(int, const unsigned int *);
void glDeleteRenderbuffers(int, const unsigned int *);
}
namespace hoc = afterhours::house_of_cards;

// Baked cards that cast and receive a real directional shadow, and the
// coverage edge under multisampling. Both claims are comparisons against
// the identical scene without the feature, measured in pixels at load and
// printed on screen, because a grove that looks shadowy proves nothing.
struct CardShadowLab : ScreenSystem<UIContext<InputAction>> {
  bool loaded = false;
  bool ready = false;
  bool dirty = true;
  int sun = 0;
  hoc::Cards cards;
  raylib::Model ground{};
  std::vector<MatrixType> trees;
  afterhours::ShadowMap shadows;
  afterhours::ShaderType caster{}, card_shadow{}, card_plain{}, ground_shadow{},
      ground_plain{};
  model_panel::Panel plain, shadowed, alpha_test, coverage;
  model_panel::Difference grove, cards_only;
  long partial_pixels = 0;
  float crop_x = 128.f, crop_y = 128.f;
  static constexpr float CROP = 96.f;

  afterhours::Lighting lighting() const {
    afterhours::Lighting light;
    const Vector3Type directions[] = {{-0.62f, -1.f, -0.34f},
                                      {0.75f, -1.f, -0.2f},
                                      {-0.15f, -1.f, 0.85f}};
    light.direction = directions[sun];
    return light;
  }

  void draw_scene(bool with_shadows, bool with_ground, afterhours::Color sky) {
    afterhours::Camera3D camera{};
    camera.position = {8.5f, 7.5f, 13.5f};
    camera.target = {-0.5f, 1.2f, 0};
    camera.up = {0, 1, 0};
    camera.fovy = 42.f;
    camera.projection = raylib::CAMERA_PERSPECTIVE;
    const auto light = lighting();
    raylib::ClearBackground(sky);
    raylib::BeginMode3D(camera);
    if (with_ground) {
      auto shader = with_shadows ? ground_shadow : ground_plain;
      ground.materials[0].shader = shader;
      afterhours::apply_lighting(shader, light, camera.position);
      if (with_shadows) {
        afterhours::apply_shadow_map(shader, shadows);
        afterhours::set_model_shadow_map(ground, shadows);
      }
      raylib::DrawModel(ground, {0, 0, 0}, 1.f, raylib::WHITE);
    }
    auto shader = with_shadows ? card_shadow : card_plain;
    afterhours::apply_lighting(shader, light, camera.position);
    if (with_shadows)
      hoc::apply_shadow_map(cards, shader, shadows);
    hoc::draw_instanced(cards, shader, trees.data(),
                        static_cast<int>(trees.size()), camera, 2);
    raylib::EndMode3D();
  }

  void render_grove(model_panel::Panel &panel, bool with_shadows,
                    bool with_ground, afterhours::Color sky) {
    panel.create(1184, 600);
    // The caster turns each card to face the light and writes the baked
    // surface's depth, so a tree doesn't shadow the ground as a quad.
    afterhours::begin_shadow_map(
        shadows, afterhours::shadow_view({0, 1.f, 0}, lighting().direction,
                                         11.f));
    hoc::draw_shadow_casters(cards, caster, trees.data(),
                             static_cast<int>(trees.size()), shadows);
    afterhours::end_shadow_map(shadows);
    raylib::BeginTextureMode(panel.target);
    draw_scene(with_shadows, with_ground, sky);
    raylib::EndTextureMode();
  }

  // raylib's render textures aren't multisampled, so coverage needs a
  // framebuffer of WM's own. That's the known limit in the afterhours
  // PR, and this is the caller-side half of it.
  void render_coverage(model_panel::Panel &panel, bool with_coverage,
                       afterhours::Color sky) {
    panel.create(512, 512);
    unsigned int fbo = 0, buffers[2] = {0, 0};
    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(0x8D40, fbo);
    glGenRenderbuffers(2, buffers);
    glBindRenderbuffer(0x8D41, buffers[0]);
    glRenderbufferStorageMultisample(0x8D41, 4, 0x8058, 512, 512);
    glFramebufferRenderbuffer(0x8D40, 0x8CE0, 0x8D41, buffers[0]);
    glBindRenderbuffer(0x8D41, buffers[1]);
    glRenderbufferStorageMultisample(0x8D41, 4, 0x81A6, 512, 512);
    glFramebufferRenderbuffer(0x8D40, 0x8D00, 0x8D41, buffers[1]);
    const bool complete = glCheckFramebufferStatus(0x8D40) == 0x8CD5;
    glBindFramebuffer(0x8D40, 0);
    if (!complete)
      return;
    auto shader = hoc::load_shader({.alpha_to_coverage = with_coverage});
    const MatrixType one =
        afterhours::model_transform({0, 0, 0}, 25.f, {3.f, 3.f, 3.f});
    afterhours::Camera3D camera{};
    camera.position = {5.f, 4.f, 8.f};
    camera.target = {0, 2.6f, 0};
    camera.up = {0, 1, 0};
    camera.fovy = 40.f;
    camera.projection = raylib::CAMERA_PERSPECTIVE;
    raylib::BeginTextureMode(panel.target);
    glBindFramebuffer(0x8D40, fbo);
    raylib::ClearBackground(sky);
    raylib::BeginMode3D(camera);
    hoc::draw_instanced(cards, shader, &one, 1, camera,
                        hoc::DrawOptions{.parallax_steps = 2,
                                         .alpha_to_coverage = with_coverage});
    raylib::EndMode3D();
    glBindFramebuffer(0x8CA8, fbo);
    glBindFramebuffer(0x8CA9, panel.target.id);
    glBlitFramebuffer(0, 0, 512, 512, 0, 0, 512, 512, 0x4000, 0x2600);
    glBindFramebuffer(0x8D40, panel.target.id);
    raylib::EndTextureMode();
    glDeleteFramebuffers(1, &fbo);
    glDeleteRenderbuffers(2, buffers);
  }

  void measure_coverage(afterhours::Color sky) {
    model_panel::Pixels a(alpha_test), b(coverage);
    if (!a.data() || !b.data())
      return;
    // Partly-covered pixels are the ones coverage changed into neither
    // background nor tree. Pick the crop where the most of them sit, so
    // the magnifier can't be aimed at a flattering spot by hand.
    std::vector<int> changed(static_cast<size_t>(a.count()), 0);
    std::vector<int> empty(static_cast<size_t>(a.count()), 0);
    for (int i = 0; i < a.count(); ++i) {
      const int diff = std::abs(a.data()[i].r - b.data()[i].r) +
                       std::abs(a.data()[i].g - b.data()[i].g) +
                       std::abs(a.data()[i].b - b.data()[i].b);
      const bool background =
          std::abs(b.data()[i].r - sky.r) + std::abs(b.data()[i].g - sky.g) +
              std::abs(b.data()[i].b - sky.b) <=
          12;
      empty[static_cast<size_t>(i)] = background ? 1 : 0;
      if (diff > 30 && !background) {
        changed[static_cast<size_t>(i)] = 1;
        ++partial_pixels;
      }
    }
    long best = -1;
    for (int y = 32; y + CROP < 512; y += 32)
      for (int x = 32; x + CROP < 512; x += 32) {
        long score = 0, bare = 0;
        for (int j = y; j < y + CROP; ++j)
          for (int i = x; i < x + CROP; ++i) {
            score += changed[static_cast<size_t>(j * 512 + i)];
            bare += empty[static_cast<size_t>(j * 512 + i)];
          }
        // An edge, not a field of leaves with a corner of sky.
        if (bare < CROP * CROP / 4 || bare > CROP * CROP * 3 / 4)
          score = 0;
        if (score > best) {
          best = score;
          crop_x = static_cast<float>(x);
          crop_y = static_cast<float>(y);
        }
      }
  }

  void ensure_loaded(afterhours::Color sky, afterhours::Color grass) {
    if (loaded && !dirty)
      return;
    if (!loaded) {
      loaded = true;
      const std::string path = model_panel::vendored_model("tree-large.glb");
      if (path.empty())
        return;
      auto model = raylib::LoadModel(path.c_str());
      if (model.meshCount == 0)
        return;
      auto baked = hoc::bake(model);
      cards = hoc::upload(baked);
      hoc::unload(baked);
      raylib::UnloadModel(model);
      ground = afterhours::load_model_from_mesh(
          afterhours::upload_mesh(afterhours::mesh_plane(34.f, 34.f, 1, 1)));
      ground.materials[0].maps[raylib::MATERIAL_MAP_DIFFUSE].color = grass;
      trees.push_back(
          afterhours::model_transform({-2.5f, 0, -1.f}, 20.f, {2.4f, 2.4f, 2.4f}));
      for (int i = 0; i < 7; ++i)
        trees.push_back(afterhours::model_transform(
            {-6.f + static_cast<float>(i) * 2.1f, 0,
             2.5f + static_cast<float>(i % 3) * 1.6f},
            static_cast<float>(i * 53), {1.15f, 1.15f, 1.15f}));
      for (int i = 0; i < 6; ++i)
        trees.push_back(afterhours::model_transform(
            {-7.f + static_cast<float>(i) * 2.8f, 0, -5.5f},
            static_cast<float>(i * 71), {1.4f, 1.4f, 1.4f}));
      shadows = afterhours::load_shadow_map(1024);
      caster = hoc::load_shadow_caster_shader();
      card_shadow =
          hoc::load_shader({.lighting = afterhours::DEFAULT_LIGHTING,
                            .shadow_map = true});
      card_plain = hoc::load_shader(afterhours::DEFAULT_LIGHTING);
      ground_shadow = afterhours::load_lit_shader({.shadow_map = true});
      ground_plain = afterhours::load_lit_shader();
      render_coverage(alpha_test, false, sky);
      render_coverage(coverage, true, sky);
      measure_coverage(sky);
      ready = shadows.valid();
    }
    if (!ready)
      return;
    dirty = false;
    render_grove(plain, false, true, sky);
    render_grove(shadowed, true, true, sky);
    // Cards receiving, with no ground in either panel to take the credit.
    model_panel::Panel bare_plain, bare_shadowed;
    render_grove(bare_plain, false, false, sky);
    render_grove(bare_shadowed, true, false, sky);
    grove = model_panel::difference(plain, shadowed);
    cards_only = model_panel::difference(bare_plain, bare_shadowed);
    raylib::UnloadRenderTexture(bare_plain.target);
    raylib::UnloadRenderTexture(bare_shadowed.target);
  }


  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto theme = Theme{};
    apply_wm_defaults(theme);
    const auto sky = afterhours::colors::mix(theme.accent, theme.font, 0.35f);
    const auto grass =
        afterhours::colors::mix(theme.success, theme.warning, 0.35f);
    ensure_loaded(sky, grass);
    auto frame = begin_screen(
        context, entity, theme,
        ScreenOptions{.bg_name = "card_shadow_bg", .lab_defaults = true});

    frame.text("Cards that cast and receive", 40, 16, 800, 38, 30,
               {.name = "cs_title", .bold = true});
    frame.text("One baked tree, fourteen cards, one directional shadow map.",
               40, 56, 800, 26, 17, {.muted = true});
    if (frame.button("Move the sun", 1000, 20, 240, {.name = "cs_move_sun"})) {
      sun = (sun + 1) % 3;
      dirty = true;
    }
    if (!ready) {
      frame.text("The vendored example tree isn't in this bundle, so there's "
                 "nothing honest to draw.",
                 40, 140, 1000, 30, 18, {.name = "cs_missing"});
      return;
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
    auto crop = [&](float x, float y, float size,
                    const model_panel::Panel &value, const std::string &name) {
      const auto copy = value;
      const float cx = crop_x, cy = crop_y;
      return div(context, mk(frame.root.ent(), ScreenFrame::identity(name, {})),
                 frame.layout(x, y, size, size)
                     .with_custom_background(theme.background)
                     .with_ignore_pointer_events()
                     .with_debug_name(name)
                     .with_on_draw_fg([copy, cx, cy](RectangleType r) {
                       copy.blit_crop(r, cx, cy, CROP);
                     }));
    };

    panel(40, 96, 592, 300, plain, "cs_plain");
    panel(648, 96, 592, 300, shadowed, "cs_shadowed");
    frame.text("No shadow map", 40, 402, 400, 22, 15, {.muted = true});
    frame.text(std::format("Shadow map, sun position {} of 3", sun + 1), 648,
               402, 500, 22, 15, {.name = "cs_sun_readout", .muted = true});

    frame.text("Edges in a 4x multisampled target", 40, 438, 700, 24, 17,
               {.bold = true});
    panel(40, 468, 216, 216, coverage, "cs_coverage_tree");
    crop(276, 468, 216, alpha_test, "cs_alpha_crop");
    crop(512, 468, 216, coverage, "cs_coverage_crop");
    frame.text("one card", 40, 688, 200, 20, 14,
               {.muted = true, .key = 10});
    frame.text("alpha test, magnified", 276, 688, 216, 20, 14,
               {.muted = true, .key = 11});
    frame.text("alpha to coverage", 512, 688, 216, 20, 14,
               {.muted = true, .key = 12});

    frame.text(std::format("The shadow darkens {:L} pixels of the grove and "
                           "brightens {:L}.",
                           grove.darker, grove.brighter),
               760, 468, 480, 52, 17, {.name = "cs_grove_readout"});
    frame.text(std::format("With the ground removed from both panels, {:L} "
                           "card pixels are still darker. Cards receive from "
                           "cards.",
                           cards_only.darker),
               760, 528, 480, 72, 17, {.name = "cs_cards_readout"});
    frame.text(std::format("Coverage leaves {:L} partly-covered edge pixels "
                           "the alpha test can't produce.",
                           partial_pixels),
               760, 608, 480, 52, 17, {.name = "cs_coverage_readout"});
    frame.text(grove.darker > 4000 && cards_only.darker > 300 &&
                       partial_pixels > 400
                   ? "All three measurements pass."
                   : "A measurement came in low. Look before trusting this.",
               760, 668, 480, 24, 16, {.name = "cs_verdict", .muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(card_shadow_lab, "System Demos",
                        "baked cards casting and receiving shadows, with "
                        "coverage edges",
                        CardShadowLab)
