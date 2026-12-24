#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/plugins/modal.h>
#include <algorithm>
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// A manuscript with its notes beside it, and the two prompts a word
// processor opens over it. The baseline shows the document-notes prompt
// open the way the app would open it -- one modal, centred, dimming the
// page -- because stacking the small note beside it would be a pose no
// app reaches. The e2e saves this one, then opens the three-line note
// and cancels it.
struct MultilinePromptLab : ScreenSystem<UIContext<InputAction>> {
  std::string saved_notes =
      "The second chapter needs a slower start, so the reveal can land "
      "without the summary giving it away.\n\n"
      "Check the dates against the logbook, and ask whether the winter "
      "crossing belongs here or at the end.";
  std::string draft_notes = saved_notes;
  std::string saved_note = "Tighten the opening.\nKeep the harbour image.";
  std::string draft_note = saved_note;
  bool notes_open = true;
  bool note_open = false;
  std::string status = "Document notes are open";

  static int lines_in(const std::string &text) {
    return 1 + static_cast<int>(std::count(text.begin(), text.end(), '\n'));
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto theme = Theme{};
    apply_wm_defaults(theme);
    auto frame = begin_screen(context, entity, theme,
                              ScreenOptions{.bg_name = "multiline_prompt_bg",
                                            .centered_stage = true,
                                            .stage_width = 1144,
                                            .lab_defaults = true});
    lab::header(frame, "Multiline prompt",
                "Enter breaks a line instead of confirming, and the "
                "dialog grows by the lines you asked for.",
                {.title_name = "multiline_prompt_title"});

    lab::section(frame, {0, 140, 724, 520}, "",
                 {.name = "multiline_prompt_page"});
    auto page = frame.column(frame.root.ent(), 40, 176, 644, 452, 18,
                             "multiline_prompt_manuscript");
    frame.flow_text(page.ent(), "CHAPTER TWO", 644, 15, {.muted = true});
    frame.flow_text(page.ent(), "The winter crossing", 644, 32,
                    {.name = "multiline_prompt_headline", .bold = true});
    frame.flow_text(
        page.ent(),
        "The ferry left the harbour before the light did, and for the "
        "first hour there was nothing to look at but the wake and the "
        "gulls deciding whether we were worth following.",
        644, 20);
    frame.flow_text(
        page.ent(),
        "Mara kept the logbook open on her knees, not reading it so much "
        "as checking that the dates still added up to the winter she "
        "remembered. Some of them didn't.",
        644, 20);
    frame.flow_text(
        page.ent(),
        "By the time the island showed itself, low and grey under a "
        "greener sky, she had already decided which of the two stories "
        "she was going to tell.",
        644, 20);

    frame.flow_text(
        page.ent(),
        "The logbook said the crossing took four hours that February. "
        "Her mother had always said six, and said it the way people say "
        "things they intend to keep being true.",
        644, 20);
    frame.flow_text(
        page.ent(),
        "She closed the book on her thumb and watched the island get "
        "its details back: the harbour wall first, then the glasshouse, "
        "then the road that had never once gone where the map said.",
        644, 20);

    lab::section(frame, {748, 140, 396, 520}, "Notes",
                 {.name = "multiline_prompt_notes", .title_x = 24});
    if (frame.button("Document notes", 772, 196, 168,
                     {.name = "multiline_prompt_open_notes",
                      .primary = true,
                      .height = 44})) {
      draft_notes = saved_notes;
      notes_open = true;
    }
    if (frame.button("Add a note", 952, 196, 168,
                     {.name = "multiline_prompt_open_note", .height = 44})) {
      draft_note = saved_note;
      note_open = true;
    }
    auto notes = frame.column(frame.root.ent(), 772, 264, 348, 372, 14,
                              "multiline_prompt_saved");
    frame.flow_text(notes.ent(), status, 348, 17,
                    {.name = "multiline_prompt_status", .muted = true});
    frame.flow_text(notes.ent(), "Document notes", 348, 19,
                    {.bold = true});
    frame.flow_text(notes.ent(), saved_notes, 348, 17,
                    {.name = "multiline_prompt_saved_notes",
                     .muted = true});
    frame.flow_text(notes.ent(), "Note on this paragraph", 348, 19,
                    {.bold = true});
    frame.flow_text(notes.ent(), saved_note, 348, 17,
                    {.name = "multiline_prompt_saved_note", .muted = true});

    // Only the width is named. The height comes from the line count, which
    // is the feature: asking for eight lines shouldn't mean doing the
    // arithmetic for the field and then again for the dialog.
    const auto field = [] {
      return ComponentConfig{}
          .with_font_size(h720(18.f))
          .with_placeholder("Write the note");
    };
    // The library pins both panels to "modal" and both fields to
    // "dialog_input", and a closed prompt's field is still in the tree,
    // so give each dialog its own names the way DialogPromptShowcase does.
    const auto name_prompt = [](const afterhours::modal::ModalResult &result,
                                const char *panel, const char *input) {
      if (!result)
        return;
      result.ent().addComponentIfMissing<UIComponentDebug>(panel).set(panel);
      for (const auto id : result.cmp().children) {
        auto child = UICollectionHolder::getEntityForID(id);
        if (!child.valid() || !child.asE().has<UIComponentDebug>())
          continue;
        if (child.asE().get<UIComponentDebug>().name() == "dialog_input")
          child.asE().get<UIComponentDebug>().set(input);
      }
    };
    const bool notes_was_open = notes_open;
    const auto notes_result = afterhours::modal::prompt(
        context,
        mk(entity, ScreenFrame::identity("multiline_prompt_notes_dialog", {})),
        notes_open, draft_notes, "Document notes",
        "Notes stay with the document.", "Save notes", "Cancel",
        afterhours::DialogConfig{}
            .with_width(h720(620.f))
            .with_font(frame.font)
            .with_multiline_input(8)
            .with_input_config(field()));
    name_prompt(notes_result, "multiline_notes_panel",
                "multiline_notes_input");
    if (notes_was_open && notes_result.confirmed()) {
      saved_notes = draft_notes;
      status =
          std::format("Document notes saved: {} lines", lines_in(saved_notes));
    } else if (notes_was_open &&
               (notes_result.cancelled() || notes_result.dismissed())) {
      draft_notes = saved_notes;
      status = "Document notes unchanged";
    }

    const bool note_was_open = note_open;
    const auto note_result = afterhours::modal::prompt(
        context,
        mk(entity, ScreenFrame::identity("multiline_prompt_note_dialog", {})),
        note_open, draft_note, "Add a note", "A note on this paragraph.",
        "Save note", "Cancel",
        afterhours::DialogConfig{}
            .with_width(h720(460.f))
            .with_font(frame.font)
            .with_multiline_input(3)
            .with_input_config(field()));
    name_prompt(note_result, "multiline_note_panel", "multiline_note_input");
    if (note_was_open && note_result.confirmed()) {
      saved_note = draft_note;
      status = std::format("Paragraph note saved: {} lines",
                           lines_in(saved_note));
    } else if (note_was_open &&
               (note_result.cancelled() || note_result.dismissed())) {
      draft_note = saved_note;
      status = "Paragraph note unchanged";
    }
  }
};

REGISTER_EXAMPLE_SCREEN(multiline_prompt_lab, "System Demos",
                        "small and large prompts whose fields hold more "
                        "than one line",
                        MultilinePromptLab)
