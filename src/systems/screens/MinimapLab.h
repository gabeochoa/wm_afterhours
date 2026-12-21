#pragma once

#include "../../external.h"
#include "../../input_mapping.h"
#include "../../plugins/screen_kit/screen_scaffold.h"
#include "../../theme_presets.h"
#include "../ExampleScreenRegistry.h"
#include "../shapes.h"
#include <afterhours/ah.h>
#include <algorithm>
#include <array>
#include <string>
#include <vector>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// A transcript minimap: imm::strip draws and hit-tests every mark on one
// entity (hanabi #327), and the same entity carries the drag listener a
// ComponentConfig can reach now (#287). A press scrubs at once, with no
// dead zone, and keeps scrubbing well off the rail because the press
// belongs to the rail until it is let go. The strip takes no focus, so
// the page buttons are the keyboard path.
struct MinimapLab : ScreenSystem<UIContext<InputAction>> {
  static constexpr int COUNT = 180;
  static constexpr int VISIBLE = 8;
  static constexpr float CONTENT_PX = 64.f; // one message, in content units
  static constexpr float RAIL_X = 864.f;
  static constexpr float RAIL_Y = 104.f;
  static constexpr float RAIL_W = 48.f;
  static constexpr float RAIL_H = 512.f;

  enum struct Kind { You, Agent, Tool, Error };
  struct Message {
    Kind kind;
    int length; // 3..10, how far its mark reaches across the rail
  };

  int first = 0;
  int selected = -1;

  // The same thread every run: a baseline of a random transcript would
  // move for no reason anyone could review.
  static const std::vector<Message> &messages() {
    static const std::vector<Message> thread = [] {
      const std::array<Kind, 10> pattern{Kind::You,   Kind::Agent, Kind::Tool,
                                          Kind::Tool,  Kind::Agent, Kind::You,
                                          Kind::Agent, Kind::Tool,  Kind::Agent,
                                          Kind::Tool};
      std::vector<Message> out;
      for (int i = 0; i < COUNT; ++i) {
        Kind kind = pattern[static_cast<size_t>(i) % pattern.size()];
        if (i % 37 == 23)
          kind = Kind::Error;
        out.push_back({kind, 3 + (i * 37 + 11) % 8});
      }
      return out;
    }();
    return thread;
  }

  static const char *kind_name(Kind kind) {
    switch (kind) {
    case Kind::You:
      return "You";
    case Kind::Agent:
      return "Agent";
    case Kind::Tool:
      return "Tool";
    case Kind::Error:
      return "Error";
    }
    return "";
  }

