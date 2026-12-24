#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/plugins/effects.h>
#include <algorithm>
#include <array>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// effects::ShaderPasses over a scene rendered once. The chain is the point,
// so the passes aren't invertible and the flat patch in the corner is a
// probe: swapping channels and then quartering red lands somewhere else
// than quartering red first, and the readout samples that pixel back from
// the target instead of predicting it.
//
// All target work happens in for_each_with, where nothing is bound. WM runs
// its UI through the batched renderer with the main render texture bound,
// and raylib targets don't nest, so a pass that ran inside on_draw_fg would
// leave the default framebuffer bound and eat the rest of the frame. The
// draw closures below only blit what update already produced.
struct ShaderPassesLab : ScreenSystem<UIContext<InputAction>> {
  static constexpr int SCENE_W = 336;
  static constexpr int SCENE_H = 210;
  // The probe's centre, far enough from its edges that the blur can't
  // reach it.
  static constexpr int PROBE_X = 54;
  static constexpr int PROBE_Y = 45;

  // Specimen colours for the little kart scene, named rather than themed:
  // the passes are what's being looked at, and a theme change shouldn't
  // quietly move the probe.
  static constexpr afterhours::Color SKY{86, 148, 206, 255};
  static constexpr afterhours::Color SUN{248, 216, 112, 255};
  static constexpr afterhours::Color CLOUD{240, 246, 250, 255};
  static constexpr afterhours::Color HILL{66, 130, 84, 255};
  static constexpr afterhours::Color GRASS{80, 150, 92, 255};
  static constexpr afterhours::Color TRACK{58, 58, 68, 255};
  static constexpr afterhours::Color LINE{245, 245, 238, 255};
  static constexpr afterhours::Color KART{212, 62, 52, 255};
  static constexpr afterhours::Color KART_DARK{150, 40, 38, 255};
  static constexpr afterhours::Color TYRE{24, 24, 30, 255};
  static constexpr afterhours::Color PROBE{200, 100, 50, 255};
  static constexpr afterhours::Color NO_TINT{255, 255, 255, 255};

  afterhours::RenderTarget source;
  afterhours::effects::ShaderPasses chain;
  afterhours::graphics::RenderTextureType *result = nullptr;
  std::array<int, 3> probe_source{};
  std::array<int, 3> probe_result{};
  bool have_probe = false;
  bool loaded = false;
  std::string rendered;

