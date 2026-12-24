#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/image.h>
#include <afterhours/src/plugins/present.h>
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// The same finished frame over the same canvas, blitted two ways. WM is
// native raylib, so this is the public draw_texture_opaque a host with its
// own present path calls; the browser canvas half belongs to the library
// change's own Chrome evidence, not to this screen.
struct OpaquePresentLab : ScreenSystem<UIContext<InputAction>> {
  static constexpr int FRAME_W = 528;
  static constexpr int FRAME_H = 364;

  afterhours::RenderTarget frame_target;
  afterhours::RenderTarget scratch;
  int canvas = 0;
  bool built = false;
  bool dirty = true;
  std::string measured;

  afterhours::Color canvas_color(const Theme &theme) const {
    if (canvas == 1)
      return afterhours::colors::lerp(theme.error, theme.accent, .3f);
    if (canvas == 2)
      return afterhours::colors::lighten(theme.secondary, .22f);
    return afterhours::colors::lerp(theme.primary, theme.focus, .48f);
  }

  void draw_frame(const Theme &theme, FontManager &fonts) {
    frame_target.ensure(FRAME_W, FRAME_H);
    afterhours::RenderTarget::Scope scope(frame_target);
    afterhours::graphics::clear_background(afterhours::colors::BLANK);
    const auto translucent = [](afterhours::Color c, unsigned char a) {
      return afterhours::colors::set_opacity(c, a);
    };
    // Translucent dusk, which is the part with alpha left under 255.
    afterhours::draw_rectangle(
        {0.f, 0.f, static_cast<float>(FRAME_W), static_cast<float>(FRAME_H)},
        translucent(afterhours::colors::lighten(theme.accent, .32f), 168));
    afterhours::draw_circle_v(
        {415.f, 108.f}, 42.f,
        translucent(afterhours::colors::lighten(theme.warning, .45f), 210));
    afterhours::draw_ellipse(90, 392, 300, 130, theme.secondary);
    afterhours::draw_ellipse(470, 402, 300, 140,
                             afterhours::colors::darken(theme.secondary, .8f));
    const float houses[][3] = {{58.f, 262.f, 64.f},
                               {150.f, 246.f, 78.f},
                               {258.f, 268.f, 60.f},
                               {340.f, 240.f, 82.f},
                               {448.f, 264.f, 66.f}};
    for (const auto &h : houses) {
      afterhours::draw_rectangle({h[0], h[1], h[2], 372.f - h[1]},
                                 theme.background);
      afterhours::draw_triangle({h[0] - 8.f, h[1]}, {h[0] + h[2] + 8.f, h[1]},
                                {h[0] + h[2] / 2, h[1] - 42.f},
                                theme.background);
      for (const float dx : {14.f, 38.f})
        afterhours::draw_rectangle(
            {h[0] + dx, h[1] + 24.f, 13.f, 18.f},
            afterhours::colors::lighten(theme.warning, .5f));
    }
    // The translucent HUD a post chain would carry in the finished frame.
    afterhours::draw_rectangle_rounded_px({24.f, 24.f, 238.f, 104.f}, 14.f,
                                          translucent(theme.surface, 178));
    const auto bold = fonts.get_font("AtkinsonMockBold");
    const auto regular = fonts.get_font("AtkinsonMock");
    afterhours::draw_text_ex(bold, "Emberfall", {46.f, 40.f}, 32.f, 1.f,
                             theme.font);
    afterhours::draw_text_ex(regular, "Day 12 · 19:30", {46.f, 80.f}, 21.f, 1.f,
                             theme.font_muted);
    afterhours::draw_rectangle_rounded_px({356.f, 306.f, 148.f, 36.f}, 18.f,
                                          translucent(theme.surface, 178));
    afterhours::draw_text_ex(regular, "Lanterns lit", {380.f, 314.f}, 19.f, 1.f,
                             theme.font);
  }

  void blit_pair(RectangleType left, RectangleType right) {
    const RectangleType src{0.f, 0.f, static_cast<float>(FRAME_W),
                            -static_cast<float>(FRAME_H)};
    afterhours::draw_texture_pro(frame_target.texture(), src, left, {0.f, 0.f},
                                 0.f, afterhours::colors::WHITE);
    afterhours::draw_texture_opaque(frame_target.texture(), src, right);
  }

