#pragma once

#include "../../external.h"
#include "../../input_mapping.h"
#include "../../theme_presets.h"
#include "../gallery_shell/ExampleScreenRegistry.h"
#include <afterhours/ah.h>
#include <afterhours/src/plugins/files.h>
#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <source_location>
#include <string>

// The preamble ~140 screens repeat: set the theme, fix the scaling mode,
// derive the 720p scale, and paint a full-screen background. begin_screen
// does that once and returns a frame whose text/panel/button are the lab
// vocabulary screens otherwise rebuild as local lambdas. The root is
// full-screen unless the caller asks for a centred stage, because the
// existing adopters aren't centred and shouldn't move.
//
// Internals follow DefaultTheme.h (Theme::Usage background, screen_pct
// stage, set_theme). Sizes stay pixels(v * s) -- see layout() for why
// with_720p_size cannot replace the box lambdas on letterboxed screens.

struct ScreenOptions {
  // Background painted as a flat color instead of Theme::Usage::Background.
  std::optional<afterhours::Color> background;
  // Text colors instead of theme.font / theme.font_muted.
  std::optional<afterhours::Color> ink;
  std::optional<afterhours::Color> muted;
  const char *bg_name = "bg";
  const char *root_name = "screen_root";
  // Centre a stage_width x stage_height root (1280 for an art mockup,
  // 1144 for lab content) instead of filling the screen from 0,0.
  bool centered_stage = false;
  float stage_width = 1280.f;
  float stage_height = 720.f;
  // Painted behind everything, for a mockup whose backdrop is art.
  std::optional<afterhours::ui::RenderPrimitive::DrawCallback>
      background_draw;
  const char *font = "AtkinsonMock";
  afterhours::ui::TextOverflow text_overflow =
      afterhours::ui::TextOverflow::Wrap;
  // Grid snapping off and a scaled default font, the pair labs set so the
  // widget under test isn't snapped or sized by a previous screen. Opt-in
  // because it changes widget defaults, not just the frame's own calls.
  bool lab_defaults = false;
  // layout() skips the 4px grid by default. Screens that were laid out
  // with snapping on set this false, or converting them would move boxes
  // that nobody asked to move.
  bool skip_grid_snap = true;
};

// Identity for frame calls. The debug name is enough when there is one, so
// authors don't number widgets by hand; a loop over unnamed widgets has
// to pass key, since the source location alone would reuse one entity for
// every iteration.
struct ScreenText {
  std::string name;
  bool muted = false;
  bool bold = false;
  std::optional<afterhours::Color> color;
  const char *font = nullptr; // the frame's font when unset
  std::optional<afterhours::ui::TextOverflow> overflow;
  std::optional<afterhours::ui::TextAlignment> alignment;
  std::optional<int> key;
};

struct ScreenButton {
  std::string name;
  bool primary = false;
  float height = 40.f;
  float font_size = 17.f;
  std::optional<int> key;
};

struct ScreenFrame {
  float s = 1.f; // min(screen_width / 1280, screen_height / 720)
  afterhours::ui::imm::ElementResult root;
  afterhours::Color ink{};
  afterhours::Color muted{};
  // Set by begin_screen and good for this frame only. The frame is a local
  // in for_each_with, so holding the context here doesn't outlive it.
  afterhours::ui::UIContext<InputAction> *context = nullptr;
  afterhours::ui::Theme theme{};
  std::string font = "AtkinsonMock";
  afterhours::ui::TextOverflow text_overflow =
      afterhours::ui::TextOverflow::Wrap;
  bool skip_grid_snap = true;
  // Where the stage sits, in design units. A screen that gets a screen-
  // space rect back from a widget needs this to place labels against it.
  float origin_x = 0.f;
  float origin_y = 0.f;

  static int identity(const std::string &name, std::optional<int> key) {
    if (key)
      return *key;
    if (name.empty())
      return -1; // the source location carries it
    std::uint32_t hash = 2166136261u;
    for (unsigned char c : name)
      hash = (hash ^ c) * 16777619u;
    return static_cast<int>(hash & 0x3fffffffu) + 1;
  }

  // Replaces the per-screen box lambda: size + absolute position in 720p
  // design units, sharp corners, no background (call sites chain styling).
  // Deliberately pixels(v * s), not with_720p_size: w1280/h720 scale each
  // axis independently, while these screens letterbox by the min() scale --
  // at 4:3 the 720p sizes outgrow their parents and the e2e containment
  // assertions fail. pixels() is also the one dim autolayout never snaps
  // to its 4px grid (850 -> 852), so glyphs stay where the screens put them.
  afterhours::ui::imm::ComponentConfig layout(float x, float y, float w,
                                         float h) const {
    return afterhours::ui::imm::ComponentConfig{}
        .with_size({afterhours::ui::pixels(w * s),
                    afterhours::ui::pixels(h * s)})
        .with_absolute_position(x * s, y * s)
        .with_background(afterhours::ui::Theme::Usage::None)
        .with_corner_radius(0)
        .with_skip_grid_snap(skip_grid_snap);
  }

