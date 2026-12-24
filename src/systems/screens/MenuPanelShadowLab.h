#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/plugins/ui/menu.h>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// One hard shadow under a whole menu. The config used to accept
// with_hard_shadow and quietly drop it, because panels are built through
// inherit_from and shadows don't inherit -- for good reason, since rows
// inherit too and a shadow under each one would stripe the panel. The
// library copies it onto the floating panel explicitly now, so the band
// runs unbroken past the separators and the rows stay flat.
struct MenuPanelShadowLab : ScreenSystem<UIContext<InputAction>> {
  // Open by default through the menu's own bool. A closed menu is an
  // empty page, and this one's the subject.
  bool edit_open = true;
  bool file_open = false;
  bool spellcheck = true;
  // Where the last right-click landed, in screen space. Empty means the
  // posed spot over the second paragraph.
  std::optional<Vector2Type> at;
  std::string status = "Menu open over the letter";

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(
        context, entity, theme_presets::cozy_kraft(),
        ScreenOptions{
            .bg_name = "menu_panel_shadow_bg",
            .centered_stage = true,
            .stage_width = 1144,
            .lab_defaults = true,
        });
    const float s = frame.s;
    const auto face = afterhours::colors::mix(frame.theme.surface,
                                              frame.theme.background, .55f);
    lab::header(frame, "Menu panel shadow",
                "The floating panel carries the shadow. Its rows don't.",
                {.title_name = "menu_panel_shadow_title"});

    div(context, mk(frame.root.ent()),
        frame.layout(0, 140, 760, 556)
            .with_custom_background(face)
            .with_bevel(BevelStyle::Sunken, frame.theme.surface,
                        frame.theme.primary, 2.f)
            .with_debug_name("menu_panel_shadow_well"));
    // The page is a button so a right-click on it is a real hit, the way
    // a word processor's document is.
    auto page = button(context, mk(frame.root.ent()),
                       frame.layout(28, 164, 704, 484)
                           .with_custom_background(frame.theme.surface)
                           .with_skip_hover_override()
                           .with_debug_name("menu_panel_shadow_page"));
    bool reopened = false;
    if (context.is_right_click(page.ent().id)) {
      at = context.mouse.pos;
      edit_open = true;
      reopened = true;
      file_open = false;
      status = "Menu open at the pointer";
    }
    frame.text("Chapter four", 76, 196, 500, 40, 30, {.bold = true});
    frame.text("The harbour had gone quiet by the time Mara reached the "
               "end of the pier, and the only sound left was rope "
               "knocking against a mast. She read the letter once more, "
               "slowly, looking for the sentence she had missed.",
               76, 256, 608, 110, 20, {.muted = true});
    frame.text("It was in the second paragraph, between the weather and "
               "the money. Tomas had written it as if it were nothing, "
               "and she had read it the same way, which was probably "
               "what he'd counted on.",
               76, 384, 608, 110, 20, {.muted = true});
    frame.text("She folded the page along its old crease and put it back "
               "in her coat. The ferry would be another hour.",
               76, 512, 608, 80, 20, {.muted = true});
    frame.text("Right-click the page to open the menu where you point.",
               28, 656, 704, 26, 16, {.muted = true});

    div(context, mk(frame.root.ent()),
        frame.layout(784, 140, 360, 556)
            .with_custom_background(frame.theme.surface)
            .with_debug_name("menu_panel_shadow_side"));
    frame.text("Same config, closed", 804, 156, 320, 32, 24);
    frame.text("The File trigger below carries the same shadow config and "
               "shows none of it while closed. The config's shadow means "
               "the menu, not the button that opens it.",
               804, 196, 320, 100, 17, {.muted = true});
    frame.text("Open it and the shadow arrives with the panel, one "
               "rectangle at the panel's offset. Close either menu and "
               "there isn't a shadow anywhere on the screen, which is "
               "what the e2e checks between the two.",
               804, 392, 320, 120, 17, {.muted = true});
    frame.text(status, 804, 640, 320, 28, 18,
               {.name = "menu_panel_shadow_status"});

    const auto menu_config = [&](float w) {
      return ComponentConfig{}
          .with_size({pixels(w * s), pixels(46 * s)})
          .with_font("AtkinsonMock", pixels(20 * s))
          .with_background(Theme::Usage::Surface)
          .with_text_color(Theme::Usage::Font)
          .with_custom_hover_bg(face)
          .with_border(frame.theme.primary, 1.f)
          .with_alignment(TextAlignment::Left)
          .with_skip_grid_snap()
          .with_render_layer(20)
          // No colour stated here: the library's hard shadow brings its
          // own, and the theme owns everything else on the screen.
          .with_hard_shadow(11 * s, 13 * s);
    };

    const std::vector<MenuItem> file_items{
        MenuItem{"New", "Cmd+N", false, false},
        MenuItem{"Open", "Cmd+O", false, false},
        MenuItem{"Save", "Cmd+S", false, false},
        MenuItem::sep(),
        MenuItem{"Print", "Cmd+P", false, false},
    };
    auto file_config = menu_config(320);
    // A usage background doesn't inherit onto the trigger, which then
    // takes the button default. The chrome face is stated for this one.
    file_config.with_custom_background(face)
        .with_alignment(TextAlignment::Center);
    file_config.with_absolute_position(804 * s, 312 * s);
    const int file_picked = dropdown_menu(context, mk(frame.root.ent(), 100),
                                          "File", file_items, file_open,
                                          file_config);
    if (file_picked >= 0 && !file_items[file_picked].separator)
      status = std::format("File: {}", file_items[file_picked].label);

    const std::vector<MenuItem> edit_items{
        MenuItem{"Undo", "Cmd+Z", false, true},
        MenuItem::sep(),
        MenuItem{"Cut", "Cmd+X", false, false},
        MenuItem{"Copy", "Cmd+C", false, false},
        MenuItem{"Paste and match style", "Cmd+V", false, false},
        MenuItem::sep(),
        MenuItem::check("Spellcheck", spellcheck),
        MenuItem{"Look up harbour", "", false, false},
    };
    const Vector2Type anchor =
        at.value_or(Vector2Type{(frame.origin_x + 280) * s,
                                (frame.origin_y + 240) * s});
    auto pair = mk(frame.root.ent(), 101);
    auto &holder = deref(pair).first;
    if (reopened && holder.has<HasMenuState>())
      holder.get<HasMenuState>().was_open_last_frame = false;
    const int picked = context_menu(
        context, pair, edit_items, anchor, edit_open,
        menu_config(380).with_debug_name("menu_panel_shadow_edit"));
    if (picked == 6) {
      spellcheck = !spellcheck;
      status = spellcheck ? "Spellcheck on" : "Spellcheck off";
    } else if (picked >= 0 && !edit_items[picked].separator) {
      status = std::format("Edit: {}", edit_items[picked].label);
    }
  }
};

REGISTER_EXAMPLE_SCREEN(menu_panel_shadow_lab, "System Demos",
                        "one shadow under a floating menu panel, with its "
                        "rows left flat",
                        MenuPanelShadowLab)
