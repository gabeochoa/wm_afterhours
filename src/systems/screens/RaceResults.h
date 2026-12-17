#pragma once

#include "../../external.h"
#include "../../input_mapping.h"
#include "../ExampleScreenRegistry.h"
#include <afterhours/ah.h>
#include <afterhours/src/plugins/files.h>
#include <algorithm>
#include <array>
#include <string>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// The racing mock's post-race results: mocks.html's racingCSS with
// raceHead/resultMarkup/raceFoot, which is where every rectangle below
// comes from. The header and footer are KartSelect's, art included,
// since the mock shares both helpers across the racing screens.
struct RaceResultsScreen : ScreenSystem<UIContext<InputAction>> {
  struct RaceEntry {
    std::string name;
    std::string time;
    int points;
    // The racer's own portrait, by driver index. The mock colours
    // portraits by row instead, which gives everyone somebody else's
    // colours; the names follow the mock here and the faces don't.
    // YOU takes red because it's the only portrait no named racer
    // claims, now that Blaze races third and keeps green.
    size_t portrait;
    bool is_player;
  };

  const std::array<RaceEntry, 8> results{{
      {"Zippy", "2:31.450", 15, 4, false},
      {"YOU", "2:33.812", 12, 0, true},
      {"Blaze", "2:35.100", 10, 1, false},
      {"Drift", "2:37.445", 8, 2, false},
      {"Tank", "2:41.220", 6, 3, false},
      {"Flash", "2:42.890", 5, 6, false},
      {"Rumble", "2:45.110", 4, 5, false},
      {"Pebble", "2:48.330", 3, 7, false},
  }};
  const std::array<int, 4> standing_points{42, 38, 30, 25};

  std::array<raylib::Texture2D, 8> portraits{};
  raylib::Texture2D scenery{};
  raylib::Texture2D header_texture{};
  raylib::Texture2D footer_texture{};
  bool artwork_loaded = false;
  size_t selected_row = 1;
  // Empty until something happens, so the resting screen carries only
  // the mock's copy. The old "Arrows to choose" line on the grass
  // duplicated the footer hint anyway.
  std::string status;

  // The mock's own palette, named once. Static so the draw helpers
  // below can reach it without an instance.
  static constexpr afterhours::Color sky{98, 193, 239, 255};
  static constexpr afterhours::Color navy{22, 71, 117, 255};
  static constexpr afterhours::Color white{255, 255, 255, 255};
  static constexpr afterhours::Color yellow{255, 223, 55, 255};
  static constexpr afterhours::Color chip_ink{38, 60, 85, 255};
  static constexpr afterhours::Color back_blue{19, 104, 157, 255};
  static constexpr afterhours::Color next_yellow{255, 224, 59, 255};
  static constexpr afterhours::Color next_ink{30, 63, 84, 255};
  static constexpr afterhours::Color next_shadow{205, 158, 9, 255};
  static constexpr afterhours::Color footer_ink{57, 101, 123, 255};
  static constexpr afterhours::Color road_asphalt{98, 114, 124, 255};
  static constexpr afterhours::Color road_red{215, 80, 67, 255};
  static constexpr afterhours::Color road_cream{221, 214, 174, 255};
  static constexpr afterhours::Color table_fill{229, 244, 250, 242};
  static constexpr afterhours::Color table_ink{33, 75, 104, 255};
  static constexpr afterhours::Color table_shadow{24, 72, 105, 128};
  static constexpr afterhours::Color labels_fill{16, 75, 117, 255};
  static constexpr afterhours::Color labels_ink{209, 244, 255, 255};
  static constexpr afterhours::Color row_rule{195, 223, 237, 255};
  static constexpr afterhours::Color active_ink{46, 69, 79, 255};
  static constexpr afterhours::Color active_rule{239, 189, 24, 255};
  static constexpr afterhours::Color points_teal{34, 123, 110, 255};
  static constexpr afterhours::Color side_fill{13, 71, 120, 184};
  static constexpr afterhours::Color side_border{161, 227, 255, 136};
  static constexpr afterhours::Color position_shadow{6, 50, 76, 255};
  static constexpr afterhours::Color standing_rule{117, 171, 209, 102};
  static constexpr afterhours::Color lap_rule{209, 241, 255, 255};
  static constexpr afterhours::Color hover_wash{255, 255, 255, 32};
  // A white wash wouldn't read on the near-white table, so the rows
  // hover in the labels bar's navy instead. The rows aren't buttons
  // in the mock at all; this is the native selection showing itself.
  static constexpr afterhours::Color row_hover{16, 75, 117, 26};

