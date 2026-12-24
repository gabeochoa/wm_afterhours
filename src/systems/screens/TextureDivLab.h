#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/image.h>
#include <array>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// A div's texture, painted inside the div. position_texture() hands back
// the bottom-right corner, and its Left and Right arms used to be written
// as though that were the top-left, so a plain div.with_texture(tex) put
// the picture one full texture width outside the box layout had centred
// for it. Every div here carries a pale background of its own, because an
// empty box with the stamp hanging off it is the whole diagnosis.
//
// The readouts come from position_texture() itself and from the rects
// layout produced, so they'd say "outside" again if the arms went back.
struct TextureDivLab : ScreenSystem<UIContext<InputAction>> {
  using Alignment = afterhours::texture_manager::HasTexture::Alignment;

  // The stamp is the specimen, so its colours are named here rather than
  // taken from a theme that could hide the edge.
  static constexpr afterhours::Color STAMP{214, 64, 170, 255};
  static constexpr afterhours::Color PAPER{245, 240, 230, 255};
  static constexpr afterhours::Color SEA{58, 96, 150, 255};
  static constexpr afterhours::Color SUN{250, 205, 90, 255};

  afterhours::OwnedTexture stamp;
  afterhours::OwnedTexture square;
  bool loaded = false;
  bool narrow = false;

  static afterhours::OwnedTexture make_stamp(int w, int h) {
    auto image = afterhours::gen_image_color(w, h, STAMP);
    if (!image)
      return {};
    // The edge colour runs all the way round, so where the magenta stops
    // is where the texture stops.
    afterhours::draw_rectangle(*image, 10, 10, w - 20, h - 20, PAPER);
    afterhours::draw_rectangle(*image, 22, 22, w - 44, h - 44, SEA);
    afterhours::draw_circle(*image, w / 2, h / 2,
                            static_cast<float>(std::min(w, h)) / 5.f, SUN);
    afterhours::draw_rectangle(*image, 22, h - 38, w - 44, 8, PAPER);
    return afterhours::texture_from_image(*image, 0);
  }

  void ensure_loaded() {
    if (loaded)
      return;
    loaded = true;
    stamp = make_stamp(160, 120);
    square = make_stamp(120, 120);
  }

  // Where the renderer will paint the texture, in stage coordinates. The
  // size is the one the renderer derives -- the image scaled to the div's
  // height -- and position_texture() supplies the bottom-right corner.
  static RectangleType painted_rect(TextureType texture, RectangleType div_rect,
                                    Alignment alignment) {
    if (div_rect.height <= 0.f || texture.height <= 0)
      return {};
    const float scale = static_cast<float>(texture.height) / div_rect.height;
    const Vector2Type size{static_cast<float>(texture.width) / scale,
                           static_cast<float>(texture.height) / scale};
    const Vector2Type corner =
        position_texture(texture, size, div_rect, alignment);
    return {corner.x - size.x, corner.y - size.y, size.x, size.y};
  }

  static std::string spans(RectangleType rect, RectangleType painted,
                           float origin_x) {
    if (rect.width <= 0.f)
      return "laying out";
    const bool inside = painted.x >= rect.x - 0.5f &&
                        painted.y >= rect.y - 0.5f &&
                        painted.x + painted.width <= rect.x + rect.width + 0.5f &&
                        painted.y + painted.height <=
                            rect.y + rect.height + 0.5f;
    return fmt::format("div {:.0f}..{:.0f} · painted {:.0f}..{:.0f} · {}",
                       rect.x - origin_x, rect.x + rect.width - origin_x,
                       painted.x - origin_x,
                       painted.x + painted.width - origin_x,
                       inside ? "inside" : "OUTSIDE");
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    ensure_loaded();
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{.bg_name = "td_bg",
                      .centered_stage = true,
                      .stage_width = 1144,
                      .lab_defaults = true});
    const float s = frame.s;
    const RectangleType root_rect = frame.root.cmp().rect();
    const auto action = lab::header(
        frame, "Texture div",
        "A texture paints inside the div layout gave it, whichever side it "
        "names.",
        {.title_name = "td_title", .action_w = 220});
    if (frame.button(narrow ? "Wider boxes" : "Narrower boxes", action.x,
                     action.y, action.w,
                     {.name = "td_narrow", .height = action.h}))
      narrow = !narrow;

