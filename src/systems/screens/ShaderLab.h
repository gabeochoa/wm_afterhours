#pragma once

#include "../../external.h"
#include "../../input_mapping.h"
#include "../../plugins/screen_kit/screen_scaffold.h"
#include "../../theme_presets.h"
#include "../ExampleScreenRegistry.h"
#include "../shapes.h"
#include <afterhours/ah.h>
#include <afterhours/src/drawing_helpers.h>
#include <afterhours/src/graphics.h>
#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <string>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// One fragment program the app wrote (hanabi #616), handed the app's own
// uniform block (#617). The three panels are the same program in the same
// frame with three blocks, so a uniform set for one quad cannot leak into
// the next. The clock is a slider stop, never wall time: a baseline that
// animated would move on every run and say nothing.
struct ShaderLab : ScreenSystem<UIContext<InputAction>> {
  // Metal's layout, which is the layout both backends are given: the vec3
  // takes sixteen bytes and the int after it starts at 32. The offsets the
  // library reports are checked against these on screen.
  struct Uniforms {
    float time = 0.f;
    float pad_time[3] = {};
    float deep[3] = {};
    float pad_deep = 0.f;
    int bands = 8;
    float pad_bands = 0.f;
    float focus[2] = {};
    float palette[2][4] = {};
    float glow = 0.7f;
  };
  static_assert(offsetof(Uniforms, time) == 0);
  static_assert(offsetof(Uniforms, deep) == 16);
  static_assert(offsetof(Uniforms, bands) == 32);
  static_assert(offsetof(Uniforms, focus) == 40);
  static_assert(offsetof(Uniforms, palette) == 48);
  static_assert(offsetof(Uniforms, glow) == 80);

  struct Preset {
    const char *name;
    float deep[3];
    float palette[2][4];
    float focus[2];
    float phase;
  };

  std::optional<afterhours::graphics::ShaderType> program;
  float time_t = 1.f / 3.f;
  float bands_t = 1.f / 3.f;
  float glow_t = 1.f / 3.f;

