#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <array>
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// The target the e2e scroll commands aim at. A script used to guess wheel
// notches and hope the content hadn't grown; these lists are long enough
// that going somewhere by geometry means something, and the panel on the
// right is the script that proves it, not buttons pretending to be one.
struct ScrollCommandsLab : ScreenSystem<UIContext<InputAction>> {
  static constexpr size_t ROWS = 2000;
  static constexpr float ROW_H = 28.f;

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(context, entity, theme_presets::neon_dark(),
                              ScreenOptions{.bg_name = "scroll_commands_bg",
                                            .centered_stage = true,
                                            .stage_width = 1144,
                                            .lab_defaults = true});
    const float s = frame.s;
    const auto &theme = frame.theme;
    lab::header(frame, "Scrolling by geometry",
                "An e2e script names a row or an end, and the library works "
                "out the offset.",
                {.title_name = "scroll_commands_title"});

    // --- a virtual list long enough to jump around in ---------------------
    lab::section(frame, {0, 138, 560, 550}, "Virtual list, 2,000 records",
                 {.name = "sc_virtual_section"});
    frame.text("Only the rows on screen are built. Row 1,500 has no entity "
               "until a script asks for it.",
               20, 184, 520, 44, 16, {.muted = true});
    size_t built = 0;
    auto list = virtual_list(
        context, mk(frame.root.ent(), 100), ROWS, ROW_H,
        [&](size_t i, afterhours::Entity &row) {
          ++built;
          static constexpr std::array<const char *, 4> kinds{
              {"ingest", "render", "export", "archive"}};
          div(context, mk(row, 0),
              ComponentConfig{}
                  .with_size({percent(1.f), pixels(ROW_H)})
                  .with_label(std::format("Record {:04}    {}", i,
                                          kinds[i % kinds.size()]))
                  .with_font("AtkinsonMock", pixels(16))
                  .with_custom_text_color(i % 250 == 0 ? theme.font
                                                       : theme.font_muted)
                  .with_custom_background(i % 2 ? theme.surface
                                                : theme.raised_surface())
                  .with_alignment(TextAlignment::Left)
                  .with_text_inset(14, 0)
                  .with_corner_radius(0)
                  .with_skip_grid_snap(true)
                  .with_debug_name(std::format("sc_record_{}", i)));
        },
        frame.layout(20, 236, 520, 336)
            .with_custom_background(theme.background)
            .with_border(theme.control_border(), 1.f)
            .with_debug_name("sc_records"));
    const auto range = virtual_list_range(list.ent());
    const auto &sv = list.ent().get<HasScrollView>();
    frame.text(std::format("Showing records {} to {} of 2,000",
                           range.visible_first,
                           range.visible_last ? range.visible_last - 1 : 0),
               20, 584, 520, 22, 16, {.name = "sc_range"});
    frame.text(std::format("Offset {:.0f} px, {} rows built",
                           sv.scroll_offset.y, built),
               20, 608, 520, 22, 16,
               {.name = "sc_virtual_offset", .muted = true});
    frame.text("The bar describes all 2,000. It barely moves on a wheel "
               "notch, which is the point.",
               20, 640, 520, 40, 16, {.muted = true});

    // --- a plain list, for bringing a child into view ---------------------
    lab::section(frame, {576, 138, 280, 550}, "Plain list",
                 {.name = "sc_plain_section"});
    frame.text("Entry 28 sits well below the fold. The script names it, "
               "not a coordinate.",
               596, 184, 240, 66, 16, {.muted = true});
    auto plain = vstack(context, mk(frame.root.ent(), 200),
                        frame.layout(596, 258, 240, 252)
                            .with_custom_background(theme.background)
                            .with_border(theme.control_border(), 1.f)
                            .with_overflow(Overflow::Scroll, Axis::Y)
                            .with_no_wrap()
                            .with_debug_name("sc_plain"));
    for (int i = 0; i < 40; ++i)
      div(context, mk(plain.ent(), i),
          ComponentConfig{}
              .with_size({percent(1.f), pixels(36 * s)})
              .with_label(std::format("Entry {:02}", i + 1))
              .with_font("AtkinsonMock", pixels(17 * s))
              .with_custom_text_color(theme.font)
              .with_custom_background(i % 2 ? theme.surface
                                            : theme.raised_surface())
              .with_alignment(TextAlignment::Left)
              .with_text_inset(14 * s, 0)
              .with_corner_radius(0)
              .with_skip_grid_snap(true)
              .with_debug_name(std::format("sc_entry_{}", i)));
    frame.text(std::format("Offset {:.0f} px",
                           plain.ent().get<HasScrollView>().scroll_offset.y),
               596, 522, 240, 22, 16, {.name = "sc_plain_offset"});
    frame.text("Asking twice scrolls once: an entry already on screen "
               "needs no scroll at all.",
               596, 556, 240, 66, 16, {.muted = true});

    // --- the script itself -------------------------------------------------
    lab::section(frame, {872, 138, 272, 550}, "What the script says",
                 {.name = "sc_script_section"});
    static constexpr std::array<const char *, 5> lines{
        {"scroll_to_row", "scroll_into_view", "scroll_to bottom",
         "scroll_to 0 360", "scroll_to top"}};
    static constexpr std::array<const char *, 5> notes{
        {"a row nobody built", "the smallest scroll", "the measured end",
         "an offset, clamped", "back where it started"}};
    for (size_t i = 0; i < lines.size(); ++i) {
      const float y = 196.f + static_cast<float>(i) * 72.f;
      frame.text(lines[i], 892, y, 232, 24, 16,
                 {.font = "NotoSansKR", .key = 300 + static_cast<int>(i) * 2});
      frame.text(notes[i], 892, y + 26, 232, 22, 15,
                 {.muted = true, .key = 301 + static_cast<int>(i) * 2});
    }
    frame.text("A row past the end fails the script. A test asking for "
               "row 2,000 of 2,000 has a bug in it.",
               892, 578, 232, 88, 16, {.muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(scroll_commands_lab, "System Demos",
                        "a 2,000-row virtual list and a plain list, scrolled "
                        "by e2e commands instead of guessed coordinates",
                        ScrollCommandsLab)
