#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <algorithm>
#include <vector>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

struct DocumentSpansLab : ScreenSystem<UIContext<InputAction>> {
  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(context, entity, theme_presets::cozy_kraft(),
                              ScreenOptions{.bg_name = "document_spans_bg",
                                            .lab_defaults = true});
    const float s = frame.s;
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
    const auto highlight =
        afterhours::colors::lighten(frame.theme.warning, 0.35f);
    const auto plain = [ink](std::string text) {
      return TextSpan{std::move(text), ink};
    };
    const auto script = [ink](std::string text, TextBaseline where) {
      return TextSpan{.text = std::move(text), .color = ink, .baseline = where};
    };
    const float notes_w = 252;
    const float main_w = content_w - 80 - notes_w - 40;
    auto main = frame.column(frame.root.ent(), left + 40, 238, main_w,
                             page_h - 150, 16, "document_spans_main");

    // No pinned line height, or the large initial would overflow it.
    const auto paragraph = [&](std::vector<TextSpan> spans,
                               const std::string &name) {
      return div(
          context, mk(main.ent(), ScreenFrame::identity(name, {})),
          ComponentConfig{}
              .with_size(
                  {pixels(main_w * s), Size{Dim::Text, 0.f, 1.f}})
              .with_styled_label(std::move(spans))
              .with_font(frame.font, pixels(23 * s))
              .with_font_size(23 * s)
              .with_custom_text_color(ink)
              .with_text_overflow(TextOverflow::Wrap)
              .with_background(Theme::Usage::None)
              .with_corner_radius(0)
              .with_skip_grid_snap(frame.skip_grid_snap)
              .with_ignore_pointer_events()
              .with_debug_name(name));
    };

    const TextSpan initial{.text = "T", .color = frame.theme.error,
                           .size_scale = 2.6f};
    const TextSpan marked{.text = "Wait until the soil has held ten degrees "
                                  "for three mornings in a row, then plant "
                                  "everything at once.",
                          .color = ink,
                          .background_color = highlight};
    const TextSpan struck{.text = "March", .color = frame.theme.error,
                          .strikethrough = true};
    paragraph(
              {initial,
               plain("he beds along the harbour wall warm up later than "
                     "the ones inland, and the seedlings know it. "),
               marked,
               plain(" That is the whole secret, according to everyone "
                     "who has gardened here long enough to be tired of "
                     "losing tomatoes in "),
               struck, plain(" April.")},
              "document_spans_opening");

    paragraph(
        {plain("Inside the glasshouse it is another story. The vents "
               "open when CO"),
         script("2", TextBaseline::Subscript),
         plain(" climbs, the misters put H"),
         script("2", TextBaseline::Subscript),
         plain("O back into the air, and 240 m"),
         script("2", TextBaseline::Superscript),
         plain(" of beds holds the heat of a sunny hour long after the "
               "wall outside has gone cold.")},
        "document_spans_glasshouse");

    const TextSpan link{.text = "tide and frost table",
                        .color = frame.theme.error, .underline = true};
    const TextSpan note{.text = "1", .color = frame.theme.error,
                        .baseline = TextBaseline::Superscript,
                        .size_scale = 0.55f,
                        .baseline_shift_em = -0.55f};
    paragraph(
        {plain("Check the "), link,
         plain(" before a mild weekend persuades you. One cold night "
               "does more damage than a cold week, because the plants "
               "have started to grow"),
         note, plain(".")},
        "document_spans_frost");

    paragraph(
        {plain("By May, nobody remembers waiting. The wall holds the "
               "afternoon sun, and the tomatoes catch up with the "
               "inland ones.")},
        "document_spans_closing");

    const TextSpan price{.text = "$6", .color = ink, .size_scale = 1.6f};
    const TextSpan cents{.text = "50", .color = ink,
                         .baseline = TextBaseline::Superscript,
                         .size_scale = 0.6f,
                         .baseline_shift_em = -0.85f};
    const TextSpan small{.text = " Deposit returns with the tray.",
                         .color = frame.muted, .size_scale = 0.72f};
    paragraph(
        {plain("Seedlings are "), price, cents, plain(" a tray."), small},
        "document_spans_price");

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
