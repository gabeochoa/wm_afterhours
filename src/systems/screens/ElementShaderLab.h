#pragma once

#include "../../plugins/screen_kit/screen_scaffold.h"
#include <afterhours/src/graphics.h>
#include <format>
#include <string>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// One shader program for the whole screen. Every coloured box below runs
// it, and neighbours differ only because each element carries its own
// uniform block, progress and clip mask into WM's batched renderer. That
// renderer used to treat an adjacent end/start of the same program as
// nothing happening, which is why the first two rows touch.
struct ElementShaderLab : ScreenSystem<UIContext<InputAction>> {
  afterhours::graphics::ShaderType program{};
  bool loaded = false;
  float live_progress = 0.5f;

  struct Block {
    float base[3]{};
    float pad0 = 0.f;
    float accent[3]{};
    float pad1 = 0.f;
    float u_progress = 0.f;
    float pad2[3]{};
  };
  static_assert(sizeof(Block) == 48);

  static Block block(float br, float bg, float bb, float ar, float ag,
                     float ab) {
    Block b;
    b.base[0] = br; b.base[1] = bg; b.base[2] = bb;
    b.accent[0] = ar; b.accent[1] = ag; b.accent[2] = ab;
    return b;
  }

  void ensure_loaded() {
    if (loaded)
      return;
    loaded = true;
    namespace g = afterhours::graphics;
    g::ShaderSourceDesc desc;
    // Raylib's batch gives a plain rectangle the white texture, so there's
    // no per-element uv in GLSL. The wave keys off gl_FragCoord instead,
    // and progress moves its phase as well as the colour.
    desc.fragment = R"(#version 330
in vec2 fragTexCoord; in vec4 fragColor;
uniform sampler2D texture0;
uniform vec3 base; uniform vec3 accent; uniform float u_progress;
out vec4 finalColor;
void main() {
  vec3 c = mix(base, accent, clamp(u_progress, 0.0, 1.0));
  float wave = sin((gl_FragCoord.x + gl_FragCoord.y * 1.7) * 0.045 +
                   u_progress * 6.2831) * 0.5 + 0.5;
  c *= 0.82 + 0.30 * wave;
  finalColor = vec4(c, texture(texture0, fragTexCoord).a * fragColor.a);
}
)";
    desc.dialect = g::ShaderDialect::Glsl;
    desc.label = "WM element shader lab";
    desc.uniforms = {{"base", g::ShaderUniformKind::Vec3},
                     {"accent", g::ShaderUniformKind::Vec3},
                     {"u_progress", g::ShaderUniformKind::Float}};
    program = g::load_shader_source(desc);
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    ensure_loaded();
    auto theme = Theme{};
    apply_wm_defaults(theme);
    auto frame = begin_screen(
        context, entity, theme,
        ScreenOptions{.bg_name = "element_shader_bg", .lab_defaults = true});

    frame.text("One program, every element's own values", 40, 16, 800, 38, 30,
               {.name = "es_title", .bold = true});
    frame.text("The boxes touch on purpose. A renderer that uploads once "
               "paints each row one colour.",
               40, 56, 800, 26, 17, {.muted = true});
    if (frame.button("Step the transition", 1000, 20, 240,
                     {.name = "es_step"}))
      live_progress = live_progress >= 1.f ? 0.f : live_progress + 0.25f;

    auto box = [&](float x, float y, float w, float h, ElementShader effect,
                   const std::string &name) {
      return div(context, mk(frame.root.ent(), ScreenFrame::identity(name, {})),
                 frame.layout(x, y, w, h)
                     .with_custom_background(theme.font)
                     .with_corner_radius(0)
                     .with_ignore_pointer_events()
                     .with_debug_name(name)
                     .with_element_shader(effect));
    };
    auto fx = [&](Block b, float progress) {
      return ElementShader(program)
          .with_uniform_block(b)
          .with_progress(progress);
    };
    auto caption = [&](const std::string &label, float x, float y, float w,
                       int key) {
      frame.text(label, x, y, w, 22, 15, {.muted = true, .key = key});
    };

    frame.text("Same block, progress per element", 40, 92, 600, 24, 17,
               {.bold = true});
    const Block ramp = block(.10f, .16f, .58f, .96f, .46f, .14f);
    for (int i = 0; i < 5; ++i) {
      const float progress = static_cast<float>(i) * 0.25f;
      box(40.f + static_cast<float>(i) * 240.f, 120, 240, 92,
          fx(ramp, progress), std::format("es_progress_{}", i));
      caption(std::format("progress {:.2f}", progress),
              40.f + static_cast<float>(i) * 240.f, 216, 220, 100 + i);
    }

