#pragma once

#include "../../external.h"
#include "../../input_mapping.h"
#include "../../theme_presets.h"
#include "../ExampleScreenRegistry.h"
#include <afterhours/ah.h>
#include <cmath>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// Raw-draw API (drawing_helpers.h): the raylib-shaped 2D variants
// consumers used to call raylib:: directly for. Every shape here goes
// through afterhours::draw_* so capture/expect_drawn sees it on all
// backends. Panels draw inside on_draw_fg, in panel-local coords.
struct RawDrawLab : ScreenSystem<UIContext<InputAction>> {
  afterhours::TextureType checker{};
  bool checker_ready = false;

  void ensure_checker() {
    if (checker_ready)
      return;
    checker_ready = true;
    std::vector<unsigned char> px;
    for (int y = 0; y < 32; y++)
      for (int x = 0; x < 32; x++) {
        const bool on = ((x / 8) + (y / 8)) % 2 == 0;
        px.push_back(on ? 240 : 60);
        px.push_back(on ? 200 : 90);
        px.push_back(on ? 90 : 200);
        px.push_back(255);
      }
    checker = afterhours::load_texture_from_rgba(px.data(), 32, 32, 0);
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto theme = afterhours::ui::theme_presets::neon_dark();
    context.theme = theme;
    context.scaling_mode = ScalingMode::Proportional;
    UIStylingDefaults::get().set_grid_snapping(false);
    const float s = std::min(context.screen_width / 1280.f,
                             context.screen_height / 720.f);
    UIStylingDefaults::get().set_default_font("AtkinsonMock", pixels(20 * s));
    ensure_checker();

    auto root = div(context, mk(entity), ComponentConfig{}
        .with_size({screen_pct(1), screen_pct(1)})
        .with_background(Theme::Usage::Background)
        .with_corner_radius(0).with_padding(Padding::all(w1280(16)))
        .with_debug_name("rdl_root"));

    auto text = [&](int id, const std::string &label, float x, float y,
                    float w, float size, const std::string &name = "") {
      return div(context, mk(root.ent(), id), ComponentConfig{}
          .with_size({pixels(w * s), pixels((size + 10) * s)})
          .with_absolute_position(x * s, y * s).with_label(label)
          .with_font("AtkinsonMock", pixels(size * s))
          .with_custom_text_color(theme.font)
          .with_text_overflow(TextOverflow::Wrap)
          .with_ignore_pointer_events().with_debug_name(name));
    };
    text(0, "Raw draw lab", 16, 0, 630, 30, "rdl_title");
    text(1, "afterhours::draw_* raw shapes (no raylib:: calls). "
            "Every panel records through capture::record.",
         16, 44, 1150, 18);

    using afterhours::Color;
    const Color ink{235, 240, 250, 255};
    const Color accent{149, 169, 192, 255};
    const Color warm{240, 180, 90, 255};
    const Color mint{120, 220, 170, 255};

    auto panel = [&](int id, float x, float y, float w, float h,
                     const std::string &caption, auto draw_fn) {
      div(context, mk(root.ent(), id), ComponentConfig{}
          .with_size({pixels(w * s), pixels(h * s)})
          .with_absolute_position(x * s, y * s)
          .with_background(Theme::Usage::Surface)
          .with_corner_radius(6 * s)
          .with_ignore_pointer_events()
          .with_debug_name("rdl_panel_" + std::to_string(id))
          .with_on_draw_fg([draw_fn, s](RectangleType r) { draw_fn(r, s); }));
      text(id + 500, caption, x, y + h + 4, w + 60, 15);
    };

    // Rects: rec / v / lines / lines_ex / pro / rounded default.
    panel(10, 40, 96, 380, 170, "rect rec · v · lines · lines_ex · pro · rounded (default corners)",
          [=](RectangleType r, float s) {
            const float x = r.x, y = r.y;
            afterhours::draw_rectangle_rec(
                RectangleType{x + 14 * s, y + 14 * s, 70 * s, 44 * s}, accent);
            afterhours::draw_rectangle_v(Vector2Type{x + 100 * s, y + 14 * s},
                                         Vector2Type{70 * s, 44 * s}, mint);
            afterhours::draw_rectangle_lines(
                RectangleType{x + 186 * s, y + 14 * s, 70 * s, 44 * s}, ink);
            afterhours::draw_rectangle_lines_ex(
                RectangleType{x + 272 * s, y + 14 * s, 70 * s, 44 * s},
                4 * s, warm);
            afterhours::draw_rectangle_pro(
                RectangleType{x + 90 * s, y + 96 * s, 90 * s, 36 * s},
                Vector2Type{45 * s, 18 * s}, 24.f, warm);
            afterhours::draw_rectangle_rounded(
                RectangleType{x + 230 * s, y + 86 * s, 100 * s, 56 * s}, 0.35f,
                8, mint);
          });

    // Circles and rings.
    panel(20, 460, 96, 380, 170, "circle_v · circle_lines_v · ring · ring_lines · sector",
          [=](RectangleType r, float s) {
            afterhours::draw_circle_v(
                Vector2Type{r.x + 60 * s, r.y + 60 * s}, 34 * s, accent);
            afterhours::draw_circle_lines_v(
                Vector2Type{r.x + 150 * s, r.y + 60 * s}, 34 * s, ink);
            afterhours::draw_ring(r.x + 240 * s, r.y + 60 * s, 16 * s,
                                  34 * s, 32, mint);
            afterhours::draw_ring_lines(r.x + 330 * s, r.y + 60 * s, 16 * s,
                                        34 * s, 0.f, 270.f, 32, warm);
            afterhours::draw_circle_sector(
                Vector2Type{r.x + 110 * s, r.y + 136 * s}, 30 * s, -30.f,
                200.f, 24, warm);
            afterhours::draw_ellipse_lines(
                static_cast<int>(r.x + 240 * s),
                static_cast<int>(r.y + 136 * s), 52 * s, 24 * s, ink);
          });

    // Triangles and polys.
    panel(30, 880, 96, 360, 170, "triangle · strip · fan · poly · poly_lines_ex",
          [=](RectangleType r, float s) {
            afterhours::draw_triangle(
                Vector2Type{r.x + 50 * s, r.y + 70 * s},
                Vector2Type{r.x + 100 * s, r.y + 20 * s},
                Vector2Type{r.x + 150 * s, r.y + 70 * s}, accent);
            const Vector2Type strip[4] = {
                {r.x + 180 * s, r.y + 70 * s},
                {r.x + 220 * s, r.y + 20 * s},
                {r.x + 220 * s, r.y + 70 * s},
                {r.x + 260 * s, r.y + 20 * s}};
            afterhours::draw_triangle_strip(strip, 4, mint);
            const Vector2Type fan[4] = {
                {r.x + 300 * s, r.y + 70 * s},
                {r.x + 340 * s, r.y + 30 * s},
                {r.x + 340 * s, r.y + 80 * s},
                {r.x + 300 * s, r.y + 110 * s}};
            afterhours::draw_triangle_fan(fan, 4, warm);
            afterhours::draw_poly(Vector2Type{r.x + 80 * s, r.y + 130 * s}, 6,
                                  26 * s, 15.f, mint);
            afterhours::draw_poly_lines_ex(
                Vector2Type{r.x + 200 * s, r.y + 130 * s}, 5, 26 * s, 0.f,
                3 * s, ink);
            afterhours::draw_triangle_lines(
                Vector2Type{r.x + 280 * s, r.y + 150 * s},
                Vector2Type{r.x + 310 * s, r.y + 110 * s},
                Vector2Type{r.x + 340 * s, r.y + 150 * s}, ink);
          });

    // Splines: linear chain, quadratic, cubic, Catmull-Rom.
    panel(40, 40, 300, 560, 170, "splines: linear · bezier quadratic · bezier cubic · catmull-rom",
          [=](RectangleType r, float s) {
            const Vector2Type chain[4] = {
                {r.x + 20 * s, r.y + 130 * s},
                {r.x + 70 * s, r.y + 40 * s},
                {r.x + 120 * s, r.y + 130 * s},
                {r.x + 170 * s, r.y + 40 * s}};
            afterhours::draw_spline_linear(chain, 4, 3 * s, accent);
            afterhours::draw_spline_segment_bezier_quadratic(
                Vector2Type{r.x + 200 * s, r.y + 130 * s},
                Vector2Type{r.x + 260 * s, r.y + 10 * s},
                Vector2Type{r.x + 320 * s, r.y + 130 * s}, 3 * s, mint);
            afterhours::draw_spline_segment_bezier_cubic(
                Vector2Type{r.x + 340 * s, r.y + 130 * s},
                Vector2Type{r.x + 380 * s, r.y + 10 * s},
                Vector2Type{r.x + 460 * s, r.y + 160 * s},
                Vector2Type{r.x + 500 * s, r.y + 40 * s}, 3 * s, warm);
            afterhours::draw_spline_segment_catmull_rom(
                Vector2Type{r.x + 200 * s, r.y + 150 * s},
                Vector2Type{r.x + 260 * s, r.y + 90 * s},
                Vector2Type{r.x + 320 * s, r.y + 150 * s},
                Vector2Type{r.x + 380 * s, r.y + 90 * s}, 2 * s, ink);
          });

    // Texture draws and scissor.
    panel(50, 640, 300, 600, 170, "texture · texture_ex (rotated, scaled) · ScopedScissor clip",
          [=](RectangleType r, float s) {
            afterhours::draw_texture(checker, r.x + 20 * s, r.y + 30 * s,
                                     ink);
            afterhours::draw_texture_ex(
                checker, Vector2Type{r.x + 110 * s, r.y + 30 * s}, 20.f,
                2.2f * s, ink);
            afterhours::draw_texture_pro(
                checker, RectangleType{0, 0, 32, 32},
                RectangleType{r.x + 230 * s, r.y + 30 * s, 120 * s, 60 * s},
                Vector2Type{0, 0}, 0.f, mint);
            {
              afterhours::ScopedScissor clip(
                  static_cast<int>(r.x + 390 * s),
                  static_cast<int>(r.y + 30 * s),
                  static_cast<int>(80 * s), static_cast<int>(80 * s));
              afterhours::draw_circle_v(
                  Vector2Type{r.x + 430 * s, r.y + 70 * s}, 60 * s, warm);
            }
            afterhours::draw_rectangle_lines(
                RectangleType{r.x + 390 * s, r.y + 30 * s, 80 * s, 80 * s},
                ink);
            afterhours::draw_text_pro(afterhours::get_default_font(),
                                      "rotated text",
                                      Vector2Type{r.x + 520 * s, r.y + 40 * s},
                                      Vector2Type{0, 0}, 90.f, 20 * s, 1.f,
                                      ink);
          });

    text(60, "Capture: every call above records an op (rectangle_pro, spline, "
             "ring_lines, ...) for expect_drawn.",
         40, 500, 1150, 18);
    text(61, "Migration: raylib::DrawRectangleRec -> draw_rectangle_rec, "
             "DrawLineEx -> draw_line_ex, DrawTexturePro -> draw_texture_pro.",
         40, 528, 1150, 18);
  }
};

REGISTER_EXAMPLE_SCREEN(raw_draw_lab, "System Demos",
                        "raw draw shapes, splines, textures, scissor",
                        RawDrawLab)
