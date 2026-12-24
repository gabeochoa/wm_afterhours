#pragma once

#include "../ExampleScreenRegistry.h"
#include "../shapes.h"
#include <afterhours/src/plugins/ui/categorical_chart.h>
#include <limits>
#include <memory>
#include <string>
#include <utility>
#include <vector>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

#include "../../plugins/screen_kit/screen_scaffold.h"

struct CategoricalChartLab : ScreenSystem<UIContext<InputAction>> {
  bool busy = true;

  void reset() { busy = true; }

  using Data = std::shared_ptr<const CategoricalChartData>;
  static Data week(std::vector<CategoricalSeries> series) {
    return std::make_shared<const CategoricalChartData>(CategoricalChartData{
        {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"}, std::move(series)});
  }
  static Data week_bars(bool busy) {
    static const auto busy_data = week({{.name = "Walk-ins", .values = {38, 44, 41, 52, 58, 66, 47}},
             {.name = "Online", .values = {24, 31, 36, 33, 45, 52, 39}},
             {.name = "Phone", .values = {12, 15, 11, 18, 16, 21, 14}}});
    static const auto quiet_data =
        week({{.name = "Walk-ins", .values = {17, 20, 19, 24, 29, 34, 22}},
             {.name = "Online", .values = {13, 15, 18, 16, 22, 26, 18}},
             {.name = "Phone", .values = {6, 8, 5, 9, 8, 11, 7}}});
    return busy ? busy_data : quiet_data;
  }

  static Data week_lines(bool busy) {
    constexpr double missing = std::numeric_limits<double>::quiet_NaN();
    static const auto busy_data = week({{.name = "Morning", .values = {18, 22, 20, 26, 30, 34, 27}},
             {.name = "Afternoon",
              .values = {26, 24, 31, missing, 36, 38, 32},
              .dash = std::pair{12.f, 7.f}},
             {.name = "Evening",
              .values = {12, 16, 14, 20, 24, 29, 21},
              .dash = std::pair{2.f, 7.f}}});
    static const auto quiet_data =
        week({{.name = "Morning", .values = {9, 11, 10, 13, 15, 18, 14}},
             {.name = "Afternoon",
              .values = {13, 12, 16, missing, 19, 21, 17},
              .dash = std::pair{12.f, 7.f}},
             {.name = "Evening",
              .values = {6, 8, 7, 10, 13, 15, 11},
              .dash = std::pair{2.f, 7.f}}});
    return busy ? busy_data : quiet_data;
  }

  static Data months() {
    static const auto data = std::make_shared<const CategoricalChartData>(
        CategoricalChartData{
            {"January", "February", "March", "April", "May", "June", "July",
             "August", "September", "October", "November", "December"},
            {{.name = "Orders",
              .values = {62, 58, 74, 81, 79, 92, 104, 98, 88, 95, 108,
                         116}}}});
    return data;
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto theme = Theme{};
    apply_wm_defaults(theme);
    auto frame = begin_screen(
        context, entity, theme,
        ScreenOptions{.bg_name = "categorical_chart_bg"});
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

    text(0, "Categorical chart", 48, 20, 700, 42, 32,
         "categorical_chart_title", false, true);
    if (button(context, mk(frame.root.ent(), 1),
               frame.layout(1024, 20, 208, 40)
                   .with_label(busy ? "Show quiet week" : "Show busy week")
                   .with_font("AtkinsonMock", pixels(17 * s))
                   .with_background(Theme::Usage::Secondary)
                   .with_corner_radius(8 * s)
                   .with_debug_name("categorical_chart_week")))
      busy = !busy;

    panel(2, 48, 80, 768, 304, "categorical_bars_panel");
    panel(3, 840, 80, 392, 304, "categorical_narrow_panel");
    panel(4, 48, 408, 1184, 288, "categorical_lines_panel");
    text(10, "Grouped bars", 72, 96, 400, 30, 20, "", false, true);
    text(11, "Narrow axis", 864, 96, 220, 30, 20, "", false, true);
    text(12, "12 months", 1096, 100, 112, 24, 16, "", true);
    text(13, "Dashed lines / Thursday afternoon missing", 72, 424, 700, 30,
         20, "", false, true);

    // Axis uses the active font; another screen may have changed it.
    auto *fonts = afterhours::EntityHelper::get_singleton_cmp<FontManager>();
    const std::string previous_font =
        fonts ? fonts->active_font : std::string{};
    if (fonts)
      fonts->set_active("AtkinsonMock");

    const auto chart = [&](int id, Data data, CategoricalChartOptions options,
                           float x, float y, float w, float h,
                           const char *name) {
      options.label_color = theme.font_muted;
      categorical_chart(context, mk(frame.root.ent(), id), data, options,
                        frame.layout(x, y, w, h)
                            .with_ignore_pointer_events()
                            .with_debug_name(name));
    };
    chart(20, week_bars(busy),
          {.mark = CategoricalMark::Bar,
           .label_font_size = 17 * s,
           .y_domain = std::pair{0., 80.}},
          72, 132, 720, 236, "categorical_bars");
    chart(21, months(),
          {.mark = CategoricalMark::Bar,
           .label_font_size = 15 * s,
           .show_legend = false,
           .max_axis_labels = 12,
           .y_domain = std::pair{0., 120.}},
          864, 132, 344, 236, "categorical_narrow");
    chart(22, week_lines(busy),
          {.mark = CategoricalMark::Line,
           .label_font_size = 17 * s,
           .stroke_width = 3 * s,
           .y_domain = std::pair{8., 40.}},
          72, 460, 1136, 220, "categorical_lines");

    if (fonts)
      fonts->set_active(previous_font);
  }
};

REGISTER_EXAMPLE_SCREEN(categorical_chart_lab, "System Demos",
                        "grouped bars and dashed lines over categories",
                        CategoricalChartLab)