  // tan(3deg), the table's skew. There's no skew transform in
  // afterhours, so the paint is parallelograms and each row's widget
  // sits at the offset its centre would have under the real transform.
  static constexpr float skew_tan = 0.0524078f;
  // The table's centre in design pixels: y=113 plus half of 497.
  static constexpr float table_center = 361.5f;

  static float skew_offset(float center_y) {
    return (table_center - center_y) * skew_tan;
  }

  ComponentConfig box(float scale, float x, float y, float width,
                      float height) const {
    return ComponentConfig{}
        .with_size({pixels(width * scale), pixels(height * scale)})
        .with_absolute_position(pixels(x * scale), pixels(y * scale))
        .with_background(Theme::Usage::None)
        .with_corner_radius(0);
  }

  // One sheared slice of the table. The rectangle is the widget's, and
  // the paint leans by half its height either side of that rectangle's
  // centre, which keeps consecutive slices flush: a slice's bottom
  // edge lands exactly where the next slice's top edge starts.
  static void draw_sheared(RectangleType r, afterhours::Color color) {
    const float lean = skew_tan * r.height * .5f;
    Vector2Type a{r.x + lean, r.y};
    Vector2Type b{r.x + r.width + lean, r.y};
    Vector2Type c{r.x + r.width - lean, r.y + r.height};
    Vector2Type d{r.x - lean, r.y + r.height};
    afterhours::draw_triangle(a, d, b, color);
    afterhours::draw_triangle(b, d, c, color);
  }

  // The footer buttons are parallelograms behind rectangular widgets,
  // the same construction KartSelect uses. Skewing by -8deg shears a
  // 47px button by about 7px top to bottom.
  static void draw_skew_plate(RectangleType r, float offset,
                              afterhours::Color color) {
    Vector2Type a{r.x + offset, r.y};
    Vector2Type b{r.x + r.width, r.y};
    Vector2Type c{r.x + r.width - offset, r.y + r.height};
    Vector2Type d{r.x, r.y + r.height};
    afterhours::draw_triangle(a, d, b, color);
    afterhours::draw_triangle(b, d, c, color);
  }

  // The chevrons in the footer labels aren't in the font atlas.
  static void draw_chevron(RectangleType r, bool points_left,
                           afterhours::Color color) {
    const float tip = points_left ? r.x : r.x + r.width;
    const float arms = points_left ? r.x + r.width : r.x;
    const float cy = r.y + r.height * .5f;
    const float thickness = r.height * .18f;
    afterhours::draw_line_ex({arms, r.y}, {tip, cy}, thickness, color);
    afterhours::draw_line_ex({tip, cy}, {arms, r.y + r.height}, thickness,
                             color);
  }

  // The mock's road can't be copied literally, because its transform
  // origin sits below the screen and the 400px perspective compresses
  // the whole plane to y=722 and under, behind the footer. What the
  // CSS describes is a wide perspective road from y=300 with cream and
  // red spread rings, dashed white edges and a dashed centre line, so
  // this draws that with Marlo's race-phase scanline geometry, in the
  // mock's colours. The full road draws even though the panels cover
  // most of it: both panels are translucent, the side one enough that
  // the road's edge shows through, and the 28px gap and the strip
  // above the footer need the real road rather than a patch.
  static void draw_road(RectangleType r) {
    const float s = r.width / 1280.f;
    for (float y = 299; y < 654; y += 2) {
      const float depth = (y - 299) / 355.f;
      const float center = 836 - depth * 200;
      const float half = 18 + depth * depth * 320;
      const float edge = 3 + depth * 17;
      const bool dash = static_cast<int>(depth * 18) % 2 == 0;
      const auto line = [&](float x, float width, afterhours::Color color) {
        afterhours::draw_rectangle(
            {r.x + x * s, r.y + (y - 299) * s, width * s, 2.1f * s}, color);
      };
      line(center - half - edge * 2, half * 2 + edge * 4, road_cream);
      line(center - half - edge, half * 2 + edge * 2, road_red);
      line(center - half, half * 2, road_asphalt);
      if (dash) {
        // The dashed white borders sit inside the asphalt, as the
        // mock's borders do, so their gaps stay asphalt.
        const float border = edge * .7f;
        line(center - half, border, white);
        line(center + half - border, border, white);
        line(center - (1 + depth * 4), 2 + depth * 8, white);
      }
    }
  }

