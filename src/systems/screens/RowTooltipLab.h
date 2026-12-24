#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/plugins/ui/tooltip.h>
#include <array>
#include <format>
#include <string>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// Changed files where the tooltip lives on the row and the path that
// ellipsized is a child. Fitting rows stay quiet on their own.
struct RowTooltipLab : ScreenSystem<UIContext<InputAction>> {
  int selected = 1;
  bool seeded_focus = false;
  std::string status = "tooltip.h selected";

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(context, entity, theme_presets::sage_natural(),
                              ScreenOptions{.bg_name = "row_tooltip_bg",
                                            .centered_stage = true,
                                            .stage_width = 1144,
                                            .lab_defaults = true});
    const float s = frame.s;
    const auto &theme = frame.theme;
    lab::header(frame, "Row tooltips",
                "A full path only when the row could not show it.",
                {.title_name = "row_tooltip_title"});

    frame.panel(0, 140, 720, 540, "row_tooltip_files");
    frame.text("Changed files", 20, 160, 340, 32, 24, {.bold = true});
    frame.text("5 files", 600, 166, 100, 26, 17,
               {.muted = true, .alignment = TextAlignment::Right});

    struct Row {
      const char *name;
      const char *path;
      const char *tip;
      const char *counts;
      bool explicit_label;
    };
    static constexpr std::array<Row, 5> ROWS{{
        {"row_tooltip_context", "src/plugins/ui/context.h",
         "src/plugins/ui/context.h", "+273  -2", false},
        {"row_tooltip_long",
         "src/plugins/ui/really/quite/long/parent/path/tooltip.h",
         "src/plugins/ui/really/quite/long/parent/path/tooltip.h", "+31  -6",
         false},
        {"row_tooltip_commit",
         "tests/really/quite/long/parent/path/tooltip_row_pixel_test.cpp",
         "fea9b9f · tests/really/quite/long/parent/path/"
         "tooltip_row_pixel_test.cpp",
         "+134", true},
        {"row_tooltip_systems", "src/plugins/ui/systems.h",
         "src/plugins/ui/systems.h", "+9", false},
        {"row_tooltip_menu", "src/plugins/ui/menu.h", "src/plugins/ui/menu.h",
         "+40  -8", false},
    }};
    for (size_t i = 0; i < ROWS.size(); ++i) {
      const float y = 214 + static_cast<float>(i) * 76;
      const bool active = selected == static_cast<int>(i);
      auto row =
          button(context, mk(frame.root.ent(), 100 + static_cast<int>(i)),
                 frame.layout(18, y, 684, 62)
                     .with_custom_background(
                         active ? afterhours::colors::mix(theme.surface,
                                                          theme.primary, 0.24f)
                                : afterhours::colors::mix(
                                      theme.surface, theme.background, 0.35f))
                     .with_corner_radius(8 * s)
                     .with_tooltip(ROWS[i].tip, 0.15f)
                     .with_tooltip_font_size(pixels(15 * s))
                     .with_tooltip_padding(12)
                     .with_debug_name(ROWS[i].name));
      auto label =
          div(context, mk(row.ent(), 0),
              frame.layout(18, 17, 340, 30)
                  .with_label(ROWS[i].path)
                  .with_font(frame.font, pixels(19 * s))
                  .with_custom_text_color(theme.font)
                  .with_text_inset(0.f)
                  .with_alignment(TextAlignment::Left)
                  .with_text_overflow(TextOverflow::Ellipsis)
                  .with_ignore_pointer_events()
                  .with_debug_name(std::format("{}_label", ROWS[i].name)));
      // The hash row's tooltip is not its label, so it has to say which
      // label decides.
      if (ROWS[i].explicit_label)
        set_tooltip_label(row.ent(), label.id());
      div(context, mk(row.ent(), 1),
          frame.layout(570, 18, 96, 28)
              .with_label(ROWS[i].counts)
              .with_font(frame.font, pixels(17 * s))
              .with_custom_text_color(theme.primary)
              .with_alignment(TextAlignment::Right)
              .with_ignore_pointer_events());
      if (row) {
        selected = static_cast<int>(i);
        status = std::format("{} selected", ROWS[i].path);
      }
      if (!seeded_focus && i == 1) {
        // Keyboard focus shows the tooltip without a pointer, which is
        // also how a baseline can hold one.
        context.set_focus(row.id());
        seeded_focus = true;
      }
    }

    frame.panel(744, 140, 400, 540, "row_tooltip_inspector");
    frame.text("Tooltip", 768, 160, 340, 32, 24, {.bold = true});
    const auto *tip =
        afterhours::EntityHelper::get_singleton_cmp<TooltipState>();
    const bool showing = tip != nullptr && tip->is_showing();
    frame.text(showing ? "Tooltip showing" : "Tooltip hidden", 768, 216, 350,
               34, 26,
               {.name = "row_tooltip_state",
                .bold = true,
                .color = showing ? theme.primary : theme.font_muted});
    frame.text("Hover or focus a row.", 768, 268, 350, 28, 18, {.muted = true});
    static constexpr std::array<std::array<const char *, 2>, 3> LEGEND{{
        {"Long path", "full path below the row"},
        {"Path that fits", "nothing to add"},
        {"Hash and path", "the label you named decides"},
    }};
    for (size_t i = 0; i < LEGEND.size(); ++i) {
      const float y = 336 + static_cast<float>(i) * 72;
      frame.text(LEGEND[i][0], 768, y, 350, 28, 20,
                 {.bold = true, .key = 300 + static_cast<int>(i)});
      frame.text(LEGEND[i][1], 768, y + 30, 350, 26, 17,
                 {.muted = true, .key = 400 + static_cast<int>(i)});
    }
    frame.text(status, 768, 590, 352, 64, 17,
               {.name = "row_tooltip_status", .muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(row_tooltip_lab, "System Demos",
                        "row tooltips follow the label that ellipsized",
                        RowTooltipLab)
