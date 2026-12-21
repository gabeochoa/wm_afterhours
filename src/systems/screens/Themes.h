#pragma once

#include "../../external.h"
#include "../../input_mapping.h"
#include "../../theme_presets.h"
#include "../ExampleScreenRegistry.h"
#include <afterhours/ah.h>
#include <afterhours/src/plugins/appearance.h>
#include <array>
#include <cmath>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// Theme specimens, plus System (hanabi #16): the OS light/dark flip
// arrives as a window event, so a "System" choice follows the desktop
// without polling a default every frame. Ocean Navy stays the default on
// purpose -- a baseline seeded from whoever's laptop rendered it would
// move between machines, and the flip itself needs a live OS toggle, so
// that half is manual evidence rather than a script pretending.
struct ThemesScreen : ScreenSystem<UIContext<InputAction>> {
  enum struct ThemeChoice {
    CozyKraft,
    NeonDark,
    OceanNavy,
    Midnight,
    SageNatural,
    System
  };

  ThemeChoice current_theme = ThemeChoice::OceanNavy;
  float slider_value = 0.5f;
  bool checkbox_state = true;
  bool toggle_state = false;
  bool observer_asked = false;
  // Unknown until System is chosen or a flip lands. Reading the OS for
  // the default screen is what would make its pixels machine-shaped.
  afterhours::os::Appearance system_appearance =
      afterhours::os::Appearance::Unknown;

  ThemeChoice system_theme() const {
    using afterhours::os::Appearance;
    return system_appearance == Appearance::Light ? ThemeChoice::CozyKraft
           : system_appearance == Appearance::Dark ? ThemeChoice::Midnight
                                                    : ThemeChoice::OceanNavy;
  }

  Theme get_theme_for_choice(ThemeChoice choice) {
    if (choice == ThemeChoice::System)
      choice = system_theme();
    switch (choice) {
    case ThemeChoice::CozyKraft:
      return theme_presets::cozy_kraft();
    case ThemeChoice::NeonDark:
      return theme_presets::neon_dark();
    case ThemeChoice::OceanNavy:
      return theme_presets::ocean_navy();
    case ThemeChoice::Midnight:
      return theme_presets::midnight();
    case ThemeChoice::SageNatural:
      return theme_presets::sage_natural();
    case ThemeChoice::System:
      return theme_presets::ocean_navy();
    }
    return theme_presets::ocean_navy();
  }

  std::string get_theme_name(ThemeChoice choice) {
    switch (choice) {
    case ThemeChoice::CozyKraft:
      return "Cozy Kraft";
    case ThemeChoice::NeonDark:
      return "Neon Dark";
    case ThemeChoice::OceanNavy:
      return "Ocean Navy";
    case ThemeChoice::Midnight:
      return "Midnight";
    case ThemeChoice::SageNatural:
      return "Sage Natural";
    case ThemeChoice::System:
      return "System";
    }
    return "Unknown";
  }

  std::string active_name() {
    if (current_theme != ThemeChoice::System)
      return get_theme_name(current_theme);
    using afterhours::os::Appearance;
    const char *os = system_appearance == Appearance::Light  ? "Light"
                     : system_appearance == Appearance::Dark ? "Dark"
                                                              : "unknown";
    return fmt::format("System ({} · {})", os,
                       get_theme_name(system_theme()));
  }

  std::string last_action = "Choose a specimen";
  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    // Explicit and idempotent, once: registering with the distributed
    // centre is not something a query should do behind the app's back.
    // A flip queues AppearanceChanged and requests a frame; last_appearance
    // is the queue's memory of it, for a frame that would rather poll than
    // drain a queue other systems may read. Choosing System before any
    // flip asks the query what the desktop starts in.
    if (!observer_asked) {
      observer_asked = true;
      afterhours::os::install_appearance_observer();
    }
    if (const auto flipped = afterhours::window_events::last_appearance();
        flipped != afterhours::os::Appearance::Unknown)
      system_appearance = flipped;
    if (current_theme == ThemeChoice::System &&
        system_appearance == afterhours::os::Appearance::Unknown)
      system_appearance = afterhours::os::appearance();

