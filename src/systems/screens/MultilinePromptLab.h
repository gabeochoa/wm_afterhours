#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/plugins/modal.h>
#include <algorithm>
#include <array>
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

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
    static constexpr std::array PARAGRAPHS{
        "The ferry left the harbour before the light did, and for the "
        "first hour there was nothing to look at but the wake and the "
        "gulls deciding whether we were worth following.",
        "Mara kept the logbook open on her knees, not reading it so much "
        "as checking that the dates still added up to the winter she "
        "remembered. Some of them didn't.",
        "By the time the island showed itself, low and grey under a "
        "greener sky, she had already decided which of the two stories "
        "she was going to tell.",
        "The logbook said the crossing took four hours that February. "
        "Her mother had always said six, and said it the way people say "
        "things they intend to keep being true.",
        "She closed the book on her thumb and watched the island get "
        "its details back: the harbour wall first, then the glasshouse, "
        "then the road that had never once gone where the map said.",
    };
    for (size_t i = 0; i < PARAGRAPHS.size(); ++i)
      frame.flow_text(page.ent(), PARAGRAPHS[i], 644, 20,
                      {.key = 10 + static_cast<int>(i)});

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

    // Only width named: height comes from the requested lines.
    const auto dialog = [&](float width, int lines) {
      return afterhours::DialogConfig{}
          .with_width(h720(width))
          .with_font(frame.font)
          .with_multiline_input(lines)
          .with_input_config(ComponentConfig{}
                                 .with_font_size(h720(18.f))
                                 .with_placeholder("Write the note"));
    };
    const auto handle = [&](const afterhours::modal::ModalResult &result,
                            bool was_open, std::string &draft,
                            std::string &saved, const char *what) {
      if (!was_open)
        return;
      if (result.confirmed()) {
        saved = draft;
        status = std::format("{} saved: {} lines", what, lines_in(saved));
      } else if (result.cancelled() || result.dismissed()) {
        draft = saved;
        status = std::format("{} unchanged", what);
      }
    };
    // Closed fields stay in the tree, so each dialog needs its own names.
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
        dialog(620.f, 8));
    name_prompt(notes_result, "multiline_notes_panel",
                "multiline_notes_input");
    handle(notes_result, notes_was_open, draft_notes, saved_notes,
           "Document notes");

    const bool note_was_open = note_open;
    const auto note_result = afterhours::modal::prompt(
        context,
        mk(entity, ScreenFrame::identity("multiline_prompt_note_dialog", {})),
        note_open, draft_note, "Add a note", "A note on this paragraph.",
        "Save note", "Cancel",
        dialog(460.f, 3));
    name_prompt(note_result, "multiline_note_panel", "multiline_note_input");
    handle(note_result, note_was_open, draft_note, saved_note,
           "Paragraph note");
  }
};

REGISTER_EXAMPLE_SCREEN(multiline_prompt_lab, "System Demos",
                        "small and large prompts whose fields hold more "
                        "than one line",
                        MultilinePromptLab)
