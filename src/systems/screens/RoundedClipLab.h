#pragma once

#include "../../external.h"
#include "../../input_mapping.h"
#include "../../theme_presets.h"
#include "../ExampleScreenRegistry.h"
#include "../shapes.h"
#include <afterhours/ah.h>
#include <array>
#include <format>
#include <string>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

#include "../../plugins/screen_kit/screen_scaffold.h"

// Rounded overflow clipping. Every backdrop is striped and every card's
// content reaches all four edges, because that is the case a rectangle
// scissor gets wrong and the one a repainted corner would have to guess
// at. The corners show the stripes that were already there.
struct RoundedClipLab : ScreenSystem<UIContext<InputAction>> {
  size_t radius_index = 1;

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto theme = Theme{};
    apply_wm_defaults(theme);
    auto frame = begin_screen(context, entity, theme,
                              ScreenOptions{.bg_name = "clip_lab_bg"});
    const float s = frame.s;
    UIStylingDefaults::get().set_grid_snapping(false);
    UIStylingDefaults::get().set_default_font("AtkinsonMock", pixels(20 * s));

    int next = 0;
    auto text = [&](const std::string &label, float x, float y, float w,
                    float h, float size, const std::string &name = "",
                    bool muted = false, bool bold = false) {
      auto config =
          frame.layout(x, y, w, h)
              .with_label(label)
              .with_font("AtkinsonMock", pixels(size * s))
              .with_custom_text_color(muted ? theme.font_muted : theme.font)
              .with_text_overflow(TextOverflow::Wrap)
              .with_ignore_pointer_events()
              .with_debug_name(name);
      if (bold)
        config.with_font_weight(afterhours::colors::FontWeight::Bold);
      return div(context, mk(frame.root.ent(), next++), config);
    };
    auto panel = [&](float x, float y, float w, float h,
                     const std::string &name) {
      return div(context, mk(frame.root.ent(), next++),
                 shapes::card(theme)
                     .with_size({pixels(w * s), pixels(h * s)})
                     .with_absolute_position(x * s, y * s)
                     .with_corner_radius(12 * s)
                     .with_ignore_pointer_events()
                     .with_debug_name(name));
    };
    auto control = [&](const std::string &label, float x, float y, float w,
                       const std::string &name, bool selected = false) {
      return button(context, mk(frame.root.ent(), next++),
                    frame.layout(x, y, w, 40)
                        .with_label(label)
                        .with_font("AtkinsonMock", pixels(17 * s))
                        .with_custom_background(selected ? theme.primary
                                                         : theme.secondary)
                        .with_corner_radius(8 * s)
                        .with_debug_name(name));
    };

    const auto stripes = [theme, s](afterhours::RectangleType r) {
      for (float x = r.x; x < r.x + r.width; x += 24 * s)
        afterhours::draw_rectangle({x, r.y, 24 * s, r.height},
                                   static_cast<int>((x - r.x) / (24 * s)) % 2
                                       ? theme.secondary
                                       : theme.primary);
    };
    const auto bands = [theme](afterhours::RectangleType r) {
      const std::array<afterhours::Color, 4> colors{
          {theme.warning, theme.success, theme.accent, theme.error}};
      for (int i = 0; i < 8; ++i)
        afterhours::draw_rectangle(
            {r.x, r.y + r.height * static_cast<float>(i) / 8, r.width,
             r.height / 8},
            colors[static_cast<size_t>(i) % colors.size()]);
    };
    auto backdrop = [&](float x, float y, float w, float h,
                        const std::string &name) {
      return div(context, mk(frame.root.ent(), next++),
                 frame.layout(x, y, w, h)
                     .with_custom_background(theme.secondary)
                     .with_ignore_pointer_events()
                     .with_on_draw_fg(stripes)
                     .with_debug_name(name));
    };
    auto card = [&](float x, float y, float w, float h, float radius,
                    const std::string &name) {
      return frame.layout(x, y, w, h)
          .with_custom_background(theme.surface)
          .with_rounded_corners(RoundedCorners().all_round())
          .with_corner_radius(radius * s)
          .with_overflow(Overflow::Hidden)
          .with_debug_name(name);
    };
    auto content = [&](afterhours::Entity &parent, float w, float h,
                       const std::string &name) {
      return div(context, mk(parent, next++),
                 frame.layout(0, 0, w, h)
                     .with_custom_background(theme.success)
                     .with_ignore_pointer_events()
                     .with_on_draw_fg(bands)
                     .with_debug_name(name));
    };
    auto child_text = [&](afterhours::Entity &parent, const std::string &label,
                          float x, float y, float w, const std::string &name) {
      return div(context, mk(parent, next++),
                 frame.layout(x, y, w, 30)
                     .with_label(label)
                     .with_font("AtkinsonMock", pixels(20 * s))
                     .with_custom_text_color(theme.darkfont)
                     .with_ignore_pointer_events()
                     .with_debug_name(name));
    };

