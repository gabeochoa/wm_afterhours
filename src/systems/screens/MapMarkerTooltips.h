#pragma once

#include "../../plugins/screen_kit/art_kit.h"
#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/drawing_helpers.h>
#include <array>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// A survey map whose markers stay nearly square while their tooltips do
// not. Only one tooltip can show at a time, so the harbour starts focused;
// hovering or tabbing to another marker swaps in that marker's own style.
struct MapMarkerTooltips : ScreenSystem<UIContext<InputAction>> {
  int selected = 0;
  bool seeded_focus = false;

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(context, entity, theme_presets::sage_natural(),
                              ScreenOptions{.bg_name = "map_tooltips_bg",
                                            .centered_stage = true,
                                            .stage_width = 1144,
                                            .lab_defaults = true});
    const float s = frame.s;
    const auto &theme = frame.theme;
    lab::header(frame, "Ashford valley",
                "Tab or hover a marker. Each tooltip carries its own paint.",
                {.title_name = "map_tooltips_title"});

    const auto land =
        afterhours::colors::mix(theme.surface, theme.background, 0.55f);
    const auto river =
        afterhours::colors::mix(theme.primary, theme.surface, 0.55f);
    const auto road =
        afterhours::colors::mix(theme.secondary, theme.surface, 0.35f);
    const auto woods =
        afterhours::colors::mix(theme.primary, theme.background, 0.35f);
    div(context, mk(frame.root.ent()),
        frame.layout(0, 140, 1144, 540)
            .with_custom_background(land)
            .with_corner_radius(12 * s)
            .with_ignore_pointer_events()
            .with_debug_name("map_tooltips_map")
            .with_on_draw_fg([s, river, road, woods, theme](RectangleType r) {
              const auto at = [r, s](float x, float y) {
                return Vector2Type{r.x + x * s, r.y + y * s};
              };
              afterhours::ScopedScissor clip(
                  static_cast<int>(r.x), static_cast<int>(r.y),
                  static_cast<int>(r.width), static_cast<int>(r.height));
              // Hills in the north-east, then the river they feed.
              for (const auto [x, y, w, h] :
                   {std::array{760.f, 130.f, 190.f, 120.f},
                    std::array{900.f, 150.f, 220.f, 145.f},
                    std::array{1010.f, 120.f, 170.f, 105.f}}) {
                art::triangle(at(x, y), at(x + w / 2, y - h), at(x + w, y),
                              woods);
                art::triangle(at(x + w / 2 - 24, y - h + 38),
                              at(x + w / 2, y - h),
                              at(x + w / 2 + 24, y - h + 38), theme.surface);
              }
              const Vector2Type river_points[] = {
                  at(880, 40),  at(800, 150), at(660, 205), at(560, 300),
                  at(420, 335), at(300, 430), at(150, 470), at(-10, 540)};
              afterhours::draw_spline_linear(river_points, 8, 26 * s, river);
              const Vector2Type road_points[] = {
                  at(90, 500),  at(230, 390), at(390, 365), at(540, 255),
                  at(700, 260), at(850, 330), at(1040, 300)};
              afterhours::draw_spline_linear(road_points, 7, 5 * s, road);
              const Vector2Type track_points[] = {at(540, 255), at(500, 150),
                                                  at(350, 90), at(180, 110)};
              afterhours::draw_spline_linear(track_points, 4, 4 * s, road);
              for (const auto [x, y] :
                   {std::array{120.f, 180.f}, std::array{175.f, 145.f},
                    std::array{230.f, 205.f}, std::array{150.f, 255.f},
                    std::array{640.f, 420.f}, std::array{710.f, 465.f},
                    std::array{790.f, 425.f}, std::array{980.f, 470.f},
                    std::array{880.f, 475.f}}) {
                art::triangle(at(x - 20, y), at(x, y - 52), at(x + 20, y),
                              woods);
                afterhours::draw_rectangle(RectangleType{r.x + (x - 3) * s,
                                                         r.y + y * s, 6 * s,
                                                         14 * s},
                                           theme.secondary);
              }
              // A lake under the camp, and a compass the surveyor can trust.
              afterhours::draw_circle_v(at(950, 455), 58 * s, river);
              afterhours::draw_circle_v(at(1085, 62), 34 * s, theme.surface);
              art::triangle(at(1085, 34), at(1074, 66), at(1096, 66),
                            theme.error);
              art::triangle(at(1085, 90), at(1096, 58), at(1074, 58),
                            theme.primary);
            }));