  static const char *fragment() {
    return R"(#version 330
in vec2 fragTexCoord;
out vec4 finalColor;
uniform float u_time;
uniform vec3 deep;
uniform int bands;
uniform vec2 focus;
uniform vec4 palette[2];
uniform float glow;

void main() {
  vec2 p = fragTexCoord * vec2(1.067, 1.0);
  vec2 home = focus * vec2(1.067, 1.0);
  vec2 q = p + vec2(sin(p.y * 5.0 + u_time) * 0.08,
                    cos(p.x * 4.0 - u_time * 0.7) * 0.06);
  float field = sin((q.x * 3.0 + q.y * 2.0) * 3.14159 + u_time +
                    sin(distance(q, home) * 9.0 - u_time) * 1.2) * 0.5 + 0.5;
  vec3 c = mix(deep, palette[0].rgb, pow(field, 1.6));
  c = mix(c, palette[1].rgb, smoothstep(0.72, 0.96, field) * 0.65);
  float line = 1.0 - smoothstep(0.0, 0.07,
                                abs(fract(field * float(bands)) - 0.5));
  c += palette[1].rgb * line * 0.16;
  c += palette[1].rgb * exp(-7.0 * distance(p, home)) * glow * 0.55;
  c *= 1.0 - 0.28 * distance(fragTexCoord, vec2(0.5));
  finalColor = vec4(c, 1.0);
}
)";
  }

  afterhours::graphics::ShaderType &shader() {
    if (!program) {
      namespace g = afterhours::graphics;
      using Kind = g::ShaderUniformKind;
      g::ShaderSourceDesc desc;
      desc.fragment = fragment();
      desc.dialect = g::ShaderDialect::Glsl;
      desc.label = "shader_lab";
      desc.uniforms = {{"u_time", Kind::Float}, {"deep", Kind::Vec3},
                       {"bands", Kind::Int},    {"focus", Kind::Vec2},
                       {"palette", Kind::Vec4, 2}, {"glow", Kind::Float}};
      program = g::load_shader_source(desc);
    }
    return *program;
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    namespace g = afterhours::graphics;
    auto theme = Theme{};
    apply_wm_defaults(theme);
    auto frame = begin_screen(context, entity, theme,
                              ScreenOptions{.bg_name = "shader_bg"});
    const float s = frame.s;
    UIStylingDefaults::get().set_grid_snapping(false);
    UIStylingDefaults::get().set_default_font("AtkinsonMock", pixels(20 * s));

    auto text = [&](int id, const std::string &label, float x, float y,
                    float w, float h, float size, const std::string &name = "",
                    bool muted = false, bool bold = false) {
      auto config = frame.layout(x, y, w, h)
                        .with_label(label)
                        .with_font("AtkinsonMock", pixels(size * s))
                        .with_custom_text_color(muted ? theme.font_muted
                                                      : theme.font)
                        .with_text_overflow(TextOverflow::Wrap)
                        .with_ignore_pointer_events()
                        .with_debug_name(name);
      if (bold)
        config.with_font_weight(afterhours::colors::FontWeight::Bold);
      return div(context, mk(frame.root.ent(), id), config);
    };
    auto card = [&](int id, float x, float y, float w, float h,
                    const std::string &name) {
      return div(context, mk(frame.root.ent(), id),
                 shapes::card(theme)
                     .with_size({pixels(w * s), pixels(h * s)})
                     .with_absolute_position(x * s, y * s)
                     .with_corner_radius(12 * s)
                     .with_ignore_pointer_events()
                     .with_debug_name(name));
    };

    // Stops, not a continuous value: the readout only ever shows a clock
    // somebody chose, and the baseline is one of them.
    static constexpr std::array<float, 4> times{{0.f, 1.25f, 2.5f, 3.75f}};
    static constexpr std::array<int, 4> band_counts{{4, 8, 12, 16}};
    static constexpr std::array<float, 4> glows{{0.3f, 0.7f, 1.1f, 1.5f}};
    const auto snap = [](float &t) {
      const int i = std::clamp(static_cast<int>(std::lround(t * 3.f)), 0, 3);
      t = static_cast<float>(i) / 3.f;
      return static_cast<size_t>(i);
    };
    const float time = times[snap(time_t)];
    const int bands = band_counts[snap(bands_t)];
    const float glow = glows[snap(glow_t)];

    text(0, "Shader", 48, 24, 700, 42, 32, "sh_title", false, true);
    text(1, "One program · three uniform blocks", 848, 32, 384, 28, 19,
         "sh_count", true);

    static constexpr std::array<Preset, 3> presets{{
        {"Lagoon",
         {0.02f, 0.10f, 0.16f},
         {{0.05f, 0.62f, 0.66f, 1.f}, {0.96f, 0.82f, 0.46f, 1.f}},
         {0.72f, 0.30f},
         0.f},
        {"Ember",
         {0.13f, 0.03f, 0.07f},
         {{0.82f, 0.24f, 0.12f, 1.f}, {1.0f, 0.76f, 0.32f, 1.f}},
         {0.28f, 0.68f},
         1.7f},
        {"Iris",
         {0.05f, 0.04f, 0.17f},
         {{0.36f, 0.24f, 0.86f, 1.f}, {0.94f, 0.46f, 0.82f, 1.f}},
         {0.62f, 0.78f},
         3.4f},
    }};

    g::ShaderType compiled = shader();
    const bool valid = g::is_shader_valid(compiled);
    for (size_t i = 0; i < presets.size(); ++i) {
      const Preset &preset = presets[i];
      const float x = 48.f + static_cast<float>(i) * 400.f;
      Uniforms block;
      block.time = time + preset.phase;
      block.bands = bands;
      block.glow = glow;
      std::copy(std::begin(preset.deep), std::end(preset.deep), block.deep);
      std::copy(std::begin(preset.focus), std::end(preset.focus),
                block.focus);
      for (int p = 0; p < 2; ++p)
        std::copy(std::begin(preset.palette[p]),
                  std::end(preset.palette[p]), block.palette[p]);
      // The block is set where the quad is drawn, panel by panel. Setting
      // all three up front would leave the last one's values on every
      // panel, which is the bug this lab exists to be able to see.
      div(context, mk(frame.root.ent(), 10 + static_cast<int>(i) * 3),
          frame.layout(x, 92, 384, 360)
              .with_custom_background(theme.surface)
              .with_ignore_pointer_events()
              .with_debug_name("sh_panel_" + std::to_string(i))
              .with_on_draw_fg([compiled, block,
                                white = theme.font](RectangleType r) mutable {
                g::set_shader_uniforms(compiled, &block, sizeof(block));
                afterhours::draw_shader_rect(compiled, r, white);
              }));
      div(context, mk(frame.root.ent(), 11 + static_cast<int>(i) * 3),
          frame.layout(x, 92, 384, 360)
              .with_border(theme.control_border(), 1.f * s)
              .with_ignore_pointer_events());
      text(12 + static_cast<int>(i) * 3,
           fmt::format("{} · u_time {:.2f}", preset.name, block.time), x, 464,
           384, 26, 18, "sh_panel_label_" + std::to_string(i), true);
    }

    card(100, 48, 512, 720, 168, "sh_controls_panel");
    card(101, 792, 512, 440, 168, "sh_block_panel");

    const std::array<std::string, 3> labels{
        fmt::format("Clock · {:.2f}", time), fmt::format("Bands · {}", bands),
        fmt::format("Glow · {:.1f}", glow)};
    const std::array<const char *, 3> names{"sh_time", "sh_bands", "sh_glow"};
    std::array<float *, 3> stops{&time_t, &bands_t, &glow_t};
    for (size_t i = 0; i < labels.size(); ++i) {
      const float x = 72.f + static_cast<float>(i) * 240.f;
      text(110 + static_cast<int>(i) * 2, labels[i], x, 538, 208, 26, 18,
           std::string(names[i]) + "_value");
      slider(context, mk(frame.root.ent(), 111 + static_cast<int>(i) * 2),
             *stops[i],
             frame.layout(x, 578, 208, 28)
                 .with_corner_radius(8 * s)
                 .with_debug_name(names[i]));
    }
    text(120, "Fixed stops. Nothing here reads a wall clock.", 72, 630, 640,
         26, 17, "sh_fixed", true);

    const auto layout = g::shader_uniforms(compiled);
    static constexpr std::array<std::size_t, 6> mine{
        offsetof(Uniforms, time),  offsetof(Uniforms, deep),
        offsetof(Uniforms, bands), offsetof(Uniforms, focus),
        offsetof(Uniforms, palette), offsetof(Uniforms, glow)};
    bool matches = valid && layout.size() == mine.size();
    for (size_t i = 0; matches && i < mine.size(); ++i)
      matches = layout[i].offset == mine[i];
    text(130,
         valid ? fmt::format("Uniform block · {} bytes{}", sizeof(Uniforms),
                             matches ? " · offsets match" : " · OFFSETS DIFFER")
               : "Program failed to compile",
         816, 530, 392, 28, 19, "sh_layout", false, true);
    for (size_t i = 0; i < layout.size() && i < 6; ++i) {
      const float x = 816.f + static_cast<float>(i % 2) * 200.f;
      const float y = 574.f + static_cast<float>(i / 2) * 32.f;
      text(131 + static_cast<int>(i),
           fmt::format("{} · {}", layout[i].name, layout[i].offset), x, y,
           190, 24, 17, "", true);
    }
  }
};

REGISTER_EXAMPLE_SCREEN(shader_lab, "System Demos",
                        "a user fragment shader with its own uniform block",
                        ShaderLab)
