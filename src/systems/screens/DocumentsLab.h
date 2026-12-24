#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <algorithm>
#include <array>
#include <format>
#include <optional>
#include <string>
#include <variant>
#include <vector>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// Nine documents, one strip that can't hold them all. The strip keeps
// readable tabs and puts the rest in its menu, closing stays a request
// this screen answers, and a tab dragged clear of the bar reaches the
// host callback below. That host records the request and says no,
// because WM has one window and inventing a second one out of a card
// would be a picture of a feature, not the feature.
struct DocumentsLab : ScreenSystem<UIContext<InputAction>> {
  struct Content {
    const char *id;
    const char *title;
    const char *meta;
    const char *first;
    const char *second;
    const char *third;
  };

  static constexpr std::array<Content, 9> CONTENTS{{
      {"outline", "Outline", "Six chapters · saved",
       "A ledger keeper finds one week of tides that somebody rewrote, "
       "and the port would rather she hadn't.",
       "The middle still needs a reason for the clerk to stay. "
       "Everything else knows where it's going.",
       "The pencil carries the last act, so it has to appear early and "
       "then be left alone."},
      {"chapter-3", "Chapter 3 — What the tide took",
       "1,497 words · saved",
       "By morning the water had taken the lower step and most of the "
       "jetty's paint. The office book said the tide was ordinary, "
       "which was the first thing in it Maren didn't believe.",
       "She wrote the real height in the margin, then stood looking at "
       "her own handwriting before she closed the book.",
       "Outside, the harbour went on being ordinary at the top of its "
       "voice."},
      {"chapter-4", "Chapter 4 — The harbour ledger",
       "2,864 words · unsaved changes",
       "Forty years of tides fit in eleven books, if the handwriting "
       "stays small. The twelfth book was mostly empty, and that was "
       "where the trouble would have to go.",
       "Maren laid the torn page against its year. The numbers matched "
       "everywhere except the week somebody had circled, and the "
       "difference was exactly one storm.",
       "One storm, in a port that priced its insurance by the ledger. "
       "Somebody had been paid for weather that never came."},
      {"letters", "Letters", "Four letters · saved",
       "The unsigned one, the clerk's apology, the harbourmaster's "
       "threat dressed as a compliment, and the one Maren never sends.",
       "Only the first letter appears whole. The rest arrive the way "
       "letters do, a line at a time and out of order.",
       "Cut the harbourmaster's second compliment. One is funny, two "
       "is a pattern he would notice."},
      {"chapter-5", "Chapter 5 — November again",
       "1,126 words · unsaved changes",
       "Winter came back the way it always did, one grey morning at a "
       "time. The new clerk asked whether the ledger mattered, and "
       "Maren said the port would find out.",
       "She left the twelfth book open on the desk, weighted with the "
       "pencil, at the first page that was entirely hers.",
       "The pencil was shorter now, and she kept it anyway, partly as "
       "evidence and partly because it fit her hand."},
      {"research", "Research", "Tide tables and harbour law · saved",
       "Real ports recorded tides against a datum nobody agreed on, "
       "which is a gift to anybody writing about a disagreement in a "
       "ledger.",
       "The harbourmaster could fine a boat for leaving on a falling "
       "tide. That rule does more plot work than the storm does.",
       "Spring tides aren't about spring. Maren would know that, and "
       "the narration has to as well."},
      {"notes", "Notes", "Loose ends · unsaved changes",
       "Who circled the tide? Decide before the epilogue, because the "
       "answer changes what the pencil means.",
       "Also: the clerk needs a name, the cat needs cutting, and "
       "November happens twice.",
       "Ask the beta reader whether the clerk reads as guilty too "
       "early. He probably does."},
      {"epilogue", "Epilogue", "640 words · saved",
       "The harbour lights came on one at a time, and Maren counted "
       "them the way she always did, as if the total might change.",
       "It didn't. That, for once, was the good news.",
       "She locked the office, checked the tide out of habit, and "
       "wrote it down when she got home."},
      {"appendix", "Appendix", "The eleven books · unsaved changes",
       "One row per ledger: years, keeper, and the state the binding "
       "was in when Maren found it.",
       "Nobody will read this, and the book is better for knowing it.",
       "Book nine lost its cover in 1962 and nobody wrote down how, "
       "which the novel should probably fix."},
  }};