    static constexpr std::array<float, 3> RADII{{16.f, 36.f, 56.f}};
    const float radius = RADII[radius_index];

    text("Rounded clip", 48, 20, 600, 42, 32, "clip_title", false, true);
    if (control("Next radius", 1040, 20, 192, "clip_next_radius"))
      radius_index = (radius_index + 1) % RADII.size();

    panel(48, 84, 760, 336, "clip_main_panel");
    panel(840, 84, 392, 336, "clip_nested_panel");
    text("Content to every edge", 72, 100, 500, 30, 20, "", false, true);
    text("Nested", 864, 100, 344, 30, 20, "", false, true);

    backdrop(72, 140, 712, 240, "clip_main_backdrop");
    auto main_card = div(context, mk(frame.root.ent(), next++),
                         card(168, 168, 520, 184, radius, "clip_main"));
    content(main_card.ent(), 520, 184, "clip_main_content");
    child_text(main_card.ent(), "Edge to edge", 28, 24, 300, "clip_main_label");
    text(std::format("Hidden overflow, radius {:.0f}", radius), 72, 388, 500,
         24, 16, "clip_radius_value", true);

    backdrop(864, 140, 344, 240, "clip_nested_backdrop");
    auto outer = div(context, mk(frame.root.ent(), next++),
                     card(896, 168, 280, 184, 32, "clip_outer"));
    content(outer.ent(), 280, 184, "clip_outer_content");
    auto inner = div(context, mk(outer.ent(), next++),
                     card(132, 76, 128, 92, 24, "clip_inner"));
    div(context, mk(inner.ent(), next++),
        frame.layout(0, 0, 128, 92)
            .with_custom_background(theme.font)
            .with_ignore_pointer_events()
            .with_debug_name("clip_inner_content"));
    text("A card inside a card", 864, 388, 344, 24, 16, "", true);

    const std::array<float, 3> columns{{48.f, 451.f, 854.f}};
    const std::array<const char *, 3> headings{
        {"Tab strip", "Scrolling", "No radius"}};
    for (size_t i = 0; i < columns.size(); ++i) {
      panel(columns[i], 444, 378, 228, std::format("clip_panel_{}", i));
      text(headings[i], columns[i] + 24, 460, 330, 30, 20, "", false, true);
      backdrop(columns[i] + 24, 500, 330, 116,
               std::format("clip_backdrop_{}", i));
    }

    // Top corners only, which is a tab strip sitting on its pane.
    auto strip =
        div(context, mk(frame.root.ent(), next++),
            card(96, 516, 282, 84, 28, "clip_tab_strip")
                .with_rounded_corners(
                    RoundedCorners().bottom_left(SHARP).bottom_right(SHARP)));
    content(strip.ent(), 282, 84, "clip_tab_content");

    auto scrolling = div(context, mk(frame.root.ent(), next++),
                         card(499, 508, 282, 100, 28, "clip_scrolling")
                             .with_overflow(Overflow::Auto, Axis::Y));
    content(scrolling.ent(), 282, 260, "clip_scroll_content");

    auto square = div(context, mk(frame.root.ent(), next++),
                      card(902, 508, 282, 100, 0, "clip_square"));
    content(square.ent(), 282, 100, "clip_square_content");

    text("Rounded on top, square below", 72, 630, 330, 24, 16, "", true);
    text("Auto overflow, 260 in 100", 475, 630, 330, 24, 16, "", true);
    text("The rectangle scissor", 878, 630, 330, 24, 16, "", true);
  }
};

REGISTER_EXAMPLE_SCREEN(rounded_clip_lab, "System Demos",
                        "Rounded overflow clipping: edge-to-edge content, a "
                        "nested card, a tab strip and a scroller",
                        RoundedClipLab)
