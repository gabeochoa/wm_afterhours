#pragma once

#include "../../plugins/screen_kit/screen_scaffold.h"
#include <afterhours/src/plugins/clipboard.h>
#include <array>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

struct TabContainerShowcase : ScreenSystem<UIContext<InputAction>> {
  size_t active_tab = 0;
  size_t wide_tab = 0;
  size_t narrow_tab = 0;
  bool open = true;
  bool copied = false;
  std::array<std::string_view, 4> tab_labels = {"Profile", "Audio", "Display",
                                                "Long labels"};

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    const afterhours::Color ink{28, 42, 61, 255}, muted{73, 91, 110, 255};
    const afterhours::Color accent{0, 105, 177, 255}, white{255, 255, 255, 255};
    const afterhours::Color field{235, 241, 247, 255};
    auto theme = theme_presets::neon_dark();
    theme.background = {232, 238, 244, 255};
    theme.surface = white;
    theme.font = ink;
    theme.font_muted = muted;
    theme.accent = accent;
    auto frame = begin_screen(
        context, entity, theme,
        ScreenOptions{.background = theme.background,
                      .ink = ink,
                      .muted = muted,
                      .bg_name = "root",
                      .centered_stage = true,
                      .stage_width = 1144,
                      .skip_grid_snap = false});
    const float scale = frame.s;
    frame.text("Tab container demo", 0, 25, 1144, 46, 35);
    frame.text("Choose a tab to swap its content. Tab and Enter activate the native controls.", 0, 78, 1144, 34, 22, {.muted = true});
    if (!open) {
      frame.text("Example closed. No account or device settings were changed.", 24, 194, 1096, 44, 27, {.name = "tc_closed"});
      if (button(context, mk(frame.root.ent()), frame.layout(24, 258, 280, 46).with_label("Reopen example")
          .with_font("AtkinsonMock", pixels(23 * scale)).with_custom_background(accent)
          .with_custom_text_color(white).with_corner_radius(4 * scale).with_debug_name("tc_reopen"))) open = true;
      return;
    }
    div(context, mk(frame.root.ent()), frame.layout(0, 141, 1144, 550).with_custom_background(white).with_corner_radius(12 * scale));
    auto tabs = tab_container(context, mk(frame.root.ent()), tab_labels, active_tab,
        frame.layout(0, 141, 1144, 58).with_font("AtkinsonMock", pixels(27 * scale))
            .with_no_wrap().with_debug_name("tabs"));
    size_t tab_index = 0;
    for (const auto child_id : tabs.ent().get<UIComponent>().children) {
      auto &tab = UICollectionHolder::getEntityForIDEnforce(child_id);
      const auto font = tab_index == active_tab ? "AtkinsonMockBold" : "AtkinsonMock";
      tab.get<UIComponent>().enable_font(font, pixels(27 * scale), true);
      ++tab_index;
    }
    const std::array<const char *, 4> titles{"Profile details", "Audio sample", "Display sample", "Long label sample"};
    frame.text(titles[active_tab], 24, 219, 720, 42, 31, {.name = "tc_title"});
    frame.text(active_tab == 0 ? "Example profile / read-only fixture data" : "Read-only fixture values / this demo does not change device settings", 24, 265, 1096, 31, 20, {.muted = true});
    const auto row = [&](int id, float y, const std::string &name, const std::string &value) {
      frame.text(name, 24, y, 170, 37, 21, {.muted = true, .key = id});
      frame.text(value, 204, y, 362, 37, 23, {.key = id + 1});
    };
    if (active_tab == 0) {
      row(20, 326, "Username", "player_one");
      frame.text("Email", 24, 380, 170, 40, 21, {.muted = true});
      div(context, mk(frame.root.ent()), frame.layout(204, 379, 374, 42).with_custom_background(field).with_corner_radius(4 * scale));
      frame.text("player@example.com", 216, 381, 350, 38, 23, {.name = "tc_email"});
      row(25, 434, "Created", "January 2024");
      frame.text("Subscription", 24, 488, 170, 40, 21, {.muted = true});
      div(context, mk(frame.root.ent()), frame.layout(204, 490, 110, 34).with_custom_background({222, 237, 255, 255}).with_corner_radius(4 * scale));
      div(context, mk(frame.root.ent(), 29), frame.layout(204, 490, 110, 34).with_label("Premium")
          .with_font("AtkinsonMockBold", pixels(20 * scale)).with_custom_text_color(accent)
          .with_alignment(TextAlignment::Center).with_ignore_pointer_events());
      row(30, 542, "Sample last login", "2024-01-15 10:30 UTC");
      div(context, mk(frame.root.ent()), frame.layout(634, 321, 486, 268).with_custom_background(field).with_corner_radius(8 * scale));
      frame.text("Example profile", 658, 341, 438, 37, 27);
      frame.text("These are fixed sample values. Closing and reopening the example keeps your selected tab.", 658, 390, 438, 90, 22, {.muted = true});
      if (button(context, mk(frame.root.ent()), frame.layout(658, 514, 230, 44).with_label(copied ? "Email copied" : "Copy email")
          .with_font("AtkinsonMock", pixels(22 * scale)).with_custom_background(white)
          .with_border({196, 209, 224, 255}, scale)
          .with_custom_text_color(accent).with_corner_radius(4 * scale).with_debug_name("tc_copy"))) {
        afterhours::clipboard::set_text("player@example.com");
        copied = true;
      }
    }
    if (active_tab == 1) {
      row(40, 326, "Master volume", "80%");
      row(42, 380, "Music volume", "60%");
      row(44, 434, "Sound effects", "75%");
      frame.text("Static percentages, shown independently. No audio is played or adjusted here.", 24, 502, 510, 72, 22, {.muted = true});
      frame.text("Bar width specimens", 602, 312, 518, 34, 25);
      for (int i = 0; i < 5; ++i) {
        const float width = 120 + static_cast<float>(i) * 90;
        const float y = 359 + static_cast<float>(i) * 48;
        div(context, mk(frame.root.ent(), 50 + i), frame.layout(602, y, width, 24).with_custom_background(accent)
            .with_corner_radius(4 * scale).with_debug_name("bar_" + std::to_string(i)));
        frame.text(fmt::format("{:.0f} × {:.0f} px", width * scale, 24 * scale), 602, y + 24, 518, 23, 17, {.muted = true, .key = 60 + i});
      }
    }
    if (active_tab == 2) {
      row(70, 326, "Resolution", "1920 × 1080");
      row(72, 380, "Fullscreen", "Enabled");
      row(74, 434, "VSync", "On");
      frame.text("The six swatches preserve the fixture colors. They are samples, not a monitor calibration.", 24, 502, 510, 72, 22, {.muted = true});
      const std::array<afterhours::Color, 6> swatches{{{255, 87, 87, 255}, {255, 189, 87, 255}, {255, 255, 87, 255}, {87, 255, 87, 255}, {87, 189, 255, 255}, {189, 87, 255, 255}}};
      frame.text(fmt::format("Color swatches / {:.0f} × {:.0f} px", 60 * scale, 60 * scale), 602, 312, 518, 34, 25);
      for (size_t i = 0; i < swatches.size(); ++i) {
        const float x = 614 + static_cast<float>(i % 3) * 176;
        const float y = 364 + static_cast<float>(i / 3) * 121;
        div(context, mk(frame.root.ent(), 80 + static_cast<int>(i)), frame.layout(x, y, 60, 60)
            .with_custom_background(swatches[i]).with_corner_radius(8 * scale).with_debug_name("swatch_" + std::to_string(i)));
        frame.text(fmt::format("#{:02X}{:02X}{:02X}", swatches[i].r, swatches[i].g, swatches[i].b), x, y + 68, 152, 28, 22, {.key = 90 + static_cast<int>(i)});
      }
    }
    if (active_tab == 3) {
      // What a tab does with a label wider than its share. Wide bar: the
      // long tab freezes at its label width and the short tabs re-split
      // what is left. Narrow bar: the labels together are wider than the
      // bar, so tabs compress inside it and labels ellipsize at full glyph
      // size instead of shrinking or spilling past the edge.
      frame.text("Wide bar: long tab takes its label width", 24, 312, 700, 34, 22, {.muted = true});
      const std::array<std::string_view, 4> wide_labels{
          "Overview", "Notification badge settings", "Audio", "Display"};
      tab_container(context, mk(frame.root.ent(), 111), wide_labels, wide_tab,
          frame.layout(24, 352, 700, 48).with_font("AtkinsonMock", pixels(20 * scale))
              .with_no_wrap().with_debug_name("tc_wide_tabs"));
      frame.text("Narrow bar: tabs compress, labels ellipsize", 24, 424, 700, 34, 22, {.muted = true});
      const std::array<std::string_view, 4> narrow_labels{
          "Notification badge", "Dropdown menu morph", "Avatar group hover",
          "Skeleton loader"};
      tab_container(context, mk(frame.root.ent(), 113), narrow_labels, narrow_tab,
          frame.layout(24, 464, 520, 48).with_font("AtkinsonMock", pixels(20 * scale))
              .with_no_wrap().with_debug_name("tc_narrow_tabs"));
      frame.text("Selected: " + std::string(narrow_labels[narrow_tab]), 24, 536, 1096, 31, 20, {.name = "tc_narrow_selected"});
    }
    div(context, mk(frame.root.ent(), 100), frame.layout(24, 609, 1096, 1).with_custom_background({203, 214, 226, 255}));
    frame.text(fmt::format("Tab {} of 4  ·  {}", active_tab + 1, tab_labels[active_tab]), 24, 633, 840, 33, 20, {.muted = true});
    if (button(context, mk(frame.root.ent()), frame.layout(940, 627, 180, 46).with_label("Close")
        .with_font("AtkinsonMock", pixels(23 * scale)).with_custom_background(accent)
        .with_custom_text_color(white).with_corner_radius(4 * scale).with_debug_name("tc_close"))) open = false;
  }
};

REGISTER_EXAMPLE_SCREEN(tab_container, "Component Galleries",
                        "Tab container component demo", TabContainerShowcase)
