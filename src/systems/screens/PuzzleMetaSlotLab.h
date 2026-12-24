#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <array>
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// Menu rows with a name on the left and a count, best time or shortcut on
// the far edge. One widget carries both now, and the label gives up space
// first: the harbour row ellipsizes while its meta keeps the exact place
// and width the short row above it has.
struct PuzzleMetaSlotLab : ScreenSystem<UIContext<InputAction>> {
  std::string selected = "Lighthouse at dusk";
  int exports = 0;

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{
            .bg_name = "puzzle_meta_bg",
            .centered_stage = true,
            .stage_width = 1144,
            .lab_defaults = true,
        });
    const float s = frame.s;
    lab::header(frame, "Meta slot",
                "A count or shortcut on the far edge, and the label "
                "truncates before it moves.",
                {.title_name = "puzzle_meta_title"});

    const auto panel = [&](float x, float w, const std::string &title,
                           const std::string &name, int key) {
      auto result =
          div(context, mk(frame.root.ent(), key),
              frame.layout(x, 140, w, 440)
                  .with_custom_background(frame.theme.surface)
                  .with_corner_radius(12 * s)
                  .with_debug_name(name));
      frame.text(result.ent(), title, 20, 14, w - 40, 34, 25,
                 {.bold = true, .key = 90});
      return result;
    };
    const auto row = [&](afterhours::Entity &parent, int key, int index,
                         float w, const std::string &label,
                         const std::string &meta, const std::string &name,
                         bool accent = false) {
      return button(
          context, mk(parent, key),
          frame.layout(20, 64 + static_cast<float>(index) * 60, w, 52)
              .with_label(label)
              .with_font(frame.font, pixels(21 * s))
              .with_text_overflow(TextOverflow::Ellipsis)
              .with_padding(Padding{.left = pixels(16 * s),
                                    .right = pixels(16 * s)})
              .with_custom_background(frame.theme.raised_surface())
              .with_border(frame.theme.subtle_border(), 1.f)
              .with_corner_radius(8 * s)
              .with_meta(meta,
                         accent ? frame.theme.font : frame.theme.font_muted,
                         16 * s)
              .with_debug_name(name));
    };

    auto puzzles = panel(0, 740, "Your puzzles", "puzzle_meta_puzzles", 0);
    struct Entry {
      const char *label;
      const char *meta;
      const char *name;
    };
    // The first two metas match on purpose: the e2e can then say the long
    // label left its meta in the identical place, not just a similar one.
    static constexpr std::array<Entry, 6> PUZZLES{{
        {"Lighthouse at dusk", "1,000 pieces", "puzzle_meta_lighthouse"},
        {"The harbour in late autumn, with every boat still in the water and "
         "the lighthouse lit for the last ferry home",
         "1,000 pieces", "puzzle_meta_harbour"},
        {"Sunday market", "4:12 best", "puzzle_meta_market"},
        {"Hint tokens", "12 left", "puzzle_meta_hints"},
        {"Daily puzzle", "7 day streak", "puzzle_meta_daily"},
        {"Winter set", "Locked", "puzzle_meta_winter"},
    }};
    for (int i = 0; i < 6; ++i) {
      const auto &entry = PUZZLES[static_cast<size_t>(i)];
      if (row(puzzles.ent(), i, i, 700, entry.label, entry.meta, entry.name))
        selected = entry.label;
    }

    auto shortcuts =
        panel(764, 380, "Shortcuts", "puzzle_meta_shortcuts", 1);
    static constexpr std::array<Entry, 4> KEYS{{
        {"Save game", "Ctrl+S", "puzzle_meta_save"},
        {"Open puzzle", "Ctrl+O", "puzzle_meta_open"},
        {"Use a hint", "H", "puzzle_meta_hint"},
        {"Quit", "Ctrl+Q", "puzzle_meta_quit"},
    }};
    for (int i = 0; i < 4; ++i) {
      const auto &entry = KEYS[static_cast<size_t>(i)];
      if (row(shortcuts.ent(), i, i, 340, entry.label, entry.meta,
              entry.name, true))
        selected = entry.label;
    }
    // Content-sized, so both halves measure their text and the button fits
    // label, gap and meta exactly rather than expanding into nothing.
    if (button(context, mk(shortcuts.ent(), 9),
               frame.layout(20, 340, 200, 52)
                   .with_size(ComponentSize{children(), pixels(52 * s)})
                   .with_label("Export")
                   .with_font(frame.font, pixels(21 * s))
                   .with_padding(Padding{.left = pixels(16 * s),
                                         .right = pixels(16 * s)})
                   .with_background(Theme::Usage::Primary)
                   .with_corner_radius(8 * s)
                   .with_meta("12 MB", frame.theme.font, 20 * s)
                   .with_debug_name("puzzle_meta_export")))
      ++exports;

    frame.text(std::format("Selected: {}   ·   Exports: {}", selected,
                           exports),
               0, 604, 1144, 32, 21, {.name = "puzzle_meta_readout"});
    lab::status(frame,
                "Clicking a meta still clicks its row, and Export sizes "
                "itself to both halves.",
                0, 648, 1144, "puzzle_meta_status", 18);
  }
};

REGISTER_EXAMPLE_SCREEN(puzzle_meta_slot_lab, "System Demos",
                        "right-aligned counts, best times and shortcuts, "
                        "with the long label truncating first",
                        PuzzleMetaSlotLab)