  // The text lambda every lab rebuilds. Geometry and size are design
  // units, pointer events are off because a caption shouldn't eat the
  // click meant for what's under it, and alignment is left alone so the
  // library's own div default (left, or right in an RTL pseudo-locale)
  // still applies.
  afterhours::ui::imm::ElementResult
  text(afterhours::Entity &parent, const std::string &label, float x,
       float y, float w, float h, float size, const ScreenText &opts = {},
       std::source_location location = std::source_location::current()) {
    auto config = layout(x, y, w, h)
                      .with_label(label)
                      .with_font(opts.font ? opts.font : font,
                                 afterhours::ui::pixels(size * s))
                      .with_custom_text_color(
                          opts.color.value_or(opts.muted ? muted : ink))
                      .with_text_overflow(opts.overflow.value_or(text_overflow))
                      .with_ignore_pointer_events()
                      .with_debug_name(opts.name);
    if (opts.bold)
      config.with_font_weight(afterhours::colors::FontWeight::Bold);
    if (opts.alignment)
      config.with_alignment(*opts.alignment);
    return afterhours::ui::imm::div(
        *context,
        afterhours::ui::imm::mk(parent, identity(opts.name, opts.key), location),
        config);
  }
  afterhours::ui::imm::ElementResult
  text(const std::string &label, float x, float y, float w, float h,
       float size, const ScreenText &opts = {},
       std::source_location location = std::source_location::current()) {
    return text(root.ent(), label, x, y, w, h, size, opts, location);
  }

  // shapes::card in design units. Deliberately no with_skip_grid_snap, so
  // a converted panel is the config the screen already built.
  afterhours::ui::imm::ComponentConfig
  panel_config(float x, float y, float w, float h,
               const std::string &name = "") const {
    return afterhours::ui::imm::ComponentConfig{}
        .with_custom_background(theme.raised_surface())
        .with_border(theme.control_border(), 1.f)
        .with_size({afterhours::ui::pixels(w * s),
                    afterhours::ui::pixels(h * s)})
        .with_absolute_position(x * s, y * s)
        .with_corner_radius(12 * s)
        .with_debug_name(name);
  }
  afterhours::ui::imm::ElementResult
  panel(afterhours::Entity &parent, float x, float y, float w, float h,
        const std::string &name = "", std::optional<int> key = {},
        std::source_location location = std::source_location::current()) {
    return afterhours::ui::imm::div(
        *context, afterhours::ui::imm::mk(parent, identity(name, key), location),
        panel_config(x, y, w, h, name).with_ignore_pointer_events());
  }
  afterhours::ui::imm::ElementResult
  panel(float x, float y, float w, float h, const std::string &name = "",
        std::optional<int> key = {},
        std::source_location location = std::source_location::current()) {
    return panel(root.ent(), x, y, w, h, name, key, location);
  }

  // The lab's own control button, not the widget under test. Bespoke
  // controls -- a mockup's art pill, a gallery's header button -- stay
  // raw on layout(), since their colours are the point.
  afterhours::ui::imm::ElementResult
  button(afterhours::Entity &parent, const std::string &label, float x,
         float y, float w, const ScreenButton &opts = {},
         std::source_location location = std::source_location::current()) {
    return afterhours::ui::imm::button(
        *context,
        afterhours::ui::imm::mk(parent, identity(opts.name, opts.key), location),
        layout(x, y, w, opts.height)
            .with_label(label)
            .with_font(font, afterhours::ui::pixels(opts.font_size * s))
            .with_background(opts.primary
                                 ? afterhours::ui::Theme::Usage::Primary
                                 : afterhours::ui::Theme::Usage::Secondary)
            .with_corner_radius(8 * s)
            .with_debug_name(opts.name));
  }
  // A column in design units, for screens whose shape really is a
  // column. Children flow, so nothing below has to be replanned when a
  // caption grows a line.
  afterhours::ui::imm::ElementResult
  column(afterhours::Entity &parent, float x, float y, float w, float h,
         float gap = 12, const std::string &name = "",
         std::optional<afterhours::Color> background = {},
         std::source_location location = std::source_location::current()) {
    auto config = layout(x, y, w, h)
                      .with_gap(afterhours::ui::pixels(gap * s))
                      .with_debug_name(name);
    if (background)
      config.with_custom_background(*background).with_corner_radius(12 * s);
    return afterhours::ui::imm::vstack(
        *context,
        afterhours::ui::imm::mk(parent, identity(name, {}), location),
        config);
  }

