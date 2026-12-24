#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/plugins/animation_presets.h>
#include <afterhours/src/plugins/ui_motion.h>
#include <algorithm>
#include <array>
#include <format>
#include <optional>

namespace motion_core = afterhours::motion;

// The motion core without the widgets: curves as data, tracks a screen can
// pause and repeat, a scope that owns its motion, and the rule builders the
// controls are made from. Play runs everything, so a still screenshot is the
// settled state and the GIF is where the claims are.
struct MotionCoreLab : ScreenSystem<afterhours::ui::UIContext<InputAction>> {
  using Track = motion_core::Track<float>;

  enum struct Key { Bar };

  std::array<Track, 8> curves;
  std::array<Track, 5> staggered;
  Track repeating, from_rest, thrown, pausable;
  std::optional<motion_core::Scope> scope;
  motion_core::AnimatedValue<float> meter =
      motion_core::tween(0.15f, 0.8f, motion_core::ease_out_strong());
  float meter_goal = 0.15f;
  bool scope_fired = false;
  bool state_on = false;
  bool loops_on = false;
  size_t stamp = 0;
  std::shared_ptr<int> alive = std::make_shared<int>(0);

  static motion_core::Timeline per_key() {
    return {.keys = {{0.f, 0.f, motion_core::ease_out_strong()},
                     {0.9f, 0.65f, motion_core::linear()},
                     {1.6f, 1.f}}};
  }

  void play() {
    ++stamp;
    loops_on = true;
    state_on = true;
    const std::array<motion_core::Easing, 5> easings{
        motion_core::cubic_bezier(0.2f, 0.9f, 0.3f, 1.25f),
        motion_core::ease_out_strong(), motion_core::ease_in_out_strong(),
        motion_core::ease_drawer(), motion_core::steps(5)};
    for (size_t i = 0; i < easings.size(); ++i)
      curves[i].from(0.f).to(1.f, motion_core::ease(1.6f, easings[i]));
    curves[5].from(0.f).to(1.f, per_key());
    motion_core::Spring playful = motion_core::Spring::playful();
    playful.response = 0.8f;
    curves[6].from(0.f).to(1.f, playful);
    // Stiffness 70, damping 26 is well past critical, so this one never
    // overshoots and spends a long time on the last few percent.
    curves[7].from(0.f).to(1.f, motion_core::Spring::from_physics(70.f, 26.f));

    std::array<Track *, 5> pointers;
    for (size_t i = 0; i < staggered.size(); ++i) {
      staggered[i].from(0.f).to(1.f, motion_core::Spring{.response = 0.55f,
                                                      .bounce = 0.25f});
      pointers[i] = &staggered[i];
    }
    motion_core::stagger(std::span<Track *>(pointers), 0.14f,
                    motion_core::StaggerOrder::CenterOut);
    repeating.from(0.f)
        .to(1.f, motion_core::ease(0.55f, motion_core::ease_in_out_strong()))
        .repeat(3)
        .repeat_alternate();
    motion_core::Spring move = motion_core::Spring::move();
    move.response = 0.7f;
    from_rest.from(0.f).to(1.f, move);
    thrown.from(0.f, 3.2f).to(1.f, move);
    pausable.from(0.f).to(1.f, motion_core::ease(2.6f, motion_core::linear()));

    scope->reset();
    scope_fired = false;
    scope->anim(Key::Bar).from(0.f).to(
        1.f, motion_core::ease(1.4f, motion_core::ease_out_strong()));
    scope->after(1.5f, [this, alive = std::weak_ptr<int>(alive)] {
      if (!alive.expired())
        scope_fired = true;
    });
    meter_goal = meter_goal > 0.5f ? 0.2f : 0.85f;
  }

