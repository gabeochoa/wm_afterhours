#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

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

    const auto chrome = [&](float x, float y, float w, float h,
                            const char *label, float size,
                            const std::string &name) {
      // The edge is the feedback, so the hover fill stays off.
      return frame.layout(x, y, w, h)
          .with_label(label)
          .with_font("AtkinsonMock", pixels(size * s))
          .with_custom_text_color(frame.ink)
          .with_custom_background(face)
          .with_skip_hover_override()
          .with_debug_name(name);
    };
    static constexpr std::array<std::pair<const char *, const char *>, 6>
        actions{{{"New", "Started an untitled document"},
                 {"Open", "Opened harbour-letter.doc"},
                 {"Save", "Saved harbour-letter.doc"},
                 {"Print", "Sent 12 pages to the printer"},
                 {"Find", "Found 4 matches for harbour"},
                 {"Undo", "Undid the last edit"}}};
    for (int i = 0; i < 6; ++i) {
      const auto &[label, done] = actions[static_cast<size_t>(i)];
      if (button(context, mk(frame.root.ent(), 100 + i),
                 chrome(26 + static_cast<float>(i) * 184, 196, 172, 66, label,
                        21,
                        i == 5 ? "toolbar_edge_undo"
                               : std::format("toolbar_edge_button_{}", i))
                     .with_hover_bevel(BevelStyle::Raised, light, dark, 3.f)
                     .with_pressed_bevel(BevelStyle::Sunken, light, dark,
                                         3.f)
                     .with_disabled(i == 5)))
        status = done;
    }
    frame.text("Flat at rest, Undo included. One pointer names one button, "
               "so raised and sunken live in the interaction.",
               20, 278, 1104, 26, 17, {.muted = true});

    lab::section(frame, {0, 332, 552, 364}, "",
                 {.name = "toolbar_edge_borders", .radius = 0});
    frame.text("Border states", 20, 348, 400, 32, 24);
    static constexpr std::array<const char *, 3> styles{"Heading", "Quote",
                                                        "Code"};
    for (int i = 0; i < 3; ++i) {
      const char *label = styles[static_cast<size_t>(i)];
      if (button(context, mk(frame.root.ent(), 200 + i),
                 chrome(20, 396 + static_cast<float>(i) * 76, 512, 58, label,
                        20, std::format("toolbar_edge_style_{}", i))
                     .with_border(frame.theme.font_muted, 1.f)
                     .with_hover_border(frame.theme.primary, 3.f)
                     .with_pressed_border(frame.theme.error, 3.f)))
        style = label;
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
    lab::section(frame, {604, 356, 512, 316}, "",
                 {.name = "toolbar_edge_page", .radius = 0});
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
