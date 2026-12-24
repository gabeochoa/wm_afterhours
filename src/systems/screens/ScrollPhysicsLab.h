#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <algorithm>
#include <cmath>
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// The new scroll view, beside the old one where the difference matters.
// ScrollViewShowcase still covers plain vertical and horizontal scrolling,
// and SyncScrollLab covers groups; this is the feel and the targeting. The
// readouts remember the peak velocity and the deepest stretch, because
// both are over by the time anyone looks at a screenshot.
struct ScrollPhysicsLab : ScreenSystem<UIContext<InputAction>> {
  float hook_progress = 0.f;
  int entered = 0;
  float peak_velocity = 0.f;
  float deepest_stretch = 0.f;
  bool ignored = false;

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(context, entity, theme_presets::neon_dark(),
                              ScreenOptions{.bg_name = "scroll_physics_bg",
                                            .centered_stage = true,
                                            .stage_width = 1144,
                                            .lab_defaults = true});
    const float s = frame.s;
    const auto &theme = frame.theme;
    lab::header(frame, "Scroll physics",
                "Momentum, a rubber band at each end, the keyboard, and a "
                "scrollbar you can actually grab.",
                {.title_name = "scroll_physics_title"});

    const auto rows = [&](afterhours::Entity &view, int count,
                          const char *noun, const std::string &prefix) {
      for (int i = 0; i < count; ++i)
        div(context, mk(view, i),
            ComponentConfig{}
                .with_size({percent(1.f), pixels(36 * s)})
                .with_label(std::format("{} {:02}", noun, i + 1))
                .with_font("AtkinsonMock", pixels(17 * s))
                .with_custom_text_color(theme.font)
                .with_custom_background(i % 2 ? theme.surface
                                              : theme.raised_surface())
                .with_alignment(TextAlignment::Left)
                .with_text_inset(14 * s, 0)
                .with_corner_radius(0)
                .with_skip_grid_snap(true)
                .with_debug_name(std::format("{}_{}", prefix, i)));
    };
    const auto list_config = [&](float x, float y, float w, float h,
                                 const char *name) {
      return frame.layout(x, y, w, h)
          .with_custom_background(theme.background)
          .with_border(theme.control_border(), 1.f)
          .with_overflow(Overflow::Scroll, Axis::Y)
          .with_no_wrap()
          .with_debug_name(name);
    };

    // --- physics, keys, and the view reporting itself ---------------------
    lab::section(frame, {0, 138, 384, 550}, "Momentum + rubber band",
                 {.name = "sp_physics_section"});
    frame.text("Point at the list and press Page Down, or flick the wheel "
               "hard into either end.",
               20, 184, 344, 44, 16, {.muted = true});
    frame.text("30 chapters, keys on", 20, 228, 344, 22, 16,
               {.muted = true});
    auto physics = vstack(
        context, mk(frame.root.ent(), 100),
        list_config(20, 254, 344, 300, "sp_physics")
            .with_scroll_momentum()
            .with_rubber_band()
            .with_keyboard_scroll()
            .with_trackpad_bypassing_smoothing()
            .with_scroll_time_constant(0.20f)
            .with_scroll_speed(h720(60.f))
            .with_scroll_edge_fade(h720(28.f), theme.background)
            .with_scrollbar_hover_thickness(h720(12.f))
            .with_on_scroll_progress(
                [this](afterhours::Vector2Type p) { hook_progress = p.y; })
            .with_on_enter_viewport([this](afterhours::EntityID) { ++entered; }));
    rows(physics.ent(), 30, "Chapter", "sp_chapter");
    auto &sv = physics.ent().get<HasScrollView>();
    peak_velocity =
        std::max(peak_velocity, std::abs(sv.scroll_velocity.y));
    if (sv.viewport_size)
      deepest_stretch = std::max(
          {deepest_stretch, -sv.scroll_offset.y,
           sv.scroll_offset.y - sv.bottom_offset()});
    if (frame.button("Glide to end", 20, 566, 168,
                     {.name = "sp_glide_end", .height = 36}))
      sv.glide_to({0.f, sv.bottom_offset()});
    if (frame.button("Glide to top", 196, 566, 168,
                     {.name = "sp_glide_top", .height = 36}))
      sv.glide_to({0.f, 0.f});
    frame.text(std::format("Offset {:.0f} px, progress hook {:.0f}%",
                           sv.scroll_offset.y, hook_progress * 100.f),
               20, 612, 344, 22, 16, {.name = "sp_physics_offset"});
    frame.text(std::format("Entered {} rows, peak {:.0f} px/s", entered,
                           peak_velocity),
               20, 636, 344, 22, 16, {.name = "sp_physics_hooks"});
    frame.text(std::format("Deepest stretch {:.0f} px past an end",
                           deepest_stretch),
               20, 660, 344, 22, 16,
               {.name = "sp_physics_stretch", .muted = true});

