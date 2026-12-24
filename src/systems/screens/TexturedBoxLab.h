#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/drawing_helpers_3d.h>
#include <afterhours/src/image.h>
#include <afterhours/src/low_level_draw.h>
#include <array>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// draw_textured_cube and draw_textured_quad_3d from low_level_draw.h, as a
// mail room rather than a checker: a carpet that wants eighteen copies
// across without smearing its thin edge, walls tiled on one axis only,
// parcels, and a plaque quad. One parcel goes through the matrix stack,
// because a tumbling parcel is exactly what the stack is there for.
//
// The camera projection is the full screen and the scissor only clips, so
// the viewport runs the width of the stage and the room is posed around
// where the screen centre actually is.
struct TexturedBoxLab : ScreenSystem<UIContext<InputAction>> {
  // The room's own colours. A checker would prove the UVs and tell a reader
  // nothing about whether this is what a carpet wanted.
  static constexpr afterhours::Color CARPET{122, 42, 54, 255};
  static constexpr afterhours::Color CARPET_DARK{92, 30, 42, 255};
  static constexpr afterhours::Color CARPET_LINE{196, 150, 96, 255};
  static constexpr afterhours::Color WALL{206, 198, 182, 255};
  static constexpr afterhours::Color WALL_LINE{168, 158, 140, 255};
  static constexpr afterhours::Color WALL_PANEL{188, 178, 160, 255};
  static constexpr afterhours::Color CARD{186, 142, 92, 255};
  static constexpr afterhours::Color CARD_DARK{158, 118, 72, 255};
  static constexpr afterhours::Color TAPE{222, 200, 160, 255};
  static constexpr afterhours::Color LABEL{245, 240, 230, 255};
  static constexpr afterhours::Color INK{58, 52, 48, 255};
  static constexpr afterhours::Color BRASS{150, 116, 62, 255};
  static constexpr afterhours::Color BRASS_DARK{104, 80, 42, 255};
  static constexpr afterhours::Color NO_TINT{255, 255, 255, 255};

  afterhours::OwnedTexture carpet;
  afterhours::OwnedTexture wall;
  afterhours::OwnedTexture parcel;
  afterhours::OwnedTexture plaque;
  bool loaded = false;
  int tiling_index = 0;
  float parcel_angle = 28.f;

  // What the carpet asks for, in the order the button walks through it.
  static constexpr std::array<std::array<float, 3>, 3> TILINGS{{
      {18.f, 1.f, 14.f},
      {6.f, 1.f, 5.f},
      {1.f, 1.f, 1.f},
  }};

  static afterhours::OwnedTexture finish(afterhours::Image &image) {
    auto texture = afterhours::texture_from_image(image, 0);
    // Tiling past 1 needs a repeating sampler, and that lives on the
    // texture. Without this the carpet stretches its edge texels.
    texture.set_wrap(afterhours::TEXTURE_WRAP_REPEAT);
    return texture;
  }

  void ensure_loaded() {
    if (loaded)
      return;
    loaded = true;
    if (auto image = afterhours::gen_image_color(64, 64, CARPET)) {
      afterhours::draw_rectangle(*image, 0, 0, 64, 4, CARPET_LINE);
      afterhours::draw_rectangle(*image, 0, 0, 4, 64, CARPET_LINE);
      afterhours::draw_rectangle(*image, 12, 12, 40, 40, CARPET_DARK);
      afterhours::draw_circle(*image, 32, 32, 11, CARPET_LINE);
      afterhours::draw_circle(*image, 32, 32, 6, CARPET);
      carpet = finish(*image);
    }
    if (auto image = afterhours::gen_image_color(128, 128, WALL)) {
      afterhours::draw_rectangle(*image, 0, 0, 128, 5, WALL_LINE);
      afterhours::draw_rectangle(*image, 0, 0, 5, 128, WALL_LINE);
      afterhours::draw_rectangle(*image, 18, 18, 92, 92, WALL_PANEL);
      afterhours::draw_rectangle(*image, 28, 28, 72, 72, WALL);
      wall = finish(*image);
    }
    if (auto image = afterhours::gen_image_color(128, 128, CARD)) {
      afterhours::draw_rectangle(*image, 0, 0, 128, 6, CARD_DARK);
      afterhours::draw_rectangle(*image, 0, 122, 128, 6, CARD_DARK);
      afterhours::draw_rectangle(*image, 0, 0, 6, 128, CARD_DARK);
      afterhours::draw_rectangle(*image, 122, 0, 6, 128, CARD_DARK);
      // Tape across the middle, and a shipping label that breaks every
      // symmetry a flipped V would otherwise hide behind.
      afterhours::draw_rectangle(*image, 56, 0, 16, 128, TAPE);
      afterhours::draw_rectangle(*image, 14, 18, 34, 26, LABEL);
      afterhours::draw_rectangle(*image, 18, 24, 26, 4, INK);
      afterhours::draw_rectangle(*image, 18, 32, 18, 4, INK);
      afterhours::draw_rectangle(*image, 84, 88, 30, 10, {190, 60, 50, 255});
      parcel = finish(*image);
    }
    if (auto image = afterhours::gen_image_color(256, 96, BRASS_DARK)) {
      afterhours::draw_rectangle(*image, 6, 6, 244, 84, BRASS);
      afterhours::draw_rectangle(*image, 14, 14, 228, 68, BRASS_DARK);
      for (int i = 0; i < 4; ++i)
        afterhours::draw_circle(*image, 20 + (i % 2) * 216,
                                20 + (i / 2) * 56, 5, LABEL);
      // Engraved lines where the route name goes.
      afterhours::draw_rectangle(*image, 58, 34, 140, 10, LABEL);
      afterhours::draw_rectangle(*image, 82, 56, 92, 7, TAPE);
      plaque = finish(*image);
    }
  }

