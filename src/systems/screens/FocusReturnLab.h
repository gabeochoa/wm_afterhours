#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/plugins/ui/text_input/text_input.h>
#include <array>
#include <format>
#include <string>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// A code reader after its file picker closes. Closing rebuilds the search
// and the hunk under new entities, and the return stack finds the same
// control by identity while the search wrapper answers for its field.
struct FocusReturnLab : ScreenSystem<UIContext<InputAction>> {
  std::string query = "focus return";
  int generation = 0;
  int seed_step = 0;
  bool document_open = true;
  bool picker_open = false;
  bool picker_just_opened = false;
  bool close_requested = false;
  bool expanded = false;
  std::string origin = "search";
  std::string status = "Picker closed · reader rebuilt · focus in search";

  void open_picker(UIContext<InputAction> &context, afterhours::EntityID target,
                   const std::string &from) {
    context.set_focus(target);
    context.push_focus_return("file-picker", [this] { return document_open; });
    picker_open = true;
    picker_just_opened = true;
    origin = from;
    status = std::format("Picker open from {}", from);
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    // A close is applied before anything is built. Resolving it in the
    // frame the old reader still rendered would spend the request on an
    // entity that is about to be retired.
    if (picker_open && context.pressed(InputAction::MenuBack))
      close_requested = true;
    if (close_requested) {
      close_requested = false;
      picker_open = false;
      ++generation;
      context.pop_focus_return("file-picker");
      status =
          std::format("Picker closed · reader rebuilt · focus in {}", origin);
    }
    if (seed_step == 1) {
      context.push_focus_return("file-picker",
                                [this] { return document_open; });
      picker_open = true;
      picker_just_opened = true;
      seed_step = 2;
    } else if (seed_step == 3) {
      picker_open = false;
      ++generation;
      context.pop_focus_return("file-picker");
      seed_step = 4;
    }

    auto frame = begin_screen(context, entity, theme_presets::sage_natural(),
                              ScreenOptions{.bg_name = "focus_return_bg",
                                            .centered_stage = true,
                                            .stage_width = 1144,
                                            .lab_defaults = true});
    const float s = frame.s;
    const auto &theme = frame.theme;
    lab::header(frame, "Focus return",
                "The reader rebuilt while the picker was up. Focus still "
                "knows where it was.",
                {.title_name = "focus_return_title"});

    frame.panel(0, 140, 240, 540, "focus_return_files");
    frame.text("Changed files", 18, 158, 204, 30, 22, {.bold = true});
    static constexpr std::array<const char *, 5> FILES{
        "context.h", "focus.h", "systems.h", "utilities.h", "menu.h"};
    for (size_t i = 0; i < FILES.size(); ++i) {
      const float y = 204 + static_cast<float>(i) * 48;
      if (i == 1)
        div(context, mk(frame.root.ent(), 90),
            frame.layout(12, y - 6, 216, 42)
                .with_custom_background(afterhours::colors::mix(
                    theme.surface, theme.primary, 0.24f))
                .with_corner_radius(8 * s)
                .with_ignore_pointer_events());
      frame.text(FILES[i], 24, y, 190, 28, 18,
                 {.bold = i == 1, .key = 100 + static_cast<int>(i)});
    }

    // frame.panel ignores the pointer, and a focus region is meant to be
    // clickable, so this one is built from the panel config directly.
    auto code =
        div(context, mk(frame.root.ent(), 80),
            frame.panel_config(264, 140, 584, 540, "focus_return_code"));
    bind_semantic_focus_region(
        code.ent(), {.scope = "afterhours/focus.h", .region = "code"});

    auto search_panel = div(context, mk(code.ent(), 10),
                            frame.layout(20, 20, 544, 82)
                                .with_custom_background(afterhours::colors::mix(
                                    theme.surface, theme.background, 0.35f))
                                .with_corner_radius(10 * s)
                                .with_debug_name("focus_search_panel"));
    frame.text(search_panel.ent(), "Search this file", 16, 8, 300, 24, 16,
               {.muted = true});
    auto search =
        text_input(context, mk(search_panel.ent(), 1000 + generation), query,
                   frame.layout(16, 34, 512, 40)
                       .with_font(frame.font, pixels(19 * s))
                       .with_custom_background(theme.surface)
                       .with_border(theme.control_border(), 1 * s)
                       .with_corner_radius(8 * s)
                       .with_debug_name("focus_search"));
    // No control in the identity: the wrapper's debug name becomes it, so
    // the field inside returns as "focus_search".
    bind_semantic_focus(search.ent(),
                        {.scope = "afterhours/focus.h", .region = "code"});
    if (seed_step == 0) {
      context.set_focus(search.id());
      seed_step = 1;
    }

    frame.text(code.ent(), "src/plugins/ui/focus.h", 20, 124, 400, 30, 22,
               {.bold = true});
    frame.text(code.ent(), "+31  -6", 470, 128, 94, 26, 17,
               {.color = theme.primary, .alignment = TextAlignment::Right});
    static constexpr std::array<const char *, 3> BEFORE{
        "  if (!state.pending) return;",
        "  const auto match = semantic_focus_match(id);",
        "  if (!match) continue;"};
    for (size_t i = 0; i < BEFORE.size(); ++i)
      frame.text(code.ent(), BEFORE[i], 20, 166 + static_cast<float>(i) * 30,
                 544, 26, 17, {.key = 200 + static_cast<int>(i)});

    auto hunk = button(
        context, mk(code.ent(), 2000 + generation),
        frame.layout(20, 266, 544, 52)
            .with_label(expanded ? "@@ -42,8 +42,11 @@   Collapse context"
                                 : "@@ -42,8 +42,11 @@   Expand context")
            .with_font(frame.font, pixels(18 * s))
            .with_custom_background(
                afterhours::colors::mix(theme.surface, theme.primary, 0.13f))
            .with_custom_text_color(theme.font)
            .with_corner_radius(8 * s)
            .with_alignment(TextAlignment::Left)
            .with_text_inset(14 * s, 0)
            .with_debug_name("focus_hunk"));
    bind_semantic_focus(hunk.ent(), {.scope = "afterhours/focus.h",
                                     .region = "code",
                                     .item = "src/plugins/ui/focus.h@hunk-3",
                                     .control = "expand-context"});
    if (hunk)
      expanded = !expanded;

    static constexpr std::array<const char *, 4> AFTER{
        "  resolve_semantic_focus();", "  compute_visual_focus();",
        "  reveal_keyboard_focus();", "  end_context();"};
    for (size_t i = 0; i < AFTER.size(); ++i)
      frame.text(code.ent(), AFTER[i], 20, 338 + static_cast<float>(i) * 30,
                 544, 26, 17, {.key = 300 + static_cast<int>(i)});
    if (expanded)
      frame.text(code.ent(), "Three lines of context above the hunk.", 20, 466,
                 544, 26, 16, {.muted = true});

    if (frame.button(code.ent(), "Picker from search", 20, 492, 262,
                     {.name = "focus_picker_from_search", .height = 40}) &&
        !picker_open)
      open_picker(context, search.id(), "search");
    if (frame.button(code.ent(), "Picker from hunk", 302, 492, 262,
                     {.name = "focus_picker_from_hunk", .height = 40}) &&
        !picker_open)
      open_picker(context, hunk.id(), "hunk");

    frame.panel(872, 140, 272, 540, "focus_return_inspector");
    frame.text("Focus", 892, 158, 232, 30, 22, {.bold = true});
    const bool wrapper = context.has_focus(search.id());
    const bool by_name = context.is_focused("focus_search");
    const bool panel = context.has_focus(search_panel.id());
    const bool subtree = context.focus_in_subtree("focus_search_panel");
    const bool ring = context.is_focus_visible("focus_search");
    const std::array<std::array<std::string, 2>, 5> rows{{
        {"Search wrapper", wrapper ? "focused" : "not focused"},
        {"by name", by_name ? "focused" : "not focused"},
        {"focus ring", ring ? "on the field" : "elsewhere"},
        {"Panel contains", subtree ? "yes" : "no"},
        {"Panel itself", panel ? "focused" : "not focused"},
    }};
    for (size_t i = 0; i < rows.size(); ++i) {
      const float y = 210 + static_cast<float>(i) * 58;
      frame.text(rows[i][0], 892, y, 232, 24, 16,
                 {.muted = true, .key = 400 + static_cast<int>(i)});
      frame.text(rows[i][1], 892, y + 24, 232, 28, 20,
                 {.name = std::format("focus_return_row_{}", i),
                  .bold = true,
                  .key = 500 + static_cast<int>(i)});
    }
    frame.text(status, 892, 548, 232, 96, 17,
               {.name = "focus_return_status", .muted = true});

    if (!picker_open)
      return;
    auto picker = div(context, mk(frame.root.ent(), 900),
                      frame.layout(322, 196, 500, 308)
                          .with_custom_background(theme.surface)
                          .with_border(theme.control_border(), 2 * s)
                          .with_corner_radius(12 * s)
                          .with_render_layer(80)
                          .with_debug_name("focus_picker"));
    frame.text(picker.ent(), "Open file", 24, 20, 300, 32, 25, {.bold = true});
    static constexpr std::array<const char *, 3> CHOICES{
        "src/plugins/ui/context.h", "src/plugins/ui/systems.h",
        "tests/focus_return_test.cpp"};
    for (size_t i = 0; i < CHOICES.size(); ++i) {
      auto choice = button(
          context, mk(picker.ent(), 10 + static_cast<int>(i)),
          frame.layout(24, 72 + static_cast<float>(i) * 54, 452, 44)
              .with_label(CHOICES[i])
              .with_font(frame.font, pixels(18 * s))
              .with_custom_background(afterhours::colors::mix(
                  theme.surface, theme.background, 0.35f))
              .with_custom_text_color(theme.font)
              .with_corner_radius(8 * s)
              .with_alignment(TextAlignment::Left)
              .with_text_inset(14 * s, 0)
              .with_debug_name(std::format("focus_picker_choice_{}", i)));
      if (picker_just_opened && i == 0)
        context.set_focus(choice.id());
      if (choice)
        close_requested = true;
    }
    picker_just_opened = false;
    if (seed_step == 2)
      seed_step = 3;
    if (frame.button(picker.ent(), "Close picker", 316, 248, 160,
                     {.name = "focus_picker_close", .height = 40}))
      close_requested = true;
  }
};

REGISTER_EXAMPLE_SCREEN(focus_return_lab, "System Demos",
                        "focus returns by identity, and wrappers answer for "
                        "their field",
                        FocusReturnLab)
