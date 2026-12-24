#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/plugins/ui_motion.h>
#include <array>
#include <format>

namespace um = afterhours::ui_motion;
using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// Layout animation and shared elements (afterhours #915). TransitionsLab
// hand-drives its accordion, card resize and tab pill, so nothing here does:
// the rows only change order in a column, the cards only change height, and
// the hero is a different widget from the thumbnail it flies from. Autolayout
// owns every rect on the first frame and a transform holds each widget where
// it used to be while the track walks it home.
//
// The tracks are a linear second on purpose. A spring would look better and
// prove less, because the e2e can read the midpoint of a linear track and
// tell a glide from a jump.
struct FlipSharedLab : ScreenSystem<UIContext<InputAction>> {
  struct Racer {
    const char *name;
    const char *slug;
    const char *time;
    int tone;
  };
  struct Track {
    const char *name;
    const char *slug;
    const char *sub;
    const char *best;
    const char *surface;
    int tone;
  };
  static constexpr std::array<Racer, 5> RACERS{{
      {"Mara", "mara", "1:45.0", 0},
      {"Juno", "juno", "1:43.9", 1},
      {"Ivo", "ivo", "1:42.8", 2},
      {"Sable", "sable", "1:44.4", 3},
      {"Theo", "theo", "1:43.1", 4},
  }};
  static constexpr std::array<Track, 3> TRACKS{{
      {"Wyrm Pass", "wyrm", "12 turns, rain", "1:42.8", "Wet stone", 1},
      {"Solar Coast", "solar", "8 turns, dusk", "1:18.3", "Warm asphalt", 0},
      {"Pine Circuit", "pine", "15 turns, fog", "2:04.7", "Packed dirt", 3},
  }};

  bool seeded = false;
  bool finished = false;
  bool expanded = false;
  int selected = -1;

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    namespace motion = afterhours::motion;
    if (!seeded) {
      // A fresh visit is a fresh run, or the first card would fly in from
      // wherever the last visit left one.
      seeded = true;
      um::clear_shared_elements();
    }
    auto frame = begin_screen(context, entity, theme_presets::neon_dark(),
                              ScreenOptions{.bg_name = "flip_bg",
                                            .centered_stage = true,
                                            .stage_width = 1144,
                                            .lab_defaults = true});
    const float s = frame.s;
    const Theme &theme = frame.theme;
    const auto glide = motion::ease(1.f, motion::linear());
    const std::array<afterhours::Color, 5> tones{theme.accent, theme.primary,
                                      theme.secondary, theme.success,
                                      theme.error};

    auto panel_button = [&](const std::string &label, float x, float y,
                            float w, const std::string &name) {
      return frame.button(label, x, y, w,
                          {.name = name, .primary = true, .height = 38});
    };

    lab::header(frame, "Gliding layout",
                "Rows reorder, cards resize and a thumbnail becomes the "
                "hero, without any of them knowing how.",
                {.title_name = "flip_title"});

    // ------------------------------------------------------- reorder
    lab::section(frame, {0, 136, 392, 534}, "Leaderboard  ·  #915",
                 {.name = "flip_board_section"});
    if (panel_button(finished ? "Reset grid" : "Finish race", 252, 148, 120,
                     "flip_reorder"))
      finished = !finished;
    frame.text("Rows keep their identity; layout moves them.", 20, 188, 352,
               24, 16, {.muted = true});

    auto list = frame.column(frame.root.ent(), 20, 224, 352, 368, 12,
                             "flip_list");
    const std::array<int, 5> grid{0, 1, 2, 3, 4};
    const std::array<int, 5> result{2, 4, 1, 3, 0};
    const auto &order = finished ? result : grid;
    for (size_t place = 0; place < order.size(); ++place) {
      const Racer &racer = RACERS[static_cast<size_t>(order[place])];
      // Keyed by racer, not by place. Key it by place and a reorder is
      // five rows changing their labels, with nothing left to animate.
      auto row = div(
          context, mk(list.ent(), order[place]),
          ComponentConfig{}
              .with_size({pixels(352 * s), pixels(64 * s)})
              .with(um::with_layout_animation(glide))
              .with_custom_background(
                  tones[static_cast<size_t>(racer.tone)])
              .with_corner_radius(10 * s)
              .with_skip_grid_snap()
              .with_debug_name(std::format("flip_row_{}", racer.slug)));
      frame.text(row.ent(), std::to_string(place + 1), 18, 18, 40, 28, 20,
                 {.bold = true, .key = 1});
      frame.text(row.ent(), racer.name, 64, 18, 170, 28, 21,
                 {.bold = true, .key = 2});
      frame.text(row.ent(), racer.time, 248, 20, 86, 24, 18, {.key = 3});
    }
    frame.text("Linear one-second tracks, so halfway really is halfway.",
               20, 612, 352, 44, 16, {.muted = true});

    // ------------------------------------------------ shared element
    lab::section(frame, {408, 136, 736, 342}, "Pick a track",
                 {.name = "flip_shared_section"});
    auto art = [&](afterhours::Entity &parent, int key, float x, float y,
                   float w, float h, const Track &track,
                   const std::string &name) {
      const afterhours::Color sun = theme.warning;
      const afterhours::Color ridge = theme.surface;
      div(context, mk(parent, key),
          frame.layout(x, y, w, h)
              .with_custom_background(
                  tones[static_cast<size_t>(track.tone)])
              .with_corner_radius(8 * s)
              .with_on_draw_fg([sun, ridge](RenderPrimitive::DrawContext d) {
                const float aw = d.rect.width, ah = d.rect.height;
                afterhours::draw_circle_v(
                    {d.rect.x + aw * 0.74f, d.rect.y + ah * 0.30f},
                    ah * 0.17f, sun);
                afterhours::draw_triangle(
                    {d.rect.x, d.rect.y + ah},
                    {d.rect.x + aw * 0.42f, d.rect.y + ah * 0.32f},
                    {d.rect.x + aw * 0.78f, d.rect.y + ah}, ridge);
                afterhours::draw_triangle(
                    {d.rect.x + aw * 0.52f, d.rect.y + ah},
                    {d.rect.x + aw * 0.84f, d.rect.y + ah * 0.48f},
                    {d.rect.x + aw, d.rect.y + ah}, ridge);
              })
              .with_ignore_pointer_events()
              .with_debug_name(name));
    };

