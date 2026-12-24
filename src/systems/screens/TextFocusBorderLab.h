#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/plugins/ui/text_input/text_input.h>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// A focused text field keeping the edge it was given (afterhours #1026).
// The same document twice: sunken fields that opt out of the focus border,
// so the caret carries the state, and default fields that still get the
// accent border both widgets used to hard-code.
//
// Only one field can hold focus, so this screen doesn't pose four focused
// fields at once. It opens with focus in the sunken title, the way a
// document editor would, and the e2e moves focus through the rest.
struct TextFocusBorderLab : ScreenSystem<UIContext<InputAction>> {
  std::string sunken_title = "Harbour notes";
  std::string default_title = "Harbour notes";
  std::string sunken_body =
      "The harbour had gone quiet by the time Mara reached the end of "
      "the pier. Rope knocked against a mast somewhere behind her, and "
      "the ferry lights were already smaller than she expected.";
  std::string default_body = sunken_body;
  std::string export_name = "harbour-notes.docx";
  std::string locked_by = "Locked by Mara";
  bool opening_focus = true;

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto theme = Theme{};
    apply_wm_defaults(theme);
    // The border is what's under test, so the ring stays off, as it does
    // in the afterhours capture. A real app can have both.
    theme.focus_ring_thickness = 0.f;
    auto frame = begin_screen(
        context, entity, theme,
        ScreenOptions{
            .bg_name = "text_focus_border_bg",
            .centered_stage = true,
            .stage_width = 1144,
            .lab_defaults = true,
        });
    const float s = frame.s;
    lab::header(frame, "Focus keeps the field's edge",
                "Click each field. The sunken document stays sunken; the "
                "default one gets its accent border.",
                {.title_name = "text_focus_border_title"});

    // Sunken: the bevel now reaches the field itself instead of sitting
    // on the wrapper under an opaque field of the same size, and the
    // field says focus shouldn't repaint it.
    const auto sunken = [&](ComponentConfig config) {
      return config.with_custom_background(frame.theme.background)
          .with_bevel(BevelStyle::Sunken, frame.theme.font_muted,
                      afterhours::colors::darken(frame.theme.background,
                                                 0.25f),
                      3.f * s)
          .disable_rounded_corners()
          .without_text_focus_border();
    };
    const auto plain = [&](float x, float y, float w, float h,
                           const std::string &name) {
      return frame.layout(x, y, w, h)
          .with_font(frame.font, pixels(19 * s))
          .with_custom_text_color(frame.ink)
          .with_corner_radius(8 * s)
          .with_debug_name(name);
    };

    std::string focused = "nothing";
    const auto note_input_focus = [&](const ElementResult &field,
                                      const char *what) {
      if (field.ent().has<afterhours::text_input::HasTextInputState>() &&
          field.ent()
              .get<afterhours::text_input::HasTextInputState>()
              .is_focused)
        focused = what;
    };
    const auto note_area_focus = [&](const ElementResult &field,
                                     const char *what) {
      if (field.ent().has<afterhours::text_input::HasTextAreaState>() &&
          field.ent().get<afterhours::text_input::HasTextAreaState>().is_focused)
        focused = what;
    };

    const auto document = [&](float x, const char *heading, bool is_sunken,
                              std::string &title, std::string &body,
                              const std::string &prefix, int key) {
      lab::section(frame, {x, 138, 564, 392}, heading,
                   {.name = prefix + "_panel", .key = key});
      frame.text("Title", x + 24, 198, 516, 26, 18,
                 {.muted = true, .key = key + 2});
      auto title_config = plain(x + 24, 228, 516, 52, prefix + "_title");
      auto body_config = plain(x + 24, 342, 516, 152, prefix + "_body")
                             .with_word_wrap(true);
      if (is_sunken) {
        title_config = sunken(title_config);
        body_config = sunken(body_config);
      }
      auto title_field =
          text_input(context, mk(frame.root.ent(), key + 3), title,
                     title_config);
      frame.text("Opening paragraph", x + 24, 308, 516, 26, 18,
                 {.muted = true, .key = key + 4});
      auto body_field =
          text_area(context, mk(frame.root.ent(), key + 5), body,
                    body_config);
      return std::pair{title_field, body_field};
    };

    const auto sunken_fields =
        document(0, "Sunken", true, sunken_title, sunken_body,
                 "text_focus_sunken", 100);
    const auto default_fields =
        document(580, "Default", false, default_title, default_body,
                 "text_focus_default", 200);
    if (opening_focus) {
      opening_focus = false;
      context.set_focus(sunken_fields.first.ent().id);
    }
    note_input_focus(sunken_fields.first, "sunken title");
    note_area_focus(sunken_fields.second, "sunken paragraph");
    note_input_focus(default_fields.first, "default title");
    note_area_focus(default_fields.second, "default paragraph");

    lab::section(frame, {0, 546, 1144, 150}, "",
                 {.name = "text_focus_border_more", .key = 300});
    frame.text("A dotted border, stated by the field", 24, 566, 400, 26, 18,
               {.muted = true});
    auto export_field = text_input(
        context, mk(frame.root.ent(), 301), export_name,
        plain(24, 598, 400, 52, "text_focus_dotted")
            .with_text_focus_border(frame.theme.accent, pixels(3 * s),
                                    BorderStyle::Dotted));
    note_input_focus(export_field, "dotted export name");
    frame.text("Disabled", 452, 566, 300, 26, 18, {.muted = true});
    text_input(context, mk(frame.root.ent(), 302), locked_by,
               sunken(plain(452, 598, 300, 52, "text_focus_disabled"))
                   .with_disabled(true));
    frame.text("Focused", 784, 566, 336, 26, 18, {.muted = true});
    frame.text(focused, 784, 606, 336, 32, 23,
               {.name = "text_focus_border_status", .bold = true});
  }
};

REGISTER_EXAMPLE_SCREEN(text_focus_border_lab, "System Demos",
                        "sunken and default text fields keeping their own "
                        "edge under focus",
                        TextFocusBorderLab)