    // --- the default target, at real size ---------------------------------
    lab::section(frame, {400, 138, 360, 550}, "The bar you grab",
                 {.name = "sp_target_section"});
    frame.text("The pink line sits 12 px in from the edge. Press on it and "
               "drag down.",
               420, 184, 320, 44, 16, {.muted = true});
    frame.text("Default", 420, 228, 152, 22, 16, {.muted = true});
    frame.text("Old target", 588, 228, 152, 22, 16,
               {.muted = true, .key = 301});
    auto fresh = vstack(context, mk(frame.root.ent(), 200),
                        list_config(420, 254, 152, 240, "sp_default_bar"));
    rows(fresh.ent(), 20, "File", "sp_default_file");
    auto old = vstack(context, mk(frame.root.ent(), 201),
                      list_config(588, 254, 152, 240, "sp_old_bar")
                          .with_scrollbar_hit_thickness(h720(6.f)));
    rows(old.ent(), 20, "File", "sp_old_file");
    for (int i = 0; i < 2; ++i) {
      const float right = (i == 0 ? 420.f : 588.f) + 152.f;
      div(context, mk(frame.root.ent(), 210 + i),
          frame.layout(right - 12, 254, 1, 240)
              .with_custom_background(
                  afterhours::colors::lighten(theme.accent, 0.35f))
              .with_ignore_pointer_events()
              .with_debug_name(i == 0 ? "sp_default_line" : "sp_old_line"));
    }
    const auto bar_readout = [&](ElementResult &view, float x, int key,
                                 const char *name) {
      const auto &state = view.ent().get<HasScrollView>();
      const auto m = scrollbar_metrics(state, view.cmp().resolved_scaling_mode,
                                       context.screen_height);
      frame.text(std::format("Drawn {:.0f}, hit {:.0f}", m.thickness,
                             m.hit_thickness),
                 x, 502, 152, 22, 15, {.name = name});
      frame.text(std::format("Offset {:.0f} px", state.scroll_offset.y), x,
                 526, 152, 22, 15, {.muted = true, .key = key});
    };
    bar_readout(fresh, 420, 302, "sp_default_metrics");
    bar_readout(old, 588, 303, "sp_old_metrics");
    const float speed = resolve_to_pixels(
        fresh.ent().get<HasScrollView>().scroll_speed, context.screen_height,
        fresh.cmp().resolved_scaling_mode, theme.ui_scale);
    frame.text(std::format("Default speed: {:.0f} px a notch, now a Size",
                           speed),
               420, 566, 320, 22, 16, {.name = "sp_default_speed"});
    frame.text(std::format("Last release: {:.0f} px/s down",
                           context.mouse.release_velocity.y),
               420, 590, 320, 22, 16, {.name = "sp_release", .muted = true});
    frame.text("Six pixels is fine to look at and a poor thing to aim at, "
               "so the target grows inward. Nothing drawn moved.",
               420, 622, 320, 58, 16, {.muted = true});

    // --- a panel that opted out, beside a live one ------------------------
    lab::section(frame, {776, 138, 368, 550}, "Panels that opt out",
                 {.name = "sp_optout_section"});
    frame.text("The same list twice. Wheel both, and try both thumbs.",
               796, 184, 328, 44, 16, {.muted = true});
    frame.text(ignored ? "Ignored pointer" : "Inert panel", 796, 228, 160,
               22, 16, {.name = "sp_optout_label", .muted = true});
    frame.text("Live", 964, 228, 160, 22, 16,
               {.muted = true, .key = 304});
    auto panel = div(context, mk(frame.root.ent(), 400),
                     frame.layout(796, 254, 160, 240)
                         .with_inert(!ignored)
                         .with_debug_name("sp_optout_panel"));
    auto opted_out = vstack(context, mk(panel.ent(), 0),
                            list_config(0, 0, 160, 240, "sp_optout")
                                .with_ignore_pointer_events(ignored));
    rows(opted_out.ent(), 16, "Note", "sp_optout_note");
    auto live = vstack(context, mk(frame.root.ent(), 401),
                       list_config(964, 254, 160, 240, "sp_live"));
    rows(live.ent(), 16, "Note", "sp_live_note");
    frame.text(std::format("Offset {:.0f} px",
                           opted_out.ent().get<HasScrollView>().scroll_offset.y),
               796, 502, 160, 22, 15, {.name = "sp_optout_offset"});
    frame.text(std::format("Offset {:.0f} px",
                           live.ent().get<HasScrollView>().scroll_offset.y),
               964, 502, 160, 22, 15, {.name = "sp_live_offset"});
    if (frame.button(ignored ? "Make the left one inert"
                             : "Make the left one ignored",
                     796, 540, 328, {.name = "sp_optout_toggle", .height = 36}))
      ignored = !ignored;
    frame.text("A screen fading out under an inert panel used to keep "
               "scrolling. The wheel and the thumb honour the opt-out now.",
               796, 592, 328, 80, 16, {.muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(scroll_physics_lab, "System Demos",
                        "scroll momentum, rubber banding, keyboard scrolling, "
                        "the wider default scrollbar target, and pointer opt-outs",
                        ScrollPhysicsLab)
