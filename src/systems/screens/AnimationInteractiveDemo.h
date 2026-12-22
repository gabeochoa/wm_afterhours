#pragma once

#include "../../plugins/screen_kit/screen_scaffold.h"
#include <afterhours/src/plugins/animation.h>
#include <array>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// Animation keys for interactive demo
enum struct InteractiveAnimKey : size_t {
  Button1Scale,
  Button2Scale,
  Button3Scale,
};

struct AnimationInteractiveDemo : ScreenSystem<UIContext<InputAction>> {
  // Theme colors
  afterhours::Color bg_dark{24, 24, 32, 255};
  afterhours::Color text_light{248, 250, 252, 255};
  afterhours::Color box_blue{59, 130, 246, 255};
  afterhours::Color box_green{34, 197, 94, 255};
  afterhours::Color box_purple{168, 85, 247, 255};

  // Click counters
  std::array<int, 3> activation_counts{};
  int last_pressed = -1;
  std::array<bool, 3> preview_mode{};

  // For first-run screenshot
  bool first_run = true;

  static constexpr std::array<InteractiveAnimKey, 3> keys{
      InteractiveAnimKey::Button1Scale, InteractiveAnimKey::Button2Scale,
      InteractiveAnimKey::Button3Scale};
  static constexpr std::array<const char *, 3> names{"Blue", "Green", "Purple"};

  static afterhours::motion::Track<float> &track(InteractiveAnimKey key) {
    return afterhours::motion::anim(key);
  }

  float get_anim_value(InteractiveAnimKey key) { return track(key).value(); }