  // Text that measures itself. This is the flow default the census asked
  // for, and it needed no library change: Dim::Text height, a pinned
  // font size so wrapping is defined, and Wrap. The author gives a width
  // and stops guessing how many lines the sentence takes.
  afterhours::ui::imm::ElementResult
  flow_text(afterhours::Entity &parent, const std::string &label, float w,
            float size, const ScreenText &opts = {},
            std::source_location location =
                std::source_location::current()) {
    auto config =
        afterhours::ui::imm::ComponentConfig{}
            .with_size({afterhours::ui::pixels(w * s),
                        afterhours::ui::Size{afterhours::ui::Dim::Text, 0.f,
                                             1.f}})
            .with_label(label)
            .with_font(opts.font ? opts.font : font,
                       afterhours::ui::pixels(size * s))
            .with_font_size(size * s)
            .with_custom_text_color(
                opts.color.value_or(opts.muted ? muted : ink))
            .with_text_overflow(afterhours::ui::TextOverflow::Wrap)
            .with_background(afterhours::ui::Theme::Usage::None)
            .with_corner_radius(0)
            .with_skip_grid_snap(skip_grid_snap)
            .with_ignore_pointer_events()
            .with_debug_name(opts.name);
    if (opts.bold)
      config.with_font_weight(afterhours::colors::FontWeight::Bold);
    return afterhours::ui::imm::div(
        *context,
        afterhours::ui::imm::mk(parent, identity(opts.name, opts.key),
                                location),
        config);
  }

  afterhours::ui::imm::ElementResult
  button(const std::string &label, float x, float y, float w,
         const ScreenButton &opts = {},
         std::source_location location = std::source_location::current()) {
    return button(root.ent(), label, x, y, w, opts, location);
  }
};

inline ScreenFrame begin_screen(afterhours::ui::UIContext<InputAction> &ctx,
                                afterhours::Entity &entity,
                                const afterhours::ui::Theme &theme,
                                const ScreenOptions &opts = {}) {
  using namespace afterhours::ui;
  // set_theme, not assignment: sizing reads metrics through ThemeDefaults.
  ctx.set_theme(theme);
  ctx.scaling_mode = ScalingMode::Proportional;
  const float s =
      std::min(ctx.screen_width / 1280.f, ctx.screen_height / 720.f);
  // Pixels, not screen_pct: an unchanged screen_pct config doesn't dirty
  // the element on resize, so a background laid out at 720p can stay that
  // size at 1080p while everything in design units moves.
  auto bg_config = imm::ComponentConfig{}
                       .with_size({pixels(ctx.screen_width),
                                   pixels(ctx.screen_height)})
                       .with_absolute_position(0, 0)
                       .with_corner_radius(0)
                       .with_skip_grid_snap()
                       .with_debug_name(opts.bg_name);
  if (opts.lab_defaults) {
    imm::UIStylingDefaults::get().set_grid_snapping(false);
    imm::UIStylingDefaults::get().set_default_font(opts.font, pixels(20 * s));
  }
  if (opts.background)
    bg_config.with_custom_background(*opts.background);
  else if (opts.background_draw)
    // on_draw_bg paints behind the fill, so a theme background here
    // would cover the art the caller asked for.
    bg_config.with_background(Theme::Usage::None);
  else
    bg_config.with_background(Theme::Usage::Background);
  if (opts.background_draw)
    bg_config.with_on_draw_bg(*opts.background_draw);
  imm::div(ctx, imm::mk(entity), bg_config);
  auto root_config = imm::ComponentConfig{}
                         .with_background(Theme::Usage::None)
                         .with_corner_radius(0)
                         .with_debug_name(opts.root_name);
  if (opts.centered_stage) {
    root_config
        .with_size({pixels(opts.stage_width * s),
                    pixels(opts.stage_height * s)})
        .with_absolute_position((ctx.screen_width - opts.stage_width * s) / 2,
                                (ctx.screen_height - opts.stage_height * s) /
                                    2);
  } else {
    root_config
        .with_size({pixels(ctx.screen_width), pixels(ctx.screen_height)})
        .with_absolute_position(0, 0)
        .with_skip_grid_snap();
  }
  auto root = imm::div(ctx, imm::mk(entity), root_config);
  return ScreenFrame{.s = s,
                     .root = root,
                     .ink = opts.ink.value_or(theme.font),
                     .muted = opts.muted.value_or(theme.font_muted),
                     .context = &ctx,
                     .theme = theme,
                     .font = opts.font,
                     .text_overflow = opts.text_overflow,
                     .skip_grid_snap = opts.skip_grid_snap,
                     .origin_x = opts.centered_stage
                                     ? (ctx.screen_width / s - opts.stage_width) / 2
                                     : 0.f,
                     .origin_y = opts.centered_stage
                                     ? (ctx.screen_height / s - opts.stage_height) / 2
                                     : 0.f};
}

// The art loop screens repeat (AngryBirdsSettings::load_art): one texture
// per name, folder + name + ".png", bilinear. Per-screen subfolder quirks
// stay at the call site.
template <size_t N>
void load_art(std::array<raylib::Texture2D, N> &art,
              const std::array<const char *, N> &names,
              const std::string &folder) {
  for (size_t i = 0; i < N; ++i) {
    const std::string path =
        afterhours::files::get_resource_path("images", folder + names[i] +
                                                           ".png")
            .string();
    art[i] = afterhours::load_texture(path.c_str());
    afterhours::set_texture_filter(art[i], raylib::TEXTURE_FILTER_BILINEAR);
  }
}
