#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/plugins/accessibility_post.h>
#include <array>
#include <format>
#include <optional>
#include <string>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// The accessibility pass the way a game would run it: render the board
// into its own render texture, call apply() after the texture mode ends,
// then present the texture. Both panels show real render textures; the
// right one is a fresh board the shader mapped in place, not a set of CPU
// swatches pretending to be a frame. WM ships the vendor's
// accessibility.fs in resources/shaders/, beside blur.fs, because
// Effect::load("accessibility") looks for it there.
struct PuzzleColourVisionLab : ScreenSystem<UIContext<InputAction>> {
  static constexpr int BOARD_W = 520;
  static constexpr int BOARD_H = 300;
  // Where the readback samples, inside the red gem and the grey stone
  // and clear of their letters.
  static constexpr int RED_X = 36, RED_Y = 68;
  static constexpr int GREY_X = 40, GREY_Y = 214;

  // The puzzle's own palette is the specimen, so these are stated
  // colours rather than theme tokens: swapping the theme shouldn't
  // quietly change the board being checked, and the red/green pair has
  // to be vivid enough that its convergence is visible. The chrome
  // around them is all theme.
  struct Palette {
    afterhours::Color red;
    afterhours::Color green;
    afterhours::Color blue;
    afterhours::Color yellow;
    afterhours::Color purple;
    afterhours::Color grey;
    afterhours::Color dim;
    afterhours::Color pale;
    afterhours::Color white;
  };
  static constexpr Palette PALETTE{{220, 40, 40, 255},
                                     {40, 190, 70, 255},
                                     {40, 90, 220, 255},
                                     {240, 200, 40, 255},
                                     {150, 70, 180, 255},
                                     {128, 128, 128, 255},
                                     {70, 80, 95, 255},
                                     {180, 190, 200, 255},
                                     {255, 255, 255, 255}};

  struct Mode {
    const char *label;
    const char *flag;
    afterhours::accessibility::Settings settings;
  };
  static constexpr std::array<Mode, 5> MODES{{
      {"Typical", "typical", {}},
      {"Protanopia",
       "protanopia",
       {afterhours::accessibility::Vision::Protanopia, 1.f}},
      {"Deuteranopia",
       "deuteranopia",
       {afterhours::accessibility::Vision::Deuteranopia, 1.f}},
      {"Tritanopia",
       "tritanopia",
       {afterhours::accessibility::Vision::Tritanopia, 1.f}},
      {"High contrast", "high_contrast", {}},
  }};

  int mode = 2;
  int built_mode = -1;
  bool applied = false;
  afterhours::RenderTarget original;
  afterhours::RenderTarget transformed;
  afterhours::accessibility::PostProcess post;
  std::string red_readback;
  std::string grey_readback;

  static afterhours::accessibility::Settings settings_for(int index) {
    // high_contrast() isn't constexpr, so the table leaves it blank.
    return index == 4
               ? afterhours::accessibility::Settings::high_contrast()
               : MODES[static_cast<size_t>(index)].settings;
  }

  void draw_board(const Theme &theme) {
    namespace ah = afterhours;
    ah::graphics::clear_background(theme.background);
    auto *fonts = ah::EntityHelper::get_singleton_cmp<FontManager>();
    const auto font = fonts ? fonts->get_font("AtkinsonMock")
                            : ah::get_default_font();
    const auto bold = fonts ? fonts->get_font("AtkinsonMock@bold") : font;
    ah::draw_text_ex(bold, "Ember Vault, level 3", {24.f, 16.f}, 24.f, 1.f,
                     theme.font);

    const std::array<ah::Color, 4> gems = {PALETTE.red, PALETTE.green,
                                           PALETTE.blue, PALETTE.yellow};
    const std::array<const char *, 4> keys = {"R", "G", "B", "Y"};
    for (int i = 0; i < 4; ++i) {
      const float x = 24.f + static_cast<float>(i) * 122.f;
      ah::draw_rectangle_rounded_px({x, 56.f, 104.f, 96.f}, 12.f,
                                    gems[static_cast<size_t>(i)]);
      ah::draw_text_centered(bold, keys[static_cast<size_t>(i)], x + 52.f,
                             88.f, 36.f, PALETTE.white);
    }
    ah::draw_text_ex(font, "The red key opens the green door.",
                     {24.f, 166.f}, 20.f, 1.f, theme.font);
    const std::array<ah::Color, 6> stones = {PALETTE.grey,   PALETTE.dim,
                                             PALETTE.pale,   PALETTE.purple,
                                             PALETTE.green,  PALETTE.red};
    for (int i = 0; i < 6; ++i)
      ah::draw_rectangle_rounded_px(
          {24.f + static_cast<float>(i) * 81.f, 202.f, 72.f, 40.f}, 6.f,
          stones[static_cast<size_t>(i)]);
    ah::draw_rectangle_rec({24.f, 264.f, 300.f, 14.f}, PALETTE.green);
    ah::draw_rectangle_rec({324.f, 264.f, 172.f, 14.f}, PALETTE.red);
  }

