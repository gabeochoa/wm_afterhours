#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <array>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// HasWidgetParts: a progress fill, a slider knob, a switch knob and a radio
// ring are painted by the widget that owns them, not built as children.
// Nothing on the right is typed in from anywhere else. The entity counts
// walk the live subtrees this screen just built, and the rectangles come
// from widget_part_rect(), which is what replaced finding "slider_handle"
// as an entity.
struct WidgetPartsLab : ScreenSystem<UIContext<InputAction>> {
  float xp = 0.37f;
  float compact_value = 0.25f;
  float volume = 0.62f;
  float music = 0.70f;
  float knob_value = 0.45f;
  bool music_on = true;
  bool sfx_on = false;
  size_t quality = 1;
  bool second_pose = false;

  // UI entities in one widget's subtree, the widget included. Children are
  // cleared and rebuilt each frame, so this is what the pipeline carries
  // now, not a number that was true once.
  static int count_entities(afterhours::Entity &entity) {
    int total = entity.has<UIComponent>() ? 1 : 0;
    if (!entity.has<UIComponent>())
      return total;
    for (const auto child_id : entity.get<UIComponent>().children)
      if (auto child = UICollectionHolder::getEntityForID(child_id);
          child.valid())
        total += count_entities(child.asE());
    return total;
  }

  // A descendant by debug name, inside one widget only: every slider calls
  // its background "slider_background", so a global search would just find
  // whichever one came first.
  static afterhours::Entity *find_part(afterhours::Entity &entity,
                                       const std::string &name) {
    if (entity.has<UIComponentDebug>() &&
        entity.get<UIComponentDebug>().name() == name)
      return &entity;
    if (!entity.has<UIComponent>())
      return nullptr;
    for (const auto child_id : entity.get<UIComponent>().children) {
      auto child = UICollectionHolder::getEntityForID(child_id);
      if (!child.valid())
        continue;
      if (auto *found = find_part(child.asE(), name))
        return found;
    }
    return nullptr;
  }

  // A painted part, as an offset from its owner, so the numbers mean the
  // same thing wherever the stage lands.
  static std::string part_text(afterhours::Entity *owner,
                               const char *part) {
    if (!owner)
      return "no owner";
    const auto rect = widget_part_rect(*owner, part);
    if (!rect)
      return "none";
    const RectangleType own = owner->get<UIComponent>().rect();
    return fmt::format("+{:.0f},+{:.0f}  {:.0f} x {:.0f}", rect->x - own.x,
                       rect->y - own.y, rect->width, rect->height);
  }

  void apply_pose() {
    if (second_pose) {
      xp = 0.82f;
      compact_value = 0.75f;
      volume = 0.30f;
      music = 0.20f;
      knob_value = 0.90f;
      music_on = false;
      sfx_on = true;
      quality = 2;
    } else {
      xp = 0.37f;
      compact_value = 0.25f;
      volume = 0.62f;
      music = 0.70f;
      knob_value = 0.45f;
      music_on = true;
      sfx_on = false;
      quality = 1;
    }
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{.bg_name = "wp_bg",
                      .centered_stage = true,
                      .stage_width = 1144,
                      .lab_defaults = true});
    const float s = frame.s;
    const auto action = lab::header(
        frame, "Widget parts",
        "Tracks, fills, knobs and rings painted by their owner, measured "
        "from the live UI.",
        {.title_name = "wp_title", .action_w = 220});
    if (frame.button(second_pose ? "First pose" : "Second pose", action.x,
                     action.y, action.w,
                     {.name = "wp_pose", .height = action.h})) {
      second_pose = !second_pose;
      apply_pose();
    }

    lab::section(frame, {0, 138, 736, 538}, "", {.name = "wp_specimens"});
    // A widget under test keeps a fresh config: the frame's transparent
    // background can erase exactly the tint this screen exists to show.
    const auto at = [&](float x, float y, float w, float h) {
      return ComponentConfig{}
          .with_size({pixels(w * s), pixels(h * s)})
          .with_absolute_position(x * s, y * s)
          .with_skip_grid_snap();
    };
    const auto heading = [&](const char *text, float y, const char *name) {
      frame.text(text, 24, y, 688, 28, 21, {.name = name, .bold = true});
    };

    heading("Progress bars", 156, "wp_progress_heading");
    auto empty = progress_bar(context, mk(frame.root.ent(), 10), 0.f,
                              at(24, 188, 688, 26)
                                  .with_label("Empty")
                                  .with_debug_name("wp_empty"));
    auto bar = progress_bar(context, mk(frame.root.ent(), 11), xp,
                            at(24, 222, 688, 26)
                                .with_label("XP")
                                .with_debug_name("wp_xp"));
    auto done = progress_bar(context, mk(frame.root.ent(), 12), 1.f,
                             at(24, 256, 688, 26)
                                 .with_label("Done")
                                 .with_debug_name("wp_done"));

