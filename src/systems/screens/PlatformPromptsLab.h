#pragma once

#include "../../plugins/screen_kit/screen_scaffold.h"
#include <afterhours/src/graphics.h>
#include <afterhours/src/plugins/appearance.h>
#include <afterhours/src/plugins/clipboard.h>
#include <afterhours/src/plugins/particles.h>
#include <afterhours/src/plugins/prompt_icons.h>
#include <afterhours/src/plugins/reduced_motion.h>
#include <cmath>
#include <format>
#include <optional>
#include <string>
#include <vector>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// What the platform actually tells us, drawn with the prompts for the pad
// in your hands. WM runs on macOS here, so the operating system row shows
// real NSWorkspace answers; the Windows and GNOME paths compile in
// afterhours and aren't claimed by this screen.
struct PlatformPromptsLab : ScreenSystem<UIContext<InputAction>> {
  int selected_button = 7; // Cross / A / B, the row where Switch swaps
  float particle_time = 0.7f;
  bool was_focused = false;
  std::optional<afterhours::os::Accessibility> os_cache;

  static std::string yes_no(std::optional<bool> value) {
    return !value ? "unknown" : (*value ? "on" : "off");
  }

  // One fixed burst, stepped in sixtieths so the baseline doesn't depend
  // on how long the capture happened to wait. Both emitters spawn the
  // identical particles; only reduced_motion differs.
  struct Burst {
    std::vector<afterhours::particles::Particle> particles;
    float furthest = 0.f;
  };
  Burst burst(bool reduced) const {
    afterhours::particles::Emitter<64> emitter;
    emitter.reduced_motion = reduced;
    emitter.gravity = {0.f, 130.f};
    std::vector<Vector2Type> origins;
    for (int i = 0; i < 36; ++i) {
      auto &p = emitter.spawn();
      p.pos = {38.f + static_cast<float>(i % 6) * 22.f,
               18.f + static_cast<float>(i / 6) * 13.f};
      origins.push_back(p.pos);
      const float spread = afterhours::particles::hash01(static_cast<size_t>(i));
      p.vel = {95.f + spread * 150.f, -38.f + spread * 34.f};
      p.life = 1.5f;
      p.size = 6.f + spread * 4.f;
      p.spin = 180.f;
    }
    for (float t = 0.f; t < particle_time; t += 1.f / 60.f)
      emitter.update(1.f / 60.f);
    Burst out;
    size_t i = 0;
    emitter.each([&](const afterhours::particles::Particle &p) {
      out.particles.push_back(p);
      out.furthest =
          std::max(out.furthest, std::hypot(p.pos.x - origins[i].x,
                                            p.pos.y - origins[i].y));
      ++i;
    });
    return out;
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto theme = Theme{};
    apply_wm_defaults(theme);
    auto frame = begin_screen(
        context, entity, theme,
        ScreenOptions{.bg_name = "platform_prompts_bg", .lab_defaults = true});
    const float s = frame.s;
    namespace prompts = afterhours::prompt_icons;

    if (!os_cache)
      os_cache = afterhours::os::accessibility();
    afterhours::os::refresh_accessibility_on_focus(
        afterhours::graphics::is_window_focused(), was_focused, *os_cache);

    frame.text("Platform and prompts", 40, 16, 700, 38, 30,
               {.name = "pp_title", .bold = true});
    frame.text("Prompts for the pad you hold, and the settings the "
               "operating system reports.",
               40, 56, 760, 26, 17, {.muted = true});
    if (frame.button("Next face button", 816, 20, 200,
                     {.name = "pp_next_button"}))
      selected_button = selected_button >= 8 ? 5 : selected_button + 1;
    if (frame.button("Step particles", 1032, 20, 208,
                     {.name = "pp_step_particles"}))
      particle_time = particle_time >= 1.3f ? 0.1f : particle_time + 0.3f;

    auto canvas = [&](float x, float y, float w, float h,
                      const std::string &name, auto draw) {
      return div(context, mk(frame.root.ent(), ScreenFrame::identity(name, {})),
                 frame.layout(x, y, w, h)
                     .with_custom_background(theme.background)
                     .with_corner_radius(8 * s)
                     .with_ignore_pointer_events()
                     .with_debug_name(name)
                     .with_on_draw_fg(draw));
    };

    // Prompts. The ring marks one button code in every row, which is
    // where the Switch face swap stops being a trivia fact.
    frame.panel(40, 92, 760, 200, "pp_prompts_panel");
    const struct {
      const char *label;
      prompts::ControllerKind kind;
    } pads[] = {{"PlayStation", prompts::ControllerKind::PlayStation},
                {"Xbox", prompts::ControllerKind::Xbox},
                {"Switch", prompts::ControllerKind::Switch}};
    for (int row = 0; row < 3; ++row) {
      const float y = 104.f + static_cast<float>(row) * 50.f;
      frame.text(pads[row].label, 60, y + 8, 118, 26, 17,
                 {.bold = true, .key = 100 + row});
      const auto kind = pads[row].kind;
      const int selected = selected_button;
      const auto ring = theme.focus;
      const auto ink = theme.font;
      const auto plate = theme.background;
      canvas(184, y, 596, 44, std::format("pp_pad_row_{}", row),
             [s, kind, selected, ring, ink, plate](RectangleType r) {
               const int codes[] = {5, 6, 7, 8, 1, 2, 9, 11, 15};
               for (int i = 0; i < 9; ++i) {
                 const RectangleType icon{r.x + static_cast<float>(i) * 66.f * s,
                                          r.y, 44.f * s, 44.f * s};
                 prompts::draw_prompt_icon(codes[i], kind, icon, ink, plate);
                 if (codes[i] == selected)
                   afterhours::draw_circle_lines_v(
                       {icon.x + icon.width / 2.f, icon.y + icon.height / 2.f},
                       25.f * s, ring);
               }
             });
    }
    const auto command_ink = theme.font;
    canvas(60, 252, 32, 32, "pp_command",
           [command_ink](RectangleType r) {
             prompts::draw_command_symbol(r, command_ink, 2.f);
           });
    frame.text(
        std::format("K ({})  |  {} / {} / {}  |  {}",
                    prompts::icon_for_super_key(true),
                    prompts::name_for_button(
                        selected_button, prompts::ControllerKind::PlayStation),
                    prompts::name_for_button(selected_button,
                                             prompts::ControllerKind::Xbox),
                    prompts::name_for_button(selected_button,
                                             prompts::ControllerKind::Switch),
                    prompts::icon_for_button(
                        selected_button, prompts::ControllerKind::PlayStation)),
        100, 256, 680, 26, 17, {.name = "pp_selected_readout", .muted = true});

    // Vignette over a scene, with the clear half left alone so the
    // falloff has something to be compared against.
    frame.panel(816, 92, 424, 200, "pp_vignette_panel");
    const auto sky = afterhours::colors::mix(theme.primary, theme.accent, 0.45f);
    const auto far_hill = afterhours::colors::mix(theme.success, theme.accent, 0.35f);
    const auto near_hill = theme.success;
    const auto sun = theme.warning;
    canvas(832, 106, 392, 138, "pp_vignette_scene",
           [s, sky, far_hill, near_hill, sun](RectangleType r) {
             afterhours::draw_rectangle(r, sky);
             afterhours::draw_circle_v({r.x + r.width * 0.72f, r.y + 34.f * s},
                                       20.f * s, sun);
             afterhours::draw_triangle(
                 {r.x, r.y + r.height}, {r.x + r.width * 0.42f, r.y + 34.f * s},
                 {r.x + r.width * 0.78f, r.y + r.height}, far_hill);
             afterhours::draw_triangle(
                 {r.x + r.width * 0.30f, r.y + r.height},
                 {r.x + r.width * 0.72f, r.y + 58.f * s},
                 {r.x + r.width, r.y + r.height}, near_hill);
             RectangleType right = r;
             right.x += r.width / 2.f;
             right.width /= 2.f;
             afterhours::draw_vignette(right, {0, 0, 0, 205}, 0.35f, 1.25f);
           });
    frame.text("draw_vignette on the right half only", 832, 256, 392, 24, 16,
               {.muted = true});

    frame.panel(40, 304, 760, 176, "pp_particles_panel");
    frame.text("Particles travel", 60, 316, 300, 24, 17, {.bold = true});
    frame.text("Reduced motion: fade in place", 428, 316, 340, 24, 17,
               {.bold = true});
    const Burst travelling = burst(false);
    const Burst reduced = burst(true);
    auto draw_burst = [theme, s](const Burst &value) {
      const auto particles = value.particles;
      const auto accent = theme.accent;
      const auto warning = theme.warning;
      return [particles, accent, warning, s](RectangleType r) {
        for (size_t i = 0; i < particles.size(); ++i) {
          auto color = i % 3 == 0 ? warning : accent;
          color.a = static_cast<unsigned char>(
              255.f * (1.f - particles[i].progress() * 0.75f));
          afterhours::draw_circle_v(
              {r.x + particles[i].pos.x * s, r.y + particles[i].pos.y * s},
              particles[i].size * 0.5f * s, color);
        }
      };
    };
    canvas(60, 344, 352, 96, "pp_particles_travelling", draw_burst(travelling));
    canvas(428, 344, 352, 96, "pp_particles_reduced", draw_burst(reduced));
    frame.text(std::format("At {:.1f}s the furthest particle moved {:.0f}px "
                           "travelling and {:.0f}px reduced.",
                           particle_time, travelling.furthest, reduced.furthest),
               60, 448, 720, 24, 16,
               {.name = "pp_particles_readout", .muted = true});

    frame.panel(816, 304, 424, 176, "pp_accented_panel");
    frame.text("Accented pseudo-locale", 836, 316, 384, 24, 17, {.bold = true});
    frame.text("Save your progress", 836, 346, 384, 26, 19,
               {.name = "pp_accented_before"});
    frame.text(pseudo_localize("Save your progress", PseudoLocale::Accented),
               836, 378, 384, 30, 19, {.name = "pp_accented_after"});
    // Scoped, so the lab never touches the real clipboard. Calling the
    // budget form on the provider itself doesn't compile: MemoryProvider's
    // get_text() hides the base overload.
    afterhours::clipboard::MemoryProvider clipboard;
    afterhours::clipboard::ScopedProvider scoped(clipboard);
    afterhours::clipboard::set_text("pastels for café, with a long tail");
    const std::string budgeted = afterhours::clipboard::get_text(16);
    frame.text(std::format("Clipboard, 16-byte budget: \"{}\" ({} bytes, "
                           "cut on a codepoint)",
                           budgeted, budgeted.size()),
               836, 420, 388, 48, 16,
               {.name = "pp_clipboard_readout", .muted = true});

    // apply_accessibility on a theme that needs it: translucent
    // selection, muted text mixed halfway into its surface, a thin ring.
    Theme plain = theme;
    plain.font_muted =
        afterhours::colors::mix(plain.font_muted, plain.surface, 0.55f);
    plain.accent = afterhours::colors::mix(plain.accent, plain.surface, 0.45f);
    plain.focus_ring_thickness = 1.5f;
    Theme adjusted = plain;
    adjusted.apply_accessibility(true, true);
    frame.panel(40, 492, 760, 204, "pp_accessibility_panel");
    auto specimen = [&](float x, const Theme &value, const std::string &label,
                        const std::string &name, int key) {
      frame.text(label, x, 504, 340, 24, 17, {.bold = true, .key = key});
      div(context, mk(frame.root.ent(), ScreenFrame::identity(name, {})),
          frame.layout(x, 534, 352, 92)
              .with_custom_background(value.raised_surface())
              .with_border(value.subtle_border(), 2.f)
              .with_corner_radius(8 * s)
              .with_ignore_pointer_events()
              .with_debug_name(name));
      frame.text("Muted caption text", x + 16, 546, 320, 24, 17,
                 {.color = value.font_muted, .key = key + 1});
      frame.text("Accent link", x + 16, 574, 160, 24, 17,
                 {.color = value.accent, .key = key + 2});
      const auto selection = value.selection;
      const auto stripe = theme.warning;
      const auto ring = value.focus;
      const float thickness = value.focus_ring_thickness;
      canvas(x + 190, 544, 144, 20, name + "_selection",
             [selection, stripe, s](RectangleType r) {
               for (int i = 0; i < 8; i += 2)
                 afterhours::draw_rectangle(
                     {r.x + static_cast<float>(i) * 18.f * s, r.y, 18.f * s,
                      r.height},
                     stripe);
               afterhours::draw_rectangle(r, selection);
             });
      canvas(x + 190, 574, 144, 36, name + "_ring",
             [ring, thickness, s](RectangleType r) {
               afterhours::draw_rectangle_outline(r, ring, thickness * s);
             });
    };
    specimen(60, plain, "Before", "pp_accessibility_before", 200);
    specimen(428, adjusted, "apply_accessibility(true, true)",
             "pp_accessibility_after", 220);
    frame.text(
        std::format("Muted contrast {:.1f}:1 to {:.1f}:1, selection alpha "
                    "{} to {}, focus ring {:.1f} to {:.1f}px",
                    afterhours::colors::contrast_ratio(plain.font_muted,
                                                       plain.surface),
                    afterhours::colors::contrast_ratio(adjusted.font_muted,
                                                       adjusted.surface),
                    plain.selection.a, adjusted.selection.a,
                    plain.focus_ring_thickness, adjusted.focus_ring_thickness),
        60, 646, 720, 26, 16,
        {.name = "pp_accessibility_readout", .muted = true});
    frame.text("Subtle borders stop being subtle, and the stripes stop "
               "showing through the selection.",
               60, 670, 720, 22, 15, {.muted = true});

    frame.panel(816, 492, 424, 204, "pp_os_panel");
    frame.text("This Mac reports", 836, 504, 384, 24, 17, {.bold = true});
    const auto appearance = afterhours::os::appearance();
    const std::vector<std::pair<std::string, std::string>> rows = {
        {"Appearance", appearance == afterhours::os::Appearance::Dark
                           ? "dark"
                           : appearance == afterhours::os::Appearance::Light
                                 ? "light"
                                 : "unknown"},
        {"Reduced motion", yes_no(os_cache->reduced_motion)},
        {"Reduce transparency", yes_no(os_cache->reduce_transparency)},
        {"Increase contrast", yes_no(os_cache->increase_contrast)},
    };
    for (size_t i = 0; i < rows.size(); ++i) {
      const float y = 538.f + static_cast<float>(i) * 28.f;
      frame.text(rows[i].first, 836, y, 220, 24, 16,
                 {.muted = true, .key = 300 + static_cast<int>(i) * 2});
      frame.text(rows[i].second, 1070, y, 150, 24, 16,
                 {.name = std::format("pp_os_value_{}", i),
                  .key = 301 + static_cast<int>(i) * 2});
    }
    frame.text("Unknown stays unknown in the *_known() forms. Re-read on "
               "focus, because that's when you changed them.",
               836, 654, 388, 38, 15, {.muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(platform_prompts_lab, "System Demos",
                        "controller prompts, vignette, accented text, "
                        "reduced particles and OS accessibility",
                        PlatformPromptsLab)