    struct Marker {
      const char *name;
      const char *glyph;
      const char *label;
      const char *tip;
      float x, y;
      afterhours::Color fill;
      TooltipStyle style;
      bool radius_only = false;
    };
    // The styles are the point: a pill with a heavy border, a sharp paper
    // card, a borderless warning, and two that leave most fields to the
    // theme. The markers themselves all keep a 3px corner.
    const std::array<Marker, 5> markers{{
        {"map_harbour",
         "H",
         "Lowford harbour",
         "Ferries leave on the hour. The morning boat takes carts.",
         205,
         500,
         theme.accent,
         {.corner_radius = 28 * s,
          .background = theme.primary,
          .text = theme.surface,
          .border = theme.accent,
          .border_thickness = 4 * s}},
        {"map_mill",
         "M",
         "Old mill",
         "Flour, repairs, and a dry place to wait out rain.",
         535,
         365,
         theme.secondary,
         {.corner_radius = 2 * s,
          .background = theme.surface,
          .text = theme.font,
          .border = theme.secondary,
          .border_thickness = 2 * s}},
        {"map_ruin",
         "R",
         "Signal ruin",
         "Loose stone on the east stair. Mind your step.",
         830,
         290,
         theme.error,
         {.corner_radius = 10 * s,
          .background = theme.error,
          .text = theme.surface,
          .border_thickness = 0.f}},
        {"map_camp",
         "C",
         "Lakeside camp",
         "Six pitches, one pump, no fee.",
         950,
         520,
         theme.primary,
         {.corner_radius = 18 * s},
         true},
        {"map_lookout",
         "L",
         "Pine lookout",
         "Clear sight of the whole valley at dawn.",
         335,
         205,
         theme.primary,
         {.corner_radius = 14 * s,
          .background = theme.secondary,
          .border = theme.surface,
          .border_thickness = 3 * s}},
    }};

    for (int i = 0; i < static_cast<int>(markers.size()); ++i) {
      const auto &marker = markers[static_cast<size_t>(i)];
      auto config = frame.layout(marker.x, marker.y, 46, 46)
                        .with_label(marker.glyph)
                        .with_font(frame.font, pixels(21 * s))
                        .with_custom_background(marker.fill)
                        .with_custom_text_color(theme.surface)
                        .with_auto_text_color(false)
                        .with_border(theme.surface, 2 * s)
                        .with_corner_radius(3 * s)
                        .with_tooltip(marker.tip, 0.f)
                        .with_tooltip_font_size(pixels(20 * s))
                        .with_tooltip_padding(16)
                        .with_tooltip_gap(12)
                        .with_debug_name(marker.name);
      if (marker.radius_only)
        config.with_tooltip_corner_radius(*marker.style.corner_radius);
      else
        config.with_tooltip_style(marker.style);
      auto pin = button(
          context, mk(frame.root.ent(), ScreenFrame::identity(marker.name, {})),
          config);
      if (pin)
        selected = i;
      if (i == 0 && !seeded_focus) {
        // A game opens its map with the harbour picked, so the screen does
        // the same instead of waiting for a cursor that capture has not got.
        seeded_focus = true;
        context.set_focus(pin.ent().id);
      }
      frame.text(marker.label, marker.x + 56, marker.y + 8, 190, 30, 19,
                 {.name = std::string(marker.name) + "_label", .bold = true});
    }
    frame.text(std::format("Selected: {}",
                           markers[static_cast<size_t>(selected)].label),
               470, 645, 320, 30, 18,
               {.name = "map_tooltips_status", .muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(map_marker_tooltips, "System Demos",
                        "a survey map where each marker styles its own "
                        "tooltip",
                        MapMarkerTooltips)
