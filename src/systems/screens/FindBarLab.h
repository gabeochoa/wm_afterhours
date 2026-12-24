#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/plugins/ui/find_bar.h>
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// Cmd+F over a real document, including a fold that is not built while it
// is collapsed. The screen registers its text; the library owns the
// shortcut, cycling, focus and the reveal. Beside it, a controller opens
// a text field already filled, focused and selected.
struct FindBarLab : ScreenSystem<UIContext<InputAction>> {
  FindSession find;
  bool seeded = false;
  TextInputController rename;
  bool rename_shown = false;
  std::string rename_text = "Old name";
  std::string rename_status = "The field does not exist yet.";

  static constexpr const char *INTRO =
      "The invoice for the north pier arrived with the morning ferry. "
      "Another invoice covered rope, paint and two days of crane hire.";
  static constexpr const char *NOTES =
      "The last invoice is filed under winter stores, beside the lamp oil "
      "and the spare beacon lamp.";
  static constexpr const char *LATER =
      "Repairs finished before noon. The ledger still lists one invoice "
      "for the beacon lamp.";

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    if (!seeded) {
      seeded = true;
      find.set_query("invoice");
    }
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{.bg_name = "find_bar_bg",
                      .centered_stage = true,
                      .stage_width = 1144,
                      .lab_defaults = true});
    const float s = frame.s;
    const auto &theme = frame.theme;
    const auto matched = afterhours::colors::lighten(theme.primary, 0.42f);
    const auto current = afterhours::colors::lighten(theme.warning, 0.35f);
    const auto action = lab::header(
        frame, "Find in the harbour log",
        "Press Cmd+F, then Enter. The fold opens when its hit is current.",
        {.title_name = "find_bar_title", .action_w = 190});
    if (frame.button("Find (Cmd+F)", action.x, action.y, action.w,
                     {.name = "open_find", .height = action.h}))
      find.open();

    lab::section(frame, {0, 140, 744, 520}, "Harbour log",
                 {.name = "find_document"});
    auto page = frame.column(frame.root.ent(), 20, 196, 704, 420, 18,
                             "find_page");
    const auto paragraph = [&](const char *id, const char *text, float h,
                               int key) {
      auto result = div(
          context, mk(page.ent(), key),
          ComponentConfig{}
              .with_styled_label(
                  find.spans_for(id, text, theme.font, matched, current))
              .with_size({pixels(704 * s), pixels(h * s)})
              .with_font("AtkinsonMock", pixels(21 * s))
              .with_text_overflow(TextOverflow::Wrap)
              .with_background(Theme::Usage::None)
              .with_corner_radius(0)
              .with_skip_grid_snap()
              .with_ignore_pointer_events()
              .with_debug_name(std::format("find_{}", id)));
      find.add_element(id, text, result.ent());
    };
    paragraph("intro", INTRO, 84, 1);
    searchable_disclosure(
        context, mk(page.ent(), 2), find, "notes", "Winter stores", NOTES,
        [&](afterhours::Entity &body) {
          div(context, mk(body, 0),
              ComponentConfig{}
                  .with_styled_label(
                      find.spans_for("notes", NOTES, theme.font, matched,
                                     current))
                  .with_size({pixels(680 * s), pixels(72 * s)})
                  .with_font("AtkinsonMock", pixels(21 * s))
                  .with_text_overflow(TextOverflow::Wrap)
                  .with_text_inset(12 * s, 8 * s)
                  .with_background(Theme::Usage::None)
                  .with_ignore_pointer_events()
                  .with_debug_name("find_notes_body"));
        },
        DisclosureConfig{.header_height = 48 * s, .chevron_size = 16 * s},
        ComponentConfig{}
            .with_size({pixels(704 * s), children()})
            .with_custom_background(theme.raised_surface())
            .with_custom_text_color(theme.font)
            .with_font("AtkinsonMock", pixels(20 * s))
            .with_corner_radius(10 * s)
            .with_debug_name("find_notes")
            .with_debug_name_prefix("winter"));
    paragraph("later", LATER, 84, 3);
    paragraph("times",
              "Ferries leave on the hour. The crane is booked until "
              "Thursday, and the north pier stays closed to cars.",
              72, 4);
    frame.text(find.is_open()
                   ? std::format("{} hit(s) for \"{}\". Enter steps, "
                                 "Shift+Enter steps back, Escape closes.",
                                 find.matches().size(), find.query())
                   : std::string("Find is closed. Four invoices are in the "
                                 "log, one of them folded away."),
               20, 624, 704, 28, 17,
               {.name = "find_status", .muted = true});

    lab::section(frame, {760, 140, 384, 520}, "Text field doors",
                 {.name = "doors_panel"});
    frame.text("The caller asks before the field exists: set this text, "
               "take focus, select only the last word.",
               780, 196, 344, 72, 18, {.muted = true, .key = 301});
    if (frame.button(rename_shown ? "Open it again" : "Open rename field",
                     780, 282, 220,
                     {.name = "open_rename", .height = 48, .font_size = 18})) {
      // Queued before the field builds below, so its first build is the
      // one that focuses it. A frame-late focus would miss typing.
      rename.set_text("Invoice for rope").request_focus().select(12, 16);
      rename_shown = true;
      rename_status = "Opened with \"rope\" selected.";
    }
    if (rename_shown) {
      text_input(context,
                 mk(frame.root.ent(), ScreenFrame::identity("rename_field", {})),
                 rename_text, rename,
                 frame.layout(780, 356, 344, 52)
                     .with_font("AtkinsonMock", pixels(20 * s))
                     .with_custom_background(theme.background)
                     .with_border(theme.control_border(), pixels(1 * s))
                     .with_corner_radius(8 * s)
                     .with_debug_name("rename_field"));
      if (frame.button("Select all", 780, 432, 150,
                       {.name = "rename_select_all",
                        .height = 44,
                        .font_size = 17})) {
        rename.request_focus().select_all();
        rename_status = "Everything selected.";
      }
      if (frame.button("Caret at start", 946, 432, 178,
                       {.name = "rename_caret",
                        .height = 44,
                        .font_size = 17})) {
        rename.request_focus().set_caret(0);
        rename_status = "Caret at the start.";
      }
    }
    frame.text(rename_status, 780, 512, 344, 32, 18,
               {.name = "rename_status", .muted = true});
    frame.text("Each request runs once. Leaving the controller attached "
               "does not keep stealing focus.",
               780, 560, 344, 64, 16, {.muted = true, .key = 302});

    // Last, every frame, open or not: this is what hears Cmd+F and what
    // consumes the text the document just registered. The bar's chrome
    // is fixed-height in the library, so its height does not scale.
    FindBarConfig options;
    options.field = ComponentConfig{}.with_custom_background(
        theme.background);
    find_bar(context,
             mk(frame.root.ent(), ScreenFrame::identity("find_bar", {})), find,
             options,
             frame.layout(224, 148, 500, 54)
                 .with_size({pixels(500 * s), pixels(58)})
                 .with_custom_background(theme.raised_surface())
                 .with_border(theme.control_border(), pixels(1 * s))
                 .with_corner_radius(12 * s)
                 .with_render_layer(50)
                 .with_debug_name("find_bar"));
  }
};

REGISTER_EXAMPLE_SCREEN(find_bar_lab, "System Demos",
                        "Cmd+F over a document with an until-found fold, "
                        "plus caller-set text fields",
                        FindBarLab)
