#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/graphics.h>
#include <array>
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// The blend mode carried by one textured blit. A real glow render
// texture goes over the same grid six times, and the mode is an
// argument of draw_texture_pro rather than a begin/end pair wrapped
// round it outside the library's sight. The grid is there so a reader
// can tell covering from adding from darkening.
struct BlendBlitLab : ScreenSystem<UIContext<InputAction>> {
  afterhours::graphics::RenderTextureType glow{};
  bool glow_ready = false;
  bool offset = false;
  std::array<std::size_t, 6> changes{};

  static constexpr int GLOW_SIZE = 192;

  // Screen blending, spelled as separate factors. CustomSeparate
  // means whatever factors are already set, so this lab sets these
  // before that one blit and says so on the card.
  static afterhours::blend::Separate screen_factors() {
    afterhours::blend::Separate factors;
    factors.src_rgb = afterhours::blend::Factor::One;
    factors.dst_rgb = afterhours::blend::Factor::OneMinusSrcColor;
    return factors;
  }

  void ensure_glow(const Theme &theme) {
    if (glow_ready)
      return;
    glow_ready = true;
    glow = afterhours::load_render_texture(GLOW_SIZE, GLOW_SIZE);
    afterhours::begin_texture_mode(glow);
    auto clear = theme.background;
    clear.a = 0;
    afterhours::graphics::clear_background(clear);
    for (int r = 92; r > 0; r -= 5) {
      auto colour = theme.warning;
      colour.a = static_cast<unsigned char>(26 + (92 - r) * 2);
      afterhours::draw_circle(GLOW_SIZE / 2, GLOW_SIZE / 2,
                              static_cast<float>(r), colour);
    }
    auto core = afterhours::colors::mix(theme.warning, theme.font, 0.55f);
    core.a = 220;
    afterhours::draw_circle(GLOW_SIZE / 2, GLOW_SIZE / 2, 17.f, core);
    afterhours::end_texture_mode();
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{
            .bg_name = "blend_blit_bg",
            .centered_stage = true,
            .stage_width = 1144,
            .lab_defaults = true,
        });
    const float s = frame.s;
    ensure_glow(frame.theme);
    // Read before this frame draws, so the footer reports a whole
    // finished frame instead of the part that has happened so far.
    const auto measured = changes;
    const auto action = lab::header(
        frame, "Blend mode on the blit",
        "One glow render texture over the same grid, six times. Each "
        "draw call carries its own mode.",
        {.title_name = "blend_blit_title", .action_w = 190});
    if (frame.button(offset ? "Centre the glow" : "Offset the glow",
                     action.x, action.y, action.w,
                     {.name = "blend_blit_move", .height = action.h}))
      offset = !offset;

    struct Specimen {
      const char *title;
      const char *name;
      const char *note;
    };
    constexpr std::array<Specimen, 6> modes{{
        {"Alpha", "blend_blit_alpha",
         "The glow covers the grid where it's brightest."},
        {"Additive", "blend_blit_additive",
         "Light adds up, so the grid still shows through."},
        {"Multiplied", "blend_blit_multiplied",
         "The grid darkens under the glow and nowhere else."},
        {"AlphaPremultiply", "blend_blit_premultiply",
         "Colour counts in full. Alpha only fades the grid."},
        {"CustomSeparate", "blend_blit_custom",
         "Screen factors, set before the blit that names the mode."},
        {"Separate", "blend_blit_separate",
         "Multiply that keeps the destination's alpha. Clear texels "
         "still multiply to black."},
    }};

    const auto grid_ink =
        afterhours::colors::mix(frame.theme.primary, frame.theme.font, 0.35f);
    auto tint = frame.theme.font;
    tint.a = 205;
    const auto cards = lab::grid(0, 138, 3, 6, 368, 252, 388, 268);
    for (int i = 0; i < 6; ++i) {
      const auto card = lab::card(
          frame, cards[i], modes[i].title,
          {.name = std::format("blend_blit_card_{}", i), .key = i * 8});
      div(context, mk(frame.root.ent(), i * 8 + 2),
          frame.layout(card.x + 16, card.y + 48, 188, 188)
              .with_custom_background(frame.theme.primary)
              .with_ignore_pointer_events()
              .with_debug_name(modes[i].name)
              .with_on_draw_fg([this, i, grid_ink, tint, s](RectangleType r) {
                namespace blend = afterhours::blend;
                for (float at = 24; at < 188; at += 24) {
                  afterhours::draw_line_ex(
                      Vector2Type{r.x + at * s, r.y},
                      Vector2Type{r.x + at * s, r.y + r.height}, 1.5f * s,
                      grid_ink);
                  afterhours::draw_line_ex(
                      Vector2Type{r.x, r.y + at * s},
                      Vector2Type{r.x + r.width, r.y + at * s}, 1.5f * s,
                      grid_ink);
                }
                const RectangleType src{0, 0, GLOW_SIZE, -GLOW_SIZE};
                const RectangleType dest{
                    r.x + (offset ? 42.f : 22.f) * s,
                    r.y + (offset ? 6.f : 22.f) * s, 144 * s, 144 * s};
                const std::size_t before = blend::transitions_this_frame();
                if (i < 4) {
                  constexpr std::array<blend::Mode, 4> named{
                      blend::Mode::Alpha, blend::Mode::Additive,
                      blend::Mode::Multiplied,
                      blend::Mode::AlphaPremultiply};
                  afterhours::draw_texture_pro(glow.texture, src, dest,
                                               Vector2Type{0, 0}, 0.f, tint,
                                               named[i]);
                } else if (i == 4) {
                  afterhours::set_blend_mode_separate(screen_factors());
                  afterhours::draw_texture_pro(glow.texture, src, dest,
                                               Vector2Type{0, 0}, 0.f, tint,
                                               blend::Mode::CustomSeparate);
                  afterhours::set_blend_mode(blend::Mode::Alpha);
                } else {
                  afterhours::draw_texture_pro(
                      glow.texture, src, dest, Vector2Type{0, 0}, 0.f, tint,
                      blend::Separate::multiply_preserving_alpha());
                }
                changes[i] = blend::transitions_this_frame() - before;
              }));
      frame.text(modes[i].note, card.x + 220, card.y + 52, 132, 150, 17,
                 {.muted = true, .key = i * 8 + 3});
    }

    lab::status(
        frame,
        std::format("Blend-state changes last frame: Alpha {} / Additive "
                    "{} / Multiplied {} / AlphaPremultiply {} / "
                    "CustomSeparate {} / Separate {}",
                    measured[0], measured[1], measured[2], measured[3],
                    measured[4], measured[5]),
        0, 672, 1144, "blend_blit_changes", 18);
  }
};

REGISTER_EXAMPLE_SCREEN(blend_blit_lab, "System Demos",
                        "one glow render texture blitted in every blend "
                        "mode, named on the draw call",
                        BlendBlitLab)