  static const char *body(int i, Kind kind) {
    static constexpr std::array<const char *, 6> you{
        "Can the rail scrub without a dead zone?",
        "Show me where the build started failing.",
        "Keep the transcript where I left it.",
        "That error is from the second run, not the first.",
        "Make the viewport box match what is on screen.",
        "Tap a mark and take me to that message."};
    static constexpr std::array<const char *, 6> agent{
        "The press anchors on the pointer, so the thumb cannot detach.",
        "I found the failing run and the commit before it.",
        "The marks are contiguous, so the rail has no dead points.",
        "Hover, press and click all read the offsets the draw used.",
        "One entity carries the vector; layout never sees a mark.",
        "The page buttons move the same window from the keyboard."};
    static constexpr std::array<const char *, 6> tool{
        "read src/plugins/ui/imm_strip.h",
        "make SCREEN=MinimapLab",
        "grep -n with_drag_threshold src/plugins/ui/component_config.h",
        "./output/ui_tester.exe --headless-screenshots",
        "git diff --stat",
        "python3 scripts/compare_baselines.py"};
    static constexpr std::array<const char *, 6> error{
        "error: the rail lost the press at the pane boundary",
        "error: two thousand marks, two thousand entities",
        "error: the cursor reverted to an arrow mid-scrub",
        "error: a six pixel threshold hid a hundred pixels of thread",
        "error: hover painted last frame's mark",
        "error: the click was renumbered by the next build"};
    const auto &lines = kind == Kind::You     ? you
                        : kind == Kind::Agent ? agent
                        : kind == Kind::Tool  ? tool
                                              : error;
    return lines[static_cast<size_t>(i * 7 + 3) % lines.size()];
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto theme = Theme{};
    apply_wm_defaults(theme);
    auto frame = begin_screen(context, entity, theme,
                              ScreenOptions{.bg_name = "minimap_bg"});
    const float s = frame.s;
    UIStylingDefaults::get().set_grid_snapping(false);
    UIStylingDefaults::get().set_default_font("AtkinsonMock", pixels(20 * s));

    const std::array<afterhours::Color, 4> colours{
        afterhours::colors::lighten(theme.success, 0.35f),
        afterhours::colors::lighten(theme.primary, 0.30f),
        afterhours::colors::lighten(theme.warning, 0.25f),
        afterhours::colors::lighten(theme.error, 0.30f)};
    const auto colour_of = [&](Kind kind) {
      return colours[static_cast<size_t>(kind)];
    };

    auto text = [&](int id, const std::string &label, float x, float y,
                    float w, float h, float size, const std::string &name = "",
                    bool muted = false, bool bold = false) {
      auto config = frame.layout(x, y, w, h)
                        .with_label(label)
                        .with_font("AtkinsonMock", pixels(size * s))
                        .with_custom_text_color(muted ? theme.font_muted
                                                      : theme.font)
                        .with_text_overflow(TextOverflow::Wrap)
                        .with_ignore_pointer_events()
                        .with_debug_name(name);
      if (bold)
        config.with_font_weight(afterhours::colors::FontWeight::Bold);
      return div(context, mk(frame.root.ent(), id), config);
    };
    auto card = [&](int id, float x, float y, float w, float h,
                    const std::string &name) {
      return div(context, mk(frame.root.ent(), id),
                 shapes::card(theme)
                     .with_size({pixels(w * s), pixels(h * s)})
                     .with_absolute_position(x * s, y * s)
                     .with_corner_radius(12 * s)
                     .with_ignore_pointer_events()
                     .with_debug_name(name));
    };

    text(0, "Minimap", 48, 24, 700, 42, 32, "mm_title", false, true);
    text(1, "180 marks · one entity", 952, 32, 280, 28, 19, "mm_count", true);

    card(2, 48, 88, 880, 544, "mm_transcript_panel");
    card(3, 952, 88, 280, 544, "mm_rail_panel");

    // The rail first, so a scrub moves the transcript built below it in
    // the same frame. Offsets are content pixels and the strip scales
    // them against whatever rect layout gave it.
    std::vector<StripItem<int>> marks;
    marks.reserve(COUNT);
    for (int i = 0; i < COUNT; ++i)
      marks.push_back({static_cast<float>(i) * CONTENT_PX, CONTENT_PX, i});
    const int chosen = selected;
    auto rail = strip(
        context, mk(frame.root.ent(), 4), Axis::Y, marks,
        [colours, s, chosen](const StripDraw &d, const StripItem<int> &mark,
                             size_t) {
          const Message &message =
              messages()[static_cast<size_t>(mark.payload)];
          const std::array<float, 4> insets{16.f, 4.f, 10.f, 4.f};
          const float inset =
              d.hovered ? 2.f : insets[static_cast<size_t>(message.kind)];
          const float width =
              d.hovered ? RAIL_W - 4.f
                        : 10.f + static_cast<float>(message.length) * 2.f;
          afterhours::draw_rectangle(
              {d.rect.x + inset * s, d.rect.y, width * s,
               std::max(1.5f * s, d.rect.height - 1.f * s)},
              mark.payload == chosen
                  ? afterhours::colors::lighten(
                        colours[static_cast<size_t>(message.kind)], 0.45f)
                  : colours[static_cast<size_t>(message.kind)]);
        },
        StripOptions{.total = static_cast<float>(COUNT) * CONTENT_PX},
        frame.layout(RAIL_X, RAIL_Y, RAIL_W, RAIL_H)
            .with_custom_background(theme.surface)
            .with_corner_radius(6 * s)
            .with_drag_threshold(2.f * s)
            .with_cursor(CursorType::ResizeV)
            .with_takes_focus(false)
            .with_skip_tabbing(true)
            .with_accessible_name("Transcript minimap")
            .with_debug_name("mm_rail"));

    // An anchor, not a delta: where the pointer is says which message is
    // at the top, so clamping at either end cannot detach the thumb from
    // the cursor the way accumulated movement does.
    if (rail.element.drag_down()) {
      const float fraction =
          std::clamp((context.mouse.pos.y / s - RAIL_Y) / RAIL_H, 0.f, 1.f);
      first = std::clamp(static_cast<int>(fraction * COUNT), 0,
                         COUNT - VISIBLE);
    }
    if (rail.clicked)
      selected = rail.clicked->payload;

    // What is on screen, drawn over the marks and out of the press's way.
    div(context, mk(frame.root.ent(), 5),
        frame.layout(RAIL_X - 3,
                     RAIL_Y + RAIL_H * static_cast<float>(first) / COUNT,
                     RAIL_W + 6, RAIL_H * VISIBLE / COUNT)
            .with_border(theme.accent, 2.f * s)
            .with_corner_radius(6 * s)
            .with_ignore_pointer_events()
            .with_debug_name("mm_viewport"));

    for (int slot = 0; slot < VISIBLE; ++slot) {
      const int i = first + slot;
      const Message &message = messages()[static_cast<size_t>(i)];
      const float y = 104.f + static_cast<float>(slot) * 64.f;
      if (i == selected)
        div(context, mk(frame.root.ent(), 100 + slot * 4),
            frame.layout(64, y - 4, 776, 60)
                .with_custom_background(theme.selection)
                .with_corner_radius(8 * s)
                .with_ignore_pointer_events()
                .with_debug_name("mm_selected_row"));
      div(context, mk(frame.root.ent(), 101 + slot * 4),
          frame.layout(72, y + 4, 4, 40)
              .with_custom_background(colour_of(message.kind))
              .with_ignore_pointer_events());
      auto heading =
          frame.layout(92, y, 400, 24)
              .with_label(fmt::format("#{:03} · {}", i + 1,
                                      kind_name(message.kind)))
              .with_font("AtkinsonMock", pixels(17 * s))
              .with_font_weight(afterhours::colors::FontWeight::Bold)
              .with_custom_text_color(colour_of(message.kind))
              .with_ignore_pointer_events()
              .with_debug_name(slot == 0 ? "mm_first_message" : "");
      div(context, mk(frame.root.ent(), 102 + slot * 4), heading);
      text(103 + slot * 4, body(i, message.kind), 92, y + 26, 740, 26, 19,
           slot == 0 ? "mm_first_body" : "");
    }

    text(200, "Rail", 976, 112, 232, 30, 20, "", false, true);
    text(201, fmt::format("Messages {}–{} of {}", first + 1, first + VISIBLE,
                          COUNT),
         976, 150, 232, 30, 21, "mm_showing", false, true);
    text(202,
         rail.hovered
             ? fmt::format("Hover: #{:03} {}", rail.hovered->payload + 1,
                           kind_name(messages()[static_cast<size_t>(
                                                    rail.hovered->payload)]
                                         .kind))
             : "Hover: —",
         976, 192, 232, 26, 18, "mm_hover", true);
    text(203,
         rail.element.dragging()    ? "Drag: dragging"
         : rail.element.drag_down() ? "Drag: down"
                                    : "Drag: idle",
         976, 224, 232, 26, 18, "mm_drag", true);
    text(204,
         selected >= 0 ? fmt::format("Selected: #{:03}", selected + 1)
                       : "Selected: none",
         976, 256, 232, 26, 18, "mm_selected", true);

    const std::array<Kind, 4> kinds{Kind::You, Kind::Agent, Kind::Tool,
                                    Kind::Error};
    for (size_t i = 0; i < kinds.size(); ++i) {
      const float y = 306.f + static_cast<float>(i) * 30.f;
      div(context, mk(frame.root.ent(), 210 + static_cast<int>(i) * 2),
          frame.layout(976, y + 7, 22, 5)
              .with_custom_background(colour_of(kinds[i]))
              .with_ignore_pointer_events());
      text(211 + static_cast<int>(i) * 2, kind_name(kinds[i]), 1010, y, 160,
           24, 18, "", true);
    }

    const auto page = [&](int id, const char *label, float x, float y,
                          const char *name) {
      return button(context, mk(frame.root.ent(), id),
                    frame.layout(x, y, 110, 40)
                        .with_label(label)
                        .with_font("AtkinsonMock", pixels(18 * s))
                        .with_custom_background(theme.secondary)
                        .with_custom_text_color(theme.font)
                        .with_corner_radius(6 * s)
                        .with_debug_name(name));
    };
    if (page(220, "Top", 976, 444, "mm_top"))
      first = 0;
    if (page(221, "End", 1098, 444, "mm_end"))
      first = COUNT - VISIBLE;
    if (page(222, "Page up", 976, 496, "mm_page_up"))
      first = std::max(0, first - VISIBLE);
    if (page(223, "Page down", 1098, 496, "mm_page_down"))
      first = std::min(COUNT - VISIBLE, first + VISIBLE);

    text(230,
         fmt::format("{:.0f} content px on a {:.0f} px rail",
                     COUNT * CONTENT_PX, RAIL_H),
         976, 562, 232, 48, 17, "mm_mapping", true);

    text(240,
         "Press the rail and sweep well off it. A tap selects a mark; the "
         "page buttons are the keyboard path.",
         48, 648, 1184, 28, 18, "mm_hint", true);
  }
};

REGISTER_EXAMPLE_SCREEN(minimap_lab, "System Demos",
                        "a strip of marks scrubbed by a drag listener",
                        MinimapLab)
