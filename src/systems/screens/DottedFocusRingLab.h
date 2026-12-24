#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <array>
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// A paragraph dialog in the classic chrome a word processor asked for:
// the focus rect is dotted and sits inside the control. One widget holds
// visual focus at a time, so the baseline shows the one honest ring --
// Left, focused the way the dialog would open -- and Tab carries it
// through the rounded styles to Save, which never asked for dots and
// keeps the solid default.
struct DottedFocusRingLab : ScreenSystem<UIContext<InputAction>> {
  int alignment = 0;
  int style = 2;
  bool initial_focus = true;
  std::string status = "Not saved yet";

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto theme = theme_presets::neon_dark();
    // Inside the control, where the classic rect lives. Style stays the
    // theme's solid default; the dialog's controls ask for dots
    // themselves, and an app that wants them everywhere sets
    // theme.focus_ring_dotted instead.
    theme.focus_ring_offset = 6.f;
    auto frame = begin_screen(context, entity, theme,
                              ScreenOptions{.bg_name = "dotted_focus_bg",
                                            .centered_stage = true,
                                            .stage_width = 1144,
                                            .lab_defaults = true});
    const float s = frame.s;
    lab::header(frame, "Dotted focus ring",
                "Tab through the dialog. The ring is dotted until Save, "
                "which keeps the solid default.",
                {.title_name = "dotted_focus_title"});

    lab::section(frame, {0, 140, 724, 520}, "Paragraph",
                 {.name = "dotted_focus_dialog"});
    frame.text("Alignment", 32, 206, 300, 28, 20, {.bold = true});
    frame.text("dotted, square corners", 412, 208, 280, 26, 17,
               {.muted = true, .alignment = TextAlignment::Right});

    std::array<std::pair<afterhours::EntityID, const char *>, 8> controls{};
    size_t control_count = 0;
    const auto control = [&](const char *label, float x, float y, float w,
                             bool selected, bool rounded, bool dotted,
                             const std::string &name) {
      auto config = frame.layout(x, y, w, 64)
                        .with_label(label)
                        .with_font(frame.font, pixels(20 * s))
                        .with_background(selected ? Theme::Usage::Primary
                                                  : Theme::Usage::Secondary)
                        .with_debug_name(name);
      if (rounded)
        config.with_corner_radius(32 * s)
            .with_rounded_corners(RoundedCorners().all_round());
      else
        config.disable_rounded_corners();
      if (dotted)
        config.with_focus_ring_dotted();
      auto result = button(context,
                           mk(frame.root.ent(),
                              ScreenFrame::identity(name, {})),
                           config);
      controls[control_count++] = {result.ent().id, label};
      return result;
    };

    static constexpr std::array<const char *, 3> ALIGNMENTS = {
        "Left", "Centre", "Right"};
    for (int i = 0; i < 3; ++i) {
      auto result = control(ALIGNMENTS[i], 32 + 226 * static_cast<float>(i),
                            244, 208, alignment == i, false, true,
                            std::format("dotted_focus_align_{}", i));
      if (i == 0 && initial_focus) {
        context.set_focus(result.ent().id);
        initial_focus = false;
      }
      if (result)
        alignment = i;
    }

    frame.text("Style", 32, 340, 300, 28, 20, {.bold = true});
    frame.text("dotted, following the corner", 352, 342, 340, 26, 17,
               {.muted = true, .alignment = TextAlignment::Right});
    static constexpr std::array<const char *, 3> STYLES = {"Heading",
                                                            "Quote", "Body"};
    for (int i = 0; i < 3; ++i) {
      if (control(STYLES[i], 32 + 226 * static_cast<float>(i), 378, 208,
                  style == i, true, true,
                  std::format("dotted_focus_style_{}", i)))
        style = i;
    }

    frame.text("Cancel is dotted like the rest of the dialog. Save never "
               "asked, so its ring stays solid.",
               32, 482, 660, 26, 17, {.muted = true});
    if (control("Cancel", 32, 528, 208, false, false, true,
                "dotted_focus_cancel")) {
      alignment = 0;
      style = 2;
      status = "Changes cancelled";
    }
    if (control("Save paragraph", 452, 528, 240, true, false, false,
                "dotted_focus_save"))
      status = std::format("Saved: {}, {}", STYLES[style],
                           ALIGNMENTS[alignment]);

    lab::section(frame, {748, 140, 396, 520}, "Preview",
                 {.name = "dotted_focus_preview", .title_x = 24});
    frame.panel(772, 196, 348, 190, "dotted_focus_preview_box");
    const auto preview_alignment = alignment == 1   ? TextAlignment::Center
                                   : alignment == 2 ? TextAlignment::Right
                                                    : TextAlignment::Left;
    frame.text("The beds along the harbour wall warm up later than the "
               "ones inland, and the seedlings know it.",
               796, 222, 300, 140, 20,
               {.name = "dotted_focus_preview_text",
                .alignment = preview_alignment});
    const char *focused = "none";
    for (const auto &[id, label] : controls)
      if (id == context.focus_id)
        focused = label;
    const std::array<std::pair<std::string, std::string>, 4> rows = {
        {{"Focus", focused},
         {"Alignment", ALIGNMENTS[alignment]},
         {"Style", STYLES[style]},
         {"", status}}};
    lab::readouts(
        frame, 772, 424, 348, rows,
        {.row_h = 34, .size = 19, .name_prefix = "dotted_focus_readout"});
    frame.text("Tab moves the ring. Enter chooses.", 772, 594, 348, 26, 17,
               {.muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(dotted_focus_ring_lab, "System Demos",
                        "a dotted focus rect on square and rounded "
                        "controls, with the solid default beside it",
                        DottedFocusRingLab)
