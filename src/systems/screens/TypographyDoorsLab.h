#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include "../../plugins/screen_kit/text_lab_fonts.h"
#include <afterhours/src/plugins/ui/text_input/text_input.h>
#include <array>
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// The typography doors afterhours #803, #804 and #815 opened, on WM's own
// faces. Boxes carry a fill wherever the box is the measurement: a tabular
// column and a proportional one differ in the shape of their edges before
// any number says so.
struct TypographyDoorsLab : ScreenSystem<UIContext<InputAction>> {
  std::string password = "contraseña";
  std::string star_password = "contraseña";
  bool revealed = false;

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    const auto report = text_lab_fonts::ensure_loaded();
    auto theme = Theme{};
    apply_wm_defaults(theme);
    // Archivo is the one bundled family with four real weights, so the
    // tiers below can show weight rather than describe it.
    theme.font_sizing.small = 17;
    theme.font_sizing.medium = 21;
    theme.font_sizing.large = 29;
    theme.font_sizing.xl = 39;
    theme.font_tiers.small = {afterhours::colors::FontWeight::Regular, 0.02f,
                              1.45f};
    theme.font_tiers.medium = {afterhours::colors::FontWeight::Medium, 0.f,
                               1.35f};
    theme.font_tiers.large = {afterhours::colors::FontWeight::SemiBold,
                              -0.01f, 1.18f};
    theme.font_tiers.xl = {afterhours::colors::FontWeight::Bold, -0.02f,
                           1.08f};
    auto frame = begin_screen(
        context, entity, theme,
        ScreenOptions{.bg_name = "typography_doors_bg",
                      .text_overflow = TextOverflow::Clip,
                      .lab_defaults = true});
    const float s = frame.s;
    lab::header(frame, "Typography doors",
                "Tabular numbers, em tracking, font tiers, a bullet mask "
                "and a declared font table.",
                {.title_name = "typography_doors_title",
                 .x = 48, .y = 18, .w = 1184, .h = 88, .title_w = 1100});

    const auto measured = [&](const std::string &label, float x,
                              float y, float h, const std::string &font,
                              float size, const std::string &name) {
      return ComponentConfig{}
          .with_size({Size{Dim::Text}, pixels(h * s)})
          .with_absolute_position(x * s, y * s)
          .with_custom_background(theme.raised_surface())
          .with_corner_radius(5 * s)
          .with_skip_grid_snap(true)
          .with_label(label)
          .with_font(font, pixels(size * s))
          .with_custom_text_color(theme.font)
          .with_alignment(TextAlignment::Left)
          .with_text_inset(8 * s, 0)
          .with_ignore_pointer_events()
          .with_debug_name(name);
    };

    // --- #804 tabular -------------------------------------------------
    lab::section(frame, {48, 122, 584, 282}, "Numbers that line up  ·  #804",
                 {.name = "td_tabular_panel"});
    frame.text("Proportional", 72, 172, 240, 24, 17, {.muted = true});
    frame.text("Tabular", 356, 172, 240, 24, 17, {.muted = true});
    const std::array<const char *, 5> fares{
        "1,111.11 cr", "8,888.88 cr", "1,234.56 cr", "9,111.10 cr",
        "4,444.44 cr"};
    for (size_t i = 0; i < fares.size(); ++i) {
      const float y = 198 + static_cast<float>(i) * 35;
      div(context, mk(frame.root.ent(), 100 + static_cast<int>(i)),
          measured(fares[i], 72, y, 32, "AtkinsonMock", 24,
                   std::format("td_prop_{}", i)));
      div(context, mk(frame.root.ent(), 110 + static_cast<int>(i)),
          measured(fares[i], 356, y, 32, "AtkinsonMock", 24,
                   std::format("td_tabular_{}", i))
              .with_tabular_numbers());
    }
    frame.text("Every tabular box is the same width, so the points and the "
               "trailing cr hold still.",
               72, 378, 540, 22, 15, {.muted = true});

    // --- #804 tiers and tracking ---------------------------------------
    lab::section(frame, {648, 122, 584, 282},
                 "Whole tiers, em tracking  ·  #804",
                 {.name = "td_tiers_panel"});
    struct TierRow {
      FontSize tier;
      const char *words;
      const char *meta;
      const char *name;
      float y, h;
    };
    const std::array<TierRow, 4> tiers{{
        {FontSize::XL, "Harbour light", "XL 39 bold", "td_tier_xl", 170, 48},
        {FontSize::Large, "Ferry times and fares", "Large 29 semibold",
         "td_tier_large", 222, 38},
        {FontSize::Medium, "The crossing takes forty minutes",
         "Medium 21 medium", "td_tier_medium", 264, 30},
        {FontSize::Small, "Gates close five minutes before sailing",
         "Small 17 regular", "td_tier_small", 298, 27},
    }};
    int tier_id = 200;
    for (const auto &row : tiers) {
      auto config = ComponentConfig{}
                        .with_size({Size{Dim::Text}, pixels(row.h * s)})
                        .with_absolute_position(672 * s, row.y * s)
                        .with_background(Theme::Usage::None)
                        .with_corner_radius(0)
                        .with_skip_grid_snap(true)
                        .with_label(row.words)
                        .with_font("Archivo", pixels(20 * s))
                        .with_custom_text_color(theme.font)
                        .with_alignment(TextAlignment::Left)
                        .with_ignore_pointer_events()
                        .with_debug_name(row.name);
      config.with_font_tier(row.tier);
      div(context, mk(frame.root.ent(), tier_id++), config);
      frame.text(row.meta, 1040, row.y + 4, 176, 22, 15,
                 {.muted = true, .key = tier_id++});
    }
    div(context, mk(frame.root.ent(), 220),
        measured("TRACKING", 672, 340, 28, "AtkinsonMock", 20,
                 "td_track_0")
            .with_letter_spacing_em(0.f));
    div(context, mk(frame.root.ent(), 221),
        measured("TRACKING", 840, 340, 28, "AtkinsonMock", 20,
                 "td_track_em")
            .with_letter_spacing_em(0.14f));
    frame.text("0em, then 0.14em. The em amount follows the size.", 672, 376,
               540, 22, 16, {.muted = true});

