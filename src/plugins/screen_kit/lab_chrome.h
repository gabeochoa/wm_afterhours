#pragma once

// The furniture a lab puts around its specimens: a header band with room
// for an action, sections, a specimen grid, readouts and a status line.
//
// This owns placement and identity only. Captions and readout strings
// stay visible at the call site, because they're the documentation, and
// the grid hands back rects instead of owning the screen -- a specimen
// that needs absolute geometry, a draw closure or its own hierarchy
// shouldn't have to fight a template for it. Labs whose subject is
// layout itself shouldn't use any of this.
//
// Geometry defaults to the band the 1144 screens already draw, and every
// number that varies between them is an option rather than a new helper.
// That's deliberate: after the frame, a header is four lines, so this is
// worth a few lines on a migrated screen and rather more on a new one,
// where the author doesn't have to go and find the numbers.

#include "screen_scaffold.h"
#include <span>
#include <utility>
#include <vector>

namespace lab {

struct Rect {
  float x = 0, y = 0, w = 0, h = 0;
  Rect inset(float dx, float dy) const {
    return {x + dx, y + dy, w - 2 * dx, h - 2 * dy};
  }
};

// One call builds several entities from one source location, so each part
// needs its own identity. An explicit key reserves a few numbers past it.
inline int part(const std::string &name, std::optional<int> key, int offset) {
  if (key)
    return *key + offset;
  if (!name.empty())
    return ScreenFrame::identity(name + "#" + std::to_string(offset), {});
  return offset;
}

struct HeaderOptions {
  std::string title_name;
  std::optional<afterhours::Color> background; // theme surface when unset
  float x = 0, y = 24, w = 1144, h = 98;
  float radius = 12;
  float title_x = 20, title_y = 10, title_w = 1104, title_h = 44;
  float title_size = 34;
  float subtitle_y = 59, subtitle_h = 28, subtitle_size = 21;
  bool bold = false;
  // Width reserved at the right for the caller's action. The title keeps
  // its own width either way, since several screens deliberately run a
  // long title under a short button.
  float action_w = 0, action_h = 40, action_y = 18, action_inset = 20;
  std::optional<int> key;
};

// Draw the band and return where the action goes. The action itself stays
// with the caller: header buttons carry each screen's own colours, and a
// helper expressive enough for all of them would be ComponentConfig.
inline Rect header(ScreenFrame &frame, const std::string &title,
                   const std::string &subtitle,
                   const HeaderOptions &opts = {},
                   std::source_location location =
                       std::source_location::current()) {
  afterhours::ui::imm::div(
      *frame.context,
      afterhours::ui::imm::mk(frame.root.ent(),
                              part(opts.title_name, opts.key, 0),
                              location),
      frame.layout(opts.x, opts.y, opts.w, opts.h)
          .with_custom_background(opts.background.value_or(frame.theme.surface))
          .with_corner_radius(opts.radius * frame.s));
  frame.text(title, opts.x + opts.title_x, opts.y + opts.title_y, opts.title_w,
             opts.title_h, opts.title_size,
             {.name = opts.title_name,
              .bold = opts.bold,
              .key = part(opts.title_name, opts.key, 1)},
             location);
  if (!subtitle.empty())
    frame.text(subtitle, opts.x + opts.title_x, opts.y + opts.subtitle_y,
               opts.w - 2 * opts.title_x, opts.subtitle_h, opts.subtitle_size,
               {.muted = true, .key = part(opts.title_name, opts.key, 2)},
               location);
  return {opts.x + opts.w - opts.action_inset - opts.action_w,
          opts.y + opts.action_y, opts.action_w, opts.action_h};
}

struct SectionOptions {
  std::string name;
  std::optional<afterhours::Color> background; // theme surface when unset
  float radius = 12;
  float title_x = 20, title_y = 14, title_h = 30, title_size = 25;
  std::string title_name;
  std::optional<int> key;
};

// A panel with its heading inside it. Returns the rect below the heading.
inline Rect section(ScreenFrame &frame, Rect rect, const std::string &title,
                    const SectionOptions &opts = {},
                    std::source_location location =
                        std::source_location::current()) {
  afterhours::ui::imm::div(
      *frame.context,
      afterhours::ui::imm::mk(frame.root.ent(),
                              part(opts.name, opts.key, 0),
                              location),
      frame.layout(rect.x, rect.y, rect.w, rect.h)
          .with_custom_background(opts.background.value_or(frame.theme.surface))
          .with_corner_radius(opts.radius * frame.s)
          .with_debug_name(opts.name));
  if (!title.empty())
    frame.text(title, rect.x + opts.title_x, rect.y + opts.title_y,
               rect.w - 2 * opts.title_x, opts.title_h, opts.title_size,
               {.name = opts.title_name, .key = part(opts.name, opts.key, 1)},
               location);
  const float used = title.empty() ? 0 : opts.title_y + opts.title_h;
  return {rect.x, rect.y + used, rect.w, rect.h - used};
}

// Rects for a specimen grid, in reading order. Pitch rather than gap,
// because that's how screens think about it and how their baselines were
// captured.
inline std::vector<Rect> grid(float x, float y, int columns, int count,
                              float card_w, float card_h, float pitch_x,
                              float pitch_y = 0) {
  std::vector<Rect> rects;
  rects.reserve(static_cast<size_t>(count));
  for (int i = 0; i < count; ++i)
    rects.push_back({x + static_cast<float>(i % columns) * pitch_x,
                     y + static_cast<float>(i / columns) *
                             (pitch_y > 0 ? pitch_y : card_h),
                     card_w, card_h});
  return rects;
}

struct CardOptions {
  std::string name;
  std::optional<afterhours::Color> background;
  float radius = 10;
  float title_x = 16, title_y = 8, title_h = 30, title_size = 25;
  std::optional<int> key;
};

inline Rect card(ScreenFrame &frame, Rect rect, const std::string &title,
                 const CardOptions &opts = {},
                 std::source_location location =
                     std::source_location::current()) {
  afterhours::ui::imm::div(
      *frame.context,
      afterhours::ui::imm::mk(frame.root.ent(),
                              part(opts.name, opts.key, 0),
                              location),
      frame.layout(rect.x, rect.y, rect.w, rect.h)
          .with_custom_background(opts.background.value_or(frame.theme.surface))
          .with_corner_radius(opts.radius * frame.s)
          .with_debug_name(opts.name));
  if (!title.empty())
    frame.text(title, rect.x + opts.title_x, rect.y + opts.title_y,
               rect.w - 2 * opts.title_x, opts.title_h, opts.title_size,
               {.key = part(opts.name, opts.key, 1)},
               location);
  return rect;
}

struct ReadoutOptions {
  float row_h = 24, size = 17, label_w = 160;
  // Debug names come from here plus the row index, so e2e can address a
  // readout without the screen numbering them.
  std::string name_prefix;
  std::optional<int> key;
};

// Key/value lines. A row with an empty key is one muted sentence, which
// is what half the readouts in the tree actually are.
inline void readouts(
    ScreenFrame &frame, float x, float y, float w,
    std::span<const std::pair<std::string, std::string>> rows,
    const ReadoutOptions &opts = {},
    std::source_location location = std::source_location::current()) {
  for (size_t i = 0; i < rows.size(); ++i) {
    const float row_y = y + static_cast<float>(i) * opts.row_h;
    const std::string name =
        opts.name_prefix.empty()
            ? ""
            : opts.name_prefix + "_" + std::to_string(i);
    const int key = opts.key.value_or(0) + static_cast<int>(i) * 2;
    if (rows[i].first.empty()) {
      frame.text(rows[i].second, x, row_y, w, opts.row_h, opts.size,
                 {.name = name, .muted = true, .key = key}, location);
      continue;
    }
    frame.text(rows[i].first, x, row_y, opts.label_w, opts.row_h, opts.size,
               {.muted = true, .key = key}, location);
    frame.text(rows[i].second, x + opts.label_w, row_y, w - opts.label_w,
               opts.row_h, opts.size, {.name = name, .key = key + 1},
               location);
  }
}

// The muted line under the specimens that says what the screen is doing.
inline void status(ScreenFrame &frame, const std::string &text, float x,
                   float y, float w, const std::string &name = "",
                   float size = 17, std::optional<int> key = {},
                   std::source_location location =
                       std::source_location::current()) {
  frame.text(text, x, y, w, size * 1.5f, size,
             {.name = name, .muted = true, .key = key}, location);
}

} // namespace lab
