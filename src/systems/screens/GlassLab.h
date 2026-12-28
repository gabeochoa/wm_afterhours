#pragma once

#include "../ExampleScreenRegistry.h"
#include "../shapes.h"
#include <array>
#include <format>
#include <string>
#include <tuple>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

#include "../../plugins/screen_kit/screen_scaffold.h"

struct GlassLab : ScreenSystem<UIContext<InputAction>> {
  int radius = 24;

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto theme = Theme{};
    apply_wm_defaults(theme);
    auto frame = begin_screen(context, entity, theme,
                              ScreenOptions{.bg_name = "glass_lab_bg"});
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

    const auto scene = [theme, s](afterhours::RectangleType r) {
      afterhours::draw_rectangle(r, theme.secondary);
      afterhours::draw_rectangle(
          {r.x + r.width * .58f, r.y, r.width * .42f, r.height}, theme.font);
      for (const auto &[x, y, radius, color] : std::array{
               std::tuple{150.f, 70.f, 86.f, theme.warning},
               std::tuple{360.f, 250.f, 110.f, theme.success},
               std::tuple{620.f, 60.f, 72.f, theme.error},
               std::tuple{750.f, 260.f, 96.f, theme.primary}})
        afterhours::draw_circle_v({r.x + x * s, r.y + y * s}, radius * s, color);
      for (int i = 0; i < 12; ++i)
        afterhours::draw_rectangle({r.x + static_cast<float>(i) * 28 * s,
                                    r.y + r.height - 44 * s, 14 * s, 44 * s},
                                   theme.accent);
    };
    const auto edge = [theme, s](afterhours::RectangleType r) {
      afterhours::draw_rectangle(r, theme.background);
      afterhours::draw_rectangle(
          {r.x + r.width / 2, r.y, r.width / 2, r.height}, theme.font);
      afterhours::draw_circle_v({r.x + 70 * s, r.y + r.height - 18 * s}, 42 * s,
                                theme.error);
      afterhours::draw_circle_v({r.x + r.width - 60 * s, r.y + 16 * s}, 36 * s,
                                theme.success);
    };
    auto backdrop = [&](float x, float y, float w, float h, bool main,
                        const std::string &name) {
      return div(context, mk(frame.root.ent(), next++),
                 frame.layout(x, y, w, h)
                     .with_custom_background(theme.secondary)
                     .with_ignore_pointer_events()
                     .with_on_draw_fg(
                         [main, scene, edge](afterhours::RectangleType r) {
                           afterhours::begin_scissor_mode(
                               static_cast<int>(r.x), static_cast<int>(r.y),
                               static_cast<int>(r.width),
                               static_cast<int>(r.height));
                           if (main)
                             scene(r);
                           else
                             edge(r);
                           afterhours::end_scissor_mode();
                         })
                     .with_debug_name(name));
    };
    auto glass = [&](float x, float y, float w, float h, float blur,
                     float saturation, const std::string &name) {
      return frame.layout(x, y, w, h)
          .with_transparent_bg()
          .with_border(afterhours::colors::set_opacity(theme.font, 190), 2 * s)
          .with_rounded_corners(RoundedCorners().all_round())
          .with_corner_radius(28 * s)
          .with_backdrop_blur(blur * s,
                              afterhours::colors::set_opacity(theme.font, 26),
                              saturation)
          .with_debug_name(name);
    };
    auto child_text = [&](afterhours::Entity &parent, const std::string &label,
                          float x, float y, float w, float size,
                          const std::string &name) {
      return div(context, mk(parent, next++),
                 frame.layout(x, y, w, 32)
                     .with_label(label)
                     .with_font("AtkinsonMock", pixels(size * s))
                     .with_custom_text_color(theme.font)
                     .with_ignore_pointer_events()
                     .with_debug_name(name));
    };

    const auto place = [&](auto config) {
      return div(context, mk(frame.root.ent(), next++), config);
    };
    text("Glass", 48, 20, 600, 42, 32, "glass_title", false, true);

    panel(48, 84, 880, 360, "glass_main_panel");
    panel(952, 84, 280, 360, "glass_control_panel");
    text("Radius", 976, 100, 232, 30, 20, "", false, true);

    backdrop(72, 108, 832, 312, true, "glass_backdrop");
    text("BACKDROP", 96, 330, 560, 72, 64, "glass_backdrop_type", false, true);
    auto composer = place(glass(168, 164, 640, 200, static_cast<float>(radius),
                              1.25f, "glass_composer"));
    child_text(composer.ent(), "Composer", 32, 28, 300, 24, "glass_heading");
    div(context, mk(composer.ent(), next++),
        frame.layout(32, 84, 452, 56)
            .with_custom_background(theme.surface)
            .with_corner_radius(28 * s)
            .with_ignore_pointer_events()
            .with_debug_name("glass_input"));
    child_text(composer.ent(), "Ask for anything", 60, 97, 360, 19,
               "glass_input_label");
    div(context, mk(composer.ent(), next++),
        frame.layout(504, 84, 104, 56)
            .with_custom_background(theme.primary)
            .with_corner_radius(28 * s)
            .with_label("Send")
            .with_font("AtkinsonMock", pixels(18 * s))
            .with_custom_text_color(theme.font)
            .with_alignment(TextAlignment::Center)
            .with_ignore_pointer_events()
            .with_debug_name("glass_send"));
    child_text(composer.ent(), "Content over glass stays sharp", 32, 158, 460,
               16, "glass_note");

    const std::array<int, 4> radii{{1, 12, 24, 40}};
    for (size_t i = 0; i < radii.size(); ++i)
      if (control(std::format("{}", radii[i]), 976,
                  146 + static_cast<float>(i) * 52, 232,
                  std::format("glass_radius_{}", radii[i]), radius == radii[i]))
        radius = radii[i];
    text(std::format("Radius {}, saturation 1.25", radius), 976, 372, 232, 48,
         16, "glass_radius_value", true);

    struct Specimen { const char *heading, *name; float blur, saturation; };
    const std::array<Specimen, 3> specimens{{{"Radius 12", "glass_small", 12, 1.2f},
        {"Radius 40", "glass_large", 40, 1.2f},
        {"Saturation 0", "glass_grey", 24, 0}}};
    for (size_t i = 0; i < specimens.size(); ++i) {
      const float x = 48 + i * 403.f;
      panel(x, 468, 378, 204, std::format("glass_panel_{}", i));
      text(specimens[i].heading, x + 24, 484, 330, 30, 20, "", false, true);
      backdrop(x + 24, 524, 330, 104, false, std::format("glass_edge_{}", i));
      place(glass(x + 88, 538, 202, 76, specimens[i].blur,
                  specimens[i].saturation, specimens[i].name));
    }
  }
};

REGISTER_EXAMPLE_SCREEN(glass_lab, "System Demos",
                        "with_backdrop_blur: a glass composer over live "
                        "widgets, radius 1 to 40, and saturation",
                        GlassLab)
