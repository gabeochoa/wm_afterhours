#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <array>
#include <cmath>
#include <format>
#include <string>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// One editor, two docked panels. The outline takes the left edge and
// Problems nests along the bottom of whatever room is left, so dragging
// the outline wider really does narrow the bottom panel too. This screen
// owns nothing but the two DockPanelStates and the open chapter -- the
// drag signs, the minima and the collapse strip are the library's.
struct DockPanelLab : ScreenSystem<UIContext<InputAction>> {
  struct Chapter {
    const char *title;
    const char *meta;
    const char *first;
    const char *second;
    const char *third;
    const char *spelling;
    const char *export_note;
  };

  static constexpr std::array<Chapter, 6> CHAPTERS{{
      {"The frozen ink", "1,842 words · edited Tuesday",
       "The harbour office kept its ledger by hand long after the rest "
       "of the port had given in. Every tide got a line, and every line "
       "got a number, and nobody had ever asked what the numbers were "
       "for.",
       "Maren read them first. They told her how far the winter had "
       "got, and whether the page in front of her was the one the "
       "letter meant.",
       "She had written the letter three times by then, and burned "
       "two of them for saying the quiet part too plainly.",
       "Spelling — 2 words to look at",
       "Export — ledger.pdf is current"},
      {"A letter arrives", "2,310 words · edited Thursday",
       "The letter came without a stamp, which the clerk treated as a "
       "personal failing and Maren treated as information. Whoever "
       "sent it had walked it down to the office themselves.",
       "Inside was one page from the old ledger, torn along the fold, "
       "with a single tide circled twice in pencil.",
       "The clerk wanted it reported. Maren wanted it understood "
       "first, which in that office counted as a disagreement.",
       "Spelling — 1 word to look at",
       "Export — the circled tide has no caption"},
      {"What the tide took", "1,497 words · edited Friday",
       "By morning the water had taken the lower step and most of the "
       "jetty's paint. The office book said the tide was ordinary, "
       "which was the first thing in it Maren didn't believe.",
       "She wrote the real height in the margin, then stood looking at "
       "her own handwriting for a long time before she closed the "
       "book.",
       "Outside, the harbour went on being ordinary at the top of "
       "its voice, gulls and rope and somebody's radio.",
       "Spelling — nothing flagged",
       "Export — margin notes are included"},
      {"The harbour ledger", "2,864 words · edited Monday",
       "Forty years of tides fit in eleven books, if the handwriting "
       "stays small. The twelfth book was mostly empty, and that was "
       "where the trouble would have to go.",
       "Maren laid the torn page against its year. The numbers matched "
       "everywhere except the week somebody had circled.",
       "One storm, in a port that priced its insurance by the "
       "ledger. Somebody had been paid for weather that never came.",
       "Spelling — 4 words to look at",
       "Export — 148 pages, 3 margin notes"},
      {"November again", "1,126 words · a first draft",
       "Winter came back the way it always did, one grey morning at a "
       "time. The new clerk asked whether the ledger mattered, and "
       "Maren said the port would find out.",
       "She left the twelfth book open on the desk, weighted with the "
       "pencil, at the first page that was entirely hers.",
       "The pencil was shorter now, and she kept it anyway. Some "
       "evidence you keep because it's evidence, and some because "
       "it fits your hand.",
       "Spelling — 6 words to look at",
       "Export — this chapter isn't in the PDF yet"},
      {"Epilogue", "640 words · a first draft",
       "The harbour lights came on one at a time, and Maren counted "
       "them the way she always did, as if the total might change.",
       "It didn't. That, for once, was the good news.",
       "Maren locked the office, checked the tide out of habit, and "
       "wrote it down in the new book when she got home.",
       "Spelling — nothing flagged",
       "Export — ready when November is"},
  }};

  DockPanelState outline{248.f, false};
  DockPanelState problems{140.f, false};
  size_t chapter = 1;
  // The states hold real pixels, the way a settings file would, while
  // the rest of the lab thinks in 720p design units.
  float last_scale = 1.f;

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto theme = Theme{};
    apply_wm_defaults(theme);
    auto frame = begin_screen(context, entity, theme,
                              ScreenOptions{.bg_name = "dock_panel_bg",
                                            .centered_stage = true,
                                            .stage_width = 1144,
                                            .lab_defaults = true});
    const float s = frame.s;
    if (s != last_scale) {
      outline.size *= s / last_scale;
      problems.size *= s / last_scale;
      last_scale = s;
    }

    const auto action = lab::header(
        frame, "Docked panels",
        "Drag either divider, or put a panel away with its chevron.",
        {.title_name = "dock_panel_title", .action_w = 180});
    if (frame.button("Reset panels", action.x, action.y, action.w,
                     {.name = "dock_panel_reset", .height = action.h})) {
      outline = {248.f * s, false};
      problems = {140.f * s, false};
    }

