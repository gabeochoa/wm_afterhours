#pragma once

#include "../../plugins/render_passes/WorldPass.h"
#include "../../plugins/screen_kit/screen_scaffold.h"
#include <array>
#include <format>
#include <string>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// A node canvas whose middle node is ordinary imm. The source and the
// door are rectangles this screen draws itself, at z 1 and z 10; the
// delay gate between them is with_world_anchor(camera, 5), so the queue
// sorts all three together and the gate's button tucks under the door
// instead of floating over it or vanishing. Input follows the picture:
// the game declares the door as an occluder, and the covered end of the
// button stops taking clicks while the rest keeps working.
//
// WM had no world pass to flush that queue from, which is why this
// screen also adds RenderWorldPass. The panel hangs off the UI root
// rather than the screen stage, because its position is world units and
// a centred parent's offset would count toward it.
struct PuzzleImmWorldLab : ScreenSystem<UIContext<InputAction>>,
                           WorldScreen {
  static constexpr std::array<float, 3> ZOOMS = {0.7f, 1.f, 1.6f};
  static constexpr RectangleType SOURCE = {120.f, 150.f, 300.f, 210.f};
  static constexpr RectangleType DOOR = {560.f, 280.f, 300.f, 210.f};

  int zoom_index = 1;
  int sends = 0;
  float mix = .35f;
  afterhours::EntityID panel_id = -1;
  WorldCamera camera{};

  void render_world(UIContext<InputAction> &context,
                    FontManager &fonts) override {
    if (panel_id < 0)
      return;
    const auto theme = theme_presets::neon_dark();
    // The canvas is the game's, so it paints the backdrop itself. The
    // screen background div is transparent and won't cover this.
    afterhours::draw_rectangle_rec(
        {0.f, 0.f, context.screen_width, context.screen_height},
        theme.background);
    const auto node = [&](RectangleType rect, afterhours::Color body,
                          const char *title, const char *detail) {
      afterhours::draw_rectangle_rounded_px(rect, 14.f, body);
      const auto bold = fonts.get_font("AtkinsonMock@bold");
      const auto font = fonts.get_font("AtkinsonMock");
      afterhours::draw_text_ex(bold, title, {rect.x + 22.f, rect.y + 18.f},
                               26.f, 1.f, theme.font);
      afterhours::draw_text_ex(font, detail, {rect.x + 22.f, rect.y + 56.f},
                               18.f, 1.f, theme.font);
      for (int i = 0; i < 3; ++i)
        afterhours::draw_circle_v(
            {rect.x + 34.f, rect.y + 104.f + static_cast<float>(i) * 40.f},
            9.f, theme.font_muted);
    };

    WorldQueue<InputAction> queue(camera);
    // Queued out of order on purpose: z decides, not submission.
    queue.draw(10.f, [&] {
      node(DOOR, theme.accent, "Output door", "z 10, drawn by the game");
    });
    queue.panel(panel_id);
    queue.draw(1.f, [&] {
      node(SOURCE, theme.secondary, "Ember source",
           "z 1, drawn by the game");
    });
    queue.draw(0.f, [&] {
      for (float x = 0; x <= 1000.f; x += 40.f)
        for (float y = 0; y <= 680.f; y += 40.f)
          afterhours::draw_circle_v({x, y}, 2.5f, theme.surface);
    });
    queue.flush(context, fonts);
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{
            // Transparent: the world pass already painted the canvas,
            // and an opaque background here would bury it.
            .background = {{0, 0, 0, 0}},
            .bg_name = "imm_world_bg",
            .lab_defaults = true,
        });
    const float s = frame.s;
    const auto &theme = frame.theme;
    camera = {{context.screen_width / 2.f, 400.f * s},
              {490.f, 320.f},
              ZOOMS[static_cast<size_t>(zoom_index)] * s};

    auto panel = div(context, mk(entity, 900),
                     ComponentConfig{}
                         .with_size({pixels(320), pixels(220)})
                         .with_absolute_position(340, 220)
                         .with_world_anchor(camera, 5.f)
                         .with_skip_grid_snap(true)
                         .with_corner_radius(14)
                         .with_overflow(Overflow::Hidden)
                         .with_custom_background(theme.primary)
                         .with_debug_name("imm_world_panel"));
    panel_id = panel.ent().id;
    const auto world_text = [&](int key, const char *label, float y, float h,
                                float size, bool bold) {
      auto config = ComponentConfig{}
                        .with_size({pixels(264), pixels(h)})
                        .with_absolute_position(28, y)
                        .with_skip_grid_snap(true)
                        .with_transparent_bg()
                        .with_label(label)
                        .with_alignment(TextAlignment::Left)
                        .with_font("AtkinsonMock", pixels(size))
                        .with_custom_text_color(theme.font)
                        .with_ignore_pointer_events();
      if (bold)
        config.with_font_weight(afterhours::colors::FontWeight::Bold);
      div(context, mk(panel.ent(), key), config);
    };
    world_text(0, "Delay gate", 18, 34, 26, true);
    world_text(1, "z 5, an imm panel", 54, 24, 18, false);
    if (button(context, mk(panel.ent(), 2),
               ComponentConfig{}
                   .with_size({pixels(264), pixels(56)})
                   .with_absolute_position(28, 84)
                   .with_skip_grid_snap(true)
                   .with_corner_radius(9)
                   .with_custom_background(theme.warning)
                   .with_label("Send pulse")
                   .with_font("AtkinsonMock", pixels(21))
                   .with_custom_text_color(theme.darkfont)
                   .with_debug_name("imm_world_send")))
      ++sends;
    world_text(3, "Mix", 148, 22, 17, false);
    auto row = div(context, mk(panel.ent(), 4),
                   ComponentConfig{}
                       .with_size({pixels(264), pixels(36)})
                       .with_absolute_position(28, 172)
                       .with_skip_grid_snap(true)
                       .with_transparent_bg());
    slider(context, mk(row.ent(), 0), mix,
           ComponentConfig{}
               .with_size({pixels(252), pixels(32)})
               .with_debug_name("imm_world_mix"),
           SliderHandleValueLabelPosition::None);
    // Only the game knows where the door it drew is.
    context.add_world_occluder(camera, 10.f, DOOR);

    // Screen chrome, painted after the canvas and first in line for the
    // pointer however the z values read.
    div(context, mk(frame.root.ent(), 10),
        frame.layout(0, 0, 1280, 92)
            .with_custom_background(theme.surface)
            .with_ignore_pointer_events()
            .with_debug_name("imm_world_chrome"));
    frame.text("Imm panels in the world pass", 24, 12, 720, 38, 30,
               {.name = "imm_world_title", .bold = true, .key = 11});
    frame.text("The gate tucks under the door. Its covered end won't "
               "take a click.",
               24, 54, 800, 26, 18, {.muted = true, .key = 12});
    for (int i = 0; i < 3; ++i) {
      const float zoom = ZOOMS[static_cast<size_t>(i)];
      if (frame.button(std::format("{:.1f}x", zoom),
                       940.f + static_cast<float>(i) * 104.f, 24, 92,
                       {.name = std::format("imm_world_zoom_{}", i),
                        .primary = zoom_index == i,
                        .height = 44,
                        .key = 20 + i}))
        zoom_index = i;
    }
    div(context, mk(frame.root.ent(), 30),
        frame.layout(24, 652, 430, 46)
            .with_custom_background(theme.surface)
            .with_corner_radius(10 * s)
            .with_ignore_pointer_events()
            .with_debug_name("imm_world_status_card"));
    frame.text(std::format("Pulses sent: {}", sends), 44, 664, 400, 26, 19,
               {.name = "imm_world_sends", .key = 31});
  }
};

REGISTER_EXAMPLE_SCREEN(puzzle_imm_world_lab, "System Demos",
                        "an imm panel sorted into the canvas at a z",
                        PuzzleImmWorldLab)