  static std::vector<TabItem> initial_documents() {
    return {{"outline", "Outline", false, true},
            {"chapter-3", "Chapter 3", false, true},
            {"chapter-4", "Chapter 4", true, true},
            {"letters", "Letters", false, true},
            {"chapter-5", "Chapter 5", true, true},
            {"research", "Research", false, true},
            {"notes", "Notes", true, true},
            {"epilogue", "Epilogue", false, true},
            {"appendix", "Appendix", true, true}};
  }

  std::vector<TabItem> documents = initial_documents();
  size_t active = 2;
  std::string pending_close;
  std::string notice;
  std::optional<TabDetachRequest> detach_request;
  std::string detach_answer;

  void close_document(const std::string &id) {
    const auto it = std::find_if(documents.begin(), documents.end(),
                                 [&](const TabItem &tab) {
                                   return tab.id == id;
                                 });
    if (it == documents.end())
      return;
    const std::string label = it->label;
    const std::string open_id =
        documents.empty() ? "" : documents[active].id;
    documents.erase(it);
    pending_close.clear();
    notice = std::format("{} closed.", label);
    if (documents.empty()) {
      active = 0;
      return;
    }
    const auto open = std::find_if(documents.begin(), documents.end(),
                                   [&](const TabItem &tab) {
                                     return tab.id == open_id;
                                   });
    active = open == documents.end()
                 ? std::min(active, documents.size() - 1)
                 : static_cast<size_t>(open - documents.begin());
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto theme = Theme{};
    apply_wm_defaults(theme);
    auto frame = begin_screen(context, entity, theme,
                              ScreenOptions{.bg_name = "documents_bg",
                                            .centered_stage = true,
                                            .stage_width = 1144,
                                            .lab_defaults = true});
    const float s = frame.s;

    const auto action = lab::header(
        frame, "Documents",
        "Close, reorder or drag a tab out. The menu holds what won't fit.",
        {.title_name = "documents_title", .action_w = 196});
    if (frame.button("Reset documents", action.x, action.y, action.w,
                     {.name = "documents_reset", .height = action.h})) {
      documents = initial_documents();
      // Outline, not Chapter 4: the strip slides its window as little
      // as it can, so reopening a tab that's already in view would
      // leave the front of the strip hidden.
      active = 0;
      pending_close.clear();
      notice.clear();
      detach_request.reset();
      detach_answer.clear();
    }

    TabStripConfig strip;
    strip.min_tab_width = 168.f * s;
    strip.max_tab_width = 210.f * s;
    strip.overflow_width = 52.f * s;
    // A clean document just closes. An unsaved one is the app's
    // decision, which is why the strip only asks.
    strip.on_close = [&](const TabCloseRequest &request) {
      if (request.dirty)
        pending_close = request.id;
      else
        close_document(request.id);
    };
    strip.on_reorder = [&](const TabReorder &move) {
      if (apply_tab_reorder(documents, active, move))
        notice = std::format("{} moved to position {} of {}.",
                             documents[move.to].label, move.to + 1,
                             documents.size());
    };
    strip.detachable = true;
    strip.detach_distance = 28.f * s;
    strip.detach_host =
        [&](const TabDetachRequest &request) -> TabDetachResult {
      detach_request = request;
      return TabDetachUnsupported{
          "WM has one window, so there's nowhere to put it"};
    };
    strip.on_detach_result = [&](const TabDetachRequest &request,
                                 const TabDetachResult &result) {
      detach_request = request;
      detach_answer =
          std::holds_alternative<TabDetachUnsupported>(result)
              ? std::get<TabDetachUnsupported>(result).reason
              : "the host didn't take it";
    };
    // The page goes down first so the strip's menu and detach card,
    // which hang below it, keep the paint order the library gave them.
    div(context, mk(frame.root.ent()),
        frame.layout(0, 186, 1144, 462)
            .with_custom_background(frame.theme.surface)
            .with_ignore_pointer_events()
            .with_debug_name("documents_page"));
    tab_strip(context, mk(frame.root.ent()), documents, active, strip,
              frame.layout(0, 140, 1144, 46)
                  .with_font(frame.font, pixels(16.f * s))
                  .with_drag_motion()
                  .with_debug_name("documents_strip"));

    if (documents.empty()) {
      frame.text("No documents open. Reset documents brings the nine back.",
                 36, 220, 700, 34, 20, {.name = "documents_empty"});
    } else {
      active = std::min(active, documents.size() - 1);
      const auto content =
          std::find_if(CONTENTS.begin(), CONTENTS.end(),
                       [&](const Content &c) {
                         return documents[active].id == c.id;
                       });
      const Content &open =
          content == CONTENTS.end() ? CONTENTS[0] : *content;
      auto page = frame.column(frame.root.ent(), 36, 216, 692, 396, 14,
                               "documents_open");
      frame.flow_text(page.ent(), open.title, 692, 28,
                      {.name = "documents_open_title", .bold = true});
      frame.flow_text(page.ent(), open.meta, 692, 15,
                      {.name = "documents_open_meta", .muted = true});
      frame.flow_text(page.ent(), open.first, 692, 18,
                      {.name = "documents_open_first"});
      frame.flow_text(page.ent(), open.second, 692, 18,
                      {.name = "documents_open_second"});
      frame.flow_text(page.ent(), open.third, 692, 18,
                      {.name = "documents_open_third"});
    }

    // What the host was asked for, kept where a reader can check it
    // against the drag they just did.
    frame.panel(772, 216, 336, 396, "documents_host");
    frame.text("Detach requests", 796, 236, 288, 30, 20,
               {.name = "documents_host_title", .bold = true});
    if (!detach_request) {
      frame.text("Drag a tab well clear of the strip and let go. The "
                 "host records what it was asked for, even when it "
                 "can't honour it.",
                 796, 282, 288, 80, 16,
                 {.name = "documents_host_empty", .muted = true});
    } else {
      const auto &request = *detach_request;
      frame.text(request.label, 796, 282, 288, 30, 20,
                 {.name = "documents_host_document", .bold = true});
      frame.text(std::format("Document {} · {}", request.index + 1,
                             request.dirty ? "unsaved changes" : "saved"),
                 796, 322, 288, 26, 16,
                 {.name = "documents_host_state", .muted = true});
      frame.text(std::format("Released at {:.0f}, {:.0f}",
                             request.release_pointer.x,
                             request.release_pointer.y),
                 796, 354, 288, 26, 16,
                 {.name = "documents_host_release", .muted = true});
      frame.text(std::format("Floating tab {:.0f} × {:.0f} at {:.0f}, "
                             "{:.0f}",
                             request.release_rect.width,
                             request.release_rect.height,
                             request.release_rect.x,
                             request.release_rect.y),
                 796, 386, 288, 26, 16,
                 {.name = "documents_host_rect", .muted = true});
      frame.text(std::format("The host said no: {}. {} stayed in the "
                             "strip.",
                             detach_answer, request.label),
                 796, 430, 288, 80, 16, {.name = "documents_host_answer"});
    }

    if (!pending_close.empty()) {
      const auto pending =
          std::find_if(documents.begin(), documents.end(),
                       [&](const TabItem &tab) {
                         return tab.id == pending_close;
                       });
      const std::string label =
          pending == documents.end() ? pending_close : pending->label;
      frame.text(std::format("{} has unsaved changes. Close it anyway?",
                             label),
                 0, 664, 780, 28, 17, {.name = "documents_pending"});
      if (frame.button("Keep editing", 800, 658, 160,
                       {.name = "documents_keep", .height = 38}))
        pending_close.clear();
      if (frame.button("Close anyway", 972, 658, 172,
                       {.name = "documents_close_anyway",
                        .primary = true,
                        .height = 38}))
        close_document(pending_close);
    } else {
      const size_t unsaved = static_cast<size_t>(std::count_if(
          documents.begin(), documents.end(),
          [](const TabItem &tab) { return tab.dirty; }));
      std::string line =
          std::format("{} documents  ·  {} unsaved", documents.size(),
                      unsaved);
      if (!notice.empty())
        line = std::format("{}  ·  {}", line, notice);
      frame.text(line, 0, 664, 1144, 28, 17,
                 {.name = "documents_status", .muted = true});
    }
  }
};

REGISTER_EXAMPLE_SCREEN(documents_lab, "System Demos",
                        "nine documents with overflow, close requests, "
                        "drag reorder and a detach host",
                        DocumentsLab)
