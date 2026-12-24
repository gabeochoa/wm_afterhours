#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <array>
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

struct RossCenteredPanelsLab : ScreenSystem<UIContext<InputAction>> {
  int print_size = 1;
  std::string status = "Medium print selected.";

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(context, entity, theme_presets::neon_dark(),
                              ScreenOptions{
                                  .bg_name = "ross_center_bg",
                                  .centered_stage = true,
                                  .stage_width = 1144,
                                  .lab_defaults = true,
                              });
    const float s = frame.s;
    lab::header(frame, "Centered panels",
                "Each crosshair runs through its container's middle.",
                {.title_name = "ross_center_title"});

    const std::array<const char *, 3> headings = {
        "Fixed size", "Sized by its children", "Center, then offset"};
    std::array<afterhours::Entity *, 3> containers{};
    for (int i = 0; i < 3; ++i) {
      const float x = i * 388.f;
      frame.text(headings[i], x, 146, 368, 28, 19,
                 {.muted = true, .key = 100 + i});
      auto box = div(context, mk(frame.root.ent(), 200 + i),
                     frame.layout(x, 184, 368, 452)
                         .with_background(Theme::Usage::Surface)
                         .with_border(frame.theme.subtle_border(), 1.f)
                         .with_corner_radius(14 * s)
                         .with_debug_name(std::format("ross_center_box_{}", i)));
      containers[i] = &box.ent();
      const auto line = afterhours::colors::opacity_pct(frame.theme.accent,
                                                        0.8f);
      const ComponentSize lines[] = {{pixels(1), percent(1.f)},
                                     {percent(1.f), pixels(1)}};
      for (int k = 0; k < 2; ++k)
        div(context, mk(box.ent(), k),
            ComponentConfig{}
                .with_size(lines[k])
                .with_absolute_center()
                .with_custom_background(line)
                .with_corner_radius(0)
                .with_ignore_pointer_events());
    }

    const auto panel = [&](int i, ComponentConfig config) {
      return div(context, mk(*containers[i], 2),
                 config.with_flex_direction(FlexDirection::Column)
                     .with_no_wrap()
                     .with_gap(pixels(10 * s))
                     .with_custom_background(frame.theme.raised_surface())
                     .with_border(frame.theme.accent, 1.f)
                     .with_corner_radius(12 * s));
    };
    const auto label = [&](afterhours::Entity &parent, int key,
                           const std::string &text, float w, float h,
                           float size, bool muted, bool fills = false) {
      auto config = ComponentConfig{}
                        .with_label(text)
                        .with_size({w > 0 ? pixels(w * s) : percent(1.f),
                                    fills ? expand() : pixels(h * s)})
                        .with_font(frame.font, pixels(size * s))
                        .with_font_size(pixels(size * s))
                        .with_text_overflow(TextOverflow::Wrap)
                        .with_ignore_pointer_events();
      if (muted)
        config.with_text_color(Theme::Usage::FontMuted);
      div(context, mk(parent, key), config);
    };

    const auto action = [&](afterhours::Entity &parent, int key,
                            const std::string &text, ComponentSize size,
                            Theme::Usage usage, const std::string &name) {
      return button(context, mk(parent, key),
                    ComponentConfig{}
                        .with_label(text)
                        .with_size(size)
                        .with_font(frame.font, pixels(17 * s))
                        .with_background(usage)
                        .with_corner_radius(9 * s)
                        .with_debug_name(name));
    };

    auto fixed = panel(0, ComponentConfig{}
                              .with_size({pixels(288 * s), pixels(216 * s)})
                              .with_absolute_center()
                              .with_padding(Padding::all(pixels(20 * s)))
                              .with_debug_name("ross_center_fixed"));
    label(fixed.ent(), 0, "Save this painting?", 0, 32, 22, false);
    label(fixed.ent(), 1, "The happy little trees aren't finished yet.", 0,
          0, 17, true, true);
    auto row = div(context, mk(fixed.ent(), 2),
                   ComponentConfig{}
                       .with_size({percent(1.f), children()})
                       .with_flex_direction(FlexDirection::Row)
                       .with_no_wrap()
                       .with_gap(pixels(12 * s)));
    if (action(row.ent(), 0, "Keep painting", {expand(), pixels(44 * s)},
               Theme::Usage::Secondary, "ross_center_keep"))
      status = "Still painting.";
    if (action(row.ent(), 1, "Save", {pixels(92 * s), pixels(44 * s)},
               Theme::Usage::Primary, "ross_center_save"))
      status = "Painting saved.";

    auto card = panel(1, ComponentConfig{}
                             .with_size({children(), children()})
                             .with_absolute_center()
                             .with_padding(Padding::all(pixels(22 * s)))
                             .with_debug_name("ross_center_children"));
    label(card.ent(), 0, "Export a print", 264, 32, 22, false);
    label(card.ent(), 1, "The card hugs whatever is in it.", 264, 24, 17,
          true);
    const std::array<std::pair<const char *, const char *>, 3> sizes = {{
        {"Small", "Small  ·  8 x 10"},
        {"Medium", "Medium  ·  16 x 20"},
        {"Large", "Large  ·  24 x 36"}}};
    for (int i = 0; i < 3; ++i)
      if (action(card.ent(), 10 + i, sizes[i].second,
                 {pixels(264 * s), pixels(46 * s)},
                 i == print_size ? Theme::Usage::Primary
                                 : Theme::Usage::Secondary,
                 std::format("ross_center_size_{}", i))) {
        print_size = i;
        status = std::format("{} print selected.", sizes[i].first);
      }

    auto offset =
        panel(2, ComponentConfig{}
                     .with_size({pixels(240 * s), pixels(168 * s)})
                     .with_absolute_center(pixels(36 * s), pixels(56 * s))
                     .with_padding(Padding::all(pixels(20 * s)))
                     .with_debug_name("ross_center_offset"));
    label(offset.ent(), 0, "Brushes packed", 0, 30, 21, false);
    label(offset.ent(), 1, "The easel goes in the car last.", 0, 0, 17, true,
          true);
    if (action(offset.ent(), 2, "Mark done", {percent(1.f), pixels(42 * s)},
               Theme::Usage::Secondary, "ross_center_done"))
      status = "Packed and ready.";

    frame.text(status, 0, 656, 1144, 28, 17,
               {.name = "ross_center_status", .muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(ross_centered_panels_lab, "System Demos",
                        "absolute panels centred fixed, by their children, "
                        "and with an offset",
                        RossCenteredPanelsLab)
