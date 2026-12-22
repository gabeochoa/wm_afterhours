#pragma once

#include "../../plugins/screen_kit/screen_scaffold.h"
#include "../../artwork_atlas.h"
#include "../../artwork_frames.h"
#include <afterhours/src/plugins/files.h>
#include <array>
#include <cmath>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

struct ImageShowcase : ScreenSystem<UIContext<InputAction>> {
  // State for tracking interactions
  int button_clicks = 0;
  std::string last_action = "None yet";
  bool show_bounds = false;
  bool tint_images = false;
  artwork::Atlas atlas;

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    atlas.load("icons.png");
    const auto gear = atlas.sprite(artwork::icons_frames[0]);
    const afterhours::Color ink{236, 242, 250, 255};
    const afterhours::Color muted{175, 193, 216, 255};
    const afterhours::Color outline{94, 120, 154, 255};
    const std::array<afterhours::Color, 5> tints{{
        {113, 190, 255, 255}, {255, 204, 102, 255}, {160, 225, 171, 255},
        {207, 164, 255, 255}, {255, 155, 155, 255}}};
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{.background = {{17, 24, 35, 255}},
                      .ink = ink,
                      .muted = muted,
                      .bg_name = "image_bg",
                      .centered_stage = true,
                      .stage_width = 1144,
                      .text_overflow = TextOverflow::Clip,
                      .skip_grid_snap = false});
    const float scale = frame.s;
    struct Specimen {
      artwork::Sprite image;
      const char *glyph;
      const char *action;
      raylib::Rectangle visible_bounds;
    };
    const std::array<Specimen, 5> specimens{{
        {gear, "Gear", "Settings", {20, 20, 64, 64}},
        {atlas.sprite(artwork::icons_frames[1]), "Star", "Favorite", {18, 20, 64, 60}},
        {atlas.sprite(artwork::icons_frames[2]), "Trophy", "Awards", {18, 28, 64, 56}},
        {atlas.sprite(artwork::icons_frames[3]), "Home", "Home", {20, 18, 64, 64}},
        {atlas.sprite(artwork::icons_frames[4]), "Fast forward", "Fast forward", {14, 20, 76, 64}},
    }};
    const auto size_text = [scale](float width, float height) {
      return fmt::format("{} x {}px", std::lround(width * scale), std::lround(height * scale));
    };
    // Title
    div(context, mk(frame.root.ent()), frame.layout(0, 24, 1144, 98)
        .with_custom_background({30, 42, 60, 255}).with_corner_radius(12 * scale));
    frame.text("Image & Sprite Components", 20, 34, 830, 44, 34, {.name = "image_title"});
    frame.text("One source, four uses. Inspect the image, its frame, and its behavior.", 20, 83, 1104, 28, 21, {.muted = true});
    if (button(context, mk(frame.root.ent()), frame.layout(894, 42, 230, 42)
        .with_label(show_bounds ? "Hide image bounds" : "Show image bounds")
        .with_font("AtkinsonMock", pixels(21 * scale)).with_custom_text_color(ink)
        .with_custom_background({49, 71, 100, 255}).with_corner_radius(4 * scale)
        .with_debug_name("image_bounds"))) show_bounds = !show_bounds;
    const auto row = [&](int id, float y, float height, const std::string &name) {
      div(context, mk(frame.root.ent(), id), frame.layout(0, y, 1144, height)
          .with_custom_background({25, 34, 49, 255}).with_corner_radius(12 * scale).with_debug_name(name));
    };
    row(4, 140, 166, "row1_sprites");
    row(5, 320, 136, "row2_buttons");
    row(6, 470, 88, "row3_image");
    row(7, 572, 104, "row4_iconrow");
    // Row 1: sprite() demo
    frame.text("Sprites", 20, 153, 166, 30, 24);
    frame.text("Static image", 20, 187, 166, 26, 19, {.muted = true});
    frame.text("Atlas region", 20, 223, 166, 25, 19, {.muted = true});
    frame.text(show_bounds ? "Bounds visible" : "Bounds hidden", 20, 255, 166, 25, 19, {.name = "image_bounds_status", .muted = true});
    for (size_t i = 0; i < specimens.size(); ++i) {
      const auto &specimen = specimens[i];
      const float x = 196 + static_cast<float>(i) * 124;
      div(context, mk(frame.root.ent(), 20 + static_cast<int>(i)), frame.layout(x, 151, 104, 94)
          .with_custom_background({35, 48, 66, 255}).with_corner_radius(8 * scale));
      auto config = frame.layout(x + 12, 158, 80, 80).with_ignore_pointer_events()
          .with_debug_name("sprite_icon_" + std::to_string(i + 1));
      if (tint_images) config.with_image_tint(tints[i]);
      if (show_bounds) config.with_on_draw_fg([outline](RectangleType r) {
        afterhours::draw_rectangle_outline(r, outline, 1.f);
      });
      sprite(context, mk(frame.root.ent(), 30 + static_cast<int>(i)), specimen.image.texture, specimen.image.source, config);
      frame.text(specimen.glyph, x - 4, 249, 112, 26, 18, {.name = "sprite_label_" + std::to_string(i + 1), .alignment = TextAlignment::Center, .key = 40 + static_cast<int>(i)});
      frame.text(fmt::format("{} x {} source", std::lround(specimen.image.source.width), std::lround(specimen.image.source.height)), x - 4, 275, 112, 22, 15, {.name = "sprite_size_" + std::to_string(i + 1), .muted = true, .alignment = TextAlignment::Center, .key = 50 + static_cast<int>(i)});
    }
    frame.text("Source rectangle", 844, 156, 280, 27, 22);
    frame.text(fmt::format("x {} / y {} / w {} / h {}", std::lround(gear.source.x), std::lround(gear.source.y), std::lround(gear.source.width), std::lround(gear.source.height)), 844, 189, 280, 25, 19, {.muted = true});
    frame.text("Full-source frame: " + size_text(80, 80), 844, 220, 280, 25, 19, {.muted = true});
    frame.text(fmt::format("Display scale: {:.2f}x", 80 * scale / gear.source.height), 844, 251, 280, 25, 19, {.muted = true});
    // Row 2: image_button() demo
    frame.text("Image buttons", 20, 335, 166, 30, 24);
    frame.text("Clickable image", 20, 373, 166, 26, 19, {.muted = true});
    frame.text("Click / Tab + Enter", 20, 411, 166, 26, 18, {.muted = true});
    const std::array<int, 3> button_indices{0, 4, 1};
    const std::array<Theme::Usage, 3> button_usage{Theme::Usage::Primary, Theme::Usage::Accent, Theme::Usage::Secondary};
    const std::array<const char *, 3> button_variants{"Primary", "Accent", "Secondary"};
    for (size_t i = 0; i < button_indices.size(); ++i) {
      const int specimen_index = button_indices[i];
      const auto &specimen = specimens[static_cast<size_t>(specimen_index)];
      const float x = 196 + static_cast<float>(specimen_index) * 124;
      auto config = frame.layout(x + 20, 333, 64, 64)
          .with_background(button_usage[i]).with_corner_radius(4 * scale)
          .with_debug_name("imgbtn_" + std::to_string(i + 1));
      if (tint_images) config.with_image_tint(tints[static_cast<size_t>(specimen_index)]);
      if (image_button(context, mk(frame.root.ent(), 80 + static_cast<int>(i)),
          specimen.image.texture, specimen.image.source, config)) {
        ++button_clicks;
        last_action = specimen.action;
      }
      frame.text(specimen.action, x - 4, 398, 112, 26, 18, {.name = "btn_label_" + std::to_string(i + 1), .alignment = TextAlignment::Center, .key = 90 + static_cast<int>(i)});
      frame.text(button_variants[i], x - 4, 427, 112, 22, 16, {.muted = true, .alignment = TextAlignment::Center, .key = 100 + static_cast<int>(i)});
    }
    div(context, mk(frame.root.ent(), 110), frame.layout(440, 333, 244, 108)
        .with_custom_background({35, 48, 66, 255}).with_corner_radius(8 * scale));
    frame.text("Total image-button clicks", 450, 340, 224, 25, 18, {.name = "image_click_scope", .muted = true});
    frame.text("Clicks: " + std::to_string(button_clicks), 450, 368, 224, 30, 26, {.name = "image_clicks"});
    frame.text("Last: " + last_action, 450, 408, 224, 25, 18, {.name = "image_last_action", .muted = true});
    frame.text("Three theme variants", 844, 337, 280, 27, 22);
    frame.text("Shared frame: " + size_text(64, 64), 844, 372, 280, 25, 19, {.muted = true});
    if (button(context, mk(frame.root.ent(), 116), frame.layout(844, 402, 280, 42)
        .with_label(tint_images ? "Reset image tint" : "Tint images")
        .with_font("AtkinsonMock", pixels(21 * scale)).with_custom_text_color(ink)
        .with_custom_background({49, 71, 100, 255}).with_corner_radius(4 * scale)
        .with_debug_name("image_tint"))) tint_images = !tint_images;
    // Row 3: Image with background demo
    frame.text("Image + text", 20, 479, 166, 30, 24);
    frame.text("Static compound", 20, 517, 166, 26, 18, {.muted = true});
    div(context, mk(frame.root.ent(), 122), frame.layout(196, 482, 260, 64)
        .with_background(Theme::Usage::Secondary).with_corner_radius(8 * scale).with_debug_name("image_container"));
    sprite(context, mk(frame.root.ent(), 123), gear.texture, gear.source, frame.layout(208, 490, 48, 48)
        .with_ignore_pointer_events().with_debug_name("container_gear"));
    frame.text("Settings", 268, 497, 176, 34, 24);
    frame.text("Image with text background", 480, 481, 348, 28, 22);
    frame.text(size_text(260, 64) + " / " + std::to_string(std::lround(12 * scale)) + "px icon gap", 480, 515, 348, 26, 19, {.muted = true});
    div(context, mk(frame.root.ent(), 127), frame.layout(844, 482, 64, 64)
        .with_custom_background({205, 215, 229, 255}).with_debug_name("image_light_background")
        .with_on_draw_fg([](RectangleType r) {
          for (int y = 0; y < 4; ++y)
            for (int x = 0; x < 4; ++x) {
              if ((x + y) % 2 == 0) continue;
              afterhours::draw_rectangle({r.x + x * r.width / 4, r.y + y * r.height / 4,
                                          r.width / 4, r.height / 4}, {148, 163, 183, 255});
            }
        }));
    auto light_image = frame.layout(844, 482, 64, 64)
        .with_ignore_pointer_events().with_debug_name("image_light_sprite");
    if (tint_images) light_image.with_image_tint({113, 190, 255, 128});
    sprite(context, mk(frame.root.ent()), gear.texture, gear.source, light_image);
    frame.text(tint_images ? "Tint + 50% alpha" : "White + alpha", 920, 482, 204, 27, 21);
    frame.text("Light checkerboard", 920, 516, 204, 25, 18, {.muted = true});
    // Row 4: Icon row demo with labels
    frame.text("Icon row", 20, 583, 166, 30, 24);
    frame.text("Static action labels", 20, 623, 166, 26, 18, {.muted = true});
    for (size_t i = 0; i < specimens.size(); ++i) {
      const auto &specimen = specimens[i];
      const float x = 196 + static_cast<float>(i) * 124;
      const float factor = 50 / std::max(specimen.visible_bounds.width, specimen.visible_bounds.height);
      const float width = specimen.visible_bounds.width * factor;
      const float height = specimen.visible_bounds.height * factor;
      div(context, mk(frame.root.ent(), 150 + static_cast<int>(i)), frame.layout(x + 20, 580, 64, 64)
          .with_custom_background({35, 48, 66, 255}).with_corner_radius(8 * scale));
      sprite(context, mk(frame.root.ent(), 160 + static_cast<int>(i)), specimen.image.texture,
          {specimen.image.source.x + specimen.visible_bounds.x, specimen.image.source.y + specimen.visible_bounds.y,
           specimen.visible_bounds.width, specimen.visible_bounds.height},
          frame.layout(x + 52 - width / 2, 612 - height / 2, width, height).with_ignore_pointer_events()
              .with_debug_name("icon_" + std::to_string(i)));
      frame.text(specimen.action, x - 4, 645, 112, 26, 18, {.name = "label_" + std::to_string(i), .alignment = TextAlignment::Center, .key = 170 + static_cast<int>(i)});
    }
    frame.text("Cropped to visible pixels", 844, 583, 280, 27, 22);
    frame.text(std::to_string(std::lround(50 * scale)) + "px longest visible side", 844, 618, 280, 25, 19, {.muted = true});
    frame.text("Same frames / varied silhouettes", 844, 647, 280, 22, 17, {.muted = true});
    frame.text("Kenney Game Icons / White 2x PNG / bilinear filtering / source aspect ratio preserved", 0, 685, 1144, 28, 19, {.muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(images, "Component Galleries",
                        "Image, sprite, and image_button demo", ImageShowcase)
