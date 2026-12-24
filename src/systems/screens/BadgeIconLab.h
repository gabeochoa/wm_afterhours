#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <cmath>
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// AH #731 (badge) and #732 (drawn button icons), as a toolbar a person
// would use rather than two specimen sheets. The badges are the library's:
// capped text, a dot, a hidden zero, in-flow rows and every corner. The
// send circle has no atlas cell and no label; its callback draws the arrow
// from the rect and control state the button hands it.
struct BadgeIconLab : ScreenSystem<UIContext<InputAction>> {
  int unread = 3;
  int sends = 0;
  int saves = 0;
  // Filled by the send icon's draw callback, so the readout says what the
  // button actually handed it on the last rendered frame.
  std::optional<IconDrawContext> send_icon;

  static void arrow_up(const IconDrawContext &icon) {
    const RectangleType r = icon.rect;
    const float cx = r.x + r.width / 2.f;
    const float t = std::max(2.f, r.width * 0.13f);
    const afterhours::Color c =
        icon.hovered && !icon.disabled
            ? afterhours::colors::lighten(icon.color, 0.35f)
            : icon.color;
    afterhours::draw_line_ex({cx, r.y + r.height * 0.88f},
                             {cx, r.y + r.height * 0.14f}, t, c);
    afterhours::draw_line_ex({r.x + r.width * 0.12f, r.y + r.height * 0.46f},
                             {cx, r.y + r.height * 0.12f}, t, c);
    afterhours::draw_line_ex({r.x + r.width * 0.88f, r.y + r.height * 0.46f},
                             {cx, r.y + r.height * 0.12f}, t, c);
  }
  static void check_mark(const IconDrawContext &icon) {
    const RectangleType r = icon.rect;
    const float t = std::max(2.f, r.width * 0.13f);
    afterhours::draw_line_ex({r.x + r.width * 0.08f, r.y + r.height * 0.55f},
                             {r.x + r.width * 0.40f, r.y + r.height * 0.88f},
                             t, icon.color);
    afterhours::draw_line_ex({r.x + r.width * 0.40f, r.y + r.height * 0.88f},
                             {r.x + r.width * 0.94f, r.y + r.height * 0.16f},
                             t, icon.color);
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(context, entity, theme_presets::neon_dark(),
                              ScreenOptions{.bg_name = "badge_icon_bg",
                                            .centered_stage = true,
                                            .stage_width = 1144,
                                            .lab_defaults = true});
    const float s = frame.s;
    lab::header(frame, "Badges and drawn icons",
                "Counts that sit on controls, and an icon the button draws "
                "itself.",
                {.title_name = "badge_icon_title"});

    // The library default is an 18px pill in real pixels. WM lays out in
    // design units, so the toolbar asks for a scaled 24; the readout
    // under the corner card keeps one badge at the default.
    const auto scaled = [&](const std::string &name) {
      return ComponentConfig{}
          .with_font("AtkinsonMock", pixels(14 * s))
          .with_size(ComponentSize{children(), pixels(24 * s)})
          .with_min_width(pixels(24 * s))
          .with_corner_radius(12 * s)
          .with_skip_grid_snap()
          .with_debug_name(name);
    };

    lab::section(frame, {0, 140, 1144, 196}, "A toolbar with counts",
                 {.name = "badge_toolbar_panel"});
    struct Nav {
      const char *label;
      const char *name;
      int count;
      BadgeOptions options;
      const char *caption;
    };
    const std::array<Nav, 5> nav{{
        {"Inbox", "inbox", unread, {}, "your count, below"},
        {"Alerts", "alerts", 140, {}, "140, capped"},
        {"Queue", "queue", 12, {.max_count = 9}, "12, cap of 9"},
        {"Deploys", "deploys", 1, {.dot = true}, "something new"},
        {"Quiet", "quiet", 0, {}, "zero hides in place"},
    }};
    ElementResult inbox_badge;
    ElementResult alerts_badge;
    ElementResult quiet_badge;
    for (size_t i = 0; i < nav.size(); ++i) {
      const float x = 30 + static_cast<float>(i) * 221;
      auto item = button(
          context, mk(frame.root.ent(), 100 + static_cast<int>(i)),
          frame.layout(x, 202, 200, 58)
              .with_label(nav[i].label)
              .with_font("AtkinsonMock", pixels(20 * s))
              .with_custom_background(frame.theme.raised_surface())
              .with_border(frame.theme.subtle_border(), 1.f)
              .with_corner_radius(10 * s)
              .with_debug_name(std::format("badge_nav_{}", nav[i].name)));
      auto config = scaled(std::format("badge_{}", nav[i].name));
      if (nav[i].options.dot)
        config.with_size(ComponentSize{pixels(13 * s), pixels(13 * s)})
            .with_min_width(pixels(13 * s))
            .with_corner_radius(6.5f * s);
      auto mark = badge(context, mk(item.ent()), nav[i].count, config,
                        nav[i].options);
      if (i == 0)
        inbox_badge = mark;
      if (i == 1)
        alerts_badge = mark;
      if (i == 4)
        quiet_badge = mark;
      frame.text(nav[i].caption, x, 268, 200, 24, 16,
                 {.muted = true,
                  .alignment = TextAlignment::Center,
                  .key = 120 + static_cast<int>(i)});
    }
    if (frame.button("Add one", 30, 296, 130,
                     {.name = "badge_add", .height = 32}))
      ++unread;
    if (frame.button("Add 100", 172, 296, 130,
                     {.name = "badge_add_100", .height = 32}))
      unread += 100;
    if (frame.button("Clear", 314, 296, 110,
                     {.name = "badge_clear", .height = 32}))
      unread = 0;
    const std::string spoken =
        alerts_badge.ent().has<HasAccessibility>()
            ? alerts_badge.ent().get<HasAccessibility>().name
            : "?";
    frame.text(
        std::format("Inbox \"{}\"{}   Alerts 99+ says \"{}\"   Quiet "
                    "result: {}",
                    badge_text(unread),
                    inbox_badge ? "" : " hidden", spoken,
                    quiet_badge ? "true" : "false"),
        450, 300, 664, 28, 17, {.name = "badge_readout", .muted = true});

    // In flow, at the end of a row.
    lab::section(frame, {0, 352, 560, 196}, "The same badge in flow",
                 {.name = "badge_flow_panel"});
    struct Row {
      const char *label;
      const char *name;
      int count;
      BadgeOptions options;
    };
    const std::array<Row, 3> rows{{
        {"Design review", "review", 12, {.anchored = false}},
        {"Release notes", "notes", 2, {.anchored = false}},
        {"On-call handoff", "handoff", 0,
         {.show_zero = true, .anchored = false}},
    }};
    for (size_t i = 0; i < rows.size(); ++i) {
      auto row = div(context, mk(frame.root.ent(), 200 + static_cast<int>(i)),
                     frame.layout(24, 410 + static_cast<float>(i) * 46, 512,
                                  40)
                         .with_custom_background(frame.theme.raised_surface())
                         .with_corner_radius(8 * s)
                         .with_flex_direction(FlexDirection::Row)
                         .with_align_items(AlignItems::Center)
                         .with_padding(Padding::horizontal(pixels(16 * s)))
                         .with_debug_name(std::format("badge_row_{}", i)));
      div(context, mk(row.ent(), 0),
          ComponentConfig{}
              .with_label(rows[i].label)
              .with_size(ComponentSize{pixels(420 * s), pixels(24 * s)})
              .with_font("AtkinsonMock", pixels(18 * s))
              .with_custom_text_color(frame.ink)
              .with_background(Theme::Usage::None)
              .with_corner_radius(0)
              .with_skip_grid_snap()
              .with_ignore_pointer_events());
      badge(context, mk(row.ent(), 1), rows[i].count,
            scaled(std::format("badge_flow_{}", rows[i].name)),
            rows[i].options);
    }

    // Every corner on one card, plus a tucked badge at library size.
    lab::section(frame, {584, 352, 560, 196}, "Corners and overlap",
                 {.name = "badge_corner_panel"});
    auto card = div(context, mk(frame.root.ent(), 300),
                    frame.layout(664, 416, 240, 96)
                        .with_custom_background(frame.theme.raised_surface())
                        .with_border(frame.theme.control_border(), 1.f)
                        .with_corner_radius(10 * s)
                        .with_label("Workspace")
                        .with_font("AtkinsonMock", pixels(20 * s))
                        .with_custom_text_color(frame.ink)
                        .with_alignment(TextAlignment::Center)
                        .with_debug_name("badge_corner_card"));
    const std::array<std::pair<AbsoluteAnchor, const char *>, 4> corners{{
        {AbsoluteAnchor::LeadingTop, "lt"},
        {AbsoluteAnchor::TrailingTop, "tt"},
        {AbsoluteAnchor::LeadingBottom, "lb"},
        {AbsoluteAnchor::TrailingBottom, "tb"},
    }};
    for (size_t i = 0; i < corners.size(); ++i)
      badge(context, mk(card.ent(), static_cast<int>(i)),
            static_cast<int>(i) + 1,
            scaled(std::format("badge_corner_{}", corners[i].second)),
            {.corner = corners[i].first, .overlap = 8 * s});
    auto tucked_host =
        div(context, mk(frame.root.ent(), 310),
            frame.layout(936, 416, 168, 96)
                .with_custom_background(frame.theme.raised_surface())
                .with_border(frame.theme.control_border(), 1.f)
                .with_corner_radius(10 * s)
                .with_label("Tucked in")
                .with_font("AtkinsonMock", pixels(18 * s))
                .with_custom_text_color(frame.ink)
                .with_alignment(TextAlignment::Center)
                .with_debug_name("badge_tucked_card"));
    badge(context, mk(tucked_host.ent()), 7,
          ComponentConfig{}.with_debug_name("badge_tucked"),
          {.overlap = -6.f});
    frame.text("Unpadded it straddles; button padding pulls it inside.",
               608, 516, 512, 26, 16, {.muted = true});

    // Drawn icons: a composer strip, its disabled twin, and a label.
    lab::section(frame, {0, 564, 1144, 140}, "Icons the button draws",
                 {.name = "icon_draw_panel"});
    div(context, mk(frame.root.ent(), 400),
        frame.layout(30, 628, 360, 56)
            .with_custom_background(frame.theme.raised_surface())
            .with_corner_radius(28 * s)
            .with_label("Message the team")
            .with_font("AtkinsonMock", pixels(18 * s))
            .with_custom_text_color(frame.muted)
            .with_text_inset(24 * s, 0)
            .with_ignore_pointer_events()
            .with_debug_name("icon_composer"));
    if (button(context, mk(frame.root.ent(), 401),
               frame.layout(330, 632, 48, 48)
                   .with_background(Theme::Usage::Primary)
                   .with_pill()
                   .with_custom_text_color(frame.theme.font)
                   .with_icon_draw(
                       [this](const IconDrawContext &icon) {
                         send_icon = icon;
                         arrow_up(icon);
                       },
                       "Send")
                   .with_icon_size(
                       ComponentSize{pixels(22 * s), pixels(22 * s)})
                   .with_debug_name("icon_send")))
      ++sends;
    button(context, mk(frame.root.ent(), 402),
           frame.layout(414, 632, 48, 48)
               .with_background(Theme::Usage::Primary)
               .with_pill()
               .with_custom_text_color(frame.theme.font)
               .with_disabled(true)
               .with_icon_draw(arrow_up, "Send, unavailable")
               .with_icon_size(ComponentSize{pixels(22 * s), pixels(22 * s)})
               .with_debug_name("icon_send_disabled"));
    frame.text("disabled", 398, 682, 80, 20, 15,
               {.muted = true, .alignment = TextAlignment::Center});
    if (button(context, mk(frame.root.ent(), 403),
               frame.layout(510, 632, 220, 48)
                   .with_label("Save")
                   .with_font("AtkinsonMock", pixels(19 * s))
                   .with_background(Theme::Usage::Secondary)
                   .with_corner_radius(10 * s)
                   .with_custom_text_color(frame.theme.font)
                   .with_icon_draw(check_mark)
                   .with_icon_size(
                       ComponentSize{pixels(20 * s), pixels(20 * s)})
                   .with_debug_name("icon_save")))
      ++saves;
    const std::string icon_state =
        !send_icon ? "not drawn yet"
                   : std::format("{:.0f}x{:.0f}px, {}",
                                 send_icon->rect.width, send_icon->rect.height,
                                 send_icon->pressed   ? "pressed"
                                 : send_icon->hovered ? "hovered"
                                 : send_icon->focused ? "focused"
                                                      : "idle");
    frame.text(std::format("Send icon the callback got: {}", icon_state), 766,
               632, 360, 26, 17, {.name = "icon_readout"});
    frame.text(std::format("Sends: {}    Saves: {}", sends, saves), 766, 664,
               360, 26, 17, {.name = "icon_counts", .muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(badge_icon_lab, "Component Galleries",
                        "library badges on a toolbar, in flow and at every "
                        "corner, plus icons a button draws itself",
                        BadgeIconLab)
