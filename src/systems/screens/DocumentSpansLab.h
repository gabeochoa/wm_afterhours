#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <algorithm>
#include <vector>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// Span highlights and span sizes in one article, because that's where a
// word processor meets them together. Every paragraph measures itself
// with Dim::Text and the page follows the window's width, so resizing
// moves the wrap: the highlight gets a band on each line it lands on,
// and only the first line grows for the large initial.
struct DocumentSpansLab : ScreenSystem<UIContext<InputAction>> {
  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(context, entity, theme_presets::cozy_kraft(),
                              ScreenOptions{.bg_name = "document_spans_bg",
                                            .lab_defaults = true});
    const float s = frame.s;
    // Design units, but not a fixed stage: a wider window makes a wider
    // page at the same type size, which is what moves the wrap.
    const float visible_w = context.screen_width / s;
    const float visible_h = context.screen_height / s;
    const float content_w = std::min(visible_w - 136.f, 1560.f);
    const float left = (visible_w - content_w) / 2.f;
    lab::header(
        frame, "Document spans",
        "Highlights wrap with the text, and one line grows for the run "
        "that needs it.",
        {.title_name = "document_spans_title",
         .x = left,
         .y = 16,
         .w = content_w,
         .h = 82,
         .title_y = 8,
         .title_h = 38,
         .title_size = 30,
         .subtitle_y = 50,
         .subtitle_h = 24,
         .subtitle_size = 18});

    const float page_h = visible_h - 136.f;
    frame.panel(left, 112, content_w, page_h, "document_spans_page");
    frame.text("THE HARBOUR GARDENER, APRIL", left + 40, 130,
               content_w - 80, 22, 15, {.muted = true});
    frame.text("Plant after the last frost", left + 40, 154, content_w - 80,
               40, 33, {.name = "document_spans_headline", .bold = true});
    frame.text("Words by June Park, the glasshouse on the harbour wall",
               left + 40, 198, content_w - 80, 22, 16, {.muted = true});

    const auto ink = frame.ink;
    // The theme's warning amber, lifted toward paper so the ink on it
    // stays readable.
    const auto highlight =
        afterhours::colors::lighten(frame.theme.warning, 0.35f);
    const auto plain = [ink](std::string text) {
      return TextSpan{std::move(text), ink};
    };
    const auto script = [ink](std::string text, TextBaseline where) {
      TextSpan span{std::move(text), ink};
      span.baseline = where;
      return span;
    };
    // Styled text that measures itself, the flow_text recipe with runs.
    // No pinned line height: a pinned row is the caller's row, and the
    // large initial would overflow it instead of growing its line.
    const auto paragraph = [&](afterhours::Entity &parent,
                               std::vector<TextSpan> spans, float w,
                               float size, const std::string &name) {
      return div(
          context, mk(parent, ScreenFrame::identity(name, {})),
          ComponentConfig{}
              .with_size(
                  {pixels(w * s), Size{Dim::Text, 0.f, 1.f}})
              .with_styled_label(std::move(spans))
              .with_font(frame.font, pixels(size * s))
              .with_font_size(size * s)
              .with_custom_text_color(ink)
              .with_text_overflow(TextOverflow::Wrap)
              .with_background(Theme::Usage::None)
              .with_corner_radius(0)
              .with_skip_grid_snap(frame.skip_grid_snap)
              .with_ignore_pointer_events()
              .with_debug_name(name));
    };

    const float notes_w = 252;
    const float main_w = content_w - 80 - notes_w - 40;
    auto main = frame.column(frame.root.ent(), left + 40, 238, main_w,
                             page_h - 150, 16, "document_spans_main");

    TextSpan initial{"T", frame.theme.error};
    initial.size_scale = 2.6f;
    TextSpan marked{"Wait until the soil has held ten degrees for three "
                    "mornings in a row, then plant everything at once.",
                    ink};
    marked.background_color = highlight;
    TextSpan struck{"March", frame.theme.error};
    struck.strikethrough = true;
    paragraph(main.ent(),
              {initial,
               plain("he beds along the harbour wall warm up later than "
                     "the ones inland, and the seedlings know it. "),
               marked,
               plain(" That is the whole secret, according to everyone "
                     "who has gardened here long enough to be tired of "
                     "losing tomatoes in "),
               struck, plain(" April.")},
              main_w, 23, "document_spans_opening");

    paragraph(
        main.ent(),
        {plain("Inside the glasshouse it is another story. The vents "
               "open when CO"),
         script("2", TextBaseline::Subscript),
         plain(" climbs, the misters put H"),
         script("2", TextBaseline::Subscript),
         plain("O back into the air, and 240 m"),
         script("2", TextBaseline::Superscript),
         plain(" of beds holds the heat of a sunny hour long after the "
               "wall outside has gone cold.")},
        main_w, 23, "document_spans_glasshouse");

    TextSpan link{"tide and frost table", frame.theme.error};
    link.underline = true;
    TextSpan note{"1", frame.theme.error};
    note.baseline = TextBaseline::Superscript;
    note.size_scale = 0.55f;
    note.baseline_shift_em = -0.55f;
    paragraph(
        main.ent(),
        {plain("Check the "), link,
         plain(" before a mild weekend persuades you. One cold night "
               "does more damage than a cold week, because the plants "
               "have started to grow"),
         note, plain(".")},
        main_w, 23, "document_spans_frost");

    paragraph(
        main.ent(),
        {plain("By May, nobody remembers waiting. The wall holds the "
               "afternoon sun, and the tomatoes catch up with the "
               "inland ones.")},
        main_w, 23, "document_spans_closing");

    TextSpan price{"$6", ink};
    price.size_scale = 1.6f;
    TextSpan cents{"50", ink};
    cents.baseline = TextBaseline::Superscript;
    cents.size_scale = 0.6f;
    cents.baseline_shift_em = -0.85f;
    TextSpan small{" Deposit returns with the tray.",
                   frame.muted};
    small.size_scale = 0.72f;
    paragraph(
        main.ent(),
        {plain("Seedlings are "), price, cents, plain(" a tray."), small},
        main_w, 23, "document_spans_price");

    auto notes = frame.column(frame.root.ent(), left + content_w - 40 - notes_w,
                              238, notes_w, page_h - 150, 14,
                              "document_spans_notes");
    frame.flow_text(notes.ent(), "Editor's notes", notes_w, 20,
                    {.bold = true});
    frame.flow_text(notes.ent(),
                    "June moved the planting date after last year's late "
                    "frost took the first tray of tomatoes.",
                    notes_w, 17, {.muted = true});
    frame.flow_text(notes.ent(),
                    "The frost table now covers six weeks instead of "
                    "four, and it names the wall separately from the "
                    "inland beds.",
                    notes_w, 17, {.muted = true});
    frame.flow_text(notes.ent(),
                    "1  Dates are for the harbour wall. Inland beds run "
                    "about a week ahead.",
                    notes_w, 17,
                    {.name = "document_spans_footnote", .muted = true});
    frame.flow_text(notes.ent(), "Next month", notes_w, 20, {.bold = true});
    frame.flow_text(notes.ent(),
                    "What the glasshouse vents do on the first hot day, "
                    "and why the misters run before sunrise.",
                    notes_w, 17, {.muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(document_spans_lab, "System Demos",
                        "a marked-up article with wrapping highlights, "
                        "scripts and a large initial",
                        DocumentSpansLab)
