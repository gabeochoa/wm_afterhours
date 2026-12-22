#pragma once

#include "../../plugins/screen_kit/screen_scaffold.h"
#include <afterhours/src/plugins/files.h>
#include <array>
#include <cmath>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

struct ExampleNineSliceBordersScreen : ScreenSystem<UIContext<InputAction>> {
  // Fantasy parchment aesthetic
  afterhours::Color bg_dark{35, 28, 22, 255};      // Dark wood/leather
  afterhours::Color bg_medium{55, 45, 38, 255};    // Medium brown
  afterhours::Color parchment{245, 235, 220, 255}; // Parchment background
  afterhours::Color gold_accent{230, 185, 60,
                                255}; // Gold (brightened for contrast)
  afterhours::Color text_dark{45, 35, 25, 255};     // Dark text
  afterhours::Color text_light{235, 225, 210, 255}; // Light text

  // High-contrast text colors for tinted panels (accessibility)
  afterhours::Color text_on_gold{30, 20, 10, 255};    // Dark brown on gold
  afterhours::Color text_on_blue{20, 30, 50, 255};    // Dark blue on blue
  afterhours::Color text_on_red{255, 255, 255, 255};  // White on red
  afterhours::Color text_on_green{20, 40, 20, 255};   // Dark green on green

  size_t section = 0;
  size_t inspected_panel = 1;
  bool show_guides = false;
  int clicks = 0;
  bool textures_loaded = false;
  std::string base_path;

  // Panel textures - different styles
  raylib::Texture2D panel_000; // Simple rounded
  raylib::Texture2D panel_005; // Ornate corners
  raylib::Texture2D panel_010; // Double border
  raylib::Texture2D panel_015; // Thick border
  raylib::Texture2D panel_020; // Decorative
  raylib::Texture2D panel_025; // Heavy ornate

  // Border-only textures (transparent center)
  raylib::Texture2D border_000;
  raylib::Texture2D border_005;
  raylib::Texture2D border_010;

  // Transparent border assets (opaque white centers)
  raylib::Texture2D trans_border_000;
  raylib::Texture2D trans_border_010;

  // Double-width versions
  raylib::Texture2D double_panel_000;
  raylib::Texture2D double_panel_010;

