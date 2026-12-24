#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/graphics.h>
#include <afterhours/src/plugins/window_manager.h>
#include <algorithm>
#include <array>
#include <format>
#include <string>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// A display settings screen that changes the size from inside a frame,
// which is what crashed Puzzle on macOS when SetWindowSize went straight
// through. The request queues here, the size still reads as the old one
// in the same call, and the backend applies it between passes.
//
// WM's click lands in the screen update, before the frame's texture
// pass, and the headless loop applies the queue at the BeginDrawing that
// starts post-processing. UpdateRenderTexture then adopts the backend's
// new target, because headless skips the collector that would read a
// real window back. The baseline can't show any of that honestly: a
// request on load would stage the state and leak a pending resize into
// every screen captured after this one, so it sits at rest and the e2e
// clicks carry the proof.
struct PuzzleDisplaySettingsLab : ScreenSystem<UIContext<InputAction>> {
  static constexpr std::array<std::array<int, 2>, 3> SIZES = {
      {{{1024, 768}}, {{1280, 720}}, {{1600, 900}}}};

  bool vsync = true;
  bool asked = false;
  std::array<int, 2> asked_for{};
  std::array<int, 2> size_when_asked{};
  bool pending_when_asked = false;

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{
            .bg_name = "display_settings_bg",
            .centered_stage = true,
            .stage_width = 1144,
            .lab_defaults = true,
        });
    const float s = frame.s;
    lab::header(frame, "Display",
                "Changing the resolution queues the request. It applies "
                "between passes.",
                {.title_name = "display_settings_title"});

    const int current_w = afterhours::graphics::get_screen_width();
    const int current_h = afterhours::graphics::get_screen_height();

    lab::card(frame, {0, 140, 560, 520}, "Resolution",
              {.name = "display_settings_card", .key = 100});
    for (int i = 0; i < 3; ++i) {
      const auto size = SIZES[static_cast<size_t>(i)];
      const bool current = size[0] == current_w && size[1] == current_h;
      if (frame.button(
              std::format("{} x {}{}", size[0], size[1],
                          current ? ", current" : ""),
              24, 208.f + static_cast<float>(i) * 80.f, 512,
              {.name = std::format("display_settings_size_{}", i),
               .primary = current,
               .height = 64,
               .font_size = 20,
               .key = 110 + i})) {
        afterhours::window_manager::set_window_size(size[0], size[1]);
        // Read back in the same call, while the frame is still running.
        asked = true;
        asked_for = size;
        size_when_asked = {afterhours::graphics::get_screen_width(),
                           afterhours::graphics::get_screen_height()};
        pending_when_asked =
            afterhours::graphics::window_resize_pending();
      }
    }
    toggle_switch(context, mk(frame.root.ent(), 120), vsync,
                  frame.layout(24, 468, 220, 52)
                      .with_label("Vsync")
                      .with_font("AtkinsonMock", pixels(19 * s))
                      .with_debug_name("display_settings_vsync"));
    frame.text("The size changes on the next frame the player sees, not "
               "in the call that asked for it.",
               24, 548, 512, 56, 17, {.muted = true, .key = 121});

    lab::card(frame, {584, 140, 560, 520}, "Preview",
              {.name = "display_settings_preview_card", .key = 200});
    // The preview takes its shape from the size the backend reports, so
    // a 4:3 request doesn't leave a 16:9 box claiming otherwise.
    const float aspect = current_h > 0 ? static_cast<float>(current_w) /
                                             static_cast<float>(current_h)
                                       : 1.f;
    const float preview_w = std::min(488.f, 280.f * aspect);
    const float preview_h = preview_w / aspect;
    const float preview_x = 584.f + (560.f - preview_w) / 2.f;
    const float preview_y = 204.f + (280.f - preview_h) / 2.f;
    div(context, mk(frame.root.ent(), 210),
        frame.layout(preview_x, preview_y, preview_w, preview_h)
            .with_custom_background(frame.theme.primary)
            .with_corner_radius(10 * s)
            .with_ignore_pointer_events()
            .with_debug_name("display_settings_preview"));
    frame.text(std::format("{} x {}", current_w, current_h), preview_x,
               preview_y + preview_h / 2.f - 16.f, preview_w, 32, 26,
               {.name = "display_settings_preview_size",
                .bold = true,
                .alignment = TextAlignment::Center,
                .key = 211});

    frame.text(std::format("Current size: {} x {}", current_w, current_h),
               608, 512, 512, 28, 19,
               {.name = "display_settings_current", .key = 220});
    frame.text(std::format("Pending: {}",
                           afterhours::graphics::window_resize_pending()
                               ? "yes"
                               : "no"),
               608, 546, 512, 28, 19,
               {.name = "display_settings_pending", .key = 221});
    frame.text(
        asked ? std::format("Asked for {} x {} while it was still {} x {} "
                            "and pending read {}.",
                            asked_for[0], asked_for[1], size_when_asked[0],
                            size_when_asked[1],
                            pending_when_asked ? "yes" : "no")
              : "No request yet.",
        608, 580, 512, 56, 17,
        {.name = "display_settings_last", .muted = true, .key = 222});
  }
};

REGISTER_EXAMPLE_SCREEN(puzzle_display_settings_lab, "System Demos",
                        "resolution changes that queue between passes",
                        PuzzleDisplaySettingsLab)
