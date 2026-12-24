#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/graphics.h>
#include <afterhours/src/image.h>
#include <afterhours/src/plugins/intro_scenes.h>
#include <algorithm>
#include <array>
#include <cmath>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// The cards a game shows before it has loaded anything, drawn with the
// font it has at that moment: none. Intro themes carry a viewport size
// but no origin, so the sequence renders into its own target during
// update and the screen only blits it. The target gets painted bright
// pink first, which is how the faded card proves its background didn't
// fade with it.
struct IntroCardLab : ScreenSystem<UIContext<InputAction>> {
  static constexpr int CARD_W = 800;
  static constexpr int CARD_H = 450;

  afterhours::RenderTarget target;
  afterhours::OwnedTexture logo;
  afterhours::IntroSequence sequence;
  afterhours::intro::Loading loading;
  int card_i = 3;
  float percent_t = 2.f / 3.f;
  float fade_t = 0.5f;
  std::array<int, 3> rendered{{-1, -1, -1}};

  void ensure_logo() {
    if (logo.valid())
      return;
    auto image = afterhours::gen_image_color(256, 128, {0, 0, 0, 0});
    if (!image)
      return;
    afterhours::draw_circle(*image, 128, 58, 38.f, {250, 190, 80, 255});
    afterhours::draw_circle(*image, 128, 58, 29.f, {240, 150, 70, 255});
    for (int i = 0; i < 3; ++i)
      afterhours::draw_rectangle(*image, 38 + i * 14, 94 + i * 11,
                                  180 - i * 28, 6, {80, 190, 200, 255});
    logo = afterhours::texture_from_image(*image, 0);
  }

  // All four steps, in the order a game would run them. The theme's font
  // stays zero on purpose: that's the state a loading screen is actually
  // in, and draw and measure now substitute the same default face.
  void build(afterhours::IntroSequence &seq,
             afterhours::intro::Loading &load) {
    ensure_logo();
    afterhours::intro::Theme theme;
    theme.font = afterhours::Font{};
    theme.viewport = [] {
      return afterhours::Vector2Type{static_cast<float>(CARD_W),
                                     static_cast<float>(CARD_H)};
    };
    theme.background = {18, 22, 34, 255};
    theme.ink = {250, 251, 255, 255};
    theme.muted = {192, 202, 224, 255};
    theme.accent = {90, 225, 150, 255};
    seq = afterhours::IntroSequence{};
    seq.add(afterhours::intro::logo_card(theme, "Pub Panic!", "a tiny bar"));
    seq.add(afterhours::intro::texture_card(theme, logo.handle,
                                             {0.f, 0.f, 256.f, 128.f},
                                             "pharmasea studio"));
    seq.add(afterhours::intro::engine_card(theme));
    seq.add(afterhours::intro::loading_scene(theme, load, "Pub Panic!"));
  }

  void render_if_needed(int percent_i, int fade_i, float percent,
                        const std::string &status, float alpha) {
    const std::array<int, 3> wanted{{card_i, percent_i, fade_i}};
    target.ensure(CARD_W, CARD_H);
    if (wanted == rendered && target.valid())
      return;
    rendered = wanted;
    build(sequence, loading);
    for (int i = 0; i < card_i; ++i)
      sequence.skip();
    loading.set(sequence, percent, status);
    // Fade stops land inside the fade-in, except the last one, which steps
    // into the hold.
    sequence.update(alpha >= 1.f ? 0.4f : 0.35f * alpha);
    // Nothing is bound during update, so the target is safe here. Doing
    // this in a draw closure would unbind the frame's own target.
    afterhours::RenderTarget::Scope scope(target);
    const afterhours::Color game = {235, 60, 170, 255};
    afterhours::graphics::clear_background(game);
    afterhours::draw_text_ex(afterhours::Font{}, "last frame's game",
                             {24.f, 20.f}, 34.f, 1.f, {255, 255, 255, 255});
    sequence.draw();
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{.bg_name = "ic_bg", .lab_defaults = true});
    const float s = frame.s;
    lab::header(frame, "Intro cards",
                "Logo, texture, engine and loading cards, all drawn before "
                "the game has a font of its own.",
                {.title_name = "ic_title", .x = 48, .w = 1184});
    lab::section(frame, {864, 138, 368, 196}, "Card",
                 {.name = "ic_card_panel"});
    lab::section(frame, {864, 350, 368, 200}, "Loading",
                 {.name = "ic_loading_panel"});
    lab::section(frame, {864, 566, 368, 130}, "The hold",
                 {.name = "ic_hold_panel"});
    lab::section(frame, {48, 604, 800, 92}, "", {.name = "ic_font_panel"});

