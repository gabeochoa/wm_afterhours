#pragma once

#include "../../plugins/screen_kit/screen_scaffold.h"
#include <afterhours/src/plugins/ui/theme_io.h>
#include <filesystem>
#include <format>

// One 1280x720 stage, written in design units. The old per-axis unit and
// native pixels sit beside it so the difference is a measurement rather
// than a claim, and grid snapping stays on because that is half of what
// the new unit had to agree with. Below, two themes are drawn after a real
// trip through a file.
struct DesignUnitsLab : ScreenSystem<UIContext<InputAction>> {
  int deploys = 0;
  bool themes_loaded = false;
  bool files_ok = false;
  afterhours::ui::Theme loaded;
  afterhours::ui::Theme loaded_none;

  static std::string hex(afterhours::Color c) {
    return std::format("#{:02X}{:02X}{:02X}", c.r, c.g, c.b);
  }

  void load_themes() {
    themes_loaded = true;
    const auto base = theme_presets::neon_dark();
    const auto ocean = theme_presets::ocean_navy();
    const auto cozy = theme_presets::cozy_kraft();

    // Every optional set, then loaded over a base that disagrees with all
    // of them. If the file dropped one, the base's value would show.
    afterhours::ui::Theme authored = base;
    authored.surface_raised = ocean.primary;
    authored.border = cozy.accent;
    authored.border_muted = ocean.accent;
    authored.corner_radius = 22.f;

    // The other direction: derived colours and a fraction radius. The
    // file has to say "none" out loud, or the base's 10px radius wins at
    // draw and the fraction quietly stops meaning anything.
    afterhours::ui::Theme derived = base;
    derived.surface_raised.reset();
    derived.border.reset();
    derived.border_muted.reset();
    derived.corner_radius.reset();
    derived.roundness = 0.45f;

    const auto dir = std::filesystem::temp_directory_path();
    const auto set_path = dir / "wm_design_units_set.theme";
    const auto none_path = dir / "wm_design_units_none.theme";
    files_ok = afterhours::ui::theme_io::save(authored, set_path) &&
               afterhours::ui::theme_io::save(derived, none_path);
    loaded = afterhours::ui::theme_io::load(set_path, base).value_or(base);
    loaded_none =
        afterhours::ui::theme_io::load(none_path, base).value_or(base);
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    using namespace afterhours::ui;
    using namespace afterhours::ui::imm;
    if (!themes_loaded)
      load_themes();
    auto frame = begin_screen(context, entity, theme_presets::neon_dark(),
                              ScreenOptions{.bg_name = "design_units_bg"});
    UIStylingDefaults::get().set_grid_snapping(true);
    UIStylingDefaults::get().set_default_font("AtkinsonMock", pixels(20));
    const auto &theme = frame.theme;
    auto stage = design_stage(
        context, mk(frame.root.ent()), StageScaling::Letterboxed,
        ComponentConfig{}
            .with_custom_background(
                afterhours::colors::lighten(theme.background, 0.07f))
            .with_corner_radius(0)
            .with_debug_name("design_stage"));
    const float scale = stage.scale();

    const auto box = [](float x, float y, float w, float h) {
      return ComponentConfig{}
          .with_design_size(w, h)
          .with_absolute_position(design_px(x), design_px(y))
          .with_background(Theme::Usage::None)
          .with_corner_radius(0);
    };
    const auto text = [&](const std::string &label, float x, float y,
                          float w, float h, float size, int key,
                          bool muted = false, const std::string &name = "") {
      return div(context, mk(stage.ent(), key),
                 box(x, y, w, h)
                     .with_label(label)
                     .with_font("AtkinsonMock", design_px(size))
                     .with_custom_text_color(muted ? theme.font_muted
                                                   : theme.font)
                     .with_text_overflow(TextOverflow::Wrap)
                     .with_ignore_pointer_events()
                     .with_debug_name(name));
    };
    const auto panel = [&](float x, float y, float w, float h, int key,
                           const std::string &name) {
      div(context, mk(stage.ent(), key),
          box(x, y, w, h)
              .with_custom_background(theme.surface)
              .with_corner_radius(12 * scale)
              .with_ignore_pointer_events()
              .with_debug_name(name));
    };

    text("Design units", 48, 22, 700, 44, 34, 1, false, "design_title");
    text("Resize the window. The stage takes the bars; nothing inside "
         "changes shape.",
         48, 70, 1000, 30, 19, 2, true);

    panel(48, 112, 1184, 292, 3, "units_panel");
    text("design_px(850) — one scale on both axes", 76, 128, 700, 28, 18, 4,
         true);
    div(context, mk(stage.ent(), 5),
        box(76, 160, 850, 34)
            .with_custom_background(
                afterhours::colors::lighten(theme.primary, 0.35f))
            .with_corner_radius(6 * scale)
            .with_ignore_pointer_events()
            .with_debug_name("design_bar"));
    text("w1280(850) — the old per-axis unit, snapped to the 4px grid", 76,
         208, 760, 28, 18, 6, true);
    div(context, mk(stage.ent(), 7),
        ComponentConfig{}
            .with_size({w1280(850), design_px(34)})
            .with_absolute_position(design_px(76), design_px(240))
            .with_custom_background(
                afterhours::colors::lighten(theme.accent, 0.35f))
            .with_corner_radius(6 * scale)
            .with_ignore_pointer_events()
            .with_debug_name("old_bar"));
    text("native_px(300) — screen pixels, whatever the stage does", 76, 288,
         700, 28, 18, 8, true);
    div(context, mk(stage.ent(), 9),
        ComponentConfig{}
            .with_size({native_px(300), design_px(34)})
            .with_absolute_position(design_px(76), design_px(320))
            .with_custom_background(theme.warning)
            .with_corner_radius(6 * scale)
            .with_ignore_pointer_events()
            .with_debug_name("native_bar"));
    text(std::format("Stage scale {:.2f}. At 720p the old bar is 852 wide "
                     "and the design bar is not.",
                     scale),
         76, 366, 760, 28, 17, 10, true, "design_scale_readout");
    if (button(context, mk(stage.ent(), 11),
               box(976, 320, 256, 56)
                   .with_label("Deploy")
                   .with_font("AtkinsonMock", design_px(20))
                   .with_background(Theme::Usage::Primary)
                   .with_corner_radius(10 * scale)
                   .with_debug_name("design_deploy")))
      ++deploys;
    text(std::format("Deploys: {}", deploys), 976, 288, 256, 28, 18, 12,
         true, "design_deploys");

    panel(48, 424, 1184, 264, 20, "theme_panel");
    text("Theme files keep their optional overrides", 76, 440, 800, 34, 25,
         21);
    text(files_ok ? "Both cards are drawn from themes saved to a file and "
                    "loaded over a base that disagrees."
                  : "The theme file could not be written.",
         76, 634, 1000, 28, 16, 22, true, "theme_file_status");

    div(context, mk(stage.ent(), 23),
        box(76, 488, 540, 132)
            .with_custom_background(loaded.raised_surface())
            .with_border(loaded.control_border(), design_px(3))
            .with_corner_radius(loaded.corner_radius.value_or(0) * scale)
            .with_ignore_pointer_events()
            .with_debug_name("theme_loaded_card"));
    text("Optionals set in the file", 100, 504, 420, 30, 20, 24);
    div(context, mk(stage.ent(), 25),
        box(100, 546, 72, 28)
            .with_custom_background(loaded.border.value_or(theme.font))
            .with_corner_radius(6 * scale)
            .with_ignore_pointer_events()
            .with_debug_name("theme_border_swatch"));
    div(context, mk(stage.ent(), 26),
        box(184, 546, 72, 28)
            .with_custom_background(
                loaded.border_muted.value_or(theme.font))
            .with_corner_radius(6 * scale)
            .with_ignore_pointer_events()
            .with_debug_name("theme_muted_swatch"));
    text(std::format("raised {} · border {} · radius {}px",
                     hex(loaded.raised_surface()), hex(loaded.control_border()),
                     loaded.corner_radius ? std::format("{:.0f}", *loaded.corner_radius)
                                          : "none"),
         100, 584, 500, 28, 17, 27, false, "theme_loaded_readout");

    div(context, mk(stage.ent(), 28),
        box(664, 488, 540, 132)
            .with_custom_background(loaded_none.raised_surface())
            .with_border(loaded_none.control_border(), design_px(2))
            .with_corner_radius(12 * scale)
            .with_ignore_pointer_events()
            .with_debug_name("theme_none_card"));
    text("The file said none", 688, 504, 420, 30, 20, 29);
    div(context, mk(stage.ent(), 30),
        box(688, 546, 220, 34)
            .with_custom_background(
                afterhours::colors::lighten(theme.primary, 0.35f))
            .with_roundness(loaded_none.roundness)
            .with_ignore_pointer_events()
            .with_debug_name("theme_none_pill"));
    text(std::format("corner_radius: {} · roundness {:.2f} · border {}",
                     loaded_none.corner_radius ? "set" : "none",
                     loaded_none.roundness,
                     loaded_none.border ? "set" : "derived"),
         688, 584, 500, 28, 17, 31, false, "theme_none_readout");
  }
};

REGISTER_EXAMPLE_SCREEN(design_units_lab, "System Demos",
                        "a letterboxed stage in design units, and theme "
                        "files that keep their optional overrides",
                        DesignUnitsLab)
