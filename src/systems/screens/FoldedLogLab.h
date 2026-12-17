#pragma once

#include "../../external.h"
#include "../../input_mapping.h"
#include "../../plugins/screen_kit/screen_scaffold.h"
#include "../../theme_presets.h"
#include "../ExampleScreenRegistry.h"
#include <afterhours/ah.h>
#include <afterhours/src/plugins/ui/folded_range.h>
#include <optional>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

struct FoldedLogLab : ScreenSystem<UIContext<InputAction>> {
  static constexpr size_t count = 10000;
  static FoldedRows condensed() {
    // Overlapping runs merge; the two failed checks remain addressable.
    return {count, {{3, 5000}, {4900, 7999}, {8002, 9997}}};
  }
  FoldedRows rows = condensed();
  size_t selected = 7999;

  void for_each_with(afterhours::Entity &entity, UIContext<InputAction> &ctx,
                     float) override {
    Theme theme{};
    apply_wm_defaults(theme);
    auto frame = begin_screen(ctx, entity, theme);
    auto &root = frame.root.ent();
    const float s = frame.s;
    auto control = [&](int id, int x, const char *label, const char *name) {
      return button(ctx, mk(root, id), frame.layout(x, 40, 190, 48)
          .with_label(label).with_font("AtkinsonMock", pixels(21 * s))
          .with_background(Theme::Usage::Secondary).with_debug_name(name));
    };
    div(ctx, mk(root, 1), frame.layout(56, 36, 480, 56)
        .with_label("Nightly checks").with_font("AtkinsonMockBold", pixels(36 * s)));
    bool jump = false;
    if (control(2, 616, "Collapse passes", "log_collapse")) {
      rows = condensed();
      jump = true;
    }
    if (control(3, 824, "Expand all", "log_expand")) {
      rows.unfold_all();
      jump = true;
    }
    if (control(4, 1032, "Next failure", "log_next")) {
      selected = selected == 7999 ? 8001 : 7999;
      jump = true;
    }
    std::optional<size_t> expand;
    auto list = virtual_list(ctx, mk(root, 5), rows.visible_count(), 44.f,
        [&](size_t index, afterhours::Entity &row) {
          const auto fold = rows.fold_at(index);
          const auto model = rows.model_index(index);
          const bool failed = model == 7999 || model == 8001;
          auto config = ComponentConfig{}.with_size({percent(1.f), pixels(44)})
              .with_corner_radius(0).with_font("AtkinsonMock", pixels(21 * s))
              .with_alignment(TextAlignment::Left).with_text_inset(16 * s, 0)
              .with_debug_name(fmt::format("check_{}", model + 1));
          if (fold.size()) {
            if (button(ctx, mk(row, 1), config.with_background(Theme::Usage::Secondary)
                .with_label(fmt::format("Show {} passing checks   /   {} to {}",
                                        fold.size(), fold.begin + 1, fold.end))))
              expand = index;
            return;
          }
          div(ctx, mk(row, 2), config.with_label(fmt::format(
              "{:05}       {:6}       {}", model + 1, failed ? "FAIL" : "PASS",
              failed ? "Frame budget exceeded" : "Frame within budget"))
              .with_background(model == selected ? Theme::Usage::Primary : Theme::Usage::Surface)
              .with_custom_text_color(failed ? theme.font : theme.font_muted));
        }, frame.layout(56, 120, 1166, 484).with_debug_name("log_list"));
    if (jump) scroll_to_item(list.ent(), rows.visible_index(selected));
    div(ctx, mk(root, 6), frame.layout(56, 624, 1166, 48)
        .with_font("AtkinsonMock", pixels(22 * s)).with_debug_name("log_summary")
        .with_label(fmt::format("{} rows   /   {} checks      Selected failure: {}",
                                rows.visible_count(), count, selected + 1)));
    // Keep the index map stable until the list finishes building this frame.
    if (expand) rows.unfold_visible(*expand);
  }
};

REGISTER_EXAMPLE_SCREEN(folded_log_lab, "Stress Tests",
                        "Folded rows, virtual scrolling and failure navigation", FoldedLogLab)
