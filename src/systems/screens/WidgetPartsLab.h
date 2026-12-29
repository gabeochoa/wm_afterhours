#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <array>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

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

  // Scoped to one widget: every slider reuses the same part names.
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
    std::tie(xp, compact_value, volume, music, knob_value, music_on, sfx_on,
             quality) =
        second_pose
            ? std::tuple{0.82f, 0.75f, 0.30f, 0.20f, 0.90f, false, true,
                         size_t{2}}
            : std::tuple{0.37f, 0.25f, 0.62f, 0.70f, 0.45f, true, false,
                         size_t{1}};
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
    // Fresh config: the frame's transparency can erase the tint on show.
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
    const auto progress = [&](int id, float value, float y, const char *label,
                              const char *name) {
      return progress_bar(context, mk(frame.root.ent(), id), value,
                          at(24, y, 688, 26)
                              .with_label(label)
                              .with_debug_name(name));
    };
    auto empty = progress(10, 0.f, 188, "Empty", "wp_empty");
    auto bar = progress(11, xp, 222, "XP", "wp_xp");
    auto done = progress(12, 1.f, 256, "Done", "wp_done");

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
    int total = 0;
    for (auto *e : {&empty.ent(), &bar.ent(), &done.ent(), &compact.ent(),
                    &labelled.ent(), &music_slider.ent(), &on_knob.ent(),
                    &toggle.ent(), &toggle_sfx.ent(), &radio.ent()})
      total += count_entities(*e);
    const auto count = [](auto &widget) {
      return fmt::format("{}", count_entities(widget.ent()));
    };
    const std::array<std::pair<std::string, std::string>, 8> counts{{
        {"progress bar", count(bar)},
        {"slider, compact", count(compact)},
        {"slider, labelled", count(labelled)},
        {"slider, styled", count(music_slider)},
        {"value on the knob", count(on_knob)},
        {"toggle switch", count(toggle)},
        {"radio group, 3", count(radio)},
        {"these specimens", fmt::format("{} entities", total)},
    }};
    frame.text("UI entities per widget", 776, 188, 348, 26, 18,
               {.name = "wp_counts_label", .muted = true});
    lab::readouts(frame, 776, 218, 348, counts,
                  {.row_h = 26, .size = 17, .label_w = 190,
                   .name_prefix = "wp_count", .key = 500});

    auto *styled_bg = find_part(music_slider.ent(), "slider_background");
    auto *labelled_bg = find_part(labelled.ent(), "slider_background");
    auto *track = find_part(toggle.ent(), "wp_toggle_music_track");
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
