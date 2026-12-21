#pragma once

#include "../../external.h"
#include "../../input_mapping.h"
#include "../../settings.h"
#include "../../theme_presets.h"
#include "../ExampleScreenRegistry.h"
#include <afterhours/ah.h>
#include <algorithm>
#include <array>
#include <cstdint>
#include <string>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// Trackpad gestures, whole (hanabi #657). This used to compose a drained
// delta because that was all there was: no phase, no anchor, no way to
// tell a cancellation from stillness. Now the zoom is the gesture's own
// arithmetic -- the scale it started at times its cumulative
// magnification -- so a cancelled gesture puts the square back, and the
// crosshair is where the fingers actually began. Rotate turns the same
// square, smart magnify fits it and a swipe pans it. The gestures cannot
// be produced headlessly, so the e2e verbs write the same state the
// monitor writes.
struct PinchZoomLab : ScreenSystem<UIContext<InputAction>> {
  float zoom = 1.f;
  float rotation = 0.f;
  float pan_x = 0.f;
  float pan_y = 0.f;
  int events = 0;

  // One latch per gesture identity. The id is what says a new gesture
  // began, including the bare `pinch 0.25` a script can still say.
  std::uint64_t pinch_id = 0;
  float zoom_at_start = 1.f;
  std::uint64_t rotate_id = 0;
  float rotation_at_start = 0.f;
  bool have_gesture = false;
  std::string phase = "none";
  float anchor_x = 0.f;
  float anchor_y = 0.f;
  float now_x = 0.f;
  float now_y = 0.f;
  float cumulative = 0.f;
  std::string last_discrete = "—";

  static constexpr float MIN_ZOOM = 0.25f;
  static constexpr float MAX_ZOOM = 4.f;

