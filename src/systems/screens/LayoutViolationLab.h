#pragma once

#include "../../plugins/screen_kit/screen_scaffold.h"
#include "../ExampleScreenRegistry.h"
#include "../shapes.h"
#include <cmath>
#include <string>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

struct LayoutViolationLab : ScreenSystem<UIContext<InputAction>> {
  bool show = true;

  void reset() { show = true; }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto theme = Theme{};
    apply_wm_defaults(theme);
    theme.show_layout_violations = show;
    auto frame = begin_screen(
        context, entity, theme,
        ScreenOptions{.bg_name = "layout_violation_bg"});
    const float s = frame.s;
    UIStylingDefaults::get().set_grid_snapping(false);
    UIStylingDefaults::get().set_default_font("AtkinsonMock", pixels(20 * s));

    auto text = [&](int id, const std::string &label, float x, float y,
                    float w, float h, float size,
                    const std::string &name = "", bool muted = false,
                    bool bold = false) {
      auto config = frame.layout(x, y, w, h)
                        .with_label(label)
                        .with_font("AtkinsonMock", pixels(size * s))
                        .with_custom_text_color(muted ? theme.font_muted
                                                      : theme.font)
                        .with_text_overflow(TextOverflow::Wrap)
                        .with_ignore_pointer_events()
                        .with_debug_name(name);
      if (bold)
        config.with_font_weight(afterhours::colors::FontWeight::Bold);
      return div(context, mk(frame.root.ent(), id), config);
    };
    auto panel = [&](int id, float x, float y, float w, float h,
                     const std::string &name) {
      return div(context, mk(frame.root.ent(), id),
                 shapes::card(theme)
                     .with_size({pixels(w * s), pixels(h * s)})
                     .with_absolute_position(x * s, y * s)
                     .with_corner_radius(12 * s)
                     .with_ignore_pointer_events()
                     .with_debug_name(name));
    };
    auto container = [&](float x, float y, float w, float h,
                         const std::string &name) {
      return frame.layout(x, y, w, h)
          .with_custom_background(theme.background)
          .with_border(theme.control_border(), 1.f)
          .with_corner_radius(0)
          .with_debug_name(name);
    };
    auto block = [&](float w, float h, const std::string &label,
                     afterhours::Color fill, const std::string &name = "") {
      return ComponentConfig{}
          .with_size({pixels(w * s), pixels(h * s)})
          .with_label(label)
          .with_font("AtkinsonMock", pixels(18 * s))
          .with_custom_text_color(theme.font)
          .with_text_inset(12 * s, 0)
          .with_custom_background(fill)
          .with_corner_radius(0)
          .with_skip_grid_snap()
          .with_ignore_pointer_events()
          .with_debug_name(name);
    };
    const auto px = [](float value) { return std::lround(value); };
    const auto violation = [](const ElementResult &child) {
      return child.ent().get<UIComponent>().layout_violation;
    };

    const auto host = [&](int id, auto config) {
      return div(context, mk(frame.root.ent(), id), config);
    };
    text(0, "Layout violations", 48, 20, 700, 42, 32,
         "layout_violation_title", false, true);
    if (button(context, mk(frame.root.ent(), 1),
               frame.layout(1056, 20, 176, 40)
                   .with_label(show ? "Stripes: on" : "Stripes: off")
                   .with_font("AtkinsonMock", pixels(17 * s))
                   .with_background(Theme::Usage::Secondary)
                   .with_corner_radius(8 * s)
                   .with_debug_name("layout_violation_toggle")))
      show = !show;

    panel(2, 48, 80, 760, 284, "layout_violation_find_panel");
    panel(3, 832, 80, 400, 284, "layout_violation_axes_panel");
    panel(4, 48, 388, 384, 308, "layout_violation_wrap_panel");
    panel(5, 448, 388, 384, 308, "layout_violation_padding_panel");
    panel(6, 848, 388, 384, 308, "layout_violation_scroll_panel");
    text(10, "Find bar", 72, 96, 400, 30, 20, "", false, true);
    text(11, "Both axes", 856, 96, 300, 30, 20, "", false, true);
    text(12, "Wrapped", 72, 404, 300, 30, 20, "", false, true);
    text(13, "Padding", 472, 404, 300, 30, 20, "", false, true);
    text(14, "Scroll view", 872, 404, 300, 30, 20, "", false, true);

