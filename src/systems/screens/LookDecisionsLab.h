#pragma once

#include "../../external.h"
#include "../../input_mapping.h"
#include "../../theme_presets.h"
#include "../ExampleScreenRegistry.h"
#include <afterhours/ah.h>
#include <afterhours/src/plugins/look_decisions.h>
#include <algorithm>
#include <cstdint>
#include <format>
#include <string>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// look_decisions: four A to D decisions drive one shoreline, so switching
// a level changes the scene itself rather than only a readout. A is the
// control. The registry is process-global and has no way to unregister a
// decision, so the lab namespaces its names, resets its own four to their
// defaults when it's destroyed, and leaves the registry-wide
// reset_to_defaults() alone.
struct LookDecisionsLab : ScreenSystem<UIContext<InputAction>> {
  struct Spec {
    const char *name;
    const char *key;
    const char *label;
    const char *description;
    int default_level;
  };
  static constexpr Spec kSpecs[] = {
      {"wm-lab-sky", "sky", "Sky", "sun and clouds", afterhours::look::B},
      {"wm-lab-water", "water", "Water", "waves and reflection",
       afterhours::look::C},
      {"wm-lab-trees", "trees", "Trees", "how many pines",
       afterhours::look::C},
      {"wm-lab-cabin", "cabin", "Cabin", "window, chimney, porch",
       afterhours::look::B},
  };

  bool initialized = false;
  uint64_t entry_generation = 0;

  static void reset_lab_defaults() {
    for (const Spec &spec : kSpecs)
      afterhours::look::set(spec.name, spec.default_level);
  }

  // Screens aren't given a leave hook that fires in every host, but the
  // cycler and the headless harness both destroy the screen they replace.
  // The destructor is therefore the one cleanup point they share.
  ~LookDecisionsLab() override { reset_lab_defaults(); }

