#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// Recursive submenus (afterhours #1027): a menu item with children opens
// the same menu again beside its row, as deep as the tree goes.
//
// The context menu opens near the right edge on purpose, because that's
// where placement has something to decide. Both submenus flip left and
// keep going left instead of zigzagging back over the menu that opened
// them, and the left and right arrows still mean shallower and deeper.
//
// No public API opens a submenu, so the baseline shows the menu open with
// its chevrons and the e2e carries the flipped chain. Poking the menu's
// internal open path would pose a state no consumer can ask for.
struct SubmenuLab : ScreenSystem<UIContext<InputAction>> {
  bool open = false;
  int frames = 0;
  // Where the menu anchors, in stage units, so a resize keeps it against
  // the same part of the page.
  float at_x = 940.f;
  float at_y = 176.f;
  std::string status = "Nothing chosen yet";

  static std::vector<MenuItem> items() {
    MenuItem legacy{"Legacy", "", false, true};
    return {
        MenuItem{"Open", "Cmd+O", false, false},
        MenuItem::submenu(
            "Export",
            {MenuItem{"PDF", "", false, false},
             MenuItem::check("Word", true, "Cmd+E"),
             MenuItem::submenu("More formats",
                               {MenuItem{"Plain text", "", false, false},
                                MenuItem{"HTML", "", false, false},
                                MenuItem::submenu(
                                    "Archive",
                                    {MenuItem{"Zip", "", false, false},
                                     MenuItem{"Tar", "", false, false}}),
                                legacy}),
             MenuItem{"Print", "Cmd+P", false, false}}),
        MenuItem::submenu("Share", {MenuItem{"Copy link", "", false, false},
                                    MenuItem{"Mail", "", false, false}}),
        MenuItem::sep(),
        MenuItem{"Quit", "Cmd+Q", false, false},
    };
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto theme = Theme{};
    apply_wm_defaults(theme);
    auto frame = begin_screen(
        context, entity, theme,
        ScreenOptions{
            .bg_name = "submenu_bg",
            .centered_stage = true,
            .stage_width = 1144,
            .lab_defaults = true,
        });
    const float s = frame.s;
    lab::header(frame, "A menu item opens the same menu again",
                "Right-click the page, or walk the open menu with the "
                "arrow keys. Its submenus have to flip left to fit.",
                {.title_name = "submenu_title"});

    // The page is a button so a right-click can land on it; its text
    // ignores the pointer, so the page keeps every press.
    auto page = button(
        context, mk(frame.root.ent()),
        frame.layout(48, 140, 820, 472)
            .with_custom_background(frame.theme.font)
            .with_custom_hover_bg(frame.theme.font)
            .with_skip_tabbing(true)
            .with_debug_name("submenu_page"));
    if (context.is_right_click(page.ent().id)) {
      at_x = context.mouse.pos.x / s - frame.origin_x;
      at_y = context.mouse.pos.y / s - frame.origin_y;
      open = true;
    }
    const auto ink = frame.theme.darkfont;
    const auto page_muted = afterhours::colors::mix(frame.theme.darkfont,
                                                    frame.theme.font, 0.12f);
    frame.text("Chapter four", 104, 182, 700, 44, 34,
               {.name = "submenu_chapter", .bold = true, .color = ink});
    frame.text("The harbour had gone quiet by the time Mara reached the "
               "end of the pier. Rope knocked against a mast somewhere "
               "behind her, and the ferry lights were already smaller "
               "than she expected them to be.",
               104, 250, 660, 92, 21, {.color = page_muted});
    frame.text("She had written the letter three times that morning and "
               "kept none of them. The fourth version was shorter, "
               "which she took as a good sign, and it said the thing "
               "the other three had been circling.",
               104, 362, 660, 92, 21, {.color = page_muted});
    frame.text("Harbour notes · page 12", 104, 556, 400, 26, 17,
               {.color = page_muted});

    if (frame.button("Open at the right edge", 48, 632, 240,
                     {.name = "submenu_open", .primary = true,
                      .height = 44})) {
      at_x = 940.f;
      at_y = 176.f;
      open = true;
    }
    frame.text(status, 316, 640, 780, 30, 20, {.name = "submenu_status"});

    // Open once the screen has laid out. A menu opened on the very first
    // frame loses focus before its panel has ever rendered, and the
    // library quite reasonably dismisses it on the next one.
    if (++frames == 3)
      open = true;
    const auto tree = items();
    const auto chosen = context_menu_selection(
        context, mk(frame.root.ent()), tree,
        {(frame.origin_x + at_x) * s, (frame.origin_y + at_y) * s}, open,
        ComponentConfig{}
            .with_size({pixels(240 * s), pixels(42 * s)})
            .with_font(frame.font, pixels(19 * s))
            .with_custom_background(frame.theme.surface)
            .with_custom_text_color(frame.ink)
            .with_custom_hover_bg(frame.theme.secondary)
            .with_alignment(TextAlignment::Left)
            .with_border(frame.theme.control_border(), 1.f)
            .with_debug_name("submenu_menu"));
    if (chosen) {
      std::string path;
      for (size_t i = 0; i < chosen.path.size(); ++i)
        path += std::format("{}{}", i ? ", " : "", chosen.path[i]);
      const MenuItem *leaf = chosen.item_in(tree);
      status = std::format("Chose {} · path {}",
                           leaf ? leaf->label : "?", path);
    }
  }
};

REGISTER_EXAMPLE_SCREEN(submenu_lab, "System Demos",
                        "recursive submenus that flip left at the right edge",
                        SubmenuLab)
