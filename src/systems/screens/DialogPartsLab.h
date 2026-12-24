#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/plugins/modal.h>
#include <afterhours/src/plugins/toast.h>
#include <array>
#include <format>
#include <vector>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// Dialogs take a presentation and widgets name the parts they draw, so a
// screen no longer walks returned children to restyle them. The left side
// restyles the drawn indicators in place; the right side opens real
// dialogs, a custom modal whose content inherits its face, and a toast
// styled when it is sent.
struct DialogPartsLab : ScreenSystem<UIContext<InputAction>> {
  size_t quality = 1;
  size_t size_choice = 0;
  bool sync_on = true;
  bool archived = true;
  size_t harbour = 1;
  size_t plain_harbour = 0;
  bool danger_open = false;
  bool prompt_open = false;
  bool fyi_open = false;
  bool face_open = false;
  std::string harbour_name = "North harbour";
  std::string face_note = "Tide tables";
  std::string status = "Nothing opened yet.";
  std::vector<std::string> harbours{"North harbour", "South harbour",
                                    "Old ferry dock"};

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{.bg_name = "dialog_parts_bg",
                      .centered_stage = true,
                      .stage_width = 1144,
                      .lab_defaults = true});
    const float s = frame.s;
    const auto &theme = frame.theme;
    const auto bright = afterhours::colors::lighten(theme.accent, 0.45f);
    afterhours::toast::position = afterhours::toast::Position::BottomCenter;
    lab::header(frame, "Dialog parts",
                "Restyle what the library draws, without forking it.",
                {.title_name = "dialog_parts_title"});

    auto host = [&](float x, float y, float w, float h,
                    const std::string &name) {
      return div(context,
                 mk(frame.root.ent(), ScreenFrame::identity(name, {})),
                 frame.layout(x, y, w, h).with_debug_name(name));
    };

    lab::section(frame, {0, 140, 564, 520}, "Named parts",
                 {.name = "parts_panel"});
    frame.text("Two radio groups keep their rings apart by prefix.", 20, 190,
               524, 26, 17, {.muted = true, .key = 101});
    auto quality_host = host(20, 212, 252, 168, "quality_host");
    constexpr std::array<std::string_view, 3> QUALITIES{"Draft", "Balanced",
                                                         "Best"};
    radio_group(
        context, mk(quality_host.ent()), QUALITIES, quality,
        ComponentConfig{}
            .with_size({pixels(252 * s), pixels(42 * s)})
            .with_font("AtkinsonMock", pixels(19 * s))
            .with_debug_name_prefix("quality")
            .with_radio_style(RadioStyle{.ring_size = 34 * s,
                                         .dot_size = 16 * s,
                                         .border_width = 3 * s,
                                         .label_gap = 14 * s,
                                         .label_width = 180 * s,
                                         .ring_selected = bright,
                                         .dot = bright}));
    auto size_host = host(292, 212, 252, 168, "size_host");
    constexpr std::array<std::string_view, 3> SIZES{"Small", "Medium",
                                                     "Large"};
    radio_group(
        context, mk(size_host.ent()), SIZES, size_choice,
        ComponentConfig{}
            .with_size({pixels(252 * s), pixels(42 * s)})
            .with_font("AtkinsonMock", pixels(19 * s))
            .with_debug_name_prefix("export_size")
            .with_radio_style(RadioStyle{.ring_size = 15 * s,
                                         .dot_size = 7 * s,
                                         .border_width = 1.5f * s,
                                         .label_width = 180 * s,
                                         .show_dash = false}));

    frame.text("A long track, and a heavier check.", 20, 388, 524, 26, 17,
               {.muted = true, .key = 102});
    auto toggle_host = host(20, 416, 330, 48, "sync_host");
    toggle_switch(context, mk(toggle_host.ent()), sync_on,
                  ComponentConfig{}
                      .with_size({pixels(330 * s), pixels(48 * s)})
                      .with_label("Sync harbour")
                      .with_font("AtkinsonMock", pixels(19 * s))
                      .with_debug_name("parts_sync")
                      .with_debug_name_prefix("sync")
                      .with_toggle_style(ToggleStyle{
                          .track_width = 82 * s,
                          .track_height = 38 * s,
                          .padding = 5 * s,
                          .track_on = afterhours::colors::lighten(
                              theme.primary, 0.35f),
                          .knob = theme.font}));
    checkbox(context, mk(frame.root.ent(), ScreenFrame::identity("parts_archive", {})),
             archived,
             frame.layout(382, 418, 44, 44)
                 .with_label("")
                 .with_background(Theme::Usage::Primary)
                 .with_corner_radius(8 * s)
                 .with_debug_name("parts_archive")
                 .with_debug_name_prefix("archive")
                 .with_checkbox_mark_style(CheckboxMarkStyle{
                     .size_fraction = 0.72f,
                     .thickness = 5 * s,
                     .color = theme.font}));
    frame.text("Archived", 438, 426, 106, 28, 19, {.key = 103});

    frame.text("Drawn chevron on the left; the text mark stays the default.",
               20, 478, 524, 26, 17, {.muted = true, .key = 104});
    auto drop_host = host(20, 508, 252, 48, "harbour_host");
    dropdown(context, mk(drop_host.ent()), harbours, harbour,
             ComponentConfig{}
                 .with_size({pixels(252 * s), pixels(48 * s)})
                 .with_font("AtkinsonMock", pixels(18 * s))
                 .with_debug_name("parts_harbour")
                 .with_debug_name_prefix("harbour_pick")
                 .with_dropdown_chevron(ChevronStyle{.size = 18 * s,
                                                     .thickness = 3 * s,
                                                     .color = bright,
                                                     .inset = 12 * s}));
    auto plain_host = host(292, 508, 252, 48, "plain_host");
    dropdown(context, mk(plain_host.ent()), harbours, plain_harbour,
             ComponentConfig{}
                 .with_size({pixels(252 * s), pixels(48 * s)})
                 .with_font("AtkinsonMock", pixels(18 * s))
                 .with_debug_name("parts_plain")
                 .with_debug_name_prefix("plain_pick"));
    frame.text(std::format("Quality {}, size {}, sync {}.", QUALITIES[quality],
                           SIZES[size_choice], sync_on ? "on" : "off"),
               20, 576, 524, 28, 18,
               {.name = "parts_status", .muted = true});
    frame.text("The ring sizes are the assertion: 34 against 15, and both "
               "rows keep a full touch target.",
               20, 604, 524, 48, 16, {.muted = true, .key = 105});

    lab::section(frame, {580, 140, 564, 520}, "Dialogs and toasts",
                 {.name = "dialogs_panel"});
    const auto launcher = [&](const char *label, const char *what, float y,
                              const std::string &name, int key) {
      frame.text(what, 832, y + 4, 292, 52, 16,
                 {.muted = true, .key = key});
      return static_cast<bool>(
          frame.button(label, 600, y, 216,
                       {.name = name, .height = 46, .font_size = 18}));
    };
    if (launcher("Delete harbour", "A danger confirm with its own size, "
                                   "face, border and actions.",
                 196, "open_danger", 201))
      danger_open = true;
    if (launcher("Rename harbour",
                 "A prompt with a styled field and left-aligned actions.",
                 268, "open_prompt", 202))
      prompt_open = true;
    if (launcher("Unsaved work",
                 "Three actions, each named for the job it does.", 340,
                 "open_fyi", 203))
      fyi_open = true;
    if (launcher("Custom modal",
                 "Content built after the call, in the modal's Archivo.",
                 412, "open_face", 204))
      face_open = true;
    if (launcher("Send toast",
                 "Styled at send time: wide, bordered, no warning prefix.",
                 484, "send_toast", 205)) {
      afterhours::toast::send_warning(
          context, "The ferry leaves in ten minutes.", 8.f,
          afterhours::toast::ToastStyle{
              .background = theme.surface,
              .text = theme.font,
              .border = theme.warning,
              .font = std::string("Archivo"),
              .font_size = h720(21.f),
              .width = h720(460.f),
              .corner_radius = 18.f,
              .icon = std::string(""),
              .render_layer = 90,
              .debug_name = std::string("dialog_toast")});
      status = "Toast sent.";
    }
    frame.text(status, 600, 574, 524, 28, 18,
               {.name = "dialog_status", .muted = true});
    frame.text("Escape, the backdrop and focus still belong to the library.",
               600, 604, 524, 48, 16, {.muted = true, .key = 206});

    const auto danger = afterhours::modal::confirm_danger(
        context, mk(entity), danger_open, "Delete this harbour?",
        "The saved layout goes with it. Boats keep their names.",
        "Delete harbour", "Keep it",
        afterhours::DialogConfig{}
            .with_size(pixels(620 * s), pixels(272 * s))
            .with_font("Archivo")
            .with_padding(Padding::all(pixels(32 * s)))
            .with_border(theme.warning, pixels(3 * s))
            .with_debug_name_prefix("harbour")
            .with_panel_config(ComponentConfig{}.with_custom_background(
                theme.raised_surface()))
            .with_action_config(
                ComponentConfig{}.with_size({pixels(176 * s), pixels(50 * s)}))
            .with_danger_action_config(
                ComponentConfig{}.with_custom_background(theme.error)));
    if (danger.confirmed())
      status = "Harbour deleted.";
    else if (danger.cancelled() || danger.dismissed())
      status = "Harbour kept.";

    const auto prompt = afterhours::modal::prompt(
        context, mk(entity), prompt_open, harbour_name, "Rename harbour",
        "The new name shows on the departure board.", "Save name", "Cancel",
        afterhours::DialogConfig{}
            .with_size(pixels(560 * s), pixels(292 * s))
            .with_font("Archivo")
            .with_padding(Padding::all(pixels(28 * s)))
            .with_actions_justify(JustifyContent::FlexStart)
            .with_action_gap(pixels(12 * s))
            .with_debug_name_prefix("rename")
            .with_panel_config(ComponentConfig{}.with_custom_background(
                theme.raised_surface()))
            .with_input_config(ComponentConfig{}
                                   .with_custom_background(theme.background)
                                   .with_border(bright, pixels(2 * s)))
            .with_action_config(
                ComponentConfig{}.with_size({pixels(150 * s), pixels(48 * s)})));
    if (prompt.confirmed())
      status = std::format("Renamed to {}.", harbour_name);
    else if (prompt.cancelled() || prompt.dismissed())
      status = "Rename cancelled.";

    const auto fyi = afterhours::modal::fyi(
        context, mk(entity), fyi_open, "Unsaved work",
        "The tide table changed since the last save.", "Save", "Discard",
        "Keep editing",
        afterhours::DialogConfig{}
            .with_size(pixels(640 * s), pixels(268 * s))
            .with_font("Archivo")
            .with_debug_name_prefix("unsaved")
            .with_action_config(
                ComponentConfig{}.with_size({pixels(164 * s), pixels(48 * s)}))
            .with_tertiary_action_config(
                ComponentConfig{}.with_custom_text_color(bright)));
    if (fyi.confirmed())
      status = "Tide table saved.";
    else if (fyi.result() == afterhours::DialogResult::Custom)
      status = "Still editing.";
    else if (fyi.cancelled() || fyi.dismissed())
      status = "Changes discarded.";

    auto face = afterhours::modal(
        context, mk(entity), face_open,
        afterhours::ModalConfig{}
            .with_size(pixels(580 * s), pixels(322 * s))
            .with_title("Harbour notes")
            .with_font("Archivo")
            .with_debug_name_prefix("face")
            .with_panel_overrides(ComponentConfig{}.with_custom_background(
                theme.raised_surface())));
    if (face) {
      // None of these names a face. Only their sizes are their own.
      auto note = div(context, mk(face.ent()),
                      ComponentConfig{}
                          .with_label("This label was built after the modal "
                                      "call and names no font.")
                          .with_size({percent(1.f), pixels(64 * s)})
                          .with_font_size(pixels(24 * s))
                          .with_text_overflow(TextOverflow::Wrap)
                          .with_custom_text_color(theme.font)
                          .with_background(Theme::Usage::None)
                          .with_ignore_pointer_events()
                          .with_debug_name("face_custom_label"));
      text_input(context, mk(face.ent()), face_note,
                 ComponentConfig{}
                     .with_size({percent(1.f), pixels(48 * s)})
                     .with_font_size(pixels(20 * s))
                     .with_margin(Margin{.top = pixels(12 * s),
                                         .bottom = pixels(12 * s)})
                     .with_debug_name("face_custom_field"));
      div(context, mk(face.ent()),
          ComponentConfig{}
              .with_label(std::format("Custom label face: {}",
                                      note.cmp().font_name))
              .with_size({percent(1.f), pixels(30 * s)})
              .with_font_size(pixels(18 * s))
              .with_custom_text_color(theme.font_muted)
              .with_background(Theme::Usage::None)
              .with_ignore_pointer_events()
              .with_debug_name("face_readout"));
      if (button(context, mk(face.ent()),
                 ComponentConfig{}
                     .with_label("Done")
                     .with_size({pixels(150 * s), pixels(46 * s)})
                     .with_font_size(pixels(19 * s))
                     .with_background(Theme::Usage::Primary)
                     .with_margin(Margin{.top = pixels(10 * s)})
                     .with_debug_name("face_done"))) {
        face_open = false;
        status = "Notes closed.";
      }
    }
  }
};

REGISTER_EXAMPLE_SCREEN(dialog_parts_lab, "System Demos",
                        "dialog presentations, named widget parts, modal "
                        "font inheritance and styled toasts",
                        DialogPartsLab)
