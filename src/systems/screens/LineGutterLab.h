#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/plugins/polyline.h>
#include <array>
#include <format>
#include <set>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

struct LineGutterLab : ScreenSystem<UIContext<InputAction>> {
  static constexpr size_t LINE_COUNT = 256;
  static constexpr float LINE_HEIGHT = 26.f;
  static constexpr float OPENING_OFFSET = 101.f * LINE_HEIGHT + 13.f;

  std::set<size_t> breakpoints{101, 106, 113, 118};
  size_t current_line = 108;
  bool posed = false;
  bool return_requested = false;
  float last_scale = 1.f;

  static const char *line_text(size_t line) {
    static const std::array<const char *, 32> TEXT = {
        "The harbour office kept its ledger by hand",
        "long after the rest of the port had given in.",
        "Every tide got a line, and every line got a number,",
        "so a clerk could name a morning without describing it.",
        "Maren learned the numbers before she learned the names",
        "of the boats, and she trusted them more.",
        "A number could not be flattered or hurried.",
        "It only said where the morning had been filed.",
        "",
        "On the last day of November the ink froze in the well.",
        "She wrote in pencil and pressed harder than she needed,",
        "while the stove ticked and the windows went white.",
        "The ferry came in late, carrying one passenger",
        "and a crate nobody had signed for.",
        "Maren wrote both down in the same careful hand.",
        "The passenger watched her do it, and said nothing.",
        "",
        "By noon the crate had been claimed twice,",
        "once by the chandler and once by a man",
        "who would not give his name to the ledger.",
        "Maren turned back three pages to check the tide,",
        "because the tide, at least, had never lied to her.",
        "Line by line, the winter made its case.",
        "She was still reading when the light went.",
        "",
        "The next morning began with gulls and bad coffee.",
        "Someone had left the office door unlocked,",
        "and the ledger open at a page she did not remember.",
        "Her own handwriting looked back at her,",
        "neat as ever, saying something she had not written.",
        "She checked the number first. She always did.",
        "Then she went to find the harbour master.",
    };
    return TEXT[line % TEXT.size()];
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{
            .bg_name = "line_gutter_bg",
            .centered_stage = true,
            .stage_width = 1144,
            .lab_defaults = true,
        });
    const float s = frame.s;
    const auto action = lab::header(
        frame, "Line gutter",
        "Breakpoints, numbers and folds stay beside the lines they name.",
        {.title_name = "line_gutter_title", .action_w = 220});
    if (frame.button("Return to line 102", action.x, action.y, action.w,
                     {.name = "line_gutter_return", .height = action.h}))
      return_requested = true;

    lab::section(frame, {0, 140, 820, 536}, "",
                 {.name = "line_gutter_editor_panel"});
    frame.text("harbour-ledger.txt", 20, 156, 400, 28, 20, {.bold = true});
    frame.text("256 lines", 660, 158, 140, 26, 17,
               {.muted = true, .alignment = TextAlignment::Right});

    auto editor = hstack(
        context, mk(frame.root.ent()),
        frame.layout(16, 198, 788, 442)
            .with_custom_background(frame.theme.background)
            .with_border(frame.theme.control_border(), 1.f)
            .with_debug_name("line_gutter_editor"));
    // Reserve first: the gutter reads its offset, layout keeps it right.
    auto document_pair = mk(editor.ent(), 1);
    auto [document_entity, document_parent] = deref(document_pair);
    (void)document_parent;

    const auto slot_box = [](const std::string &name = "") {
      return ComponentConfig{}
          .with_size(ComponentSize{percent(1.f), percent(1.f)})
          .with_transparent_bg()
          .with_ignore_pointer_events()
          .with_skip_tabbing(true)
          .with_debug_name(name);
    };
    GutterColumn marks;
    marks.name = "breakpoints";
    marks.width = 20 * s;
    marks.render = [this, &context, &frame, s, slot_box](afterhours::Entity &slot,
                                                size_t line) {
      if (!breakpoints.contains(line))
        return;
      div(context, mk(slot, 0),
          slot_box(std::format("gutter_dot_{}", line))
              .with_on_draw_fg([s, color = frame.theme.error](
                                   RectangleType r) {
                afterhours::draw_circle_v(
                    {r.x + r.width / 2.f, r.y + r.height / 2.f}, 6.f * s,
                    color);
              }));
    };
    GutterColumn folds;
    folds.name = "folds";
    folds.width = 18 * s;
    folds.clickable = false;
    folds.render = [&context, &frame, s, slot_box](afterhours::Entity &slot,
                                          size_t line) {
      if (line != 101 && line != 108 && line != 115 && line != 118)
        return;
      const bool open = line != 115;
      div(context, mk(slot, 0),
          slot_box()
              .with_on_draw_fg(
                  [open, s, color = frame.theme.font_muted](RectangleType r) {
                    afterhours::polyline::draw_chevron_in_rect(
                        RectangleType{r.x + 4.f * s, r.y + 8.f * s,
                                      r.width - 8.f * s, r.height - 16.f * s},
                        open ? afterhours::polyline::ChevronDirection::Down
                             : afterhours::polyline::ChevronDirection::Right,
                        2.f * s, color);
                  }));
    };