  static std::string pixel_at(const afterhours::RGBACapture &shot, int x,
                              int y) {
    const size_t o =
        (static_cast<size_t>(y) * static_cast<size_t>(shot.width) +
         static_cast<size_t>(x)) *
        4;
    return std::format("{}, {}, {}", shot.pixels[o], shot.pixels[o + 1],
                       shot.pixels[o + 2]);
  }

  // Runs in the update, before WM opens the frame's texture pass, which
  // is when a caller that owns its own targets would do this.
  void build_boards(const Theme &theme) {
    if (built_mode == mode)
      return;
    built_mode = mode;
    original.ensure(BOARD_W, BOARD_H);
    afterhours::begin_texture_mode(original.rt);
    draw_board(theme);
    afterhours::end_texture_mode();

    transformed.ensure(BOARD_W, BOARD_H);
    afterhours::begin_texture_mode(transformed.rt);
    draw_board(theme);
    afterhours::end_texture_mode();
    post.settings = settings_for(mode);
    applied = post.apply(transformed.rt);

    const auto shot = afterhours::capture_render_texture_rgba(transformed.rt);
    red_readback = shot ? pixel_at(*shot, RED_X, RED_Y) : "unreadable";
    grey_readback = shot ? pixel_at(*shot, GREY_X, GREY_Y) : "unreadable";
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{
            .bg_name = "colour_vision_bg",
            .centered_stage = true,
            .stage_width = 1144,
            .lab_defaults = true,
        });
    build_boards(frame.theme);
    lab::header(frame, "Colour vision over a board",
                "One board, rendered twice. The pass maps the right "
                "frame in place.",
                {.title_name = "colour_vision_title"});

    for (int i = 0; i < 5; ++i) {
      const auto &m = MODES[static_cast<size_t>(i)];
      if (frame.button(m.label, static_cast<float>(i) * 232.f, 138, 216,
                       {.name = std::format("colour_vision_{}", m.flag),
                        .primary = mode == i,
                        .height = 42}))
        mode = i;
    }
    // A click lands after the boards above were built, so rebuild here
    // rather than showing last frame's texture under this frame's label.
    build_boards(frame.theme);

    const auto panel = [&](float x, const std::string &title,
                           afterhours::RenderTarget &target,
                           const std::string &name, int key) {
      lab::card(frame, {x, 196, 560, 380}, title,
                {.name = name + "_card", .key = key});
      const auto texture = target.rt.texture;
      div(context, mk(frame.root.ent(), key + 10),
          frame.layout(x + 20, 252, BOARD_W, BOARD_H)
              .with_ignore_pointer_events()
              .with_debug_name(name)
              .with_on_draw_fg([texture](RectangleType rect) {
                afterhours::draw_texture_pro(
                    texture,
                    {0.f, 0.f, static_cast<float>(BOARD_W),
                     -static_cast<float>(BOARD_H)},
                    rect, {0.f, 0.f}, 0.f, PALETTE.white);
              }));
    };
    panel(0, "Board as rendered", original, "colour_vision_original", 100);
    panel(584,
          std::format("After the pass: {}",
                      MODES[static_cast<size_t>(mode)].label),
          transformed, "colour_vision_transformed", 200);

    frame.text(std::format("Read back from the right texture: red gem {}, "
                           "grey stone {}. {}",
                           red_readback, grey_readback,
                           applied ? "The pass applied."
                                   : "The pass refused."),
               0, 596, 1144, 28, 19, {.name = "colour_vision_readback"});
    frame.text("Simulation checks whether colour coding survives. It "
               "doesn't correct the board for a player.",
               0, 630, 1144, 26, 17, {.muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(puzzle_colour_vision_lab, "System Demos",
                        "colour-vision simulation over a rendered board",
                        PuzzleColourVisionLab)