    if (selected < 0) {
      frame.text("The card itself travels to the hero, and flies home again.",
                 428, 184, 500, 24, 16, {.muted = true});
      for (size_t i = 0; i < TRACKS.size(); ++i) {
        const Track &track = TRACKS[i];
        auto card = div(
            context, mk(frame.root.ent(), 100 + static_cast<int>(i)),
            frame.layout(428 + static_cast<float>(i) * 236, 216, 224, 232)
                .with(um::with_shared_id(std::format("track-{}", track.slug),
                                         glide))
                .with_custom_background(theme.raised_surface())
                .with_border(theme.control_border(), 1.f * s)
                .with_corner_radius(12 * s)
                .with_debug_name(std::format("flip_card_{}", track.slug)));
        art(card.ent(), 1, 16, 16, 192, 104, track,
            std::format("flip_art_{}", track.slug));
        frame.text(card.ent(), track.name, 16, 132, 192, 28, 21,
                   {.bold = true, .key = 2});
        frame.text(card.ent(), track.sub, 16, 162, 192, 22, 16,
                   {.muted = true, .key = 3});
        if (frame.button(card.ent(), "View track", 16, 190, 124,
                         {.name = std::format("flip_view_{}", track.slug),
                          .primary = true,
                          .height = 34,
                          .key = 4}))
          selected = static_cast<int>(i);
      }
    } else {
      const Track &track = TRACKS[static_cast<size_t>(selected)];
      // A different widget, built in a different place, carrying the same
      // shared id. That's the whole mechanism.
      auto hero = div(
          context, mk(frame.root.ent(), 200),
          frame.layout(428, 184, 456, 272)
              .with(um::with_shared_id(std::format("track-{}", track.slug),
                                       glide))
              .with_custom_background(theme.raised_surface())
              .with_border(theme.control_border(), 1.f * s)
              .with_corner_radius(12 * s)
              .with_debug_name("flip_hero"));
      art(hero.ent(), 1, 20, 20, 416, 150, track, "flip_hero_art");
      frame.text(hero.ent(), track.name, 20, 186, 320, 38, 30,
                 {.name = "flip_hero_name", .bold = true, .key = 2});
      frame.text(hero.ent(), track.sub, 20, 228, 320, 24, 18,
                 {.muted = true, .key = 3});
      frame.text("Best lap", 908, 192, 200, 22, 16, {.muted = true});
      frame.text(track.best, 908, 216, 200, 34, 28, {.bold = true});
      frame.text("Surface", 908, 268, 200, 22, 16, {.muted = true});
      frame.text(track.surface, 908, 292, 216, 28, 20, {});
      if (panel_button("Back to tracks", 908, 356, 176, "flip_back"))
        selected = -1;
    }

    // ---------------------------------------------------------- resize
    lab::section(frame, {408, 492, 736, 178}, "Cards that change height",
                 {.name = "flip_resize_section"});
    if (panel_button(expanded ? "Close both" : "Open both", 1004, 504, 120,
                     "flip_expand"))
      expanded = !expanded;
    const float card_h = expanded ? 104.f : 52.f;
    struct ResizeCard {
      float x;
      const char *slug;
      const char *title;
      const char *body;
      bool animate_size;
    };
    const std::array<ResizeCard, 2> cards{{
        {428, "flip_glide_card", "Size glides",
         "animate_size stays on, so the text stretches for a moment. "
         "That's the trade FLIP makes.",
         true},
        {784, "flip_jump_card", "Size jumps",
         "animate_size is off, so this card takes its new height at once "
         "and only its position would glide.",
         false},
    }};
    for (size_t i = 0; i < cards.size(); ++i) {
      const ResizeCard &spec = cards[i];
      auto card = div(
          context, mk(frame.root.ent(), 300 + static_cast<int>(i)),
          frame.layout(spec.x, 548, 340, card_h)
              .with(um::with_layout_animation(glide, spec.animate_size))
              .with_custom_background(i == 0 ? theme.primary
                                             : theme.secondary)
              .with_corner_radius(10 * s)
              .with_debug_name(spec.slug));
      frame.text(card.ent(), spec.title, 18, 13, 300, 26, 20,
                 {.bold = true, .key = 1});
      if (expanded)
        frame.text(card.ent(), spec.body, 18, 46, 304, 50, 16, {.key = 2});
    }

    lab::status(frame,
                std::format("Order: {}  ·  Track: {}  ·  Cards: {}",
                            finished ? "finished" : "starting grid",
                            selected < 0
                                ? "browsing"
                                : TRACKS[static_cast<size_t>(selected)].name,
                            expanded ? "open" : "closed"),
                0, 682, 1144, "flip_status");
  }
};

REGISTER_EXAMPLE_SCREEN(flip_shared_lab, "Animations",
                        "layout animation for reordering rows and resizing "
                        "cards, plus a shared element that flies home",
                        FlipSharedLab)