  // The portrait art is square and its CSS box is 38x43, so it draws
  // at 38x38 centred in that box, which is what the browser does with
  // the square viewBox. Painting it to the box stretched every face.
  static void draw_portrait(raylib::Texture2D texture, RectangleType r) {
    if (!texture.id)
      return;
    const RectangleType square{r.x, r.y + (r.height - r.width) * .5f,
                               r.width, r.width};
    afterhours::draw_texture_pro(
        texture, {0, 0, (float)texture.width, (float)texture.height},
        square, {0, 0}, 0, raylib::WHITE);
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    UIStylingDefaults::get().default_font_name = "ArchivoMockBold";
    UIStylingDefaults::get().set_grid_snapping(false);
    const float screen_w =
        context.screen_width > 0.f
            ? context.screen_width
            : static_cast<float>(Settings::get().get_screen_width());
    const float screen_h =
        context.screen_height > 0.f
            ? context.screen_height
            : static_cast<float>(Settings::get().get_screen_height());
    const float scale = std::min(screen_w / 1280.f, screen_h / 720.f);
    // CSS letter-spacing, given that the renderer already adds a pixel
    // of its own between glyphs.
    const auto tracking = [scale](float css_px) {
      return css_px * scale - 1.f;
    };
    // A label's width in design pixels, measured the way the renderer
    // will draw it, so the footer prompts sit against their words.
    const auto measured = [scale](const char *font, const std::string &value,
                                  float size) {
      return measure_text_line(value, font, size * scale, 1.f).x / scale;
    };

    if (context.pressed(InputAction::WidgetDown))
      selected_row = (selected_row + 1) % results.size();
    if (context.pressed(InputAction::WidgetUp))
      selected_row = (selected_row + results.size() - 1) % results.size();
    // Enter activates whichever footer button has focus, so there's no
    // global WidgetPress handler to overwrite Back with Next race.
    if (context.pressed(InputAction::MenuBack))
      status = "Back";

    Theme theme;
    theme.font = table_ink;
    theme.darkfont = white;
    theme.background = sky;
    theme.surface = labels_fill;
    theme.primary = yellow;
    theme.secondary = labels_fill;
    theme.accent = points_teal;
    theme.roundness = 0.f;
    theme.corner_radius = 0.f;
    theme.segments = 16;
    context.set_theme(theme);
    context.scaling_mode = ScalingMode::Proportional;

    if (!artwork_loaded) {
      artwork_loaded = true;
      const auto load = [](const std::string &path) {
        auto texture = afterhours::load_texture(
            afterhours::files::get_resource_path("images", path)
                .string()
                .c_str());
        afterhours::set_texture_filter(texture,
                                       raylib::TEXTURE_FILTER_BILINEAR);
        return texture;
      };
      // scenery is the mock's flat sky, peaks and fields; header and
      // footer are its header plate and footer band, the same art
      // KartSelect and Marlo already use for the shared helpers.
      scenery = load("marlo_kart/scenery.png");
      header_texture = load("marlo_kart/header.png");
      footer_texture = load("marlo_kart/footer.png");
      for (size_t i = 0; i < portraits.size(); ++i)
        portraits[i] = load("marlo_kart/portrait_" + std::to_string(i) +
                            ".png");
    }

    auto root = div(context, mk(entity),
                    box(scale, 0, 0, 1280, 720)
                        .with_absolute_position(
                            (screen_w - 1280 * scale) / 2,
                            (screen_h - 720 * scale) / 2)
                        .with_debug_name("race_root"));

    // Font sizes below run about 1.25x the mock's CSS, the multiplier
    // the other racing screen already uses. Text boxes are the CSS
    // line boxes, since a single line centres in its box.
    auto text = [&](int id, const std::string &label, float x, float y,
                    float width, float height, float size,
                    afterhours::Color color,
                    TextAlignment alignment = TextAlignment::Left,
                    const std::string &font = "ArchivoMockBold",
                    const std::string &debug_name = "",
                    float spacing = 0.f, bool shadow = false) {
      auto config = box(scale, x, y, width, height)
                        .with_label(label)
                        .with_font(font, pixels(size * scale))
                        .with_letter_spacing(spacing)
                        .with_custom_text_color(color)
                        .with_alignment(alignment)
                        .with_text_inset(0.f, 0.f)
                        .with_ignore_pointer_events()
                        .with_debug_name(debug_name);
      if (shadow)
        config.with_text_shadow(position_shadow, 3.f * scale, 4.f * scale);
      return div(context, mk(root.ent(), id), config);
    };
    const auto picture = [&](int id, raylib::Texture2D texture, float x,
                             float y, float width, float height,
                             const std::string &debug_name = "") {
      return sprite(context, mk(root.ent(), id), texture,
                    box(scale, x, y, width, height)
                        .with_ignore_pointer_events()
                        .with_debug_name(debug_name));
    };

    picture(10, scenery, 0, 0, 1280, 720);
    div(context, mk(root.ent(), 13),
        box(scale, 0, 299, 1280, 355)
            .with_on_draw_bg([](RectangleType r) { draw_road(r); })
            .with_ignore_pointer_events()
            .with_debug_name("race_road"));
    picture(11, header_texture, 0, 0, 1280, 88, "race_header");
    picture(12, footer_texture, 0, 654, 1280, 66);

    // The shared raceHead, exactly as KartSelect draws it: the italic
    // title on the white plate, one white line for the circuit and the
    // race, and the P1 chip ending at the 42px right padding. The
    // header is 88px and its cyan bottom border comes with the art, as
    // does the chip's yellow, so only the letters draw here. There
    // aren't any progress ticks in the mock.
    text(1, "RACE RESULTS", 42, 17, 600, 50, 46, navy,
         TextAlignment::Left, "ArchivoMockBoldItalic", "race_title",
         tracking(-1.f));
    text(2, "Rainbow Circuit · Race 3/4", 768, 29, 400, 27, 25, white,
         TextAlignment::Right, "ArchivoMock", "race_subtitle");
    text(3, "P1", 1192, 21, 46, 43, 26, chip_ink, TextAlignment::Center,
         "ArchivoMockBold", "race_p1");

    // One uniform translucent table, with no zebra and no backing plate
    // peeking out at the corners. The mock's grid stretches it to the
    // side panel, which is the taller of the two at 497px, so 18px of
    // pale table sits under the last row and both panels end flush.
    // The panel widget is the CSS box before the transform; its paint
    // leans about 13px further out at the top and bottom, over an
    // offset shadow at half alpha.
    div(context, mk(root.ent(), 20),
        box(scale, 42, 113, 746, 497)
            .with_on_draw_bg([scale](RectangleType r) {
              draw_sheared(
                  {r.x - skew_tan * 6.f * scale, r.y + 6.f * scale, r.width,
                   r.height},
                  table_shadow);
              draw_sheared(r, table_fill);
            })
            .with_ignore_pointer_events()
            .with_debug_name("race_results_panel"));

    // Each row's widget moves with its paint, rather than the paint
    // leaning away from a square hit rectangle. That keeps the focus
    // ring and the pointer target on the visible row, within the 1.4px
    // the row itself leans from centre to edge, and it's the same
    // call KartSelect makes for the active card's lift. The e2e rows
    // therefore step left as they go down. Glyphs don't lean, since
    // there's no transform to lean them with.
    const float labels_x = 42 + skew_offset(132.5f);
    div(context, mk(root.ent(), 21),
        box(scale, labels_x, 113, 746, 39)
            .with_on_draw_bg(
                [](RectangleType r) { draw_sheared(r, labels_fill); })
            .with_ignore_pointer_events()
            .with_debug_name("race_table_header"));
    // The columns are the mock's grid inside 22px of side padding:
    // 56, 49, the rest, 132 and 66.
    text(22, "POS.", labels_x + 22, 113, 56, 39, 15, labels_ink,
         TextAlignment::Left, "ArchivoMock", "", tracking(1.f));
    text(23, "RACER", labels_x + 127, 113, 399, 39, 15, labels_ink,
         TextAlignment::Left, "ArchivoMock", "", tracking(1.f));
    text(24, "TIME", labels_x + 526, 113, 132, 39, 15, labels_ink,
         TextAlignment::Right, "ArchivoMock", "", tracking(1.f));
    text(25, "PTS", labels_x + 658, 113, 66, 39, 15, labels_ink,
         TextAlignment::Right, "ArchivoMock", "", tracking(1.f));

    for (size_t i = 0; i < results.size(); ++i) {
      const auto &entry = results[i];
      const float y = 152.f + static_cast<float>(i) * 55.f;
      const float x = 42 + skew_offset(y + 27.5f);
      const bool active = i == selected_row;
      const auto ink = active ? active_ink : table_ink;
      auto row = button(
          context, mk(root.ent(), 200 + static_cast<int>(i)),
          box(scale, x, y, 746, 55)
              .with_custom_hover_bg(row_hover)
              .with_on_draw_bg([active, scale](RectangleType r) {
                if (active)
                  draw_sheared(r, yellow);
                // The 2px rule is the row's bottom border, so it takes
                // the lean of its own centre rather than the row's.
                draw_sheared({r.x - skew_tan * (r.height * .5f - scale),
                              r.y + r.height - 2.f * scale, r.width,
                              2.f * scale},
                             active ? active_rule : row_rule);
              })
              .with_accessible_name(entry.name)
              .with_accessible_value(active ? "Selected" : "")
              .with_debug_name("race_result_row_" + std::to_string(i)));
      // The weights differ in the mock: an italic position, a bold
      // name, and the time and points in the regular face, which is
      // what gives the times their column feel back.
      text(300 + static_cast<int>(i), std::to_string(i + 1), x + 22, y, 56,
           55, 31, ink, TextAlignment::Left, "ArchivoMockBoldItalic");
      div(context, mk(root.ent(), 400 + static_cast<int>(i)),
          box(scale, x + 78, y + 6, 38, 43)
              .with_on_draw_fg(
                  [texture = portraits[entry.portrait]](RectangleType r) {
                    draw_portrait(texture, r);
                  })
              .with_ignore_pointer_events()
              .with_debug_name("race_portrait_" + std::to_string(i)));
      text(500 + static_cast<int>(i), entry.name, x + 127, y, 399, 55, 28,
           ink);
      text(600 + static_cast<int>(i), entry.time, x + 526, y, 132, 55, 26,
           ink, TextAlignment::Right, "ArchivoMock");
      text(700 + static_cast<int>(i), "+" + std::to_string(entry.points),
           x + 658, y, 66, 55, 28, points_teal, TextAlignment::Right,
           "ArchivoMock");
      if (row) {
        selected_row = i;
        status = entry.name;
      }
    }

    // Four things in a translucent panel, so the road and the peaks
    // show through it. The y positions are the mock's own flow at its
    // 1.35 line height: the placing, a 6px margin, the standings
    // heading, 18px, four 44.7px standings with the rule under each
    // one, then the lap card 24px later. That flow is what makes the
    // panel 497px tall and stretches the table to match. Fredoka has
    // no italic face here, so the placing loses its slant and keeps
    // its size and hard shadow.
    div(context, mk(root.ent(), 800), box(scale, 816, 113, 422, 497)
        .with_custom_background(side_fill)
        .with_border(side_border, 1.f * scale)
        .with_ignore_pointer_events()
        .with_debug_name("race_standings_panel"));
    text(801, "2nd", 841, 129, 372, 91.8f, 85, yellow,
         TextAlignment::Center, "FredokaMockBold", "race_position", 0.f,
         true);
    text(802, "CUP STANDINGS", 841, 226.8f, 372, 32.4f, 30, yellow,
         TextAlignment::Center, "ArchivoMockBoldItalic", "",
         tracking(1.f));
    for (size_t i = 0; i < standing_points.size(); ++i) {
      const auto &entry = results[i];
      const float y = 277.2f + static_cast<float>(i) * 44.65f;
      const auto ink = entry.is_player ? yellow : white;
      // The name is regular and the points are bold, which is the
      // reverse of what a quick reading suggests.
      text(820 + static_cast<int>(i) * 3,
           std::to_string(i + 1) + ".   " + entry.name, 844, y + 9, 260,
           25.7f, 24, ink, TextAlignment::Left, "ArchivoMock",
           "race_standing_" + std::to_string(i));
      text(821 + static_cast<int>(i) * 3,
           std::to_string(standing_points[i]) + " pts", 1122, y + 9, 88,
           25.7f, 24, ink, TextAlignment::Right);
      div(context, mk(root.ent(), 822 + static_cast<int>(i) * 3),
          box(scale, 841, y + 43.65f, 372, 1)
              .with_custom_background(standing_rule)
              .with_ignore_pointer_events());
    }
    div(context, mk(root.ent(), 850), box(scale, 841, 479.8f, 372, 3)
        .with_custom_background(lap_rule)
        .with_ignore_pointer_events()
        .with_debug_name("race_lap_card"));
    text(851, "BEST LAP", 841, 496.8f, 372, 16.2f, 15, white,
         TextAlignment::Center, "ArchivoMock", "", tracking(2.f));
    text(852, "0:48.220", 841, 513, 372, 60, 48, white,
         TextAlignment::Center, "FredokaMockBold", "race_best_lap");
    text(853, "New personal best!", 841, 570, 372, 20.3f, 19, yellow,
         TextAlignment::Center, "ArchivoMock");

    // The shared raceFoot, as KartSelect draws it. The buttons keep
    // fixed rectangles sized from the mock's padding around their
    // labels, and their words and chevrons centre inside from a
    // measurement. NEXT RACE is wider than READY!, so its button
    // starts further left and still ends at the 40px padding.
    const auto button_label = [&](int text_id, int chevron_id,
                                  const std::string &label, float x, float y,
                                  float width, float height, float size,
                                  afterhours::Color color, const char *font,
                                  bool points_left) {
      const float word = measured(font, label, size);
      const float start = x + (width - word - 18) / 2;
      div(context, mk(root.ent(), chevron_id),
          box(scale, points_left ? start : start + word + 8,
              y + (height - 14) / 2, 10, 14)
              .with_on_draw_fg([points_left, color](RectangleType r) {
                draw_chevron(r, points_left, color);
              })
              .with_ignore_pointer_events());
      text(text_id, label, points_left ? start + 18 : start, y, word + 6,
           height, size, color, TextAlignment::Left, font);
    };

    auto back =
        button(context, mk(root.ent(), 900), box(scale, 40, 666, 96, 47)
                   .with_custom_hover_bg(hover_wash)
                   .with_on_draw_bg([scale](RectangleType r) {
                     draw_skew_plate(r, 7.f * scale, back_blue);
                   })
                   .with_accessible_name("Back")
                   .with_debug_name("race_back"));
    button_label(901, 902, "Back", 40, 666, 96, 47, 25, white,
                 "ArchivoMock", true);
    if (back)
      status = "Back";

    // The circled letters aren't in the atlas either, so each prompt
    // is a drawn ring with the letter centred in the same box 12px
    // after the words before it. Arrows, Enter and Esc still do what
    // they did.
    float hint_x = 162;
    const auto hint_text = [&](int id, const char *label,
                               const std::string &debug_name) {
      const float word = measured("ArchivoMock", label, 20);
      text(id, label, hint_x, 678, word + 6, 22, 20, footer_ink,
           TextAlignment::Left, "ArchivoMock", debug_name);
      hint_x += word;
    };
    const auto prompt = [&](int id, const char *letter) {
      hint_x += 12;
      div(context, mk(root.ent(), id),
          box(scale, hint_x, 679, 20, 20)
              .with_label(letter)
              .with_on_draw_bg([](RectangleType r) {
                afterhours::draw_ring(r.x + r.width * .5f,
                                      r.y + r.height * .5f, r.width * .40f,
                                      r.width * .48f, 32, footer_ink);
              })
              .with_font("ArchivoMockBold", pixels(13.f * scale))
              .with_custom_text_color(footer_ink)
              .with_alignment(TextAlignment::Center)
              .with_text_inset(0.f, 0.f)
              .with_ignore_pointer_events());
      hint_x += 26;
    };
    hint_text(910, "Arrows to choose", "race_hint_arrows");
    prompt(911, "A");
    hint_text(912, "Confirm", "race_hint_confirm");
    prompt(913, "b");
    hint_text(914, "Back", "race_hint_back");

    auto next =
        button(context, mk(root.ent(), 920), box(scale, 1048, 663, 192, 53)
                   .with_custom_hover_bg(hover_wash)
                   .with_on_draw_bg([scale](RectangleType r) {
                     draw_skew_plate(
                         {r.x, r.y + 3.f * scale, r.width, r.height},
                         7.f * scale, next_shadow);
                     draw_skew_plate(r, 7.f * scale, next_yellow);
                   })
                   .with_accessible_name("Next race")
                   .with_debug_name("race_next"));
    button_label(921, 922, "NEXT RACE", 1048, 663, 192, 53, 29, next_ink,
                 "ArchivoMockBold", false);
    if (next)
      status = "Next race selected";

    // Transient feedback in the strip above the footer, empty until
    // something changes. The mock's resting screen has nothing there,
    // and neither does this one.
    if (!status.empty())
      text(930, status, 42, 618, 500, 28, 20, white, TextAlignment::Left,
           "ArchivoMock", "race_status");
  }
};

REGISTER_EXAMPLE_SCREEN(race_results, "Game Mockups",
                        "Racing game post-race results and standings",
                        RaceResultsScreen)