  void load_textures_if_needed() {
    if (textures_loaded)
      return;
    textures_loaded = true;

    base_path = afterhours::files::get_resource_path(
                    "kenney", "kenney_fantasy-ui-borders/PNG")
                    .string();

    // Default panels
    panel_000 = afterhours::load_texture(
        (base_path + "/Default/Panel/panel-000.png").c_str());
    panel_005 = afterhours::load_texture(
        (base_path + "/Default/Panel/panel-005.png").c_str());
    panel_010 = afterhours::load_texture(
        (base_path + "/Default/Panel/panel-010.png").c_str());
    panel_015 = afterhours::load_texture(
        (base_path + "/Default/Panel/panel-015.png").c_str());
    panel_020 = afterhours::load_texture(
        (base_path + "/Default/Panel/panel-020.png").c_str());
    panel_025 = afterhours::load_texture(
        (base_path + "/Default/Panel/panel-025.png").c_str());

    // Border-only (transparent center)
    border_000 = afterhours::load_texture(
        (base_path + "/Default/Border/panel-border-000.png").c_str());
    border_005 = afterhours::load_texture(
        (base_path + "/Default/Border/panel-border-005.png").c_str());
    border_010 = afterhours::load_texture(
        (base_path + "/Default/Border/panel-border-010.png").c_str());

    // Transparent border
    trans_border_000 = afterhours::load_texture(
        (base_path +
         "/Default/Transparent border/panel-transparent-border-000.png")
            .c_str());
    trans_border_010 = afterhours::load_texture(
        (base_path +
         "/Default/Transparent border/panel-transparent-border-010.png")
            .c_str());

    // Double-width panels (thicker borders)
    double_panel_000 = afterhours::load_texture(
        (base_path + "/Double/Panel/panel-000.png").c_str());
    double_panel_010 = afterhours::load_texture(
        (base_path + "/Double/Panel/panel-010.png").c_str());
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    load_textures_if_needed();
    Theme theme;
    theme.font = text_light;
    theme.darkfont = text_dark;
    theme.background = bg_dark;
    theme.surface = bg_medium;
    theme.primary = gold_accent;
    theme.secondary = {139, 90, 43, 255};
    theme.accent = gold_accent;
    theme.corner_radius = 0;
    const afterhours::Color muted{205, 190, 171, 255};
    auto frame = begin_screen(
        context, entity, theme,
        ScreenOptions{.background = bg_dark,
                      .ink = text_light,
                      .muted = muted,
                      .bg_name = "bg",
                      .centered_stage = true,
                      .stage_width = 1144,
                      .skip_grid_snap = false});
    const float scale = frame.s;
    const auto dimensions = [scale](float width, float height) {
      return fmt::format("{} x {}px", std::lround(width * scale), std::lround(height * scale));
    };
    const auto hex = [](afterhours::Color color) {
      return fmt::format("#{:02X}{:02X}{:02X}", color.r, color.g, color.b);
    };
    frame.text("9-slice borders", 0, 24, 1144, 46, 36, {.name = "ns_title"});
    frame.text("Inspect source slices, transparent pixels, resizing, and tint independently.", 0, 78, 1144, 29, 22, {.muted = true});
    const std::array<const char *, 5> sections{"Panels", "Transparency", "Stretching", "Width & tint", "Examples"};
    for (size_t i = 0; i < sections.size(); ++i) {
      if (button(context, mk(frame.root.ent(), 10 + static_cast<int>(i)), frame.layout(static_cast<float>(i) * 231, 121, 220, 44)
          .with_label(sections[i]).with_font("AtkinsonMock", pixels(23 * scale))
          .with_custom_background(section == i ? gold_accent : bg_medium)
          .with_custom_text_color(section == i ? text_dark : text_light)
          .with_corner_radius(7 * scale).with_debug_name("ns_tab_" + std::to_string(i)))) section = i;
    }
    div(context, mk(frame.root.ent()), frame.layout(0, 183, 1144, 490)
        .with_custom_background({45, 37, 30, 255}).with_corner_radius(10 * scale));
    frame.text("Kenney Fantasy UI / native nine-slice rendering / source corners keep their pixel dimensions", 0, 685, 1144, 27, 19, {.muted = true});
    const auto specimen = [&](int id, raylib::Texture2D texture, int slice, float x, float y,
                               float width, float height, const std::string &name,
                               afterhours::Color tint = afterhours::Color{255, 255, 255, 255}) {
      auto result = div(context, mk(frame.root.ent(), id < 30 ? id : static_cast<int>(section) * 1000 + id), frame.layout(x, y, width, height)
          .with_nine_slice_border(texture, slice, tint).with_ignore_pointer_events().with_debug_name(name));
      result.ent().addComponentIfMissing<afterhours::HasColor>(afterhours::Color{0, 0, 0, 0}).set({0, 0, 0, 0});
      return result;
    };
    const auto checker = [](RectangleType r) {
      for (int y = 0; y < 8; ++y)
        for (int x = 0; x < 10; ++x)
          afterhours::draw_rectangle({r.x + static_cast<float>(x) * r.width / 10,
                                      r.y + static_cast<float>(y) * r.height / 8, r.width / 10, r.height / 8},
              (x + y) % 2 == 0 ? afterhours::Color{86, 97, 111, 255} : afterhours::Color{153, 161, 172, 255});
    };
    if (section == 0) {
      frame.text("Panel styles / filled centers", 20, 194, 690, 36, 28, {.color = gold_accent, .key = static_cast<int>(section) * 1000 + 30});
      frame.text("Default sources: 48 x 48px / uniform source slices: 16px", 20, 237, 690, 28, 20, {.muted = true, .key = static_cast<int>(section) * 1000 + 31});
      const std::array<raylib::Texture2D, 6> textures{panel_000, panel_005, panel_010, panel_015, panel_020, panel_025};
      const std::array<const char *, 6> names{"Simple", "Ornate", "Double Line", "Thick", "Decorative", "Heavy"};
      const std::array<const char *, 6> ids{"000", "005", "010", "015", "020", "025"};
      for (size_t i = 0; i < textures.size(); ++i) {
        const float x = 20 + static_cast<float>(i % 3) * 228;
        const float y = i < 3 ? 281.f : 471.f;
        auto config = frame.layout(x, y, 208, 100).with_label(names[i]).with_nine_slice_border(textures[i], 16)
            .with_font("AtkinsonMock", pixels(24 * scale)).with_custom_text_color(text_dark)
            .with_alignment(TextAlignment::Center).with_debug_name("panel_" + std::to_string(i));
        config.with_on_draw_fg([guides = show_guides, chosen = inspected_panel == i, scale](RectangleType r) {
          if (guides) afterhours::draw_rectangle_outline({r.x + 16, r.y + 16, r.width - 32, r.height - 32}, {36, 90, 150, 255}, scale);
          if (chosen) afterhours::draw_rectangle_outline({r.x - 3 * scale, r.y - 3 * scale, r.width + 6 * scale, r.height + 6 * scale}, {230, 185, 60, 255}, 2 * scale);
        });
        if (button(context, mk(frame.root.ent(), static_cast<int>(section) * 1000 + 40 + static_cast<int>(i)), config)) inspected_panel = i;
        frame.text("panel-" + std::string(ids[i]) + ".png", x, y + 112, 208, 27, 21, {.key = static_cast<int>(section) * 1000 + 50 + static_cast<int>(i)});
        frame.text(dimensions(208, 100), x, y + 143, 208, 24, 18, {.muted = true, .key = static_cast<int>(section) * 1000 + 60 + static_cast<int>(i)});
      }
      frame.text("Corner inspection", 744, 194, 380, 36, 28, {.color = gold_accent, .key = static_cast<int>(section) * 1000 + 70});
      frame.text(std::string(names[inspected_panel]) + " / panel-" + ids[inspected_panel], 744, 237, 380, 29, 23, {.name = "ns_inspected", .key = static_cast<int>(section) * 1000 + 71});
      sprite(context, mk(frame.root.ent(), static_cast<int>(section) * 1000 + 72), textures[inspected_panel], {0, 0, 16, 16},
          frame.layout(744, 286, 96, 96).with_ignore_pointer_events().with_debug_name("ns_corner_zoom"));
      frame.text("16 x 16 source pixels", 862, 286, 262, 29, 21, {.key = static_cast<int>(section) * 1000 + 73});
      frame.text(dimensions(96, 96) + " display", 862, 321, 262, 28, 20, {.muted = true, .key = static_cast<int>(section) * 1000 + 74});
      frame.text(fmt::format("{:.1f}x magnification", 6 * scale), 862, 355, 262, 29, 20, {.muted = true, .key = static_cast<int>(section) * 1000 + 75});
      if (button(context, mk(frame.root.ent(), static_cast<int>(section) * 1000 + 76), frame.layout(744, 416, 380, 44)
          .with_label(show_guides ? "Hide slice guides" : "Show slice guides")
          .with_font("AtkinsonMock", pixels(23 * scale)).with_custom_background(bg_medium)
          .with_custom_text_color(text_light).with_corner_radius(7 * scale).with_debug_name("ns_guides"))) show_guides = !show_guides;
      frame.text("Guides mark the 16px slice boundary, not the visible stroke width.", 744, 483, 380, 76, 23, {.key = static_cast<int>(section) * 1000 + 77});
      frame.text("Select a panel to inspect its top-left corner. The same guide also exposes usable center space.", 744, 570, 380, 76, 21, {.muted = true, .key = static_cast<int>(section) * 1000 + 78});
      return;
    }
    if (section == 1) {
      frame.text("Transparency / inspect the actual pixels", 20, 194, 1104, 36, 28, {.color = gold_accent, .key = static_cast<int>(section) * 1000 + 30});
      frame.text("Checkerboards show through transparent pixels. White centers belong to the source image.", 20, 237, 1104, 29, 21, {.muted = true, .key = static_cast<int>(section) * 1000 + 31});
      frame.text("Border only / transparent centers", 20, 287, 646, 32, 25, {.key = static_cast<int>(section) * 1000 + 32});
      frame.text("Transparent border assets", 692, 287, 432, 32, 25, {.key = static_cast<int>(section) * 1000 + 33});
      const std::array<raylib::Texture2D, 5> textures{border_000, border_005, border_010, trans_border_000, trans_border_010};
      const std::array<const char *, 5> names{"Border 000 / simple", "Border 005 / ornate", "Border 010 / double", "Transparent border 000", "Transparent border 010"};
      for (size_t i = 0; i < textures.size(); ++i) {
        const float x = 20 + static_cast<float>(i) * 224;
        div(context, mk(frame.root.ent(), static_cast<int>(section) * 1000 + 40 + static_cast<int>(i)), frame.layout(x, 336, 208, 164)
            .with_on_draw_bg(checker).with_nine_slice_border(textures[i], 16)
            .with_ignore_pointer_events().with_debug_name("border_" + std::to_string(i)));
        frame.text(names[i], x, 516, 208, 54, 21, {.key = static_cast<int>(section) * 1000 + 50 + static_cast<int>(i)});
        frame.text(i < 3 ? "Center alpha: 0" : "Center alpha: 255", x, 578, 208, 27, 19, {.muted = true, .key = static_cast<int>(section) * 1000 + 60 + static_cast<int>(i)});
      }
      frame.text("All samples: 16px source slices. 'Transparent border' is an asset folder name, not a transparent-center guarantee.", 20, 622, 1104, 43, 20, {.muted = true, .key = static_cast<int>(section) * 1000 + 70});
      return;
    }
    if (section == 2) {
      frame.text("Stretching / original sizes, aligned bottoms", 20, 194, 1104, 36, 28, {.color = gold_accent, .key = static_cast<int>(section) * 1000 + 30});
      frame.text("Small, Medium, Large: panel-010 / Wide: panel-015 / Tall: panel-005", 20, 237, 1104, 28, 21, {.muted = true, .key = static_cast<int>(section) * 1000 + 31});
      const std::array<float, 5> widths{80, 130, 180, 350, 70};
      const std::array<float, 5> heights{55, 70, 85, 55, 110};
      const std::array<float, 5> xs{20, 132, 292, 504, 924};
      const std::array<const char *, 5> names{"Small", "Medium", "Large", "Wide / menu-shaped example", "Tall"};
      const std::array<raylib::Texture2D, 5> textures{panel_010, panel_010, panel_010, panel_015, panel_005};
      for (size_t i = 0; i < widths.size(); ++i) {
        specimen(40 + static_cast<int>(i), textures[i], 16, xs[i], 390 - heights[i], widths[i], heights[i], "ns_original_size_" + std::to_string(i));
        frame.text(names[i], xs[i], 398, std::max(widths[i], 100.f), 27, 21, {.key = static_cast<int>(section) * 1000 + 50 + static_cast<int>(i)});
        frame.text(dimensions(widths[i], heights[i]), xs[i], 428, std::max(widths[i], 100.f), 24, 18, {.muted = true, .key = static_cast<int>(section) * 1000 + 60 + static_cast<int>(i)});
      }
      frame.text("Same-source comparison / panel-010 everywhere / 16px source slices", 20, 473, 1104, 32, 25, {.color = gold_accent, .key = static_cast<int>(section) * 1000 + 70});
      for (size_t i = 0; i < widths.size(); ++i) {
        specimen(80 + static_cast<int>(i), panel_010, 16, xs[i], 623 - heights[i], widths[i], heights[i], "ns_same_size_" + std::to_string(i));
        frame.text(dimensions(widths[i], heights[i]), xs[i], 635, std::max(widths[i], 100.f), 25, 18, {.muted = true, .key = static_cast<int>(section) * 1000 + 90 + static_cast<int>(i)});
      }
      return;
    }
    if (section == 3) {
      frame.text("Width / 16px default and 32px double source slices", 20, 194, 1104, 36, 28, {.color = gold_accent, .key = static_cast<int>(section) * 1000 + 30});
      const std::array<raylib::Texture2D, 3> widths{panel_000, double_panel_000, double_panel_010};
      const std::array<const char *, 3> width_names{"Default / panel-000", "Double / panel-000", "Double / panel-010"};
      for (size_t i = 0; i < widths.size(); ++i) {
        const float x = 20 + static_cast<float>(i) * 244;
        specimen(40 + static_cast<int>(i), widths[i], i == 0 ? 16 : 32, x, 246, 220, 116, "ns_width_" + std::to_string(i));
        frame.text(width_names[i], x, 373, 220, 28, 21, {.key = static_cast<int>(section) * 1000 + 50 + static_cast<int>(i)});
        frame.text(i == 0 ? "48 x 48 source / 16px" : "96 x 96 source / 32px", x, 405, 220, 25, 18, {.muted = true, .key = static_cast<int>(section) * 1000 + 60 + static_cast<int>(i)});
      }
      frame.text("Same destination size", 768, 254, 356, 33, 25, {.color = gold_accent, .key = static_cast<int>(section) * 1000 + 70});
      frame.text(dimensions(220, 116), 768, 298, 356, 30, 23, {.key = static_cast<int>(section) * 1000 + 71});
      frame.text("Double sources keep larger corner and edge slices.", 768, 346, 356, 67, 22, {.muted = true, .key = static_cast<int>(section) * 1000 + 72});
      frame.text("Tint / border color and text color are chosen separately", 20, 451, 1104, 34, 26, {.color = gold_accent, .key = static_cast<int>(section) * 1000 + 73});
      const std::array<afterhours::Color, 4> tints{gold_accent, afterhours::Color{100, 150, 220, 255}, afterhours::Color{200, 80, 80, 255}, afterhours::Color{80, 180, 100, 255}};
      const std::array<afterhours::Color, 4> text_colors{text_on_gold, text_on_blue, text_on_red, text_on_green};
      const std::array<const char *, 4> names{"Gold Tint", "Blue Tint", "Red Tint", "Green Tint"};
      for (size_t i = 0; i < tints.size(); ++i) {
        const float x = 20 + static_cast<float>(i) * 278;
        specimen(80 + static_cast<int>(i), panel_010, 16, x, 497, 254, 90,
            "ns_tint_" + std::to_string(i), tints[i]);
        frame.text(names[i], x + 24, 523, 206, 36, 25, {.color = text_colors[i], .key = static_cast<int>(section) * 1000 + 90 + static_cast<int>(i)});
        frame.text("Tint " + hex(tints[i]), x, 597, 254, 27, 20, {.key = static_cast<int>(section) * 1000 + 100 + static_cast<int>(i)});
        frame.text("Text " + hex(text_colors[i]), x, 630, 254, 26, 19, {.muted = true, .key = static_cast<int>(section) * 1000 + 110 + static_cast<int>(i)});
      }
      return;
    }

    // Interactive button example
    frame.text("Examples / controls, dialogs, and real nested panels", 20, 194, 1104, 36, 28, {.color = gold_accent, .key = static_cast<int>(section) * 1000 + 30});
    if (button(context, mk(frame.root.ent(), static_cast<int>(section) * 1000 + 40), frame.layout(20, 253, 264, 88).with_label("Click Me!")
        .with_nine_slice_border(panel_020, 16).with_font("AtkinsonMock", pixels(26 * scale))
        .with_custom_text_color(text_dark).with_alignment(TextAlignment::Center).with_debug_name("ns_button"))) {
      ++clicks;
      log_info("Nine-slice button clicked!");
    }
    frame.text("Each click increments the counter.", 20, 362, 290, 64, 23, {.key = static_cast<int>(section) * 1000 + 41});
    frame.text("Button clicks: " + std::to_string(clicks), 20, 442, 290, 40, 29, {.name = "ns_clicks", .color = gold_accent, .key = static_cast<int>(section) * 1000 + 42});
    frame.text("Tab + Enter works too.\nSource: panel-020 / 16px slices", 20, 510, 290, 82, 21, {.muted = true, .key = static_cast<int>(section) * 1000 + 43});
    div(context, mk(frame.root.ent(), static_cast<int>(section) * 1000 + 50), frame.layout(332, 253, 372, 220)
        .with_custom_background(parchment).with_nine_slice_border(border_010, 16)
        .with_debug_name("dialog_box"));
    frame.text("Bordered dialog", 358, 275, 320, 39, 28, {.color = text_dark, .key = static_cast<int>(section) * 1000 + 51});
    frame.text("Corners keep their shape as this frame grows.", 358, 334, 320, 92, 24, {.color = text_dark, .key = static_cast<int>(section) * 1000 + 52});
    frame.text("panel-border-010 / 16px slices", 332, 488, 372, 30, 21, {.muted = true, .key = static_cast<int>(section) * 1000 + 53});
    frame.text("Separate parchment fill beneath a transparent-center border.", 332, 531, 372, 87, 22, {.key = static_cast<int>(section) * 1000 + 54});
    auto outer = div(context, mk(frame.root.ent(), static_cast<int>(section) * 1000 + 60), frame.layout(752, 253, 372, 220)
        .with_custom_background(parchment).with_nine_slice_border(border_010, 16)
        .with_padding(Padding::all(pixels(20 * scale))).with_flex_direction(FlexDirection::Column)
        .with_debug_name("nested_outer"));
    div(context, mk(outer.ent(), 0), ComponentConfig{}.with_size({percent(1.f), pixels(42 * scale)})
        .with_label("Nested panels").with_font("AtkinsonMock", pixels(27 * scale))
        .with_custom_text_color(text_dark).with_background(Theme::Usage::None).with_corner_radius(0));
    auto children_row = hstack(context, mk(outer.ent()), ComponentConfig{}
        .with_size({percent(1.f), pixels(108 * scale)}).with_gap(pixels(16 * scale))
        .with_margin(Margin{.top = pixels(12 * scale)}).with_background(Theme::Usage::None));
    div(context, mk(children_row.ent()), ComponentConfig{}.with_size({pixels(146 * scale), pixels(104 * scale)})
        .with_label("Gold child").with_nine_slice_border(border_005, 16, {180, 140, 80, 255})
        .with_font("AtkinsonMock", pixels(22 * scale)).with_custom_text_color(text_dark)
        .with_alignment(TextAlignment::Center).with_background(Theme::Usage::None).with_corner_radius(0).with_debug_name("ns_gold_child"));
    div(context, mk(children_row.ent()), ComponentConfig{}.with_size({pixels(146 * scale), pixels(104 * scale)})
        .with_label("Blue child").with_nine_slice_border(border_010, 16, {100, 140, 180, 255})
        .with_font("AtkinsonMock", pixels(22 * scale)).with_custom_text_color(text_dark)
        .with_alignment(TextAlignment::Center).with_background(Theme::Usage::None).with_corner_radius(0).with_debug_name("ns_blue_child"));
    frame.text("Light backing", 752, 492, 176, 28, 21, {.key = static_cast<int>(section) * 1000 + 70});
    frame.text("Dark backing", 948, 492, 176, 28, 21, {.key = static_cast<int>(section) * 1000 + 71});
    specimen(72, border_010, 16, 752, 532, 176, 96, "ns_light_backing")
        .ent().addComponentIfMissing<afterhours::HasColor>(parchment).set(parchment);
    specimen(73, border_010, 16, 948, 532, 176, 96, "ns_dark_backing")
        .ent().addComponentIfMissing<afterhours::HasColor>(bg_medium).set(bg_medium);
    frame.text("Same border texture / only the fill changes", 752, 640, 372, 27, 18, {.muted = true, .key = static_cast<int>(section) * 1000 + 74});
  }
};

REGISTER_EXAMPLE_SCREEN(nine_slice_borders, "Component Galleries",
                        "9-slice border textures",
                        ExampleNineSliceBordersScreen)