  void draw_room() const {
    using namespace afterhours;
    const auto tile = TILINGS[static_cast<size_t>(tiling_index)];
    // Carpet: eighteen copies one way, fourteen the other, one through the
    // thickness. The thin faces don't smear a differently scaled copy.
    draw_textured_cube(carpet.handle, {0, -1.06f, 0}, {10, 0.12f, 8}, NO_TINT,
                       tile[0], tile[1], tile[2]);
    // Walls tile on the axis that runs along them and nowhere else.
    draw_textured_cube(wall.handle, {0, 1.4f, -4.05f}, {10, 5, 0.12f}, NO_TINT,
                       5, 2, 1);
    draw_textured_cube(wall.handle, {-5.05f, 1.4f, 0}, {0.12f, 5, 8},
                       {226, 220, 210, 255}, 1, 2, 4);
    // Parcels, stacked the way parcels get stacked.
    draw_textured_cube(parcel.handle, {-2.7f, -0.25f, -2.4f}, {1.6f, 1.5f, 1.6f},
                       NO_TINT);
    draw_textured_cube(parcel.handle, {-2.6f, 1.05f, -2.5f}, {1.2f, 1.1f, 1.2f},
                       {244, 232, 214, 255});
    draw_textured_cube(parcel.handle, {2.9f, -0.45f, -2.8f}, {1.9f, 1.1f, 1.3f},
                       NO_TINT);
    draw_textured_cube(parcel.handle, {3.4f, -0.65f, -0.7f}, {1.1f, 0.7f, 1.1f},
                       {232, 218, 198, 255});
    // One parcel on the matrix stack. The call itself doesn't know where it
    // ended up, which is the same arrangement a cart already relies on.
    push_matrix();
    translatef(0.2f, -0.15f, -0.4f);
    rotatef(parcel_angle, 0, 1, 0);
    rotatef(12, 1, 0, 0);
    draw_textured_cube(parcel.handle, {0, 0, 0}, {1.7f, 1.4f, 1.7f}, NO_TINT);
    pop_matrix();
    // The plaque: one quad, corners running round it with the image's
    // top-left first, sitting just proud of the back wall.
    draw_textured_quad_3d(plaque.handle, {-1.7f, 2.35f, -3.96f},
                          {-1.7f, 1.45f, -3.96f}, {1.1f, 1.45f, -3.96f},
                          {1.1f, 2.35f, -3.96f}, NO_TINT);
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    ensure_loaded();
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{.bg_name = "tb_bg",
                      .centered_stage = true,
                      .stage_width = 1144,
                      .lab_defaults = true});
    const auto action = lab::header(
        frame, "Textured boxes",
        "One texture on all six faces, repeated per axis, plus a plaque "
        "quad.",
        {.title_name = "tb_title", .action_w = 220});
    const auto tile = TILINGS[static_cast<size_t>(tiling_index)];
    if (frame.button("Change the tiling", action.x, action.y, action.w,
                     {.name = "tb_tiling", .height = action.h}))
      tiling_index = (tiling_index + 1) % static_cast<int>(TILINGS.size());

    div(context, mk(frame.root.ent(), 10),
        frame.layout(0, 138, 1144, 404)
            .with_custom_background(frame.theme.surface)
            .with_corner_radius(12 * frame.s)
            .with_ignore_pointer_events()
            .with_debug_name("tb_viewport")
            .with_on_draw_fg([this](RectangleType r) {
              afterhours::Camera3D cam{};
              cam.position = {5.4f, 4.0f, 8.8f};
              cam.target = {-0.3f, 0.35f, -0.8f};
              cam.up = {0, 1, 0};
              cam.fovy = 45.f;
              cam.projection = afterhours::camera::PERSPECTIVE;
              afterhours::ScopedScissor clip(
                  static_cast<int>(r.x), static_cast<int>(r.y),
                  static_cast<int>(r.width), static_cast<int>(r.height));
              {
                afterhours::ScopedMode3D scope(cam);
                // Depth and culling are the caller's state, so this asks
                // for both and gives them back. Leaving either on would
                // reach whatever draws next.
                afterhours::enable_depth_test();
                afterhours::enable_depth_mask();
                afterhours::enable_backface_culling();
                draw_room();
                afterhours::disable_backface_culling();
                afterhours::disable_depth_test();
              }
            }));

    const std::array<std::pair<std::string, std::string>, 4> rows{{
        {"carpet", fmt::format("draw_textured_cube · tile {:.0f}, {:.0f}, {:.0f}",
                               tile[0], tile[1], tile[2])},
        {"walls", "tile 5, 2, 1 at the back · 1, 2, 4 down the side"},
        {"parcels", fmt::format("one copy a face · the turned one is at {:.0f} "
                                "degrees on the matrix stack",
                                parcel_angle)},
        {"plaque", fmt::format("draw_textured_quad_3d · {} x {} source",
                               plaque.handle.width, plaque.handle.height)},
    }};
    lab::readouts(frame, 0, 562, 820, rows,
                  {.row_h = 28, .size = 17, .label_w = 110,
                   .name_prefix = "tb_readout", .key = 500});
    if (frame.button("Turn the parcel", 900, 566, 244,
                     {.name = "tb_turn", .height = 42}))
      parcel_angle = parcel_angle >= 88.f ? 28.f : parcel_angle + 30.f;
    frame.text("Wrap goes on at load: TEXTURE_WRAP_REPEAT, or the carpet "
               "stretches its edge texels.",
               900, 620, 244, 52, 16, {.name = "tb_wrap_note", .muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(textured_box_lab, "System Demos",
                        "textured boxes and a quad with per-axis tiling, as a "
                        "mail room",
                        TexturedBoxLab)
