#pragma once

#include "../../plugins/screen_kit/art_kit.h"
#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/drawing_helpers.h>
#include <afterhours/src/plugins/closed_captions.h>
#include <array>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// Closed captions over the valley they describe. WM has no audio assets, so
// the registered sounds are empty SoundTypes; everything after that is the
// library's real path. play_at hands the caption and its world position to
// the sink, repeats merge, and the chevrons read the same side the pan does.
struct ValleyCaptions : ScreenSystem<UIContext<InputAction>> {
  float caption_now = 0.f;
  bool attached = false;
  bool captions_on = true;

  ~ValleyCaptions() override {
    if (!attached)
      return;
    afterhours::sound_system::SoundLibrary::get().set_caption_sink({});
    auto &queue = afterhours::closed_captions::queue();
    queue.clear();
    queue.enabled = true;
    queue.set_clock({});
    afterhours::sound_system::set_listener(
        afterhours::sound_system::Listener{});
  }

  static void play(const char *name, Vector3Type position) {
    afterhours::sound_system::play_at(name, position);
  }

  void attach() {
    if (attached)
      return;
    attached = true;
    auto &queue = afterhours::closed_captions::queue();
    queue.clear();
    queue.enabled = true;
    // The screen owns the clock, so a capture, an e2e run and a pause all
    // age captions the same way.
    queue.set_clock([this] { return caption_now; });
    afterhours::closed_captions::attach();
    afterhours::sound_system::set_listener(
        afterhours::sound_system::Listener{{0, 1.7f, 0}, {0, 0, -1}});
    auto &sounds = afterhours::sound_system::SoundLibrary::get();
    const std::array<std::tuple<const char *, const char *, float>, 5> bank{{
        {"wm_valley_bird", "[birdsong]", 1.f},
        {"wm_valley_gate", "[gate creaks open]", 2.f},
        {"wm_valley_stream", "[stream babbling]", 0.4f},
        {"wm_valley_steps", "[footsteps on gravel]", 0.8f},
        {"wm_valley_wind", "[wind in the pines]", 0.2f},
    }};
    for (const auto &[name, text, priority] : bank) {
      if (!sounds.contains(name))
        sounds.add(name, afterhours::SoundType{});
      sounds.set_caption(name, text, 6.f, priority);
    }
    // One sound from each side, with the bird played three times so the
    // queue has something to merge before anyone touches it.
    play("wm_valley_bird", {-6, 3, -4});
    play("wm_valley_bird", {-6, 3, -4});
    play("wm_valley_bird", {-6, 3, -4});
    play("wm_valley_gate", {0, 1, -8});
    play("wm_valley_stream", {6, 0, -2});
    play("wm_valley_steps", {0, 1, 8});
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float dt) override {
    attach();
    caption_now += dt;
    auto &queue = afterhours::closed_captions::queue();
    queue.enabled = captions_on;
    auto frame = begin_screen(context, entity, theme_presets::sage_natural(),
                              ScreenOptions{.bg_name = "captions_bg",
                                            .centered_stage = true,
                                            .stage_width = 1144,
                                            .lab_defaults = true});
    const float s = frame.s;
    const auto &theme = frame.theme;
    lab::header(frame, "The valley, captioned",
                "A chevron points where the sound came from.",
                {.title_name = "captions_title"});

    const auto sky =
        afterhours::colors::mix(theme.background, theme.surface, 0.35f);
    const auto far_hill =
        afterhours::colors::mix(theme.primary, theme.background, 0.55f);
    const auto near_hill =
        afterhours::colors::mix(theme.primary, theme.background, 0.25f);
    const auto stream =
        afterhours::colors::mix(theme.primary, theme.surface, 0.55f);
    div(context, mk(frame.root.ent()),
        frame.layout(0, 140, 820, 540)
            .with_custom_background(sky)
            .with_corner_radius(12 * s)
            .with_ignore_pointer_events()
            .with_debug_name("captions_scene")
            .with_on_draw_fg([=](RectangleType r) {
              const auto at = [r, s](float x, float y) {
                return Vector2Type{r.x + x * s, r.y + y * s};
              };
              afterhours::ScopedScissor clip(
                  static_cast<int>(r.x), static_cast<int>(r.y),
                  static_cast<int>(r.width), static_cast<int>(r.height));
              afterhours::draw_circle_v(at(690, 82), 38 * s, theme.accent);
              art::triangle(at(-40, 330), at(300, 130), at(560, 330), far_hill);
              art::triangle(at(330, 330), at(650, 105), at(880, 330), far_hill);
              afterhours::draw_rectangle(
                  RectangleType{r.x, r.y + 320 * s, r.width, 220 * s},
                  near_hill);
              art::triangle(at(-40, 380), at(260, 240), at(520, 380),
                            near_hill);
              const Vector2Type water[] = {at(700, 300), at(640, 380),
                                           at(680, 455), at(610, 545)};
              afterhours::draw_spline_linear(water, 4, 24 * s, stream);
              // The gate ahead, on the track the footsteps are coming up.
              art::triangle(at(350, 545), at(405, 350), at(470, 545),
                            afterhours::colors::mix(theme.secondary,
                                                    theme.surface, 0.4f));
              for (const float x : {355.f, 445.f})
                afterhours::draw_rectangle(
                    RectangleType{r.x + x * s, r.y + 255 * s, 14 * s, 130 * s},
                    theme.secondary);
              for (int i = 0; i < 4; ++i)
                afterhours::draw_rectangle(
                    RectangleType{r.x + (369 + static_cast<float>(i) * 19) * s,
                                  r.y + 285 * s, 8 * s, 95 * s},
                    theme.secondary);
              afterhours::draw_rectangle(
                  RectangleType{r.x + 355 * s, r.y + 300 * s, 104 * s, 10 * s},
                  theme.secondary);
              for (const auto [x, y, h] : {std::array{90.f, 360.f, 150.f},
                                           std::array{165.f, 390.f, 180.f},
                                           std::array{245.f, 350.f, 125.f},
                                           std::array{575.f, 340.f, 130.f},
                                           std::array{760.f, 380.f, 165.f}}) {
                art::triangle(at(x - h * 0.3f, y), at(x, y - h),
                              at(x + h * 0.3f, y), theme.primary);
                afterhours::draw_rectangle(RectangleType{r.x + (x - 5) * s,
                                                         r.y + y * s, 10 * s,
                                                         26 * s},
                                           theme.secondary);
              }
              // The bird, off to the left where its chevron says it is.
              afterhours::draw_circle_v(at(165, 205), 13 * s, theme.error);
              art::triangle(at(175, 200), at(205, 185), at(180, 215),
                            theme.accent);
              // The scene is the viewport here, so pills centre and stack
              // inside it at any window size.
              afterhours::closed_captions::draw(2 * (r.x + r.width / 2),
                                                r.y + r.height,
                                                {.font_size = 20 * s,
                                                 .row_height = 38 * s,
                                                 .row_gap = 7 * s,
                                                 .bottom_margin = 20 * s,
                                                 .background = theme.font,
                                                 .border = theme.accent,
                                                 .text = theme.surface,
                                                 .accent = theme.accent});
            }));

    auto side = lab::section(frame, {844, 140, 300, 540}, "Sounds",
                             {.name = "captions_panel"});
    struct Source {
      const char *debug;
      const char *label;
      const char *sound;
      Vector3Type position;
    };
    const std::array<Source, 5> sources{{
        {"captions_bird", "Birdsong, left", "wm_valley_bird", {-6, 3, -4}},
        {"captions_gate", "Gate, ahead", "wm_valley_gate", {0, 1, -8}},
        {"captions_stream", "Stream, right", "wm_valley_stream", {6, 0, -2}},
        {"captions_steps", "Footsteps, behind", "wm_valley_steps", {0, 1, 8}},
        {"captions_wind", "Wind, ambience", "wm_valley_wind", {-4, 4, -6}},
    }};
    for (int i = 0; i < static_cast<int>(sources.size()); ++i) {
      const auto &source = sources[static_cast<size_t>(i)];
      if (frame.button(source.label, side.x + 20,
                       side.y + 4 + static_cast<float>(i) * 50, 260,
                       {.name = source.debug, .height = 42}))
        play(source.sound, source.position);
    }
    if (frame.button("Skip 10 seconds", side.x + 20, side.y + 262, 260,
                     {.name = "captions_skip", .height = 42}))
      caption_now += 10.f;
    if (frame.button(captions_on ? "Captions off" : "Captions on", side.x + 20,
                     side.y + 312, 260,
                     {.name = "captions_toggle", .height = 42})) {
      captions_on = !captions_on;
      queue.enabled = captions_on;
    }

    const auto visible = queue.visible();
    frame.text(std::format("{} queued, {} shown", queue.size(), visible.size()),
               side.x + 20, side.y + 368, 260, 28, 18,
               {.name = "captions_status", .bold = true});
    if (visible.empty())
      frame.text("No captions.", side.x + 20, side.y + 398, 260, 28, 17,
                 {.name = "captions_empty", .muted = true});
    for (int i = 0; i < static_cast<int>(visible.size()); ++i)
      frame.text(visible[static_cast<size_t>(i)].display_text(), side.x + 20,
                 side.y + 398 + static_cast<float>(i) * 24, 260, 24, 16,
                 {.name = std::format("captions_line_{}", i), .muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(valley_captions, "System Demos",
                        "directional closed captions over a valley, with a "
                        "priority queue",
                        ValleyCaptions)
