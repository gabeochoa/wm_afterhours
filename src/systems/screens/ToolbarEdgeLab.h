#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// Classic document chrome from state edges alone. The toolbar buttons are
// flat here because no pointer is over them, and that's the honest still:
// hot and active each name one widget, so a raised Save beside a sunken
// Print would be a frame the app can't reach. Hover and press do the
// showing, and the e2e captures them.
struct ToolbarEdgeLab : ScreenSystem<UIContext<InputAction>> {
  std::string status = "No action yet";
  std::string style = "Body";

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(
        context, entity, theme_presets::cozy_kraft(),
        ScreenOptions{
            .bg_name = "toolbar_edge_bg",
            .centered_stage = true,
            .stage_width = 1144,
            .lab_defaults = true,
        });
    const float s = frame.s;
    // Period chrome, but the theme still owns every colour: the face sits
    // between page and desk, the surface catches the light, and the
    // primary brown is the shadow side.
    const auto face = afterhours::colors::mix(frame.theme.surface,
                                              frame.theme.background, .55f);
    const auto light = frame.theme.surface;
    const auto dark = frame.theme.primary;
    lab::header(frame, "Toolbar edges",
                "Hover raises a button's edge. Pressing sinks it, and the "
                "fill never moves.",
                {.title_name = "toolbar_edge_title"});

    div(context, mk(frame.root.ent()),
        frame.layout(0, 140, 1144, 176)
            .with_custom_background(face)
            .with_bevel(BevelStyle::Raised, light, dark, 2.f)
            .with_debug_name("toolbar_edge_bar"));
    frame.text("Harbour letter toolbar", 20, 152, 500, 32, 24);
    frame.text(status, 624, 156, 500, 28, 18,
               {.name = "toolbar_edge_status",
                .muted = true,
                .alignment = TextAlignment::Right});

    const std::array<std::string, 6> actions{"New",   "Open", "Save",
                                             "Print", "Find", "Undo"};
    const std::array<std::string, 6> done{
        "Started an untitled document", "Opened harbour-letter.doc",
        "Saved harbour-letter.doc",     "Sent 12 pages to the printer",
        "Found 4 matches for harbour",  "Undid the last edit"};
    for (int i = 0; i < 6; ++i) {
      const float x = 26 + static_cast<float>(i) * 184;
      if (button(
              context, mk(frame.root.ent(), 100 + i),
              frame.layout(x, 196, 172, 66)
                  .with_label(actions[i])
                  .with_font("AtkinsonMock", pixels(21 * s))
                  .with_custom_text_color(frame.ink)
                  .with_custom_background(face)
                  // The edge is the whole feedback. Without this the
                  // hover fill would tint the button as well, which is
                  // exactly what classic chrome doesn't do.
                  .with_skip_hover_override()
                  .with_hover_bevel(BevelStyle::Raised, light, dark, 3.f)
                  .with_pressed_bevel(BevelStyle::Sunken, light, dark, 3.f)
                  .with_disabled(actions[i] == "Undo")
                  .with_debug_name(i == 5 ? "toolbar_edge_undo"
                                          : std::format("toolbar_edge_button_{}", i))))
        status = done[i];
    }
    frame.text("Flat at rest, Undo included. One pointer names one button, "
               "so raised and sunken live in the interaction.",
               20, 278, 1104, 26, 17, {.muted = true});

    div(context, mk(frame.root.ent()),
        frame.layout(0, 332, 552, 364)
            .with_custom_background(frame.theme.surface)
            .with_debug_name("toolbar_edge_borders"));
    frame.text("Border states", 20, 348, 400, 32, 24);
    const std::array<std::string, 3> styles{"Heading", "Quote", "Code"};
    for (int i = 0; i < 3; ++i) {
      const float y = 396 + static_cast<float>(i) * 76;
      if (button(context, mk(frame.root.ent(), 200 + i),
                 frame.layout(20, y, 512, 58)
                     .with_label(styles[i])
                     .with_font("AtkinsonMock", pixels(20 * s))
                     .with_custom_text_color(frame.ink)
                     .with_custom_background(face)
                     .with_skip_hover_override()
                     .with_border(frame.theme.font_muted, 1.f)
                     .with_hover_border(frame.theme.primary, 3.f)
                     .with_pressed_border(frame.theme.error, 3.f)
                     .with_debug_name(std::format("toolbar_edge_style_{}", i))))
        style = styles[i];
    }
    frame.text("A thin muted border at rest, a heavier one under the "
               "pointer, and the pressed border wins while the button is "
               "down.",
               20, 626, 512, 52, 17, {.muted = true});

    div(context, mk(frame.root.ent()),
        frame.layout(576, 332, 568, 364)
            .with_custom_background(face)
            .with_bevel(BevelStyle::Sunken, light, dark, 2.f)
            .with_debug_name("toolbar_edge_well"));
    div(context, mk(frame.root.ent()),
        frame.layout(604, 356, 512, 316)
            .with_custom_background(frame.theme.surface)
            .with_debug_name("toolbar_edge_page"));
    frame.text("Chapter four", 632, 380, 456, 38, 28, {.bold = true});
    frame.text("The harbour had gone quiet by the time Mara reached the end "
               "of the pier, and the only sound left was rope knocking "
               "against a mast. She read the letter once more, slowly, "
               "looking for the sentence she had missed.",
               632, 432, 456, 100, 19, {.muted = true});
    frame.text("It was in the second paragraph, between the weather and "
               "the money. Tomas had written it as if it were nothing, "
               "and she had read it the same way.",
               632, 532, 456, 80, 19, {.muted = true});
    frame.text(std::format("Paragraph style: {}", style), 632, 616, 456, 28,
               18, {.name = "toolbar_edge_style_readout"});
  }
};

REGISTER_EXAMPLE_SCREEN(toolbar_edge_lab, "System Demos",
                        "toolbar edges that raise on hover and sink on press",
                        ToolbarEdgeLab)