  void initialize() {
    // Defining again on a return visit returns false and keeps the first
    // definition, which is exactly what the lab wants.
    for (const Spec &spec : kSpecs)
      afterhours::look::define(spec.name, spec.description,
                               spec.default_level);
    reset_lab_defaults();
    // The absolute generation depends on everything that ran earlier in
    // the process. A delta from entry doesn't, so that's what's shown.
    entry_generation = afterhours::look::generation();
    initialized = true;
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    if (!initialized)
      initialize();
    namespace look = afterhours::look;
    auto theme = afterhours::ui::theme_presets::neon_dark();
    context.theme = theme;
    context.scaling_mode = ScalingMode::Proportional;
    UIStylingDefaults::get().set_grid_snapping(false);
    const float s = std::min(context.screen_width / 1280.f,
                             context.screen_height / 720.f);
    UIStylingDefaults::get().set_default_font("AtkinsonMock", pixels(20 * s));

    auto root = div(context, mk(entity), ComponentConfig{}
        .with_size({screen_pct(1), screen_pct(1)})
        .with_background(Theme::Usage::Background)
        .with_corner_radius(0).with_padding(Padding::all(w1280(16)))
        .with_debug_name("ldl_root"));
    auto box = [s](float x, float y, float w, float h) {
      return ComponentConfig{}.with_size({pixels(w * s), pixels(h * s)})
          .with_absolute_position(x * s, y * s).with_corner_radius(0)
          .with_background(Theme::Usage::None);
    };
    auto text = [&](int id, const std::string &label, float x, float y,
                    float w, float h, float size, afterhours::Color color,
                    const std::string &name = "") {
      return div(context, mk(root.ent(), id), box(x, y, w, h).with_label(label)
          .with_font("AtkinsonMock", pixels(size * s))
          .with_custom_text_color(color)
          .with_text_overflow(TextOverflow::Wrap)
          .with_ignore_pointer_events().with_debug_name(name));
    };
    auto btn = [&](int id, const std::string &label, float x, float y,
                   float w, float h, bool selected,
                   const std::string &name) {
      return button(context, mk(root.ent(), id), box(x, y, w, h)
          .with_label(label).with_font("AtkinsonMock", pixels(17 * s))
          .with_custom_background(selected ? theme.primary
                                           : theme.raised_surface())
          .with_custom_text_color(theme.font)
          .with_border(selected ? theme.font : theme.control_border(),
                       (selected ? 2.f : 1.f) * s)
          .with_corner_radius(6 * s).with_debug_name(name));
    };

    text(0, "Look decisions lab", 24, 4, 700, 40, 30, theme.font,
         "ldl_title");
    text(1, "Four look::define decisions drive the shoreline. A is the "
            "control, and pick() chooses each level's colours and counts.",
         24, 48, 1180, 28, 18, theme.font_muted);

    // Controls first so a press changes this frame's scene.
    div(context, mk(root.ent(), 300), box(768, 88, 456, 440)
        .with_background(Theme::Usage::Surface).with_corner_radius(6 * s)
        .with_ignore_pointer_events().with_debug_name("ldl_controls"));
    text(301, "Decisions", 792, 104, 408, 28, 21, theme.font);
    for (int i = 0; i < 4; ++i) {
      const Spec &spec = kSpecs[i];
      const float y = 142.f + static_cast<float>(i) * 82.f;
      text(310 + i * 10,
           std::format("{} - {} (default {})", spec.label, spec.description,
                       look::letter_of(spec.default_level)),
           792, y, 408, 26, 17, theme.font);
      for (int level = look::A; level <= look::D; ++level) {
        const std::string letter(1, look::letter_of(level));
        if (btn(311 + i * 10 + level,
                std::string(1, static_cast<char>('A' + level)),
                792 + static_cast<float>(level) * 104, y + 30, 96, 40,
                look::level(spec.name) == level,
                std::format("ldl_{}_{}", spec.key, letter)))
          look::set(spec.name, level);
      }
    }
    // Named decisions rather than "all=", which would also move decisions
    // some other screen owns.
    if (btn(360, "All A", 792, 472, 132, 40, false, "ldl_all_a"))
      look::apply_overrides(
          "wm-lab-sky=a,wm-lab-water=a,wm-lab-trees=a,wm-lab-cabin=a");
    if (btn(361, "All D", 930, 472, 132, 40, false, "ldl_all_d"))
      look::apply_overrides(
          "wm-lab-sky=d,wm-lab-water=d,wm-lab-trees=d,wm-lab-cabin=d");
    if (btn(362, "Defaults", 1068, 472, 132, 40, false, "ldl_defaults"))
      reset_lab_defaults();

    const int sky_level = look::level("wm-lab-sky");
    const int water_level = look::level("wm-lab-water");
    const int cabin_level = look::level("wm-lab-cabin");
    const auto sky = look::pick(
        "wm-lab-sky", theme.surface,
        afterhours::colors::mix(theme.surface, theme.primary, 0.65f),
        theme.secondary, theme.accent);
    const auto water = look::pick(
        "wm-lab-water", theme.raised_surface(), theme.primary,
        afterhours::colors::lighten(theme.primary, 0.18f),
        afterhours::colors::mix(theme.primary, theme.secondary, 0.5f));
    const auto roof = look::pick("wm-lab-cabin", theme.font_muted,
                                 theme.error, theme.accent, theme.warning);
    const int clouds = look::pick("wm-lab-sky", 0, 0, 2, 3);
    const int waves = look::pick("wm-lab-water", 0, 2, 4, 6);
    const int trees = look::pick("wm-lab-trees", 2, 3, 5, 7);
    const float sun_radius = look::pick("wm-lab-sky", 0.f, 34.f, 42.f, 56.f);
    const float sun_x = look::pick("wm-lab-sky", 590.f, 590.f, 590.f, 360.f);
    const float sun_y = look::pick("wm-lab-sky", 78.f, 78.f, 78.f, 232.f);

    div(context, mk(root.ent(), 10), box(24, 88, 720, 440)
        .with_custom_background(sky).with_corner_radius(6 * s)
        .with_ignore_pointer_events().with_debug_name("ldl_scene")
        .with_on_draw_fg([=](RectangleType r) {
          const auto rect = [&](float x, float y, float w, float h,
                                afterhours::Color color) {
            afterhours::draw_rectangle_rec(
                RectangleType{r.x + x * s, r.y + y * s, w * s, h * s}, color);
          };
          const auto circle = [&](float x, float y, float radius,
                                  afterhours::Color color) {
            afterhours::draw_circle_v(Vector2Type{r.x + x * s, r.y + y * s},
                                      radius * s, color);
          };
          const auto tri = [&](float x1, float y1, float x2, float y2,
                               float x3, float y3, afterhours::Color color) {
            afterhours::draw_triangle(
                Vector2Type{r.x + x1 * s, r.y + y1 * s},
                Vector2Type{r.x + x2 * s, r.y + y2 * s},
                Vector2Type{r.x + x3 * s, r.y + y3 * s}, color);
          };
          const auto line = [&](float x1, float y1, float x2, float y2,
                                float thickness, afterhours::Color color) {
            afterhours::draw_line_ex(
                Vector2Type{r.x + x1 * s, r.y + y1 * s},
                Vector2Type{r.x + x2 * s, r.y + y2 * s}, thickness * s, color);
          };

          if (sky_level > look::A)
            circle(sun_x, sun_y, sun_radius, theme.warning);
          const float cloud_x[] = {90, 300, 500};
          const float cloud_y[] = {70, 52, 96};
          const auto cloud_color =
              afterhours::colors::opacity_pct(theme.font, 0.85f);
          for (int i = 0; i < clouds; ++i) {
            circle(cloud_x[i], cloud_y[i], 22, cloud_color);
            circle(cloud_x[i] + 32, cloud_y[i] - 8, 28, cloud_color);
            circle(cloud_x[i] + 66, cloud_y[i], 22, cloud_color);
            rect(cloud_x[i] - 20, cloud_y[i], 108, 20, cloud_color);
          }

          tri(0, 300, 210, 176, 430, 300,
              afterhours::colors::mix(theme.surface, theme.secondary, 0.6f));
          tri(290, 300, 520, 196, 720, 300,
              afterhours::colors::mix(theme.surface, theme.secondary, 0.35f));
          rect(0, 318, 720, 122, water);
          rect(0, 292, 720, 28, afterhours::colors::darken(theme.success, 0.7f));

          const float tree_x[] = {56, 118, 180, 242, 304, 618, 672};
          const float tree_h[] = {96, 76, 108, 84, 100, 88, 72};
          for (int i = 0; i < trees; ++i) {
            rect(tree_x[i] - 4, 296, 8, 20, theme.background);
            tri(tree_x[i] - 30, 302, tree_x[i], 302 - tree_h[i],
                tree_x[i] + 30, 302, theme.success);
          }

          if (cabin_level >= look::C)
            rect(532, 176, 18, 44, theme.font_muted);
          rect(440, 238, 124, 72, theme.raised_surface());
          tri(428, 240, 502, 188, 576, 240, roof);
          rect(488, 268, 28, 42, theme.background);
          const auto window = cabin_level >= look::B ? theme.warning
                                                     : theme.background;
          rect(456, 256, 24, 24, window);
          rect(526, 256, 24, 24, window);
          if (cabin_level >= look::D) {
            rect(430, 310, 144, 8, theme.font_muted);
            circle(502, 254, 7, theme.warning);
          }

          const auto wave_color =
              afterhours::colors::opacity_pct(theme.font, 0.75f);
          for (int i = 0; i < waves; ++i) {
            const float y = 336.f + static_cast<float>(i) * 16.f;
            const float offset = i % 2 == 0 ? 0.f : 50.f;
            for (int j = 0; j < 4; ++j) {
              const float x = 36.f + offset + static_cast<float>(j) * 170.f;
              if (x + 86.f <= 716.f)
                line(x, y, x + 86, y, 3, wave_color);
            }
          }
          if (water_level >= look::D)
            for (int i = 0; i < 5; ++i) {
              const float y = 330.f + static_cast<float>(i) * 20.f;
              const float half = 28.f - static_cast<float>(i) * 3.f;
              line(590 - half, y, 590 + half, y, 4, theme.warning);
            }
        }));

    int lab_decisions = 0;
    for (const auto &decision : look::all())
      if (decision.name.starts_with("wm-lab-"))
        ++lab_decisions;
    int at_control = 0;
    std::string spec = "overrides:";
    for (int i = 0; i < 4; ++i) {
      at_control += look::is_control(kSpecs[i].name) ? 1 : 0;
      spec += std::format("{}{}={}", i == 0 ? " " : ",", kSpecs[i].name,
                          look::letter(kSpecs[i].name));
    }

    div(context, mk(root.ent(), 400), box(24, 540, 1200, 148)
        .with_background(Theme::Usage::Surface).with_corner_radius(6 * s)
        .with_ignore_pointer_events().with_debug_name("ldl_registry"));
    text(401, "Registry", 48, 554, 400, 26, 20, theme.font);
    text(402, std::format("scene: sky {} | clouds {} | waves {} | trees {} "
                          "| cabin {}",
                          look::letter("wm-lab-sky"), clouds, waves, trees,
                          look::letter("wm-lab-cabin")),
         48, 582, 1150, 24, 17, theme.font, "ldl_scene_readout");
    text(403, std::format("lab decisions in all(): {} | generation +{} this "
                          "visit | at control A: {}",
                          lab_decisions,
                          look::generation() - entry_generation, at_control),
         48, 608, 1150, 24, 17, theme.font, "ldl_generation");
    text(404, spec, 48, 634, 1150, 24, 16, theme.font, "ldl_spec");
    text(405, std::format("expand_path(\"shore-@wm-lab-water@-@wm-lab-sky@"
                          ".gltf\") = {} | no save/load: the overrides "
                          "string above is built from letter()",
                          look::expand_path(
                              "shore-@wm-lab-water@-@wm-lab-sky@.gltf")),
         48, 660, 1150, 24, 16, theme.font_muted, "ldl_path");
  }
};

REGISTER_EXAMPLE_SCREEN(look_decisions_lab, "System Demos",
                        "look A/B/C/D decisions driving a scene",
                        LookDecisionsLab)