    // Text that takes the panel's width, because that width is the one
    // thing on this screen nobody gets to know in advance.
    auto text = [&](afterhours::Entity &parent, int key,
                    const std::string &label, float size, bool muted,
                    const std::string &name = "", bool bold = false,
                    float inset = 0.f) {
      auto config = ComponentConfig{}
                        .with_size({percent(1.f),
                                    Size{Dim::Text, 0.f, 1.f}})
                        .with_label(label)
                        .with_font(frame.font, pixels(size * s))
                        .with_font_size(size * s)
                        .with_custom_text_color(muted ? frame.muted
                                                      : frame.ink)
                        .with_text_overflow(TextOverflow::Wrap)
                        .with_text_inset(inset * s, 0.f)
                        .with_background(Theme::Usage::None)
                        .with_corner_radius(0)
                        .with_skip_grid_snap()
                        .with_ignore_pointer_events()
                        .with_debug_name(name);
      if (bold)
        config.with_font_weight(afterhours::colors::FontWeight::Bold);
      return div(context, mk(parent, key), config);
    };
    auto padded = [&](afterhours::Entity &parent, float inset,
                      const std::string &name) {
      return div(
          context, mk(parent, 0),
          ComponentConfig{}
              .with_size({percent(1.f), percent(1.f)})
              .with_flex_direction(FlexDirection::Column)
              .with_padding(Padding{.top = pixels(inset * s),
                                    .left = pixels(inset * s),
                                    .bottom = pixels(inset * s),
                                    .right = pixels(inset * s)})
              .with_gap(pixels(12.f * s))
              .with_background(Theme::Usage::None)
              .with_corner_radius(0)
              .with_skip_grid_snap()
              .with_ignore_pointer_events()
              .with_debug_name(name));
    };

    const auto &open = CHAPTERS[chapter];
    dock_panel(
        context, mk(frame.root.ent()), outline,
        DockPanelConfig{.edge = DockEdge::Left,
                        .title = "Outline",
                        .min_size = 160.f * s,
                        .max_size = 420.f * s,
                        .min_content_size = 420.f * s,
                        .collapsed_size = 32.f * s,
                        .header_height = 38.f * s,
                        .divider_thickness = 4.f * s,
                        .panel_color = frame.theme.raised_surface()},
        [&](afterhours::Entity &body) {
          div(context, mk(body, 40),
              ComponentConfig{}
                  .with_size({percent(1.f), pixels(12.f * s)})
                  .with_background(Theme::Usage::None)
                  .with_corner_radius(0)
                  .with_skip_grid_snap()
                  .with_ignore_pointer_events());
          text(body, 0, "The harbour office", 15, true,
               "dock_outline_book", false, 16);
          // Chapters are the outline's whole job, so picking one really
          // does change the document and its checks.
          for (size_t i = 0; i < CHAPTERS.size(); ++i) {
            const bool selected = i == chapter;
            auto config =
                ComponentConfig{}
                    .with_size({percent(1.f), pixels(44.f * s)})
                    .with_label(std::format("{}   {}", i + 1,
                                            CHAPTERS[i].title))
                    .with_font(frame.font, pixels(17.f * s))
                    .with_alignment(TextAlignment::Left)
                    .with_text_inset(16.f * s, 0.f)
                    .with_text_overflow(TextOverflow::Ellipsis)
                    .with_no_wrap()
                    .with_corner_radius(0)
                    .with_skip_grid_snap()
                    .with_debug_name(std::format("dock_chapter_{}", i));
            if (selected)
              config.with_background(Theme::Usage::Primary);
            else
              config.with_transparent_bg().with_custom_text_color(
                  frame.ink);
            if (button(context, mk(body, 10 + static_cast<int>(i)), config))
              chapter = i;
          }
          text(body, 30, "10,279 words in six chapters", 15, true,
               "dock_outline_total", false, 16);
        },
        [&](afterhours::Entity &content) {
          dock_panel(
              context, mk(content, 0), problems,
              DockPanelConfig{.edge = DockEdge::Bottom,
                              .title = "Problems",
                              .min_size = 76.f * s,
                              .max_size = 240.f * s,
                              .min_content_size = 220.f * s,
                              .collapsed_size = 32.f * s,
                              .header_height = 38.f * s,
                              .divider_thickness = 4.f * s,
                              .panel_color = frame.theme.raised_surface()},
              [&](afterhours::Entity &body) {
                auto inner = padded(body, 14, "dock_problems_inner");
                text(inner.ent(), 0, open.spelling, 16, true,
                     "dock_problems_spelling");
                text(inner.ent(), 1, open.export_note, 16, true,
                     "dock_problems_export");
                text(inner.ent(), 2, "Links — every cross-reference lands",
                     16, true, "dock_problems_links");
              },
              [&](afterhours::Entity &doc) {
                auto inner = padded(doc, 28, "dock_document");
                text(inner.ent(), 0, open.title, 28, false,
                     "dock_document_title", true);
                text(inner.ent(), 1, open.meta, 15, true,
                     "dock_document_meta");
                text(inner.ent(), 2, open.first, 18, false,
                     "dock_document_first");
                text(inner.ent(), 3, open.second, 18, false,
                     "dock_document_second");
                text(inner.ent(), 4, open.third, 18, false,
                     "dock_document_third");
              },
              ComponentConfig{}
                  .with_size({percent(1.f), percent(1.f)})
                  .with_font(frame.font, pixels(17.f * s))
                  .with_background(Theme::Usage::None)
                  .with_corner_radius(0)
                  .with_skip_grid_snap()
                  .with_debug_name("dock_problems"));
        },
        frame.layout(0, 140, 1144, 500)
            .with_font(frame.font, pixels(17.f * s))
            .with_custom_background(frame.theme.surface)
            .with_debug_name("dock_outline"));

    // The sizes are the lab's point, and the collapsed wording says the
    // preference survived rather than leaving a reader to guess.
    auto describe = [&](const char *name, const DockPanelState &state) {
      const long size = std::lround(state.size / s);
      return state.collapsed
                 ? std::format("{} put away at {} px", name, size)
                 : std::format("{} {} px", name, size);
    };
    frame.text(std::format("{}  ·  {}", describe("Outline", outline),
                           describe("Problems", problems)),
               0, 656, 1144, 28, 17,
               {.name = "dock_panel_sizes", .muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(dock_panel_lab, "System Demos",
                        "an editor outline and Problems panel that drag, "
                        "clamp and collapse",
                        DockPanelLab)