    heading("Sliders", 298, "wp_sliders_heading");
    auto compact = slider(context, mk(frame.root.ent(), 20), compact_value,
                          at(24, 330, 688, 38).with_debug_name("wp_compact"));
    auto labelled = slider(context, mk(frame.root.ent(), 21), volume,
                           at(24, 376, 688, 38)
                               .with_label("Volume")
                               .with_debug_name("wp_volume"));
    const SliderStyle styled{.handle = frame.theme.font,
                             .handle_size = pixels(20 * s),
                             .track_thickness = pixels(8 * s)};
    auto music_slider = slider(context, mk(frame.root.ent(), 22), music,
                               at(24, 422, 688, 38)
                                   .with_label("Music")
                                   .with_slider_style(styled)
                                   .with_debug_name("wp_music"));
    auto on_knob = slider(context, mk(frame.root.ent(), 23), knob_value,
                          at(24, 468, 688, 38)
                              .with_label("Balance")
                              .with_slider_style(styled)
                              .with_debug_name("wp_balance"),
                          SliderHandleValueLabelPosition::OnHandle);

    // Toggles on the left, the radio group on the right. radio_group()
    // doesn't forward an absolute position to its tray, so it gets a
    // wrapper to sit in.
    auto toggle = toggle_switch(context, mk(frame.root.ent(), 30), music_on,
                                at(24, 532, 300, 42)
                                    .with_label("Music")
                                    .with_debug_name("wp_toggle_music"));
    auto toggle_sfx = toggle_switch(context, mk(frame.root.ent(), 31), sfx_on,
                  at(24, 590, 300, 42)
                      .with_label("Sound effects")
                      .with_debug_name("wp_toggle_sfx"));
    auto radio_box = div(context, mk(frame.root.ent(), 32),
                         frame.layout(380, 522, 320, 140)
                             .with_debug_name("wp_radio_box"));
    const std::array<std::string_view, 3> options{"Low", "Medium", "High"};
    auto radio = radio_group(context, mk(radio_box.ent(), 0), options, quality,
                             ComponentConfig{}
                                 .with_size({pixels(320 * s), pixels(42 * s)})
                                 .with_debug_name("wp_radio"));

    lab::section(frame, {756, 138, 388, 538}, "Measured this frame",
                 {.name = "wp_measurements"});
    const std::array<std::pair<std::string, std::string>, 8> counts{{
        {"progress bar", fmt::format("{}", count_entities(bar.ent()))},
        {"slider, compact", fmt::format("{}", count_entities(compact.ent()))},
        {"slider, labelled", fmt::format("{}", count_entities(labelled.ent()))},
        {"slider, styled",
         fmt::format("{}", count_entities(music_slider.ent()))},
        {"value on the knob", fmt::format("{}", count_entities(on_knob.ent()))},
        {"toggle switch", fmt::format("{}", count_entities(toggle.ent()))},
        {"radio group, 3", fmt::format("{}", count_entities(radio.ent()))},
        {"these specimens",
         fmt::format("{} entities",
                     count_entities(empty.ent()) + count_entities(bar.ent()) +
                         count_entities(done.ent()) +
                         count_entities(compact.ent()) +
                         count_entities(labelled.ent()) +
                         count_entities(music_slider.ent()) +
                         count_entities(on_knob.ent()) +
                         count_entities(toggle.ent()) +
                         count_entities(toggle_sfx.ent()) +
                         count_entities(radio.ent()))},
    }};
    frame.text("UI entities per widget", 776, 188, 348, 26, 18,
               {.name = "wp_counts_label", .muted = true});
    lab::readouts(frame, 776, 218, 348, counts,
                  {.row_h = 26, .size = 17, .label_w = 190,
                   .name_prefix = "wp_count", .key = 500});

    auto *styled_bg = find_part(music_slider.ent(), "slider_background");
    auto *labelled_bg = find_part(labelled.ent(), "slider_background");
    auto *track = find_part(toggle.ent(), "toggle_track");
    auto *selected =
        find_part(radio.ent(), fmt::format("radio_{}", quality));
    const std::array<std::pair<std::string, std::string>, 7> parts{{
        {"progress_fill", part_text(&bar.ent(), "progress_fill")},
        {"empty / full fill",
         fmt::format("{} / {}", part_text(&empty.ent(), "progress_fill"),
                     part_text(&done.ent(), "progress_fill"))},
        {"slider_handle", part_text(labelled_bg, "slider_handle")},
        {"styled track", part_text(styled_bg, "slider_track")},
        {"styled knob", part_text(styled_bg, "slider_handle")},
        {"toggle_knob", part_text(track, "toggle_knob")},
        {"radio_dot", part_text(selected, "radio_dot")},
    }};
    frame.text("widget_part_rect(), from the owner", 776, 444, 348, 26, 18,
               {.name = "wp_parts_label", .muted = true});
    lab::readouts(frame, 776, 474, 348, parts,
                  {.row_h = 26, .size = 17, .label_w = 164,
                   .name_prefix = "wp_part", .key = 600});
  }
};

REGISTER_EXAMPLE_SCREEN(widget_parts_lab, "System Demos",
                        "compound widget parts painted instead of built, "
                        "with live entity counts",
                        WidgetPartsLab)