    const auto find_bar = [&](int id, float y, float field_w, const char *name,
                              const char *field_name, const char *close_name) {
      auto bar = host(id, container(72, y, 600, 56, name)
                              .with_flex_direction(FlexDirection::Row)
                              .with_no_wrap()
                              .with_ignore_pointer_events());
      div(context, mk(bar.ent(), 0),
          block(field_w, 56, "Find in document", theme.secondary, field_name));
      return div(context, mk(bar.ent(), 1),
                 block(84, 56, "Close", theme.primary, close_name));
    };
    auto close = find_bar(20, 140, 564, "layout_violation_bar",
                          "layout_violation_field", "layout_violation_close");
    text(40,
         fmt::format("{} px past the right edge", px(violation(close).past_right)),
         72, 206, 500, 24, 16, "layout_violation_bar_readout", true);
    find_bar(21, 248, 516, "layout_violation_fixed", "",
             "layout_violation_fixed_close");
    text(41, "Same bar, field narrowed to fit / no stripe", 72, 314, 560, 24,
         16, "", true);

    auto axes = host(22, container(872, 152, 220, 148, "layout_violation_axes")
                        .with_flex_direction(FlexDirection::Column)
                        .with_no_wrap()
                        .with_ignore_pointer_events());
    div(context, mk(axes.ent(), 0),
        block(220, 76, "Header", theme.secondary));
    auto body = div(context, mk(axes.ent(), 1),
                    block(292, 108, "Body", theme.primary,
                          "layout_violation_axes_body"));
    text(42,
         fmt::format("{} px right / {} px bottom",
                     px(violation(body).past_right),
                     px(violation(body).past_bottom)),
         856, 124, 352, 24, 16, "layout_violation_axes_readout", true);

    auto wrapping = host(30, container(80, 456, 300, 176, "layout_violation_wrap")
                            .with_flex_direction(FlexDirection::Row)
                            .with_wrap()
                            .with_ignore_pointer_events());
    div(context, mk(wrapping.ent(), 0),
        block(224, 64, "First", theme.secondary));
    div(context, mk(wrapping.ent(), 1),
        block(152, 64, "Second", theme.primary, "layout_violation_wrapped")
            .with_debug_wrap());
    text(43, "Second wrapped / red leading edge", 72, 648, 336, 24, 16, "",
         true);

    auto padded = div(
        context, mk(frame.root.ent(), 31),
        container(480, 456, 300, 176, "layout_violation_padded")
            .with_flex_direction(FlexDirection::Row)
            .with_no_wrap()
            .with_padding(Padding::all(pixels(24 * s)))
            .with_ignore_pointer_events());
    auto wide = div(context, mk(padded.ent(), 0),
                    block(296, 96, "Wide child", theme.primary,
                          "layout_violation_wide"));
    text(44,
         fmt::format("{} px past the content box", px(violation(wide).past_right)),
         472, 648, 336, 24, 16, "layout_violation_padding_readout", true);

    auto view = host(32, container(880, 456, 300, 176, "layout_violation_scroll")
                        .with_overflow(Overflow::Scroll, Axis::Y));
    auto rows = div(context, mk(view.ent(), 0),
                    ComponentConfig{}
                        .with_size({pixels(300 * s), pixels(264 * s)})
                        .with_flex_direction(FlexDirection::Column)
                        .with_no_wrap()
                        .with_background(Theme::Usage::None)
                        .with_corner_radius(0)
                        .with_skip_grid_snap()
                        .with_debug_name("layout_violation_rows"));
    for (int i = 0; i < 6; ++i)
      div(context, mk(rows.ent(), i),
          block(300, 44, fmt::format("Row {}", i + 1),
                i % 2 ? theme.surface : theme.secondary));
    text(45, "Taller than its view / no stripe", 872, 648, 336, 24, 16, "",
         true);
  }
};

REGISTER_EXAMPLE_SCREEN(layout_violation_lab, "System Demos",
                        "layout violations painted where they happen",
                        LayoutViolationLab)