    // Mailboy's shape: a fixed-size texture div, no alignment named,
    // directly inside Column + AlignItems::Center.
    lab::section(frame, {0, 138, 500, 538}, "The centred column",
                 {.name = "td_column_panel"});
    const float column_w = narrow ? 340.f : 452.f;
    auto container =
        div(context, mk(frame.root.ent(), 10),
            ComponentConfig{}
                .with_size({pixels(column_w * s), pixels(360 * s)})
                .with_absolute_position((500 - column_w) / 2 * s, 196 * s)
                .with_flex_direction(FlexDirection::Column)
                .with_align_items(AlignItems::Center)
                .with_custom_background(frame.theme.raised_surface())
                .with_corner_radius(10 * s)
                .with_padding(Padding::all(pixels(24 * s)))
                .with_gap(pixels(18 * s))
                .with_skip_grid_snap()
                .with_debug_name("td_container"));
    div(context, mk(container.ent(), 0),
        ComponentConfig{}
            .with_size({pixels(300 * s), pixels(34 * s)})
            .with_background(Theme::Usage::None)
            .with_label("Column + Center")
            .with_alignment(TextAlignment::Center)
            .with_font("AtkinsonMock", pixels(22 * s))
            .with_custom_text_color(frame.theme.font)
            .with_ignore_pointer_events()
            .with_skip_grid_snap()
            .with_debug_name("td_column_label"));
    auto centred = div(context, mk(container.ent(), 1),
                       ComponentConfig{}
                           .with_size({pixels(200 * s), pixels(150 * s)})
                           .with_custom_background(frame.theme.font_muted)
                           .with_corner_radius(0)
                           .with_texture(stamp.handle)
                           .with_skip_grid_snap()
                           .with_debug_name("td_centred"));
    div(context, mk(container.ent(), 2),
        ComponentConfig{}
            .with_size({pixels(300 * s), pixels(30 * s)})
            .with_background(Theme::Usage::None)
            .with_label("div.with_texture(tex), 200 x 150")
            .with_alignment(TextAlignment::Center)
            .with_font("AtkinsonMock", pixels(18 * s))
            .with_custom_text_color(frame.theme.font_muted)
            .with_ignore_pointer_events()
            .with_skip_grid_snap()
            .with_debug_name("td_column_caption"));
    const RectangleType box = container.cmp().rect();
    const RectangleType centred_rect = centred.cmp().rect();
    const RectangleType centred_painted =
        painted_rect(stamp.handle, centred_rect, Alignment::None);
    const std::array<std::pair<std::string, std::string>, 3> rows{{
        {"container centre",
         box.width > 0 ? fmt::format("{:.0f}", box.x + box.width / 2 - root_rect.x)
                       : "laying out"},
        {"div centre",
         centred_rect.width > 0
             ? fmt::format("{:.0f}",
                           centred_rect.x + centred_rect.width / 2 - root_rect.x)
             : "laying out"},
        {"painted centre",
         centred_painted.width > 0
             ? fmt::format("{:.0f}", centred_painted.x +
                                         centred_painted.width / 2 - root_rect.x)
             : "laying out"},
    }};
    lab::readouts(frame, 24, 578, 452, rows,
                  {.row_h = 27, .size = 17, .label_w = 190,
                   .name_prefix = "td_centre", .key = 500});

    // The three arms of the same function, in divs wider than the texture
    // the renderer derives from their height. Center was the only one that
    // was ever right.
    lab::section(frame, {524, 138, 620, 538}, "Left, Center, Right",
                 {.name = "td_align_panel"});
    const float div_w = narrow ? 360.f : 500.f;
    const std::array<std::pair<const char *, Alignment>, 3> arms{{
        {"Left", Alignment::Left},
        {"Center", Alignment::Center},
        {"Right", Alignment::Right},
    }};
    for (size_t i = 0; i < arms.size(); ++i) {
      const float y = 196 + static_cast<float>(i) * 158;
      const std::string name = fmt::format("td_{}", arms[i].first);
      frame.text(arms[i].first, 548, y, 200, 28, 20,
                 {.name = name + "_label", .bold = true});
      auto box_div = div(
          context, mk(frame.root.ent(), 20 + static_cast<int>(i)),
          ComponentConfig{}
              .with_size({pixels(div_w * s), pixels(92 * s)})
              .with_absolute_position(548 * s, (y + 32) * s)
              .with_custom_background(frame.theme.font_muted)
              .with_corner_radius(0)
              .with_texture(square.handle, arms[i].second)
              .with_ignore_pointer_events()
              .with_skip_grid_snap()
              .with_debug_name(name));
      const RectangleType rect = box_div.cmp().rect();
      frame.text(spans(rect, painted_rect(square.handle, rect, arms[i].second),
                       root_rect.x),
                 548, y + 128, 560, 26, 17,
                 {.name = name + "_readout", .muted = true});
    }
  }
};

REGISTER_EXAMPLE_SCREEN(texture_div_lab, "System Demos",
                        "a div's texture painted inside the div, left, "
                        "centred and right",
                        TextureDivLab)