    auto gutter = line_gutter(
        context, mk(editor.ent(), 0),
        LineGutterConfig{
            .line_count = LINE_COUNT,
            .line_height = LINE_HEIGHT * s,
            .scroll_offset = OPENING_OFFSET * s,
            .scroll_source = &document_entity,
            .current_line = current_line,
            .columns = {marks, GutterColumn::numbers(), folds},
            .column_gap = 2.f * s,
            .horizontal_padding = 6.f * s,
        },
        ComponentConfig{}
            .with_font(frame.font, pixels(15 * s))
            .with_debug_name("line_gutter_gutter"));
    if (gutter) {
      if (gutter.click->column_name == "breakpoints") {
        const size_t line = gutter.click->line;
        if (!breakpoints.erase(line))
          breakpoints.insert(line);
      } else if (gutter.click->column_name == "line_numbers") {
        current_line = gutter.click->line;
      }
    }

    auto document = div(
        context, document_pair,
        ComponentConfig{}
            .with_size(ComponentSize{expand(), percent(1.f)})
            .with_overflow(Overflow::Scroll, Axis::Y)
            .with_flex_direction(FlexDirection::Column)
            .with_custom_background(frame.theme.background)
            .with_debug_name("line_gutter_document"));
    if (document.ent().has<HasScrollView>()) {
      auto &scroll = document.ent().get<HasScrollView>();
      if (!posed || return_requested) {
        scroll.scroll_to({0.f, OPENING_OFFSET * s});
        posed = true;
        return_requested = false;
      } else if (s != last_scale && last_scale > 0.f) {
        // Offset is pixels, line height design units: rescale on resize.
        const float ratio = s / last_scale;
        scroll.scroll_to(
            {scroll.scroll_offset.x * ratio, scroll.scroll_offset.y * ratio});
      }
      last_scale = s;
    }
    const auto current_wash = afterhours::colors::mix(
        frame.theme.surface, frame.theme.accent, 0.28f);
    for (size_t i = 0; i < LINE_COUNT; i++) {
      const bool current = i == current_line;
      div(context, mk(document.ent(), static_cast<int>(i)),
          ComponentConfig{}
              .with_label(line_text(i))
              .with_size(ComponentSize{percent(1.f), pixels(LINE_HEIGHT * s)})
              .with_alignment(TextAlignment::Left)
              .with_text_inset(16.f * s, 0.f)
              .with_font(frame.font, pixels(17 * s))
              .with_text_overflow(TextOverflow::Ellipsis)
              .with_custom_text_color(current ? frame.theme.font
                                              : frame.theme.font_muted)
              .with_auto_text_color(false)
              .with_custom_background(current ? current_wash
                                              : frame.theme.background)
              .with_corner_radius(0)
              .with_skip_grid_snap()
              .with_skip_tabbing(true)
              .with_debug_name(std::format("line_gutter_doc_{}", i)));
    }

    lab::section(frame, {844, 140, 300, 536}, "",
                 {.name = "line_gutter_side"});
    frame.text("What the gutter built", 868, 160, 252, 30, 21,
               {.bold = true});
    const std::array<std::pair<std::string, std::string>, 4> rows = {{
        {"Lines on screen",
         gutter.last_line > gutter.first_line
             ? std::format("{}-{}", gutter.first_line + 1, gutter.last_line)
             : "none"},
        {"Current line", std::format("{}", current_line + 1)},
        {"Breakpoints", std::format("{}", breakpoints.size())},
        {"Document", "256 lines"},
    }};
    lab::readouts(frame, 868, 208, 252, rows,
                  {.row_h = 30, .size = 17, .label_w = 150,
                   .name_prefix = "line_gutter_readout"});
    frame.text("Only the lines touching the viewport get slots, and the "
               "half rows at both edges keep their real offsets instead of "
               "snapping to the top.",
               868, 356, 252, 110, 17, {.muted = true});
    frame.text("Scroll the document and the numbers follow its rendered "
               "offset, not the one it's easing toward.",
               868, 476, 252, 86, 17, {.muted = true});
    frame.text("Click a breakpoint slot to toggle it, or a number to make "
               "that line current.",
               868, 574, 252, 78, 17, {.muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(line_gutter_lab, "System Demos",
                        "a scrolled manuscript whose gutter follows it",
                        LineGutterLab)