  void animate_button_press(size_t index, bool preview = false) {
    using afterhours::motion::Timeline;
    using afterhours::motion::curves::ease_out_quad;
    preview_mode[index] = preview;
    const float duration_scale = preview ? 4.f : 1.f;
    const auto leg = [&](float seconds) {
      return Timeline{.keys = {{0.f, 0.f}, {seconds * duration_scale, 1.f}}, .curve = ease_out_quad};
    };
    // Quick scale down and back up for press feedback
    track(keys[index]).from(1.f).to(.85f, leg(.08f)).then(1.10f, leg(.12f)).then(1.f, leg(.10f));
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    // Initialize animation tracks to 1.0 on first run for screenshot
    if (first_run) {
      first_run = false;
      for (auto key : keys) track(key).from(1.f);
    }

    // Setup theme
    auto theme = theme_presets::neon_dark();
    if (std::min(context.screen_height / 720.f, context.screen_width / 1280.f) <= 0.f) return;
    const afterhours::Color muted{183, 194, 214, 255};
    const afterhours::Color border{75, 87, 108, 255};

    auto frame = begin_screen(
        context, entity, theme,
        ScreenOptions{.background = bg_dark,
                      .ink = text_light,
                      .muted = muted,
                      .bg_name = "interactive_canvas",
                      .centered_stage = true,
                      .stage_width = 1144,
                      .text_overflow = TextOverflow::Clip,
                      .skip_grid_snap = false});
    const float s = frame.s;
    int id = 0;
    div(context, mk(frame.root.ent()), frame.layout(0, 24, 1144, 96)
        .with_custom_background({36, 43, 57, 255}).with_corner_radius(12 * s));
    // Title
    frame.text("Interactive animations", 24, 35, 1096, 42, 34, {.key = id++});
    // Subtitle
    frame.text("Three independent buttons. One shared press response: compress, overshoot, settle.", 24, 81, 1096, 27, 21, {.muted = true, .key = id++});

    const std::array<afterhours::Color, 3> colors{box_blue, box_green, box_purple};
    for (size_t i = 0; i < keys.size(); ++i) {
      const float x = static_cast<float>(i) * 388.f;
      const std::string prefix = "interactive_" + std::to_string(i + 1);
      div(context, mk(frame.root.ent(), id++), frame.layout(x, 140, 368, 404)
          .with_custom_background({32, 38, 51, 255}).with_border(border, s).with_corner_radius(12 * s));
      frame.text(fmt::format("0{}  {} instance", i + 1, names[i]), x + 20, 152, 328, 33, 27, {.color = colors[i], .key = id++});
      frame.text("80 + 120 + 100 ms = 300 ms", x + 20, 194, 328, 26, 21, {.muted = true, .key = id++});
      frame.text("EaseOutQuad / every segment", x + 20, 225, 328, 26, 20, {.muted = true, .key = id++});
      div(context, mk(frame.root.ent(), id++), frame.layout(x + 134, 278, 100, 100)
          .with_on_draw_fg([s](RectangleType r) {
            afterhours::draw_rectangle_rounded_lines_ex(r, .15f, 16, 2 * s, {183, 194, 214, 255});
          }).with_ignore_pointer_events());
      const float scale = get_anim_value(keys[i]);
      // Using with_scale() for smooth animations - bypasses layout recalculation
      if (button(context, mk(frame.root.ent(), id++), frame.layout(x + 134, 278, 100, 100)
          .with_label("Press").with_scale(scale)
          .with_font("AtkinsonMock", pixels(25 * s))
          .with_custom_background(colors[i]).with_custom_text_color({12, 23, 40, 255})
          .with_corner_radius(4 * s).with_click_activation(ClickActivationMode::Press)
          .with_debug_name("btn" + std::to_string(i + 1)))) {
        ++activation_counts[i];
        last_pressed = static_cast<int>(i);
        animate_button_press(i);
      }
      frame.text("100% > 85% > 110% > 100%", x + 20, 391, 328, 27, 22, {.key = id++});
      div(context, mk(frame.root.ent(), id++), frame.layout(x + 20, 430, 328, 34)
          .with_custom_background({23, 29, 40, 255}).with_corner_radius(8 * s));
      frame.text(fmt::format("Scale: {:3.0f}%", get_anim_value(keys[i]) * 100), x + 32, 430, 304, 34, 27, {.name = prefix + "_scale", .font = "AtkinsonMockBold", .key = id++});
      frame.text(fmt::format("{} activations: {}", names[i], activation_counts[i]), x + 20, 475, 328, 26, 22, {.name = prefix + "_count", .key = id++});
      const bool active = track(keys[i]).active();
      const std::string phase = preview_mode[i] ? (active ? "Slow preview running / 1.20 s" : "Slow preview complete / 1.20 s")
                                              : (active ? "Press response running / 0.30 s" : "Ready / 0.30 s response");
      frame.text(phase, x + 20, 509, 328, 24, 19, {.name = prefix + "_phase", .muted = true, .key = id++});
    }

    if (button(context, mk(frame.root.ent(), id++), frame.layout(0, 564, 280, 42)
        .with_label("Preview all at 1/4 speed").with_font("AtkinsonMock", pixels(21 * s))
        .with_custom_background({62, 104, 173, 255}).with_custom_text_color(text_light)
        .with_corner_radius(4 * s).with_debug_name("interactive_preview"))) {
      for (size_t i = 0; i < keys.size(); ++i) animate_button_press(i, true);
    }
    if (button(context, mk(frame.root.ent()), frame.layout(296, 564, 180, 42)
        .with_label("Reset counts").with_font("AtkinsonMock", pixels(21 * s))
        .with_custom_background({53, 70, 97, 255}).with_custom_text_color(text_light)
        .with_corner_radius(4 * s).with_debug_name("interactive_reset"))) {
      activation_counts.fill(0);
      last_pressed = -1;
    }
    // Click counter display
    const int total = activation_counts[0] + activation_counts[1] + activation_counts[2];
    frame.text(fmt::format("Total activations: {}", total), 504, 568, 308, 31, 25, {.name = "interactive_total", .key = id++});
    frame.text(last_pressed < 0 ? "Last pressed: none" : "Last pressed: " + std::string(names[last_pressed]), 824, 568, 320, 31, 23, {.name = "interactive_last", .key = id++});
    frame.text("Pointer press or keyboard activation. Preview leaves counts unchanged; Reset clears counts only.", 0, 622, 1144, 27, 21, {.muted = true, .key = id++});
    // Instructions section
    frame.text("with_scale() changes visual size after layout. Resting buttons are 100 x 100 px at 720p.", 0, 662, 1144, 28, 20, {.name = "interactive_api", .muted = true, .font = "AtkinsonMockBold", .key = id++});
  }
};

REGISTER_EXAMPLE_SCREEN(animation_interactive, "Animations",
                        "Independent buttons with the same press-scale response",
                        AnimationInteractiveDemo)