    auto theme = get_theme_for_choice(current_theme);
    context.theme = theme;
    context.scaling_mode = ScalingMode::Proportional;
    UIStylingDefaults::get().set_grid_snapping(false);
    const float s = std::min(context.screen_width / 1280.f, context.screen_height / 720.f);
    UIStylingDefaults::get().set_default_font("AtkinsonMock", pixels(20 * s));
    auto at = [s](float x, float y, float w, float h) {
      return ComponentConfig{}.with_size({pixels(w * s), pixels(h * s)})
          .with_absolute_position(x * s, y * s).with_background(Theme::Usage::None).with_corner_radius(0);
    };
    auto background = div(context, mk(entity), ComponentConfig{}
        .with_size({screen_pct(1), screen_pct(1)}).with_background(Theme::Usage::Background)
        .with_corner_radius(0).with_debug_name("main_bg"));
    auto root = div(context, mk(background.ent()), at(0, 0, 1280, 720)
        .with_absolute_position((context.screen_width - 1280 * s) / 2, (context.screen_height - 720 * s) / 2));
    const auto label = [&](int id, const std::string &caption, float x, float y,
                           float w, float h, float size, const std::string &name = "") {
      return div(context, mk(root.ent(), id), at(x, y, w, h).with_label(caption)
          .with_font("AtkinsonMock", pixels(size * s)).with_custom_text_color(theme.font)
          .with_ignore_pointer_events().with_debug_name(name));
    };
    const auto hex = [](afterhours::Color color) { return fmt::format("#{:02X}{:02X}{:02X}", color.r, color.g, color.b); };
    // ========== HEADER ==========
    label(0, "Theme Switcher", 48, 22, 600, 44, 34);
    label(1, current_theme == ThemeChoice::System
                 ? "Following the OS. Flip Appearance in System Settings."
                 : "Switching themes recolors every specimen below.",
          48, 77, 900, 30, 21, "theme_subtitle");
    label(2, "Active: " + active_name(), 740, 30, 492, 32, 22, "theme_active");
    // ========== MAIN CONTENT ==========
    // LEFT - Theme Selection
    div(context, mk(root.ent()), at(48, 128, 264, 558)
        .with_background(Theme::Usage::Surface).with_corner_radius(10 * s).with_debug_name("selector_panel"));
    label(4, "Select Theme", 64, 145, 232, 30, 24);
    // Theme buttons
    const std::array<ThemeChoice, 6> choices{ThemeChoice::CozyKraft, ThemeChoice::NeonDark,
        ThemeChoice::OceanNavy, ThemeChoice::Midnight, ThemeChoice::SageNatural, ThemeChoice::System};
    const auto idle_btn_bg = afterhours::colors::mix(theme.surface, theme.background, 0.45f);
    const auto subtle_border = afterhours::colors::opacity_pct(theme.font, 0.18f);
    for (size_t i = 0; i < choices.size(); ++i) {
      const bool selected = choices[i] == current_theme;
      const auto choice_theme = get_theme_for_choice(choices[i]);
      const float row_y = 188 + static_cast<float>(i) * 47;
      auto btn_cfg = at(64, row_y, 232, 38).with_label(get_theme_name(choices[i]))
          .with_font("AtkinsonMock", pixels(20 * s)).with_alignment(TextAlignment::Left)
          .with_custom_background(selected ? theme.accent : idle_btn_bg)
          .with_auto_text_color(true).with_corner_radius(6 * s)
          .with_debug_name("theme_btn_" + std::to_string(i + 1));
      if (!selected) btn_cfg.with_border(subtle_border, s);
      auto option = button(context, mk(root.ent(), 10 + static_cast<int>(i)), btn_cfg);
      option.ent().get<HasLabel>().text_x_offset = 14 * s;
      // Preview swatches for each theme. System wears both of its
      // palettes, and the same two on every machine.
      const std::array<afterhours::Color, 3> dots =
          choices[i] == ThemeChoice::System
              ? std::array<afterhours::Color, 3>{
                    theme_presets::cozy_kraft().background,
                    theme_presets::midnight().background,
                    theme_presets::midnight().accent}
              : std::array<afterhours::Color, 3>{choice_theme.primary,
                                                 choice_theme.secondary,
                                                 choice_theme.accent};
      for (size_t d = 0; d < dots.size(); ++d) {
        div(context, mk(root.ent(), 140 + static_cast<int>(i * 3 + d)),
            at(246 + static_cast<float>(d) * 14, row_y + 14, 10, 10)
                .with_custom_background(dots[d])
                .with_border(afterhours::colors::opacity_pct(theme.font, 0.35f), s)
                .with_corner_radius(5 * s).with_ignore_pointer_events());
      }
      if (selected)
        div(context, mk(root.ent(), 20 + static_cast<int>(i)), at(64, row_y, 4, 38)
            .with_custom_background(theme.font).with_ignore_pointer_events());
      if (option) current_theme = choices[i];
    }
    label(30, "Color tokens", 64, 474, 146, 26, 18);
    if (button(context, mk(root.ent(), 39), at(224, 472, 72, 26).with_label("Copy")
        .with_font("AtkinsonMock", pixels(15 * s)).with_custom_background(idle_btn_bg)
        .with_border(subtle_border, s).with_custom_text_color(theme.font)
        .with_corner_radius(5 * s).with_debug_name("theme_copy_tokens"))) {
      afterhours::clipboard::set_text(fmt::format(
          "// {} theme tokens\nbackground: {}\nsurface: {}\nprimary: {}\nsecondary: {}\naccent: {}\nfont: {}\ndarkfont: {}",
          get_theme_name(current_theme), hex(theme.background), hex(theme.surface),
          hex(theme.primary), hex(theme.secondary), hex(theme.accent),
          hex(theme.font), hex(theme.darkfont)));
      last_action = get_theme_name(current_theme) + " tokens copied to clipboard";
    }
    const std::array<const char *, 7> token_names{"Background", "Surface", "Primary", "Secondary", "Accent", "Font", "Dark font"};
    const std::array<afterhours::Color, 7> colors{theme.background, theme.surface, theme.primary,
        theme.secondary, theme.accent, theme.font, theme.darkfont};
    for (size_t i = 0; i < colors.size(); ++i)
      label(31 + static_cast<int>(i), std::string(token_names[i]) + "  " + hex(colors[i]),
          64, 511 + static_cast<float>(i) * 23, 232, 22, 16);
    // RIGHT - Component Preview
    div(context, mk(root.ent(), 50), at(336, 128, 896, 558)
        .with_background(Theme::Usage::Surface).with_corner_radius(10 * s).with_debug_name("preview_panel"));
    label(51, "Component Preview / " + get_theme_name(current_theme), 356, 143, 856, 36, 27);
    label(52, last_action, 356, 184, 856, 26, 18, "theme_feedback");
    // Buttons row
    const std::array<Theme::Usage, 4> roles{Theme::Usage::Primary, Theme::Usage::Secondary, Theme::Usage::Accent, Theme::Usage::Primary};
    const std::array<const char *, 4> names{"Primary", "Secondary", "Accent", "Disabled"};
    for (size_t i = 0; i < names.size(); ++i) {
      if (button(context, mk(root.ent(), 60 + static_cast<int>(i)),
          at(356 + static_cast<float>(i) * 216, 221, 200, 40).with_label(names[i])
              .with_font("AtkinsonMock", pixels(20 * s)).with_background(roles[i])
              .with_auto_text_color(true).with_disabled(i == 3).with_corner_radius(6 * s)
              .with_debug_name("theme_sample_" + std::to_string(i)))) last_action = std::string(names[i]) + " button activated";
    }
    label(65, "Disabled state / no action", 1004, 265, 208, 22, 15);
    // Slider
    label(70, "Slider / " + std::to_string(static_cast<int>(std::round(slider_value * 100))) + "%",
          356, 282, 856, 27, 21, "theme_slider_value");
    slider(context, mk(root.ent(), 71), slider_value,
        at(356, 316, 856, 32).with_background(Theme::Usage::Primary).with_debug_name("preview_slider"),
        SliderHandleValueLabelPosition::None);
    label(72, fmt::format("Native {:g} px track height / handle is 25% of the track width", 32 * s), 356, 355, 856, 23, 16);
    // Checkbox
    label(80, "Checkbox", 356, 389, 190, 32, 21);
    checkbox(context, mk(root.ent(), 81), checkbox_state,
        at(566, 389, 36, 32).with_checkbox_indicators("", "").with_custom_background(theme.primary)
            .with_border(theme.font, s).with_corner_radius(0).with_debug_name("theme_checkbox"));
    if (checkbox_state)
      div(context, mk(root.ent(), 82), at(566, 389, 36, 32).with_ignore_pointer_events()
          .with_on_draw_fg([theme, s](RectangleType r) {
            afterhours::draw_line_ex({r.x + 8 * s, r.y + 16 * s}, {r.x + 15 * s, r.y + 23 * s}, 3 * s, theme.font);
            afterhours::draw_line_ex({r.x + 15 * s, r.y + 23 * s}, {r.x + 28 * s, r.y + 9 * s}, 3 * s, theme.font);
          }));
    label(83, checkbox_state ? "On" : "Off", 614, 389, 84, 32, 20, "theme_checkbox_state");
    // Toggle switch - increased height to fit toggle_track
    label(84, "Toggle", 792, 389, 160, 32, 21);
    label(85, toggle_state ? "On" : "Off", 974, 389, 70, 32, 20, "theme_toggle_state");
    auto toggle_config = at(1108, 385, 104, 40).with_debug_name("theme_toggle");
    toggle_config.corner_radius.reset();
    toggle_switch(context, mk(root.ent()), toggle_state, toggle_config);
    // Cards with shadows demo
    label(90, "Shadow comparison / same Primary background", 356, 431, 856, 24, 18);
    const std::string offset = fmt::format("{:g}", 2 * s);
    const std::array<std::string, 3> shadow_names{"Hard / offset " + offset + "," + offset,
        fmt::format("Soft / blur {:g}", 6 * s), fmt::format("Soft / blur {:g}", 5 * s)};
    for (int i = 0; i < 3; ++i) {
      auto config = at(356 + static_cast<float>(i) * 288, 466, 268, 44)
          .with_label(shadow_names[static_cast<size_t>(i)]).with_background(Theme::Usage::Primary)
          .with_auto_text_color(true).with_font("AtkinsonMock", pixels(20 * s)).with_corner_radius(6 * s);
      if (i == 0) config.with_hard_shadow(2 * s, 2 * s);
      if (i == 1) config.with_soft_shadow(2 * s, 3 * s, 6 * s);
      if (i == 2) config.with_soft_shadow(2 * s, 2 * s, 5 * s);
      div(context, mk(root.ent(), 91 + i), config).ent().get<HasLabel>().text_x_offset = 12 * s;
    }
    // Text display row for theme colors
    const std::array<afterhours::Color, 3> backgrounds{theme.primary, theme.secondary, theme.surface};
    const std::array<const char *, 3> swatches{"Primary Text", "Secondary Text", "Surface Text"};
    for (size_t i = 0; i < backgrounds.size(); ++i) {
      const auto foreground = afterhours::colors::auto_text_color(backgrounds[i], theme.font, theme.darkfont);
      const float x = 356 + static_cast<float>(i) * 288;
      auto sample = div(context, mk(root.ent(), 100 + static_cast<int>(i)), at(x, 532, 268, 34)
          .with_label(swatches[i]).with_custom_background(backgrounds[i]).with_custom_text_color(foreground)
          .with_border(afterhours::colors::opacity_pct(theme.font, 0.22f), s).with_corner_radius(5 * s)
          .with_font("AtkinsonMock", pixels(20 * s)));
      sample.ent().get<HasLabel>().text_x_offset = 12 * s;
      label(110 + static_cast<int>(i), "FG " + hex(foreground) + " / BG " + hex(backgrounds[i]),
          x, 571, 268, 23, 15);
    }
    // Labeled separator
    label(120, "Separator / Secondary " + hex(theme.secondary), 356, 602, 856, 24, 17);
    auto line = separator(context, mk(root.ent(), 121), SeparatorOrientation::Horizontal,
        at(356, 631, 856, 2).with_background(Theme::Usage::Secondary).with_debug_name("theme_separator"));
    for (auto edge : {Axis::top, Axis::bottom}) line.cmp().desired_margin[edge] = pixels(0);
    // Progress bar
    label(122, "Loading: 72% / fill Primary / track Secondary", 356, 639, 856, 25, 18);
    progress_bar(context, mk(root.ent()), .72f,
        at(356, 668, 856, 12).with_background(Theme::Usage::Primary).with_debug_name("theme_progress"),
        ProgressBarLabelStyle::None);
  }
};

REGISTER_EXAMPLE_SCREEN(themes, "Tools", "Real-time theme switching demo",
                        ThemesScreen)