    // --- #803 bullet mask ----------------------------------------------
    lab::section(frame, {48, 420, 584, 264}, "A mask that can be a bullet  ·  #803",
                 {.name = "td_mask_panel"});
    frame.text("Bullet, three bytes of UTF-8", 72, 470, 340, 24, 17,
               {.muted = true});
    auto bullet_cfg = frame.layout(72, 498, 340, 46)
                          .with_font("AtkinsonMock", pixels(26 * s))
                          .with_custom_background(theme.raised_surface())
                          .with_border(theme.control_border(), 1.f)
                          .with_corner_radius(8 * s)
                          .with_debug_name("td_password");
    if (!revealed)
      bullet_cfg.with_mask_char("•");
    text_input(context, mk(frame.root.ent(), 300), password, bullet_cfg);
    if (frame.button(revealed ? "Hide" : "Reveal", 428, 498, 120,
                     {.name = "td_reveal", .height = 46}))
      revealed = !revealed;
    frame.text("The old spelling", 72, 560, 340, 24, 17, {.muted = true});
    text_input(context, mk(frame.root.ent(), 301), star_password,
               frame.layout(72, 588, 340, 46)
                   .with_font("AtkinsonMock", pixels(26 * s))
                   .with_custom_background(theme.raised_surface())
                   .with_border(theme.control_border(), 1.f)
                   .with_corner_radius(8 * s)
                   .with_mask_char('*')
                   .with_debug_name("td_password_star"));
    frame.text(std::format("{} codepoints, {} bytes — one bullet each, "
                           "and the caret knows it.",
                           unicode::codepoint_count(password),
                           password.size()),
               72, 646, 540, 24, 16,
               {.name = "td_mask_readout", .muted = true});

    // --- #815 registry and mock ----------------------------------------
    lab::section(frame, {648, 420, 584, 264},
                 "Declared faces, mocked advances  ·  #815",
                 {.name = "td_registry_panel"});
    const auto table = text_lab_fonts::registry();
    const auto *jp = table.find(text_lab_fonts::JAPANESE_ALIAS);
    frame.text("設定の画面を開く。", 672, 468, 400, 38, 28,
               {.name = "td_japanese", .font = text_lab_fonts::JAPANESE});
    frame.text("설정 화면", 1000, 468, 200, 38, 28,
               {.name = "td_korean", .font = text_lab_fonts::KOREAN});
    fonts::FontRegistry broken;
    broken.add({.name = "ui", .path = "a.ttf"});
    broken.add({.name = "other", .path = "b.ttf", .aliases = {"ui"}});
    const auto problems = broken.problems();
    frame.text(std::format(
                   "{} faces loaded; Japanese packs: {} codepoints, "
                   "full stops in.",
                   report.loaded.size(),
                   jp ? fonts::expand(jp->packs).size() : 0),
               672, 514, 540, 24, 16,
               {.name = "td_registry_readout", .muted = true});
    frame.text(problems.empty()
                   ? "A table claiming one name twice loads anyway."
                   : std::format("Claimed twice: \"{}\" — refused "
                                 "before any file.",
                                 problems.front()),
               672, 540, 540, 24, 16,
               {.name = "td_registry_problem", .muted = true});

    // Mock advances as bars. Measured, never installed: install_mock_font
    // replaces the measure cache for every name, and a lab shouldn't move
    // the next screen's layout to make its point.
    const fonts::MockFont mock;
    const std::array<std::pair<const char *, const char *>, 4> samples{{
        {"iiii", "narrow"},
        {"WWWW", "wide"},
        {"設定の画面", "CJK, an em each"},
        {"cafe\u0301", "the mark rides its letter"},
    }};
    for (size_t i = 0; i < samples.size(); ++i) {
      const float y = 576 + static_cast<float>(i) * 26;
      const float w = mock.measure(samples[i].first, 20.f, 1.f).x;
      frame.text(i == 3 ? "cafe + mark" : samples[i].first, 672, y, 130, 24, 17,
                 {.key = 400 + static_cast<int>(i) * 3,
                  .font = i == 2 ? text_lab_fonts::JAPANESE
                                 : "AtkinsonMock"});
      div(context, mk(frame.root.ent(), 401 + static_cast<int>(i) * 3),
          frame.layout(810, y + 4, w, 14)
              .with_custom_background(theme.accent)
              .with_corner_radius(3 * s)
              .with_ignore_pointer_events()
              .with_debug_name(std::format("td_mock_bar_{}", i)));
      frame.text(std::format("{:.0f}px  {}", w, samples[i].second), 940, y,
                 280, 24, 16,
                 {.name = std::format("td_mock_{}", i),
                  .muted = true,
                  .key = 402 + static_cast<int>(i) * 3});
    }
  }
};

REGISTER_EXAMPLE_SCREEN(typography_doors_lab, "System Demos",
                        "tabular numbers, em tracking, font tiers, a "
                        "bullet mask and a declared font table",
                        TypographyDoorsLab)