    frame.text("Same progress, uniform block per element", 40, 248, 700, 24,
               17, {.bold = true});
    const Block blocks[] = {block(.05f, .45f, .30f, .75f, .90f, .35f),
                            block(.45f, .10f, .62f, .92f, .30f, .66f),
                            block(.08f, .32f, .68f, .18f, .82f, .88f),
                            block(.62f, .18f, .08f, .98f, .76f, .20f)};
    const char *block_labels[] = {"green block", "purple block", "teal block",
                                  "amber block"};
    for (int i = 0; i < 4; ++i) {
      box(40.f + static_cast<float>(i) * 300.f, 276, 300, 92,
          fx(blocks[i], 0.45f), std::format("es_block_{}", i));
      caption(block_labels[i], 40.f + static_cast<float>(i) * 300.f, 372, 280,
              120 + i);
    }

    frame.text("Clip masks, against their own bounds", 40, 404, 700, 24, 17,
               {.bold = true});
    const char *clip_labels[] = {
        "right half masked off", "inset 24px all round",
        "insets cross: nothing paints", "the next element still paints",
        "mask meets a hidden parent"};
    for (int i = 0; i < 5; ++i) {
      const float x = 40.f + static_cast<float>(i) * 244.f;
      div(context, mk(frame.root.ent(), 500 + i),
          frame.layout(x, 432, 224, 96)
              .with_custom_background(theme.background)
              .with_border(theme.control_border(), 1.f)
              .with_ignore_pointer_events());
      caption(clip_labels[i], x, 532, 228, 140 + i);
    }
    box(40, 432, 224, 96,
        fx(blocks[1], 0.6f).with_clip(ShaderClip::inset_fraction(0, 0, .5f, 0)),
        "es_clip_half");
    box(284, 432, 224, 96,
        fx(blocks[2], 0.7f).with_clip(ShaderClip::inset_px(24, 18, 24, 18)),
        "es_clip_inset");
    box(528, 432, 224, 96,
        fx(blocks[3], 0.5f).with_clip(ShaderClip::inset_fraction(.6f, 0, .6f, 0)),
        "es_clip_closed");
    box(772, 432, 224, 96, fx(blocks[0], 0.55f), "es_clip_after");
    // Wider than its parent and masked off on the left: only the
    // intersection paints, so the mask folds into the ancestor scissor
    // instead of replacing it.
    auto parent = div(context, mk(frame.root.ent(), 600),
                      frame.layout(1016, 432, 224, 96)
                          .with_background(Theme::Usage::None)
                          .with_overflow(Overflow::Hidden)
                          .with_ignore_pointer_events()
                          .with_debug_name("es_clip_parent"));
    div(context, mk(parent.ent(), 0),
        frame.layout(0, 0, 360, 96)
            .with_custom_background(theme.font)
            .with_corner_radius(0)
            .with_ignore_pointer_events()
            .with_debug_name("es_clip_intersection")
            .with_element_shader(fx(blocks[2], 0.35f).with_clip(
                ShaderClip::inset_fraction(.25f, 0, 0, 0))));

    frame.text(std::format("A transition you can step: progress {:.2f}, "
                           "wipe clipped to match",
                           live_progress),
               40, 566, 800, 24, 17,
               {.name = "es_live_readout", .bold = true});
    div(context, mk(frame.root.ent(), 700),
        frame.layout(40, 596, 1200, 72)
            .with_custom_background(theme.background)
            .with_border(theme.control_border(), 1.f)
            .with_ignore_pointer_events());
    box(40, 596, 1200, 72,
        fx(ramp, live_progress)
            .with_clip(ShaderClip::inset_fraction(0, 0, 1.f - live_progress, 0)),
        "es_live");
    frame.text(afterhours::graphics::is_shader_valid(program)
                   ? "Program valid: base, accent and u_progress declared."
                   : "Program failed to compile.",
               850, 566, 390, 24, 15,
               {.name = "es_program_readout", .muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(element_shader_lab, "System Demos",
                        "one shader program with per-element uniforms, "
                        "progress and clip masks",
                        ElementShaderLab)
