#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <array>
#include <format>
#include <optional>
#include <span>
#include <vector>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// Control prompts without any shipped artwork. The library draws every
// key and gamepad button into one texture at runtime, the prompt bar picks
// the region for each binding, and a chord or a stick keeps its text,
// because no single sprite would be honest for either one.
struct PuzzlePromptAtlasLab : ScreenSystem<UIContext<InputAction>> {
  std::optional<afterhours::prompt_atlas::Atlas> generated;
  afterhours::prompt_atlas::Atlas empty;
  bool tried = false;
  std::string last = "none";

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    const auto theme = theme_presets::neon_dark();
    if (!tried) {
      tried = true;
      auto *fonts =
          afterhours::EntityHelper::get_singleton_cmp<FontManager>();
      afterhours::prompt_atlas::Style style;
      if (fonts)
        style.font = fonts->get_font("AtkinsonMock");
      style.cap = theme.font;
      style.edge = theme.font_muted;
      style.text = theme.darkfont;
      style.accent = theme.primary;
      style.quiet = theme.font_muted;
      generated = afterhours::prompt_atlas::generate(style);
    }
    const auto &atlas = generated ? *generated : empty;
    auto frame = begin_screen(
        context, entity, theme,
        ScreenOptions{
            .bg_name = "puzzle_prompt_bg",
            .centered_stage = true,
            .stage_width = 1144,
            .lab_defaults = true,
        });
    const float s = frame.s;
    lab::header(frame, "Prompt atlas",
                "Generated keyboard and gamepad art, with text where a "
                "sprite wouldn't be honest.",
                {.title_name = "puzzle_prompt_title"});

    const auto panel = [&](float y, float h, const std::string &title,
                           const std::string &name, int key) {
      auto result =
          div(context, mk(frame.root.ent(), key),
              frame.layout(0, y, 1144, h)
                  .with_custom_background(frame.theme.surface)
                  .with_corner_radius(12 * s)
                  .with_debug_name(name));
      frame.text(result.ent(), title, 20, 14, 700, 34, 25,
                 {.bold = true, .key = 90});
      return result;
    };

    // The art at a size you can judge. Source rects trim to each cap, so
    // Enter and Space stay wide instead of squeezing into the arrow's cell.
    auto art = panel(140, 176, "Generated art", "puzzle_prompt_art", 0);
    struct Specimen {
      afterhours::prompt_atlas::Resolved resolved;
      const char *caption;
      const char *name;
    };
    const std::array<Specimen, 6> specimens{{
        {atlas.key(afterhours::keys::UP), "Up arrow",
         "puzzle_prompt_up"},
        {atlas.key(afterhours::keys::ENTER), "Enter",
         "puzzle_prompt_enter"},
        {atlas.key(afterhours::keys::SPACE), "Space",
         "puzzle_prompt_space"},
        {atlas.button(afterhours::gamepad_buttons::RIGHT_FACE_DOWN),
         "Face down", "puzzle_prompt_face"},
        {atlas.button(afterhours::gamepad_buttons::LEFT_FACE_UP),
         "D-pad up", "puzzle_prompt_dpad"},
        {atlas.button(afterhours::gamepad_buttons::LEFT_TRIGGER_1), "L1",
         "puzzle_prompt_l1"},
    }};
    for (int i = 0; i < 6; ++i) {
      const auto &specimen = specimens[static_cast<size_t>(i)];
      const float slot_x = 20 + static_cast<float>(i) * 184;
      const float height = 72;
      const float width =
          specimen.resolved.sprite
              ? height * specimen.resolved.sprite->source.width /
                    specimen.resolved.sprite->source.height
              : 96.f;
      auto config = frame.layout(slot_x + (164 - width) / 2, 58, width,
                                 height)
                        .with_debug_name(specimen.name);
      if (specimen.resolved.sprite)
        sprite(context, mk(art.ent(), i),
               specimen.resolved.sprite->texture,
               specimen.resolved.sprite->source, config);
      else
        div(context, mk(art.ent(), i),
            config.with_label(specimen.resolved.text)
                .with_alignment(TextAlignment::Center));
      frame.text(art.ent(), specimen.caption, slot_x, 140, 164, 26, 17,
                 {.muted = true,
                  .alignment = TextAlignment::Center,
                  .key = 20 + i});
    }

    auto bars = panel(332, 256, "In a prompt bar", "puzzle_prompt_bars", 1);
    const auto bar = [&](int key, float y, const std::string &row_label,
                         const std::string &name,
                         std::vector<PromptItem> items) {
      frame.text(bars.ent(), row_label, 20, y + 8, 132, 30, 19,
                 {.muted = true, .key = 30 + key});
      prompt_bar(
          context, mk(bars.ent(), key), std::span<const PromptItem>(items),
          ComponentConfig{}
              .with_absolute_position(164 * s, y * s)
              .with_font(frame.font, pixels(19 * s))
              .with_debug_name(name),
          ComponentConfig{},
          ComponentConfig{}.with_size(
              ComponentSize{pixels(112 * s), children()}));
    };
    const auto press = [this](const std::string &what) {
      return [this, what] { last = what; };
    };
    bar(0, 64, "Keyboard", "puzzle_prompt_keyboard",
        {prompt_item(atlas.key(afterhours::keys::UP), "Navigate",
                     press("Navigate")),
         prompt_item(atlas.key(afterhours::keys::ENTER), "Confirm",
                     press("Confirm")),
         prompt_item(atlas.key(afterhours::keys::ESCAPE), "Back",
                     press("Back")),
         prompt_item(atlas.key(afterhours::keys::R), "Rotate",
                     press("Rotate"))});
    bar(1, 128, "Gamepad", "puzzle_prompt_pad",
        {prompt_item(
             atlas.button(afterhours::gamepad_buttons::RIGHT_FACE_DOWN),
             "Confirm", press("Confirm")),
         prompt_item(
             atlas.button(afterhours::gamepad_buttons::LEFT_FACE_UP),
             "Navigate", press("Navigate")),
         prompt_item(
             atlas.button(afterhours::gamepad_buttons::LEFT_TRIGGER_1),
             "Previous", press("Previous")),
         prompt_item(
             atlas.button(afterhours::gamepad_buttons::RIGHT_THUMB),
             "Camera", press("Camera"))});
    bar(2, 192, "Still text", "puzzle_prompt_fallback",
        {prompt_item(atlas.binding(afterhours::input::AnyInput{
                         afterhours::input::KeyChord{
                             afterhours::keys::Q,
                             afterhours::input::KeyChord::MOD_CTRL}}),
                     "Quit", press("Quit")),
         prompt_item(
             atlas.binding(afterhours::input::AnyInput{
                 afterhours::input::GamepadAxisWithDir{
                     static_cast<afterhours::input::GamepadAxis>(0), 1}}),
             "Steer", press("Steer")),
         prompt_item(atlas.key(afterhours::keys::F9), "Screenshot",
                     press("Screenshot"))});

    frame.text(std::format("{} prompts in one generated texture   ·   "
                           "Last prompt: {}",
                           atlas.size(), last),
               0, 612, 1144, 32, 21, {.name = "puzzle_prompt_readout"});
    lab::status(frame,
                "The pad art marks a position rather than a brand, so it "
                "doesn't claim to know which controller you're holding.",
                0, 656, 1144, "puzzle_prompt_status", 18);
  }
};

REGISTER_EXAMPLE_SCREEN(puzzle_prompt_atlas_lab, "System Demos",
                        "generated key and gamepad prompts in a prompt bar, "
                        "with chord and stick text fallback",
                        PuzzlePromptAtlasLab)