  void for_each_with(afterhours::Entity &entity,
                     afterhours::ui::UIContext<InputAction> &context,
                     float dt) override {
    using namespace afterhours::ui;
    using namespace afterhours::ui::imm;
    namespace um = afterhours::ui_motion;
    namespace presets = afterhours::presets;
    if (!scope)
      scope.emplace();
    const float step = motion_core::scaled_dt(dt);
    for (auto &t : curves)
      t.advance(step);
    for (auto &t : staggered)
      t.advance(step);
    repeating.advance(step);
    from_rest.advance(step);
    thrown.advance(step);
    pausable.advance(step);
    meter.set(meter_goal); // every frame; it only retargets on a change
    meter.advance(step);

    auto theme = Theme{};
    apply_wm_defaults(theme);
    auto frame = begin_screen(context, entity, theme,
                              ScreenOptions{.bg_name = "motion_core_bg",
                                            .centered_stage = true,
                                            .stage_width = 1144,
                                            .lab_defaults = true});
    const float s = frame.s;
    const std::array<afterhours::Color, 8> hues{
        theme.accent,
        afterhours::colors::lighten(theme.success, 0.35f),
        afterhours::colors::lighten(theme.warning, 0.3f),
        afterhours::colors::lighten(theme.error, 0.3f),
        theme.font,
        afterhours::colors::lighten(theme.primary, 0.45f),
        afterhours::colors::lighten(theme.accent, 0.25f),
        theme.font_muted};
    const auto config = [&](float x, float y, float w, float h,
                            const std::string &name) {
      return frame.layout(x, y, w, h).with_debug_name(name);
    };
    const auto place = [&](afterhours::Entity &parent,
                           const std::string &name, ComponentConfig cfg) {
      return div(context,
                 mk(parent, ScreenFrame::identity(name, {})),
                 std::move(cfg));
    };
    const auto chip = [&](float x, float y, float w, float h,
                          const std::string &label, afterhours::Color fill,
                          const std::string &name) {
      return config(x, y, w, h, name)
          .with_custom_background(fill)
          .with_corner_radius(8 * s)
          .with_label(label)
          .with_font("AtkinsonMock", pixels(15 * s))
          .with_custom_text_color(
              afterhours::colors::auto_text_color(fill, theme.font,
                                                  theme.darkfont))
          .with_alignment(TextAlignment::Center)
          .with_ignore_pointer_events();
    };
    // One lane: a rail, a tick where the move is going, and the dot. The
    // tick sits short of the end so an overshoot has somewhere to go.
    const auto lane = [&](float x, float y, float w, float value,
                          afterhours::Color fill, const std::string &name) {
      const float travel = w * 0.84f;
      // The dot is painted by the rail, because an absolute div whose x
      // changes every frame doesn't repaint in this tree until something
      // else dirties layout -- the GIF showed dots teleporting at the end.
      // The invisible div below keeps the same geometry for e2e.
      place(frame.root.ent(), name + "_rail",
            config(x, y, w, 15, name + "_rail")
                .with_ignore_pointer_events()
                .with_on_draw_fg([value, travel, fill, s,
                                  rail = theme.subtle_border(),
                                  tick = theme.font_muted](RectangleType r) {
                  afterhours::draw_rectangle_rounded(
                      {r.x, r.y + 6 * s, r.width, 3 * s}, 0.5f, 4, rail);
                  afterhours::draw_rectangle(
                      {r.x + travel * s, r.y, 2 * s, 15 * s}, tick);
                  afterhours::draw_circle(
                      static_cast<int>(r.x + value * travel * s),
                      static_cast<int>(r.y + 7.5f * s), 7.5f * s, fill);
                }));
      place(frame.root.ent(), name,
            config(x + value * travel - 7, y, 15, 15, name)
                .with_transparent_bg()
                .with_corner_radius(8 * s)
                .with_ignore_pointer_events());
    };
    const auto bar = [&](float x, float y, float w, float value,
                         afterhours::Color fill, const std::string &name) {
      place(frame.root.ent(), name + "_rail",
            config(x, y, w, 16, name + "_rail")
                .with_custom_background(theme.background)
                .with_corner_radius(8 * s)
                .with_ignore_pointer_events());
      place(frame.root.ent(), name,
            config(x, y, std::max(2.f, w * std::clamp(value, 0.f, 1.f)), 16,
                   name)
                .with_custom_background(fill)
                .with_corner_radius(8 * s)
                .with_ignore_pointer_events());
    };
    const auto panel = [&](lab::Rect rect, const std::string &title,
                           const std::string &name) {
      lab::section(frame, rect, title,
                   {.name = name, .title_y = 12, .title_size = 20});
    };

    const auto action = lab::header(
        frame, "Motion core",
        "Curves, tracks, scopes and rule builders. Play runs the lot.",
        {.title_name = "motion_core_title", .action_w = 330});
    if (frame.button("Play", action.x, action.y, 130,
                     {.name = "mc_play", .primary = true, .height = 40}))
      play();
    const bool reduced = motion_core::is_reduced();
    if (frame.button(reduced ? "Reduced: on" : "Reduced: off",
                     action.x + 144, action.y, 186,
                     {.name = "mc_reduced", .height = 40}))
      motion_core::set_reduced(!reduced);

    // AH #776. The plot draws five of the easings; every lane is a real
    // track, so the springs beside them are the same code the widgets run.
    panel({0, 136, 564, 270}, "Curves, drawn and driven   #776", "mc_curves");
    {
      const std::array<motion_core::Easing, 5> easings{
          motion_core::cubic_bezier(0.2f, 0.9f, 0.3f, 1.25f),
          motion_core::ease_out_strong(), motion_core::ease_in_out_strong(),
          motion_core::ease_drawer(), motion_core::steps(5)};
      const auto axis = theme.subtle_border();
      place(frame.root.ent(), "mc_plot",
            config(20, 196, 146, 172, "mc_plot")
                .with_custom_background(theme.background)
                .with_corner_radius(8 * s)
                .with_ignore_pointer_events()
                .with_on_draw_fg([easings, hues, axis,
                                  s](RectangleType r) {
                  const float inset = 12 * s;
                  const float w = r.width - 2 * inset;
                  const float h = r.height - 2 * inset;
                  afterhours::draw_line_ex({r.x + inset, r.y + inset + h},
                                           {r.x + inset + w, r.y + inset + h},
                                           s, axis);
                  afterhours::draw_line_ex({r.x + inset, r.y + inset},
                                           {r.x + inset, r.y + inset + h}, s,
                                           axis);
                  for (size_t c = 0; c < easings.size(); ++c) {
                    Vector2Type prev{};
                    for (int i = 0; i <= 48; ++i) {
                      const float u = static_cast<float>(i) / 48.f;
                      const float v =
                          std::clamp(easings[c].at(u), -0.08f, 1.12f);
                      const Vector2Type at{
                          r.x + inset + u * w,
                          r.y + inset + h - (v + 0.08f) / 1.2f * h};
                      if (i)
                        afterhours::draw_line_ex(prev, at, 2 * s, hues[c]);
                      prev = at;
                    }
                  }
                }));
      const std::array<const char *, 8> names{
          "cubic-bezier", "out strong", "in-out strong", "drawer",
          "steps(5)",     "per-key",    "playful",       "overdamped"};
      for (size_t i = 0; i < names.size(); ++i) {
        const float y = 190 + static_cast<float>(i) * 23.f;
        frame.text(names[i], 182, y - 2, 112, 20, 14,
                   {.muted = true, .key = 900 + static_cast<int>(i)});
        lane(302, y, 238, curves[i].value(), hues[i],
             std::format("mc_curve_{}", i));
      }
      frame.text(std::format("out strong at 1/4 time: {:.2f}   ·   physics "
                             "spring keeps its tail",
                             motion_core::ease_out_strong().at(0.25f)),
                 20, 376, 524, 20, 14,
                 {.name = "mc_curve_readout", .muted = true});
    }

    // AH #778.
    panel({580, 136, 564, 270}, "Track control   #778", "mc_tracks");
    if (frame.button(pausable.paused() ? "Resume" : "Pause", 1030, 146, 94,
                     {.name = "mc_pause", .height = 32, .font_size = 15}))
      pausable.pause(!pausable.paused());
    frame.text("stagger, centre out", 600, 186, 300, 20, 14, {.muted = true});
    for (size_t i = 0; i < staggered.size(); ++i) {
      const float v = staggered[i].value();
      place(frame.root.ent(), std::format("mc_stagger_{}", i),
            chip(600 + static_cast<float>(i) * 74.f, 240 - v * 30.f, 62, 34,
                 std::to_string(i + 1), theme.secondary,
                 std::format("mc_stagger_{}", i))
                .with_opacity(0.35f + 0.65f * std::clamp(v, 0.f, 1.f)));
    }
    frame.text("repeat(3) alternate", 600, 284, 160, 20, 14, {.muted = true});
    lane(768, 286, 270, repeating.value(), hues[1], "mc_repeat");
    frame.text(std::format("{} of 3 plays", repeating.iterations()), 1050,
               284, 94, 20, 14, {.name = "mc_repeat_readout", .muted = true});
    frame.text("from rest", 600, 312, 160, 20, 14, {.muted = true});
    lane(768, 314, 270, from_rest.value(), hues[5], "mc_rest");
    frame.text("thrown, 3.2/s", 600, 340, 160, 20, 14, {.muted = true});
    lane(768, 342, 270, thrown.value(), hues[3], "mc_thrown");
    frame.text(pausable.paused() ? "paused" : "pausable", 600, 368, 160, 20,
               14, {.name = "mc_pause_readout", .muted = true});
    lane(768, 370, 270, pausable.value(), hues[2], "mc_pausable");

    // AH #780.
    panel({0, 420, 368, 272}, "A screen owns its tracks   #780", "mc_scope");
    frame.text("Scope bar", 20, 476, 200, 20, 15, {.muted = true});
    bar(20, 500, 328, scope->anim(Key::Bar).value(), hues[0], "mc_scope_bar");
    frame.text(std::format("active: {}   ·   after(): {}",
                           scope->any_active() ? "yes" : "no",
                           scope_fired ? "fired" : "waiting"),
               20, 526, 328, 20, 14,
               {.name = "mc_scope_readout", .muted = true});
    if (frame.button("Reset scope", 20, 554, 130,
                     {.name = "mc_scope_reset", .height = 34, .font_size = 15})) {
      scope->reset();
      scope_fired = false;
    }
    frame.text(std::format("AnimatedValue, aimed at {:.0f}% every frame",
                           meter_goal * 100.f),
               20, 606, 328, 20, 15,
               {.name = "mc_meter_label", .muted = true});
    bar(20, 632, 328, meter.value(), hues[1], "mc_meter");
    frame.text(std::format("{:.0f}%", meter.value() * 100.f), 20, 656, 200,
               20, 14, {.name = "mc_meter_readout", .muted = true});

    // AH #782. The four rows arrive on one key, so a new key is a new
    // appearance; the state card comes in fast and leaves slowly.
    panel({388, 420, 368, 272}, "Rule knobs   #782", "mc_rules");
    {
      auto rows = place(
          frame.root.ent(), "mc_child_rows",
          config(408, 472, 328, 118, "mc_child_rows")
              .with(um::with_child_stagger(0.12f,
                                           motion_core::StaggerOrder::CenterOut,
                                           4)));
      const std::array<const char *, 4> labels{"child stagger", "one key",
                                               "four rows", "centre out"};
      for (size_t i = 0; i < labels.size(); ++i) {
        const std::string name = std::format("mc_child_{}", i);
        place(rows.ent(), name,
              chip(0, static_cast<float>(i) * 30.f, 328, 24, labels[i],
                   theme.secondary, name)
                  .with_alignment(TextAlignment::Left)
                  .with(um::on_appear_keyed(
                      stamp,
                      {.translate_y = {26.f * s, 0.f}, .opacity = {0.f, 1.f}},
                      motion_core::Spring{.response = 0.55f, .bounce = 0.2f})));
      }
    }
    place(frame.root.ent(), "mc_state_card",
          chip(408, 606, 200, 46, state_on ? "state: on" : "state: off",
               theme.secondary, "mc_state_card")
              .with(um::on_state(
                        state_on,
                        {.scale = {0.92f, 1.06f},
                         .opacity = {0.45f, 1.f},
                         .background = {theme.secondary, theme.primary}},
                        motion_core::Spring{.response = 0.24f},
                        motion_core::ease(0.8f, motion_core::ease_out_strong()))
                        .with_mode(um::MotionProperty::Opacity,
                                   motion_core::ease(0.18f,
                                                motion_core::ease_out_strong()))));
    if (frame.button("Toggle", 626, 612, 110,
                     {.name = "mc_state", .height = 34, .font_size = 15}))
      state_on = !state_on;
    frame.text("Fast in, slow out. Opacity keeps its own mode.", 408, 660,
               328, 20, 14, {.muted = true});

    // AH #785.
    panel({776, 420, 368, 272}, "Builders   #785", "mc_builders");
    {
      const std::array<std::pair<presets::Direction, const char *>, 4> sides{
          {{presets::Direction::Left, "left"},
           {presets::Direction::Right, "right"},
           {presets::Direction::Up, "up"},
           {presets::Direction::Down, "down"}}};
      for (size_t i = 0; i < sides.size(); ++i) {
        auto rule = presets::slide_in(sides[i].first, h720(42.f), 0.7f,
                                      static_cast<float>(i) * 0.08f);
        rule.appear_key = stamp;
        rule.has_appear_key = true;
        const std::string name = std::format("mc_slide_{}", i);
        place(frame.root.ent(), name,
              chip(796 + static_cast<float>(i) * 84.f, 480, 76, 36,
                   sides[i].second, theme.secondary, name)
                  .with(rule));
      }
    }
    auto spin = chip(796, 542, 76, 44, "spin", theme.primary, "mc_spin");
    auto pulse =
        chip(886, 542, 76, 44, "pulse", theme.secondary, "mc_pulse");
    if (loops_on) {
      spin.with(presets::spin_rule(1.6f));
      pulse.with(presets::pulse_rule(1.14f, 0.6f));
    }
    place(frame.root.ent(), "mc_spin", spin);
    place(frame.root.ent(), "mc_pulse", pulse);
    place(frame.root.ent(), "mc_shake",
          chip(976, 542, 76, 44, "shake", theme.secondary, "mc_shake")
              .with(presets::shake_rule(stamp, 9.f, 0.5f)));
    frame.text(loops_on ? "Looping, until reduced lands them."
                        : "Play starts the loops.",
               796, 594, 328, 20, 14,
               {.name = "mc_loop_readout", .muted = true});
    // initial() is the dim pose; the state rule fades text and border, not
    // just a background, and the card grows from the edge an overlay below
    // its anchor would touch.
    place(frame.root.ent(), "mc_initial_card",
          config(796, 622, 328, 46, "mc_initial_card")
              .with_custom_background(theme.background)
              .with_border(theme.subtle_border(), 2.f)
              .with_corner_radius(8 * s)
              .with_label("initial pose, then text and border")
              .with_font("AtkinsonMock", pixels(15 * s))
              .with_custom_text_color(theme.font_muted)
              .with_alignment(TextAlignment::Center)
              .with_ignore_pointer_events()
              .with(um::initial({.scale = 0.94f, .opacity = 0.4f}))
              .with(um::on_state(
                  state_on,
                  {.scale = {0.94f, 1.f},
                   .opacity = {0.4f, 1.f},
                   .text = {theme.font_muted, theme.accent},
                   .border = {theme.subtle_border(), theme.accent}},
                  motion_core::ease(0.7f, motion_core::ease_out_strong())))
              .with(um::with_origin_from(overlay::Placed{
                  0, 0, overlay::Placement::Below, true})));
  }
};

REGISTER_EXAMPLE_SCREEN(motion_core_lab, "System Demos",
                        "motion core: curves and springs, track control, "
                        "scoped tracks, rule knobs and builders",
                        MotionCoreLab)