  static const char *phase_name(afterhours::gestures::Phase phase) {
    using afterhours::gestures::Phase;
    switch (phase) {
    case Phase::None:
      return "none";
    case Phase::Began:
      return "began";
    case Phase::Changed:
      return "changed";
    case Phase::Ended:
      return "ended";
    case Phase::Cancelled:
      return "cancelled";
    }
    return "none";
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    using afterhours::gestures::Phase;
    context.theme = afterhours::ui::theme_presets::neon_dark();
    const float s = std::min(context.screen_width / 1280.f, context.screen_height / 720.f);
    const float left = (context.screen_width - 1280.f * s) / 2.f;
    const float top = (context.screen_height - 720.f * s) / 2.f;
    // Surface/text tokens derive from ctx.theme; cyan is the deliberate
    // accent for the zoom readout and pinch state.
    const auto white = context.theme.font;
    const auto muted = context.theme.font_muted;
    const auto ink = context.theme.darkfont;
    const auto panel = context.theme.surface;
    const auto cyan = afterhours::Color{112, 218, 230, 255};
    const auto grid = afterhours::colors::mix(context.theme.surface, context.theme.font, 0.12f);
    const auto zoom_box = afterhours::colors::lighten(context.theme.primary, 0.35f);
    const auto outline = afterhours::colors::opacity_pct(context.theme.font, 0.67f);
    const auto idle_state = afterhours::colors::lighten(context.theme.surface, 0.15f);
    UIStylingDefaults::get().set_default_font("AtkinsonMock", pixels(20 * s));

    // The whole integration. Points arrive in content space; the stage is
    // in design units, so the anchor is kept in those.
    const auto gesture = afterhours::input::pinch();
    if (gesture.phase != Phase::None) {
      if (gesture.id != pinch_id) {
        pinch_id = gesture.id;
        zoom_at_start = zoom;
      }
      if (gesture.delta != 0.f)
        events++;
      have_gesture = true;
      phase = phase_name(gesture.phase);
      anchor_x = (gesture.anchor_x - left) / s;
      anchor_y = (gesture.anchor_y - top) / s;
      now_x = (gesture.x - left) / s;
      now_y = (gesture.y - top) / s;
      cumulative = gesture.cumulative;
      // A cancelled gesture is an answer, not an absence: it arrives
      // with what it had reached, and the square goes back.
      zoom = gesture.phase == Phase::Cancelled
                 ? zoom_at_start
                 : std::clamp(zoom_at_start * gesture.scale(), MIN_ZOOM,
                              MAX_ZOOM);
    }
    const auto turn = afterhours::input::rotate();
    if (turn.phase != Phase::None) {
      if (turn.id != rotate_id) {
        rotate_id = turn.id;
        rotation_at_start = rotation;
      }
      rotation = turn.phase == Phase::Cancelled
                     ? rotation_at_start
                     : rotation_at_start + turn.cumulative;
    }
    if (afterhours::input::smart_magnify()) {
      zoom = 1.8f; // the square, fitted to the stage with a margin
      pan_x = pan_y = 0.f;
      last_discrete = "smart magnify";
    }
    if (const auto swipe = afterhours::input::swipe()) {
      pan_x = std::clamp(pan_x + swipe->dx * 44.f, -176.f, 176.f);
      pan_y = std::clamp(pan_y + swipe->dy * 44.f, -88.f, 88.f);
      last_discrete = swipe->dx > 0   ? "swipe right"
                      : swipe->dx < 0 ? "swipe left"
                      : swipe->dy > 0 ? "swipe down"
                                      : "swipe up";
    }

    div(context, mk(entity), ComponentConfig{}
        .with_size({pixels(context.screen_width), pixels(context.screen_height)})
        .with_absolute_position(0, 0).with_custom_background(ink).with_corner_radius(0)
        .with_ignore_pointer_events());
    auto root = div(context, mk(entity), ComponentConfig{}
        .with_size({pixels(1280 * s), pixels(720 * s)})
        .with_absolute_position(left, top).with_transparent_bg().with_skip_grid_snap(true)
        .with_debug_name("pz_root"));
    auto box = [&](float x, float y, float w, float h) {
      return ComponentConfig{}.with_size({pixels(w * s), pixels(h * s)})
          .with_absolute_position(x * s, y * s).with_transparent_bg()
          .with_corner_radius(0).with_skip_grid_snap(true);
    };
    auto text = [&](int id, std::string value, float x, float y, float w,
                    float h, float size, afterhours::Color color,
                    const char *debug = "", bool bold = false) {
      div(context, mk(root.ent(), id), box(x, y, w, h).with_label(value)
          .with_font(bold ? "AtkinsonMockBold" : "AtkinsonMock", pixels(size * s))
          .with_alignment(TextAlignment::Left).with_custom_text_color(color)
          .with_ignore_pointer_events().with_debug_name(debug));
    };
    text(0, "Pinch zoom", 48, 24, 700, 48, 38, white, "pz_title", true);
    text(1, "Pinch two fingers on the trackpad to resize the square.",
         48, 78, 1184, 30, 23, muted, "pz_instruction");
    if (button(context, mk(root.ent()), box(1058, 132, 174, 44)
        .with_label("Reset to 1.00×").with_font("AtkinsonMock", pixels(20 * s))
        .with_custom_background(cyan).with_custom_text_color(ink)
        .with_corner_radius(4).with_debug_name("pz_reset"))) {
      zoom = 1.f;
      rotation = 0.f;
      pan_x = pan_y = 0.f;
    }
    text(3, "Scale", 48, 120, 180, 24, 17, muted);
    text(4, fmt::format("{:.2f}×", zoom), 48, 148, 180, 42, 32, white, "pz_readout", true);
    text(5, "Width / design px", 252, 120, 220, 24, 17, muted);
    text(6, fmt::format("{:.1f}", 220.f * zoom), 252, 148, 180, 42, 30, white, "pz_width", true);
    text(7, "Height / design px", 472, 120, 220, 24, 17, muted);
    text(8, fmt::format("{:.1f}", 220.f * zoom), 472, 148, 180, 42, 30, white, "pz_height", true);
    text(9, "Pinch updates received", 712, 120, 260, 24, 17, muted);
    text(10, std::to_string(events), 712, 148, 260, 42, 30, white, "pz_events", true);

    auto stage = div(context, mk(root.ent()), box(48, 214, 816, 424)
        .with_custom_background(panel).with_clip_children(true).with_debug_name("pz_stage"));
    for (int i = 0; i < 37; ++i) {
      div(context, mk(stage.ent(), 20 + i), box(12.f + static_cast<float>(i) * 22, 0, 1, 424)
          .with_custom_background(grid).with_ignore_pointer_events());
    }
    for (int i = 0; i < 19; ++i) {
      div(context, mk(stage.ent(), 60 + i), box(0, 14.f + static_cast<float>(i) * 22, 816, 1)
          .with_custom_background(grid).with_ignore_pointer_events());
    }
    // A square that scales, so the zoom is visible rather than just numeric.
    const float side = 220.f * zoom;
    const float centre_x = 408.f + pan_x;
    const float centre_y = 212.f + pan_y;
    div(context, mk(stage.ent()), box(centre_x - side / 2, centre_y - side / 2, side, side)
        .with_custom_background(zoom_box)
        .with_rotation(rotation)
        .with_ignore_pointer_events().with_debug_name("pz_box"));
    const std::array<RectangleType, 4> reference{{
        {298, 102, 220, 1}, {298, 321, 220, 1}, {298, 102, 1, 220}, {517, 102, 1, 220}}};
    for (size_t i = 0; i < reference.size(); ++i) {
      const auto r = reference[i];
      div(context, mk(stage.ent(), 100 + static_cast<int>(i)), box(r.x, r.y, r.width, r.height)
          .with_custom_background(outline).with_ignore_pointer_events());
    }
    // Where the fingers began, kept after the gesture is gone. A pinch
    // that started off the stage has no crosshair to draw on it.
    if (have_gesture && anchor_x >= 48 && anchor_x <= 864 &&
        anchor_y >= 214 && anchor_y <= 638) {
      div(context, mk(stage.ent(), 110),
          box(anchor_x - 48 - 14, anchor_y - 214 - 1, 28, 2)
              .with_custom_background(cyan)
              .with_ignore_pointer_events()
              .with_debug_name("pz_anchor"));
      div(context, mk(stage.ent(), 111),
          box(anchor_x - 48 - 1, anchor_y - 214 - 14, 2, 28)
              .with_custom_background(cyan)
              .with_ignore_pointer_events());
    }
    div(context, mk(stage.ent()), box(centre_x - 110, centre_y - 18, 220, 36)
        .with_label(fmt::format("{:.2f}×", zoom)).with_alignment(TextAlignment::Center)
        .with_font("AtkinsonMockBold", pixels(26 * s)).with_custom_text_color(white)
        .with_ignore_pointer_events().with_debug_name("pz_box_label"));
    div(context, mk(root.ent()), box(888, 214, 344, 424).with_custom_background(panel));
    const bool pinching = gesture.active();
    div(context, mk(root.ent()), box(908, 234, 144, 34)
        .with_label(pinching ? "Pinching" : "Idle").with_alignment(TextAlignment::Center)
        .with_font("AtkinsonMock", pixels(20 * s)).with_custom_text_color(pinching ? ink : white)
        .with_custom_background(pinching ? cyan : idle_state)
        .with_corner_radius(4).with_debug_name("pz_state"));
    text(14, "The gesture", 908, 288, 304, 34, 26, white, "pz_gesture", true);
    text(15, "Phase: " + phase, 908, 332, 304, 28, 19, cyan, "pz_phase");
    text(16,
         have_gesture ? fmt::format("Anchor: {:.0f}, {:.0f}", anchor_x, anchor_y)
                      : "Anchor: —",
         908, 368, 304, 28, 19, muted, "pz_anchor_readout");
    text(17,
         have_gesture ? fmt::format("Now: {:.0f}, {:.0f}", now_x, now_y)
                      : "Now: —",
         908, 404, 304, 28, 19, muted, "pz_now");
    text(18, fmt::format("Cumulative: {:+.2f}", cumulative), 908, 440, 304,
         28, 19, muted, "pz_cumulative");
    text(19, fmt::format("Rotation: {:.0f}°", rotation), 908, 476, 304, 28,
         19, muted, "pz_rotation");
    text(20, "Last discrete: " + last_discrete, 908, 512, 304, 28, 19,
         muted, "pz_discrete");
#if defined(__APPLE__) && defined(AFTER_HOURS_ENABLE_MACOS_GESTURES)
    text(21, "Native backend compiled", 908, 562, 304, 28, 18, cyan, "pz_support");
#else
    text(21, "Unavailable in this build", 908, 562, 304, 28, 18, cyan, "pz_support");
#endif
    text(24, "A cancelled pinch puts it back.", 908, 594, 304, 28, 17, muted);
    text(22, "Range 0.25× to 4.00× / outline 1.00× / grid 22 design px",
         48, 650, 1184, 26, 19, muted, "pz_range");
    text(23, fmt::format("Square {:.1f} × {:.1f} screen px. Large zoom is clipped to the preview.", side * s, side * s),
         48, 682, 1184, 26, 18, muted, "pz_hint");
  }
};

REGISTER_EXAMPLE_SCREEN(pinch_zoom_lab, "System Demos",
                        "Trackpad pinch, rotate, smart magnify and swipe",
                        PinchZoomLab)