  static const char *swap_glsl() {
    return R"(#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
uniform sampler2D texture0;
uniform vec4 colDiffuse;
out vec4 finalColor;
void main() {
  vec4 c = texture(texture0, fragTexCoord);
  finalColor = vec4(c.g, c.r, c.b, c.a) * colDiffuse * fragColor;
}
)";
  }
  static const char *scale_red_glsl() {
    return R"(#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
uniform sampler2D texture0;
uniform vec4 colDiffuse;
uniform float amount;
out vec4 finalColor;
void main() {
  vec4 c = texture(texture0, fragTexCoord);
  c.r *= amount;
  finalColor = c * colDiffuse * fragColor;
}
)";
  }

  void render_scene() {
    source.ensure(SCENE_W, SCENE_H);
    afterhours::begin_texture_mode(source.rt);
    afterhours::graphics::clear_background(SKY);
    afterhours::draw_circle(288, 36, 20, SUN);
    for (const auto [x, y, r] :
         {std::array{206, 34, 15}, {228, 28, 19}, {252, 36, 14},
          {128, 58, 12}, {148, 52, 15}})
      afterhours::draw_circle(x, y, static_cast<float>(r), CLOUD);
    afterhours::draw_circle(40, 148, 78, HILL);
    afterhours::draw_circle(306, 152, 84, HILL);
    afterhours::draw_rectangle(RectangleType{0, 132, SCENE_W, 78}, GRASS);
    afterhours::draw_triangle({70, SCENE_H}, {282, SCENE_H}, {190, 128},
                              TRACK);
    afterhours::draw_rectangle(RectangleType{180, 140, 7, 22}, LINE);
    afterhours::draw_rectangle(RectangleType{172, 176, 9, 30}, LINE);
    // The kart: body, seat, wing, wheels.
    afterhours::draw_ellipse(168, 188, 46, 7, {40, 40, 48, 255});
    afterhours::draw_rectangle_rounded(RectangleType{132, 158, 74, 20}, 0.5f,
                                       8, KART);
    afterhours::draw_rectangle_rounded(RectangleType{152, 140, 34, 22}, 0.4f,
                                       8, KART_DARK);
    afterhours::draw_rectangle(RectangleType{196, 132, 22, 7}, KART);
    afterhours::draw_rectangle(RectangleType{204, 138, 5, 16}, KART_DARK);
    afterhours::draw_circle(168, 138, 10, {46, 74, 140, 255});
    afterhours::draw_circle(144, 180, 12, TYRE);
    afterhours::draw_circle(196, 180, 12, TYRE);
    afterhours::draw_circle(144, 180, 5, LINE);
    afterhours::draw_circle(196, 180, 5, LINE);
    afterhours::draw_rectangle(RectangleType{16, 16, 76, 58}, PROBE);
    afterhours::end_texture_mode();
  }

  void ensure_loaded() {
    if (loaded)
      return;
    loaded = true;
    render_scene();
    namespace fx = afterhours::effects;
    chain.add("swap_rg", fx::Effect::load_from_memory("swap_rg", {"", swap_glsl()}));
    // An Effect that never loaded. Deliberately broken GLSL can't stand
    // here: Effect::reload() reports it with log_error, which WM's logger
    // turns into an assert, so the app dies before ShaderPasses ever gets
    // to skip the pass or describe it. This is the failed pass a WM screen
    // can actually reach.
    chain.add("unloaded", fx::Effect{});
    chain.add("scale_red",
              fx::Effect::load_from_memory("scale_red", {"", scale_red_glsl()}),
              [](fx::Effect &e, int, int) { e.set("amount", 0.25f); });
    // The shipped blur, once per axis. The callback gets the target size
    // right before the pass draws, which is what a texel step needs.
    chain.add("blur_h", fx::Effect::load("blur"),
              [](fx::Effect &e, int w, int) {
                e.set("direction",
                      Vector2Type{8.f / 6.46f / static_cast<float>(w), 0.f});
              });
    chain.add("blur_v", fx::Effect::load("blur"),
              [](fx::Effect &e, int, int h) {
                e.set("direction",
                      Vector2Type{0.f, 8.f / 6.46f / static_cast<float>(h)});
              });
    chain.set_enabled("blur_v", false);
  }

  static std::array<int, 3> sample(const afterhours::RGBACapture &capture,
                                   int x, int y) {
    const size_t i =
        (static_cast<size_t>(y) * static_cast<size_t>(capture.width) +
         static_cast<size_t>(x)) *
        4;
    return {capture.pixels[i], capture.pixels[i + 1], capture.pixels[i + 2]};
  }

  // The chain reruns only when its own description changes, so a toggle or
  // a reversal costs one apply() and steady frames just blit.
  void apply_if_changed() {
    if (chain.describe() == rendered && result)
      return;
    rendered = chain.describe();
    result = &chain.apply(source.rt);
    const auto from = afterhours::capture_render_texture_rgba(source.rt);
    const auto to = afterhours::capture_render_texture_rgba(*result);
    have_probe = from.has_value() && to.has_value();
    if (have_probe) {
      probe_source = sample(*from, PROBE_X, PROBE_Y);
      probe_result = sample(*to, PROBE_X, PROBE_Y);
    }
  }

  static const char *detail_for(const std::string &name) {
    if (name == "swap_rg")
      return "memory GLSL · red and green trade places";
    if (name == "unloaded")
      return "never loaded · skipped, never a fallback draw";
    if (name == "scale_red")
      return "memory GLSL · amount = 0.25, set per apply";
    if (name == "blur_h")
      return "shaders/blur.fs · horizontal texel step";
    return "shaders/blur.fs · vertical texel step";
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    ensure_loaded();
    apply_if_changed();
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{.bg_name = "sp_bg",
                      .centered_stage = true,
                      .stage_width = 1144,
                      .lab_defaults = true});
    const auto action = lab::header(
        frame, "Shader passes",
        "One scene rendered once, then named passes over ping-pong targets.",
        {.title_name = "sp_title", .action_w = 220});
    if (frame.button("Reverse the chain", action.x, action.y, action.w,
                     {.name = "sp_reverse", .height = action.h}))
      std::reverse(chain.passes.begin(), chain.passes.end());

    lab::section(frame, {0, 138, 736, 348}, "Source and result",
                 {.name = "sp_scene_panel"});
    frame.text(fmt::format("Source · {} x {}", SCENE_W, SCENE_H), 20, 186,
               336, 24, 18, {.name = "sp_source_label", .muted = true});
    frame.text("chain.apply(source)", 380, 186, 336, 24, 18,
               {.name = "sp_result_label", .muted = true});

    // Blits only. Negative source height, because render textures are
    // stored bottom-up and apply() already lands each pass upright.
    const auto blit = [&](afterhours::graphics::RenderTextureType *target,
                          float x, const char *name) {
      div(context,
          mk(frame.root.ent(), ScreenFrame::identity(name, {})),
          frame.layout(x, 214, SCENE_W, SCENE_H)
              .with_ignore_pointer_events()
              .with_debug_name(name)
              .with_on_draw_fg([target](RectangleType r) {
                if (!target)
                  return;
                afterhours::draw_texture_pro(
                    afterhours::texture_of(*target),
                    {0.f, 0.f, static_cast<float>(SCENE_W),
                     -static_cast<float>(SCENE_H)},
                    r, {0.f, 0.f}, 0.f, NO_TINT);
              }));
    };
    blit(&source.rt, 20, "sp_source");
    blit(result, 380, "sp_result");
    frame.text("The flat patch is the probe. The sky staying at the top says "
               "the ping-pong blits aren't flipping the picture.",
               20, 434, 696, 40, 17,
               {.name = "sp_scene_caption", .muted = true});

    lab::section(frame, {0, 502, 736, 174}, "What the chain says",
                 {.name = "sp_readout_panel"});
    frame.text(chain.describe(), 20, 550, 230, 114, 16,
               {.name = "sp_describe"});
    std::string order;
    for (const auto &name : chain.last_order)
      order += order.empty() ? name : " -> " + name;
    const auto probe = [&](const char *label, std::array<int, 3> p) {
      return have_probe ? fmt::format("{} {},{},{}", label, p[0], p[1], p[2])
                        : fmt::format("{} unreadable", label);
    };
    const std::array<std::pair<std::string, std::string>, 5> rows{{
        {"last_order", order.empty() ? "(nothing ran)" : order},
        {"last_skipped", fmt::format("{}", chain.last_skipped)},
        {"probe", fmt::format("{} · {}", probe("source", probe_source),
                              probe("result", probe_result))},
        {"intermediates",
         fmt::format("{} x {}, following the input", chain.width(),
                     chain.height())},
        {"returns", result == &source.rt ? "the input itself"
                                         : "a ping-pong target"},
    }};
    lab::readouts(frame, 268, 548, 448, rows,
                  {.row_h = 25, .size = 16, .label_w = 132,
                   .name_prefix = "sp_readout", .key = 400});

    lab::section(frame, {756, 138, 388, 538}, "Passes, in order",
                 {.name = "sp_passes_panel"});
    frame.text("Each pass reads what the pass before it wrote.",
               776, 186, 348, 48, 17,
               {.name = "sp_passes_intro", .muted = true});
    for (size_t i = 0; i < chain.passes.size(); ++i) {
      const auto &pass = chain.passes[i];
      const float y = 248 + static_cast<float>(i) * 76;
      frame.text(fmt::format("{}. {}", i + 1, pass.name), 776, y, 250, 28, 20,
                 {.name = fmt::format("sp_pass_name_{}", pass.name)});
      frame.text(detail_for(pass.name), 776, y + 30, 250, 42, 16,
                 {.name = fmt::format("sp_pass_detail_{}", pass.name),
                  .muted = true});
      if (!pass.effect.ok())
        frame.text("failed", 1040, y + 4, 84, 28, 17,
                   {.name = "sp_broken_state", .muted = true});
      else if (frame.button(pass.enabled ? "On" : "Off", 1040, y, 84,
                            {.name = fmt::format("sp_toggle_{}", pass.name),
                             .height = 38}))
        chain.set_enabled(pass.name, !pass.enabled);
    }
    frame.text("Order isn't a label here. Two channel passes that don't "
               "invert can't come out the same both ways.",
               776, 634, 348, 36, 16,
               {.name = "sp_passes_note", .muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(shader_passes_lab, "System Demos",
                        "named shader passes over ping-pong targets, with the "
                        "result probed in pixels",
                        ShaderPassesLab)
