#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/plugins/ui/menu.h>
#include <array>
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// A Format menu over a selection that disagrees with itself. Bold holds
// throughout, italic holds in one paragraph of three and underline
// nowhere, so one real menu has to say yes, partly and no in the same
// column -- with the alignment radios underneath. Choosing the dash is
// how the selection starts agreeing, so it comes back as a check.
struct MixedMenuMarkLab : ScreenSystem<UIContext<InputAction>> {
  enum class Italic { None, Mixed, All };

  // Open by default through the menu's own state: it takes focus on the
  // first frame and keeps it, so the baseline is a frame an interactive
  // run reaches. Escape, an outside press and choosing a row all close
  // it from here.
  bool menu_open = true;
  bool bold = true;
  Italic italic = Italic::Mixed;
  bool underline = false;
  int alignment = 0;
  std::string status =
      "Three paragraphs selected: bold throughout, italic in one, "
      "underlined nowhere.";

  std::vector<MenuItem> format_items() const {
    return {
        MenuItem::check("Bold", bold, "Cmd+B"),
        italic == Italic::Mixed
            ? MenuItem::mixed("Italic", "Cmd+I")
            : MenuItem::check("Italic", italic == Italic::All, "Cmd+I"),
        MenuItem::check("Underline", underline, "Cmd+U"),
        MenuItem::sep(),
        MenuItem::radio("Align left", alignment == 0),
        MenuItem::radio("Align centre", alignment == 1),
        MenuItem::radio("Align right", alignment == 2),
    };
  }

  void apply(int picked) {
    if (picked == 0) {
      bold = !bold;
      status = bold ? "Bold throughout again."
                    : "Bold removed from the selection.";
    } else if (picked == 1) {
      // A mixed row stays choosable because choosing it is the point:
      // the first press makes the whole selection italic.
      italic = italic == Italic::All ? Italic::None : Italic::All;
      status = italic == Italic::All
                   ? "Italic throughout now, so the dash becomes a check."
                   : "Italic removed from the selection.";
    } else if (picked == 2) {
      underline = !underline;
      status = underline ? "Underlined throughout."
                         : "Underline removed from the selection.";
    } else if (picked >= 4 && picked <= 6) {
      alignment = picked - 4;
      static constexpr std::array NAMES{"left", "centre", "right"};
      status = std::string("The selection aligns ") +
               NAMES[static_cast<size_t>(alignment)] + ".";
    }
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(context, entity, Theme{},
                              ScreenOptions{.bg_name = "mixed_menu_bg",
                                            .centered_stage = true,
                                            .stage_width = 1144,
                                            .lab_defaults = true});
    const float s = frame.s;
    const auto &theme = frame.theme;
    lab::header(frame, "A menu with a third answer",
                "The selection is bold everywhere and italic in part, so "
                "Format says so with a dash.",
                {.title_name = "mixed_menu_title"});

    div(context, mk(frame.root.ent()),
        frame.layout(0, 140, 1144, 540)
            .with_custom_background(theme.surface)
            .with_corner_radius(12 * s)
            .with_debug_name("mixed_menu_window"));
    bool reopen = false;
    if (frame.button("Format", 20, 158, 150,
                     {.name = "mixed_menu_format", .height = 44})) {
      menu_open = true;
      reopen = true;
    }
    frame.text("winter-ferry.md", 192, 166, 300, 28, 18,
               {.name = "mixed_menu_file", .muted = true});

    // The page, with the selection washed in. Its alignment and weight
    // are the state the menu reports, so choosing a row visibly changes
    // the document and not just a readout.
    div(context, mk(frame.root.ent()),
        frame.layout(476, 224, 644, 428)
            .with_custom_background(theme.background)
            .with_border(theme.control_border(), 1.f)
            .with_corner_radius(8 * s)
            .with_debug_name("mixed_menu_page"));
    frame.text("The winter ferry", 508, 248, 580, 36, 26,
               {.name = "mixed_menu_heading", .bold = true});
    frame.text("The clinic boat came Tuesdays, weather permitting, "
               "which it rarely did.",
               508, 296, 580, 52, 19, {.muted = true});
    div(context, mk(frame.root.ent()),
        frame.layout(496, 360, 604, 216)
            .with_custom_background(theme.selection)
            .with_corner_radius(6 * s)
            .with_ignore_pointer_events()
            .with_debug_name("mixed_menu_selection"));
    static constexpr std::array PARAGRAPHS{
        "Mara could name the families who timed their lives to that "
        "crossing.",
        "Tomorrow she would argue for the winter ferry at the town "
        "meeting.",
        "Tonight she wrote the argument down while it still sounded "
        "simple.",
    };
    const auto align = alignment == 1   ? TextAlignment::Center
                       : alignment == 2 ? TextAlignment::Right
                                        : TextAlignment::Left;
    for (size_t i = 0; i < PARAGRAPHS.size(); ++i)
      frame.text(PARAGRAPHS[i], 508,
                 374 + static_cast<float>(i) * 68, 580, 58, 20,
                 {.name = std::format("mixed_menu_paragraph_{}", i),
                  .bold = bold,
                  .alignment = align,
                  .key = static_cast<int>(i)});
    frame.text("The tide turned, and every boat in the basin swung with it.",
               508, 594, 580, 28, 19, {.muted = true});

    frame.text(status, 20, 570, 420, 60, 18,
               {.name = "mixed_menu_status", .muted = true});

    const auto items = format_items();
    auto pair = mk(frame.root.ent());
    auto &holder = deref(pair).first;
    if (reopen && holder.has<HasMenuState>())
      holder.get<HasMenuState>().was_open_last_frame = false;
    const Vector2Type at{(frame.origin_x + 20) * s,
                         (frame.origin_y + 214) * s};
    apply(context_menu(
        context, pair, items, at, menu_open,
        ComponentConfig{}
            .with_size({pixels(420 * s), pixels(52 * s)})
            .with_font(frame.font, pixels(20 * s))
            .with_custom_text_color(theme.font)
            .with_custom_background(theme.surface)
            .with_custom_hover_bg(afterhours::colors::lighten(
                theme.surface, 0.10f))
            .with_alignment(TextAlignment::Left)
            .with_border(
                afterhours::colors::opacity_pct(theme.font, 0.25f), 2 * s)
            .with_render_layer(20)
            .with_debug_name("mixed_menu")));
  }
};

REGISTER_EXAMPLE_SCREEN(mixed_menu_mark_lab, "System Demos",
                        "check, dash, empty column and radios in one "
                        "Format menu",
                        MixedMenuMarkLab)