    static constexpr std::array<const char *, 4> CARDS{
        {"Logo", "Texture", "Engine", "Loading"}};
    for (size_t i = 0; i < CARDS.size(); ++i) {
      const float x = 884.f + static_cast<float>(i % 2) * 170.f;
      const float y = 190.f + static_cast<float>(i / 2) * 56.f;
      if (frame.button(CARDS[i], x, y, 158,
                       {.name = fmt::format("ic_card_{}", i),
                        .primary = card_i == static_cast<int>(i)}))
        card_i = static_cast<int>(i);
    }
    slider(context, mk(frame.root.ent()), percent_t,
           frame.layout(884, 438, 328, 28)
               .with_corner_radius(8 * s)
               .with_debug_name("ic_percent"));
    slider(context, mk(frame.root.ent()), fade_t,
           frame.layout(884, 504, 328, 28)
               .with_corner_radius(8 * s)
               .with_debug_name("ic_fade"));
    static constexpr std::array<float, 4> PERCENTS{{0.f, 0.35f, 0.62f, 1.f}};
    static constexpr std::array<const char *, 4> STATUSES{
        {"Starting up", "Loading furniture", "Loading furniture", "Ready"}};
    static constexpr std::array<float, 3> FADES{{0.f, 0.7f, 1.f}};
    const int percent_i =
        std::clamp(static_cast<int>(std::lround(percent_t * 3.f)), 0, 3);
    const int fade_i =
        std::clamp(static_cast<int>(std::lround(fade_t * 2.f)), 0, 2);
    percent_t = static_cast<float>(percent_i) / 3.f;
    fade_t = static_cast<float>(fade_i) / 2.f;
    const float percent = PERCENTS[static_cast<size_t>(percent_i)];
    const float alpha = FADES[static_cast<size_t>(fade_i)];
    render_if_needed(percent_i, fade_i, percent,
                     STATUSES[static_cast<size_t>(percent_i)], alpha);

    // The blit is the only thing draw time does, with the Y flip raylib
    // targets need.
    afterhours::TextureType texture = target.texture();
    div(context, mk(frame.root.ent()),
        frame.layout(48, 138, 800, 450)
            .with_ignore_pointer_events()
            .with_debug_name("ic_card")
            .with_on_draw_fg([texture](RectangleType r) {
              afterhours::draw_texture_pro(
                  texture,
                  {0.f, 0.f, static_cast<float>(CARD_W),
                   -static_cast<float>(CARD_H)},
                  r, {0.f, 0.f}, 0.f, {255, 255, 255, 255});
            }));

    // One line through a zero font, outside the target as well, because
    // that's the door a game reaches for directly.
    const afterhours::Color ink = frame.theme.font;
    div(context, mk(frame.root.ent()),
        frame.layout(72, 620, 520, 40)
            .with_ignore_pointer_events()
            .with_debug_name("ic_zero_font")
            .with_on_draw_fg([ink, s](RectangleType r) {
              afterhours::draw_text_ex(afterhours::Font{},
                                       "No font loaded yet, and this still reads",
                                       {r.x, r.y + 4.f * s}, 25.f * s, 1.f, ink);
            }));
    const auto source = afterhours::ensure_default_font();
    using Source = afterhours::DefaultFontSource;
    const char *source_name = source == Source::Bundled   ? "Bundled"
                              : source == Source::Override ? "Override"
                              : source == Source::RaylibBuiltin
                                  ? "RaylibBuiltin"
                                  : "None";
    const char *sample = "No font loaded yet, and this still reads";
    const float zero_w =
        afterhours::measure_text(afterhours::Font{}, sample, 25.f, 1.f).x;
    const float default_w = afterhours::measure_text(
                                afterhours::get_default_font(), sample, 25.f, 1.f)
                                .x;
    frame.text(fmt::format("ensure_default_font: {}", source_name), 610, 618,
               220, 24, 16, {.name = "ic_font_source"});
    frame.text(fmt::format("Font{{}} measures {:.0f}px · the default {:.0f}px",
                           zero_w, default_w),
               610, 648, 220, 40, 15,
               {.name = "ic_font_measure", .muted = true});

    frame.text(fmt::format("Step {} of 4 · alpha {:.2f}", sequence.index(),
                           sequence.alpha()),
               884, 302, 328, 24, 16, {.name = "ic_step", .muted = true});
    frame.text(fmt::format("Percent · {:.0f}%", percent * 100.f), 884, 406,
               328, 24, 17, {.name = "ic_percent_value"});
    frame.text(fmt::format("Fade · {:.0f}%", alpha * 100.f), 884, 472, 328, 24,
               17, {.name = "ic_fade_value"});

    // A second sequence takes the thirty seconds the visible one can't,
    // because the visible one is posed inside its fade.
    afterhours::IntroSequence probe;
    afterhours::intro::Loading probe_loading;
    build(probe, probe_loading);
    probe.skip();
    probe.skip();
    probe.skip();
    probe_loading.set(probe, percent,
                      STATUSES[static_cast<size_t>(percent_i)]);
    probe.update(30.f);
    const std::array<std::pair<std::string, std::string>, 2> hold_rows{{
        {"Bar and hold",
         fmt::format("{:.0f}% and {:.0f}%", loading.progress * 100.f,
                     sequence.progress() * 100.f)},
        {"After 30 seconds",
         probe.finished() ? std::string("finished")
                          : fmt::format("still on step {}", probe.index())},
    }};
    lab::readouts(frame, 884, 610, 328, hold_rows,
                  {.name_prefix = "ic_hold_row", .label_w = 140});
    frame.text("Painted bright pink first; none shows through.", 884, 666,
               328, 24, 14, {.muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(intro_card_lab, "System Demos",
                        "intro and loading cards drawn through a zero font",
                        IntroCardLab)