  void measure(const Theme &theme) {
    scratch.ensure(FRAME_W * 2, FRAME_H);
    {
      afterhours::RenderTarget::Scope scope(scratch);
      afterhours::graphics::clear_background(canvas_color(theme));
      blit_pair({0.f, 0.f, FRAME_W, FRAME_H}, {FRAME_W, 0.f, FRAME_W, FRAME_H});
    }
    const auto shot = afterhours::capture_render_texture_rgba(scratch.rt);
    if (!shot)
      return;
    const auto pixel = [&](int x, int y) {
      const size_t i =
          (static_cast<size_t>(y) * static_cast<size_t>(shot->width) + x) * 4;
      return std::format("{}, {}, {}", shot->pixels[i], shot->pixels[i + 1],
                         shot->pixels[i + 2]);
    };
    measured = std::format("Dusk sky · blended {} · opaque {}", pixel(320, 42),
                           pixel(FRAME_W + 320, 42));
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(context, entity, theme_presets::ocean_navy(),
                              ScreenOptions{.bg_name = "present_bg",
                                            .centered_stage = true,
                                            .stage_width = 1144,
                                            .lab_defaults = true});
    lab::header(frame, "Opaque present",
                "A finished frame isn't a sprite, so it shouldn't composite "
                "a second time.",
                {.title_name = "present_title"});
    auto *fonts = afterhours::EntityHelper::get_singleton_cmp<FontManager>();
    if (!fonts)
      return;
    if (!built) {
      built = true;
      draw_frame(frame.theme, *fonts);
    }
    if (dirty) {
      dirty = false;
      measure(frame.theme);
    }

    const afterhours::Color backdrop = canvas_color(frame.theme);
    frame.text("Blended again", 0, 136, 300, 28, 20, {.bold = true});
    frame.text("Opaque", 584, 136, 300, 28, 20, {.bold = true});
    div(context, mk(frame.root.ent()),
        frame.layout(0, 170, 560, 396)
            .with_custom_background(backdrop)
            .with_ignore_pointer_events()
            .with_debug_name("present_blended")
            .with_on_draw_fg([this](RectangleType r) {
              const float pad = r.width * 16.f / 560.f;
              afterhours::draw_texture_pro(
                  frame_target.texture(),
                  {0.f, 0.f, static_cast<float>(FRAME_W),
                   -static_cast<float>(FRAME_H)},
                  {r.x + pad, r.y + pad, r.width - 2 * pad, r.height - 2 * pad},
                  {0.f, 0.f}, 0.f, afterhours::colors::WHITE);
            }));
    div(context, mk(frame.root.ent()),
        frame.layout(584, 170, 560, 396)
            .with_custom_background(backdrop)
            .with_ignore_pointer_events()
            .with_debug_name("present_opaque")
            .with_on_draw_fg([this](RectangleType r) {
              const float pad = r.width * 16.f / 560.f;
              afterhours::draw_texture_opaque(
                  frame_target.texture(),
                  {0.f, 0.f, static_cast<float>(FRAME_W),
                   -static_cast<float>(FRAME_H)},
                  {r.x + pad, r.y + pad, r.width - 2 * pad,
                   r.height - 2 * pad});
            }));

    const char *labels[] = {"Blue canvas", "Red canvas", "Green canvas"};
    const char *names[] = {"present_blue", "present_red", "present_green"};
    for (int i = 0; i < 3; ++i)
      if (frame.button(labels[i], static_cast<float>(i) * 188.f, 592, 174,
                       {.name = names[i], .height = 44})) {
        canvas = i;
        measure(frame.theme);
      }
    frame.text(measured, 584, 596, 560, 34, 19,
               {.name = "present_status", .muted = true});
    frame.text("Change the canvas and only the blended side moves. The "
               "opaque sky keeps its own colour.",
               0, 656, 1000, 26, 17, {.muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(opaque_present_lab, "System Demos",
                        "opaque present against a blended blit",
                        OpaquePresentLab)
