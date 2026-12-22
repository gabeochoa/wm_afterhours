#pragma once

#include "../../plugins/screen_kit/screen_scaffold.h"
#include <afterhours/src/plugins/animation.h>
#include <array>
#include <optional>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// Animation keys for this demo
enum struct BasicAnimKey : size_t {
  FadeIn,
  SlideIn,
  ScaleUp,
};

struct AnimationBasicDemo : ScreenSystem<UIContext<InputAction>> {
  // Theme colors
  afterhours::Color bg_dark{24, 24, 32, 255};
  afterhours::Color text_light{248, 250, 252, 255};
  afterhours::Color box_blue{59, 130, 246, 255};
  afterhours::Color box_green{34, 197, 94, 255};
  afterhours::Color box_purple{168, 85, 247, 255};

  bool animations_started = false;
  bool first_run = true; // Start with completed values for screenshot

  std::optional<BasicAnimKey> last_replayed;

  static afterhours::motion::Track<float> &track(BasicAnimKey key) {
    return afterhours::motion::anim(key);
  }

  static float duration(BasicAnimKey key) {
    return key == BasicAnimKey::SlideIn ? 1.2f : key == BasicAnimKey::FadeIn ? 1.6f : 1.f;
  }

  void start_animations(std::optional<BasicAnimKey> only = std::nullopt) {
    using afterhours::motion::Timeline;
    using afterhours::motion::curves::ease_out_quad;
    if (animations_started && !only)
      return;
    animations_started = true;
    last_replayed = only;

    if (first_run) {
      // For first run, set to end values so screenshot shows something
      first_run = false;
      track(BasicAnimKey::FadeIn).from(1.0f);
      track(BasicAnimKey::SlideIn).from(0.0f);
      track(BasicAnimKey::ScaleUp).from(1.0f);
      return;
    }

    // Fade: 0 -> 1 over 1.6s (slower for visibility)
    if (!only || *only == BasicAnimKey::FadeIn)
      track(BasicAnimKey::FadeIn).from(0.0f).to(
          1.0f, Timeline{.keys = {{0.f, 0.f}, {1.6f, 1.f}}, .curve = ease_out_quad});

    // Slide: -200 -> 0 over 1.2s (slower for visibility)
    if (!only || *only == BasicAnimKey::SlideIn)
      track(BasicAnimKey::SlideIn).from(-200.0f).to(
          0.0f, Timeline{.keys = {{0.f, 0.f}, {1.2f, 1.f}}, .curve = ease_out_quad});

    // Scale: 0 -> 1 over 1.0s with bounce effect (sequence)
    if (!only || *only == BasicAnimKey::ScaleUp)
      track(BasicAnimKey::ScaleUp).from(0.0f).to(
          1.0f, Timeline{.keys = {{0.f, 0.f}, {0.6f, 1.15f}, {1.0f, 1.f}}, .curve = ease_out_quad});
  }

  float get_anim_value(BasicAnimKey key) { return track(key).value(); }

  float elapsed(BasicAnimKey key) {
    const auto &tr = track(key);
    if (!tr.active()) return duration(key);
    return std::min(duration(key), tr.elapsed());
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    // Start animations on first frame
    start_animations();
    auto theme = theme_presets::neon_dark();
    const auto muted = afterhours::Color{183, 194, 214, 255};
    const auto border = afterhours::Color{75, 87, 108, 255};
    auto frame = begin_screen(
        context, entity, theme,
        ScreenOptions{.background = bg_dark,
                      .ink = text_light,
                      .muted = muted,
                      .bg_name = "basic_canvas",
                      .centered_stage = true,
                      .stage_width = 1144,
                      .text_overflow = TextOverflow::Clip,
                      .skip_grid_snap = false});
    const float s = frame.s;
    int id = 0;
    div(context, mk(frame.root.ent()), frame.layout(0, 24, 1144, 96)
        .with_custom_background({36, 43, 57, 255}).with_corner_radius(12 * s));
    // Title
    frame.text("Animation basics", 24, 35, 1096, 42, 34, {.key = id++});
    // Subtitle
    frame.text("Slide, fade, scale. Replay together or inspect one motion at a time.", 24, 81, 1096, 27, 21, {.muted = true, .key = id++});
    const std::array<BasicAnimKey, 3> keys{BasicAnimKey::SlideIn, BasicAnimKey::FadeIn, BasicAnimKey::ScaleUp};
    const std::array<afterhours::Color, 3> colors{box_green, box_blue, box_purple};
    const std::array<const char *, 3> titles{"01  Slide in", "02  Fade in", "03  Scale up"};
    const std::array<const char *, 3> timing{"1.2 s / EaseOutQuad", "1.6 s / EaseOutQuad", "0.6 + 0.4 s / EaseOutQuad"};
    const std::array<const char *, 3> ranges{"x: -200 px to 0 px", "Opacity: 0% to 100%", "Scale: 0% to 115% to 100%"};
    const std::array<const char *, 3> names{"slide", "fade", "scale"};
    for (int i = 0; i < 3; ++i) {
      const float x = i * 388.f;
      const float value = get_anim_value(keys[i]);
      const bool active = track(keys[i]).active();
      div(context, mk(frame.root.ent(), id++), frame.layout(x, 140, 368, 412)
          .with_custom_background({32, 38, 51, 255}).with_border(border, s).with_corner_radius(12 * s));
      frame.text(titles[i], x + 20, 152, 328, 33, 27, {.color = colors[i], .key = id++});
      frame.text(timing[i], x + 20, 193, 328, 25, 20, {.muted = true, .key = id++});
      frame.text(ranges[i], x + 20, 222, 328, 25, 19, {.key = id++});
      const float base_x = x + (i == 0 ? 224.f : 124.f);
      if (i == 0) {
        div(context, mk(frame.root.ent(), id++), frame.layout(x + 24, 262, 120, 120)
            .with_on_draw_fg([s](RectangleType r) {
              afterhours::draw_rectangle_rounded_lines_ex(r, .15f, 16, 2 * s, {84, 131, 105, 255});
            }).with_ignore_pointer_events());
        frame.text("origin", x + 51, 304, 74, 28, 19, {.muted = true, .key = id++});
      }
      if (i == 1) {
        div(context, mk(frame.root.ent(), id++), frame.layout(base_x - 12, 250, 144, 144)
            .with_on_draw_bg([](RectangleType r) {
              const float cell = r.width / 10;
              for (int row = 0; row < 10; ++row)
                for (int col = 0; col < 10; ++col)
                  afterhours::draw_rectangle({r.x + col * cell, r.y + row * cell, cell, cell},
                      (row + col) % 2 ? afterhours::Color{88, 99, 117, 255} : afterhours::Color{50, 61, 79, 255});
            }).with_ignore_pointer_events());
      }
      if (i == 2)
        div(context, mk(frame.root.ent(), id++), frame.layout(base_x - 3, 259, 126, 126)
            .with_on_draw_fg([s](RectangleType r) {
              afterhours::draw_rectangle_rounded_lines_ex(r, .17f, 16, s, {192, 158, 215, 255});
            }).with_ignore_pointer_events());
      auto specimen = frame.layout(base_x + (i == 0 ? value : 0.f), 262, 120, 120)
          .with_custom_background(i == 1 ? afterhours::colors::opacity_pct(colors[i], value) : colors[i])
          .with_corner_radius(8 * s).with_ignore_pointer_events().with_debug_name(std::string(names[i]) + "_box");
      if (i == 2) specimen.with_scale(value);
      div(context, mk(frame.root.ent(), id++), specimen);
      const std::string metric = i == 0 ? fmt::format("x offset: {:.0f}px", value)
                                : i == 1 ? fmt::format("opacity: {:.0f}%", value * 100)
                                         : fmt::format("scale: {:.0f}%", value * 100);
      div(context, mk(frame.root.ent(), id++), frame.layout(x + 20, 397, 328, 32)
          .with_custom_background({23, 29, 40, 255}).with_corner_radius(8 * s));
      frame.text(metric, x + 32, 397, 304, 32, 27, {.name = std::string(names[i]) + "_metric", .font = "AtkinsonMockBold", .key = id++});
      if (button(context, mk(frame.root.ent(), id++), frame.layout(x + 20, 439, 144, 35)
          .with_label("Replay " + std::string(names[i])).with_font("AtkinsonMock", pixels(20 * s))
          .with_custom_background({53, 70, 97, 255}).with_custom_text_color(text_light).with_corner_radius(4 * s)
          .with_debug_name("replay_" + std::string(names[i])))) start_animations(keys[i]);
      frame.text(active ? "Running" : "Complete", x + 184, 442, 164, 28, 19, {.name = std::string(names[i]) + "_phase", .muted = true, .key = id++});
      const std::array<const char *, 3> phases{"Start", "Midpoint", "End"};
      for (int step = 0; step < 3; ++step) {
        frame.text(phases[step], x + 20 + step * 112, 482, 104, 23, 16, {.muted = true, .key = id++});
        const float preview = step == 0 ? 0.f : step == 2 ? 1.f : i == 2 ? 1.15f * (1.f - 1.f / 36.f) : .75f;
        div(context, mk(frame.root.ent(), id++), frame.layout(x + 20 + step * 112, 509, 96, 26)
            .with_on_draw_bg([i, preview, color = colors[i]](RectangleType r) {
              afterhours::draw_rectangle(r, {23, 29, 40, 255});
              float width = r.height - 6.f;
              if (i == 2) width *= preview;
              const float offset = i == 0 ? 3.f + preview * (r.width - width - 6.f) : (r.width - width) / 2.f;
              afterhours::draw_rectangle({r.x + offset, r.y + (r.height - width) / 2.f, width, width},
                  i == 1 ? afterhours::colors::opacity_pct(color, preview) : color);
            }).with_ignore_pointer_events());
      }
    }
    const BasicAnimKey clock_key = last_replayed.value_or(BasicAnimKey::FadeIn);
    const float clock_duration = duration(clock_key);
    const float time = elapsed(clock_key);
    const std::string replay_name = !last_replayed ? "all three" : clock_key == BasicAnimKey::FadeIn ? "fade" : clock_key == BasicAnimKey::SlideIn ? "slide" : "scale";
    frame.text(fmt::format("Last replay: {}  /  {:.2f} of {:.1f} s", replay_name, time, clock_duration), 0, 567, 1144, 28, 21, {.name = "basic_timeline_label", .key = id++});
    div(context, mk(frame.root.ent()), frame.layout(0, 604, 1144, 8)
        .with_custom_background({66, 79, 101, 255}).with_ignore_pointer_events()
        .with_on_draw_fg([time, clock_duration](RectangleType r) {
          afterhours::draw_rectangle({r.x, r.y, r.width * time / clock_duration, r.height}, {129, 167, 232, 255});
          afterhours::draw_circle_v({r.x + r.width * time / clock_duration, r.y + r.height / 2}, r.height * .8f, {235, 240, 250, 255});
        }));
    // ========== Restart Button ==========
    if (button(context, mk(frame.root.ent()), frame.layout(0, 612, 240, 40)
        .with_label("Replay all animations").with_font("AtkinsonMock", pixels(23 * s))
        .with_custom_background({62, 104, 173, 255}).with_custom_text_color(text_light).with_corner_radius(4 * s)
        .with_debug_name("restart_btn"))) {
      animations_started = false;
      start_animations();
    }
    bool running = false;
    for (auto key : keys) running |= track(key).active();
    frame.text(running ? "Running" : "Complete", 270, 616, 170, 30, 23, {.name = "basic_phase", .key = id++});
    frame.text("Thumbnails show 0%, 50% and 100% of each duration.", 500, 616, 644, 30, 19, {.muted = true, .key = id++});
  }

};

REGISTER_EXAMPLE_SCREEN(animation_basic, "Animations",
                        "Basic property animations (fade, slide, scale)",
                        AnimationBasicDemo)
