#pragma once

#include "../../external.h"
#include "../../input_mapping.h"
#include "../ExampleScreenRegistry.h"
#include <afterhours/ah.h>
#include <afterhours/src/image.h>
#include <afterhours/src/plugins/files.h>
#include <algorithm>
#include <array>
#include <string>
#include <cctype>
#include <cmath>
#include <vector>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

struct GuessWhoLab : ScreenSystem<UIContext<InputAction>> {
  static constexpr int kCols = 8;
  static constexpr int kRows = 3;
  static constexpr int kCount = kCols * kRows;

  struct Face {
    const char *name;
    int hair;
    int eyes;
    bool glasses;
    bool hat;
  };

  static const Face &face(int index) {
    static const Face faces[kCount] = {
        {"Ada", 0, 1, true, false},   {"Bram", 1, 0, false, true},
        {"Cleo", 2, 1, false, false}, {"Dov", 0, 0, true, true},
        {"Esme", 1, 1, false, false}, {"Finn", 2, 0, true, false},
        {"Gil", 0, 1, false, true},   {"Hana", 1, 0, true, false},
        {"Ivo", 2, 1, true, true},    {"Juno", 0, 0, false, false},
        {"Kit", 1, 1, true, true},    {"Lior", 2, 0, false, true},
        {"Mira", 0, 1, false, false}, {"Nils", 1, 0, true, false},
        {"Oona", 2, 1, true, false},  {"Pax", 0, 0, false, true},
        {"Quin", 1, 1, false, true},  {"Rune", 2, 0, true, true},
        {"Sena", 0, 1, true, false},  {"Tao", 1, 0, false, false},
        {"Uma", 2, 1, false, true},   {"Vero", 0, 0, true, false},
        {"Wren", 1, 1, true, false},  {"Yuki", 2, 0, false, true},
    };
    return faces[index];
  }

  const std::vector<std::string> attributes{
      "wear glasses?", "wear a hat?",      "have dark hair?",
      "have fair hair?", "have red hair?", "have blue eyes?"};
  const std::vector<std::string> answers{"Yes", "No"};
  const std::vector<std::string> notes{"Not sure", "Maybe", "No",
                                       "This one!"};

  size_t attribute_index = 0;
  size_t answer_index = 0;
  size_t note_index[kCount]{};
  bool down[kCount]{};
  int asked = 0;
  bool loaded = false;
  raylib::Texture2D portrait_texture{};
  std::string feedback = "A little question. A big clue.";

  ComponentConfig box(float scale, float x, float y, float width,
                      float height) const {
    return ComponentConfig{}
        .with_size({pixels(width * scale), pixels(height * scale)})
        .with_absolute_position(pixels(x * scale), pixels(y * scale))
        .with_background(Theme::Usage::None).with_corner_radius(0).with_skip_grid_snap(true);
  }

  static bool matches(const Face &candidate, size_t attribute) {
    switch (attribute) {
    case 0:
      return candidate.glasses;
    case 1:
      return candidate.hat;
    case 2:
      return candidate.hair == 0;
    case 3:
      return candidate.hair == 1;
    case 4:
      return candidate.hair == 2;
    default:
      return candidate.eyes == 1;
    }
  }

  int faces_left() const {
    int count = 0;
    for (bool eliminated : down)
      count += eliminated ? 0 : 1;
    return count;
  }

  void ask_question() {
    const bool desired = answer_index == 0;
    for (int index = 0; index < kCount; ++index)
      if (matches(face(index), attribute_index) != desired)
        down[index] = true;
    ++asked;
    const int left = faces_left();
    feedback = fmt::format("Question {}: {}! {} possible {} left.", asked,
                           answers[answer_index], left,
                           left == 1 ? "person" : "people");
  }

  void reset() {
    for (int index = 0; index < kCount; ++index) {
      down[index] = false;
      note_index[index] = 0;
    }
    attribute_index = 0;
    answer_index = 0;
    asked = 0;
    feedback = "A little question. A big clue.";
  }

  static void draw_background(RectangleType r, float) {
    afterhours::draw_rectangle(r, {167, 210, 235, 255});
    // The mock's radial highlight, as stacked translucent ellipses.
    for (int i = 8; i > 0; --i)
      afterhours::draw_ellipse(static_cast<int>(r.x + r.width / 2),
                               static_cast<int>(r.y + r.height * .3f),
                               r.width * .11f * i, r.height * .13f * i,
                               {211, 237, 251, 34});
  }

  static void draw_board(RectangleType r, float scale) {
    afterhours::draw_rectangle_rounded({r.x, r.y + 10 * scale, r.width, r.height},
                                       19 * scale / (r.height / 2), 16, {8, 73, 120, 255},
                                       RoundedCorners().all_round());
    afterhours::draw_rectangle_rounded(r, 19 * scale / (r.height / 2), 16,
                                       {34, 120, 184, 255}, RoundedCorners().all_round());
    const RectangleType inner{r.x + 7 * scale, r.y + 7 * scale, r.width - 14 * scale,
                              r.height - 14 * scale};
    // Vertical gradient in bands, narrowed at the corners so it stays
    // inside the tray's radius.
    const int bands = 28;
    for (int i = 0; i < bands; ++i) {
      const float t = i / static_cast<float>(bands - 1);
      const float y = inner.y + inner.height * i / bands;
      const float edge = std::min(y - inner.y, inner.y + inner.height - y);
      const float radius = 12 * scale;
      const float inset = edge < radius
          ? radius - std::sqrt(std::max(0.f, radius * radius - (radius - edge) * (radius - edge)))
          : 0;
      afterhours::draw_rectangle(
          {inner.x + inset, y, inner.width - 2 * inset, inner.height / bands + 1},
          {static_cast<unsigned char>(40 + (18 - 40) * t),
           static_cast<unsigned char>(122 + (98 - 122) * t),
           static_cast<unsigned char>(192 + (169 - 192) * t), 255});
    }
    afterhours::draw_rectangle({r.x + 19 * scale, r.y, r.width - 38 * scale, 7 * scale},
                               {81, 158, 222, 255});
    afterhours::draw_rectangle({r.x + 19 * scale, r.y + r.height - 7 * scale,
                                r.width - 38 * scale, 7 * scale}, {9, 76, 134, 255});
  }

  // A flipped card keeps its hit rect but paints squashed against the bottom
  // of its slot, which is what the mock's rotateX(64deg) projects to.
  static RectangleType flip_rect(RectangleType r, bool eliminated) {
    if (!eliminated) return r;
    const float h = r.height * .438f;
    return {r.x + r.width * .04f, r.y + r.height - h, r.width * .92f, h};
  }
  static void draw_portrait_panel(RectangleType full, bool eliminated,
                                  float scale, bool candidate, bool hot = false) {
    const RectangleType r = flip_rect(full, eliminated);
    const unsigned char alpha = eliminated ? 107 : 255;
    afterhours::draw_rectangle_rounded({r.x, r.y + 3 * scale, r.width, r.height}, .1f, 8,
                                       {6, 47, 97, alpha}, RoundedCorners().all_round());
    afterhours::draw_rectangle_rounded(
        r, .1f, 8,
        hot ? afterhours::Color{255, 241, 165, alpha}
        : candidate ? afterhours::Color{255, 255, 255, alpha}
                    : afterhours::Color{248, 208, 86, alpha},
        RoundedCorners().all_round());
    const RectangleType inner{r.x + 4 * scale, r.y + 4 * scale, r.width - 8 * scale,
                              r.height - 9 * scale};
    afterhours::draw_rectangle_gradient_v(inner, {255, 247, 219, alpha},
                                          {255, 253, 244, alpha});
    afterhours::draw_rectangle({r.x + 6 * scale, r.y + r.height - 5 * scale,
                                r.width - 12 * scale, 5 * scale}, {229, 172, 34, alpha});
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    const float scale =
        std::min(context.screen_width / 1280.f, context.screen_height / 720.f);
    const afterhours::Color navy{18, 63, 113, 255};
    const afterhours::Color white{255, 255, 255, 255};
    Theme theme;
    theme.font = navy;
    theme.darkfont = white;
    theme.font_muted = afterhours::Color{54, 95, 130, 255};
    theme.background = afterhours::Color{167, 210, 235, 255};
    theme.surface = afterhours::Color{255, 255, 255, 255};
    theme.primary = afterhours::Color{236, 75, 70, 255};
    theme.secondary = afterhours::Color{7, 70, 121, 255};
    theme.accent = afterhours::Color{248, 208, 86, 255};
    theme.corner_radius = 6;
    theme.roundness = 0;
    theme.segments = 16;
    context.set_theme(theme);
    context.scaling_mode = ScalingMode::Proportional;
    UIStylingDefaults::get().set_default_font("Fredoka", pixels(16.f * scale));

    if (!loaded) {
      loaded = true;
      if (auto portrait_image = afterhours::load_image(
              afterhours::files::get_resource_path(
                  "images", "guess_who_lab/portraits.png")
                  .string())) {
        afterhours::color_contrast(*portrait_image, 10.f);
        portrait_texture =
            afterhours::texture_from_image(*portrait_image).release();
        afterhours::set_texture_filter(portrait_texture,
                                       raylib::TEXTURE_FILTER_BILINEAR);
      }
    }

    div(context, mk(entity, 1), ComponentConfig{}
        .with_size({pixels(context.screen_width), pixels(context.screen_height)})
        .with_custom_background(theme.background).with_corner_radius(0).with_debug_name("gw_canvas"));
    auto root =
        div(context, mk(entity),
            box(scale, 0.f, 0.f, 1280.f, 720.f)
                .with_absolute_position((context.screen_width - 1280 * scale) / 2,
                                        (context.screen_height - 720 * scale) / 2)
                .with_on_draw_bg([scale](RectangleType r) {
                  draw_background(r, scale);
                })
                .with_debug_name("gw_root"));

    auto text = [&](int id, const std::string &label, float x, float y,
                    float width, float height, float size,
                    afterhours::Color color,
                    TextAlignment alignment = TextAlignment::Left,
                    const std::string &font = "Fredoka", float spacing = 0) {
      return div(context, mk(root.ent(), id),
                 box(scale, x, y, width, height)
                     .with_label(label)
                     .with_font(font, pixels(size * scale))
                     .with_custom_text_color(color)
                     .with_alignment(alignment)
                     .with_text_inset(0.f, 0.f).with_letter_spacing(spacing * scale)
                     .with_ignore_pointer_events());
    };

    const auto pick = [&](int id, const auto &options, size_t &index, float x, float y,
                          float width, float height, float font_size,
                          afterhours::Color fill, afterhours::Color ink, const std::string &name,
                          bool chip = false) {
      auto result = dropdown(context, mk(root.ent(), id), options, index,
          box(scale, x, y, width, height).with_font("Fredoka", pixels(font_size * scale))
              .with_custom_background(fill).with_custom_text_color(ink).with_alignment(TextAlignment::Left)
              .with_dropdown_indicators("", "")
              .with_text_inset((chip ? 6 : 14) * scale, 0)
              .with_border(chip ? afterhours::Color{0,0,0,0} : afterhours::Color{176,207,225,255}, chip ? 0.f : 2 * scale)
              .with_corner_radius((chip ? 3 : 8) * scale).with_debug_name(name));
      const bool opened = result.ent().template get<HasDropdownState>().on;
      div(context, mk(root.ent(), 1000 + id), box(scale, x + width - 23, y + height / 2 - 4, 12, 8)
          .with_ignore_pointer_events().with_render_layer(2)
          .with_on_draw_fg([scale, ink, opened](RectangleType r) {
            const float y1 = opened ? r.y + r.height : r.y;
            const float y2 = opened ? r.y : r.y + r.height;
            afterhours::draw_line_ex({r.x, y1}, {r.x + r.width / 2, y2}, 1.5f * scale, ink);
            afterhours::draw_line_ex({r.x + r.width / 2, y2}, {r.x + r.width, y1}, 1.5f * scale, ink);
          }));
      return result;
    };
    div(context, mk(root.ent(), 2), box(scale, 44, 12, 265, 84)
        .with_ignore_pointer_events().with_debug_name("gw_logo"));
    // The mock's tilted Fredoka wordmark with its stacked shadows. The
    // flattened logo image lost the white half against a pale ground.
    const auto logo_line = [&](int id, const std::string &word, float y,
                               afterhours::Color color) {
      const std::array<std::pair<float, float>, 4> offsets{{
          {4, 5}, {2, 3}, {-2, -2}, {0, 0}}};
      const std::array<afterhours::Color, 4> inks{{
          {173, 52, 48, 255}, {255, 255, 255, 255}, {255, 255, 255, 255}, color}};
      for (int i = 0; i < 4; ++i)
        div(context, mk(root.ent(), id + i),
            box(scale, 44 + offsets[i].first, y + offsets[i].second, 265, 58)
                .with_label(word).with_font("FredokaMockBold", pixels(48 * scale))
                .with_letter_spacing(-2 * scale).with_custom_text_color(inks[i])
                .with_alignment(TextAlignment::Left).with_text_inset(0, 0)
                .with_rotation(-4).with_ignore_pointer_events());
    };
    logo_line(3, "WHO'S", 10, {232, 62, 63, 255});
    logo_line(7, "WHO?", 51, {248, 251, 254, 255});
    div(context, mk(root.ent(), 25), box(scale, 379, 35, 10, 10)
        .with_custom_background({230, 62, 62, 255}).with_corner_radius(5 * scale)
        .with_ignore_pointer_events());
    text(4, "YOUR TURN", 397, 29, 300, 21, 17, navy, TextAlignment::Left, "FredokaMockBold", 1.5f);
    text(6, "Find the mystery person", 379, 56, 400, 20, 16,
         {54, 95, 130, 255});
    if (button(context, mk(root.ent()), box(scale, 1084, 31, 152, 42)
            .with_label("New game").with_font("Fredoka", pixels(17 * scale))
            .with_custom_background({255, 255, 255, 102}).with_border(white, 2 * scale)
            .with_corner_radius(21 * scale).with_custom_text_color({25, 68, 106, 255})
            .with_alignment(TextAlignment::Center).with_text_inset(0, 0)
            .with_text_offset(-10 * scale, 0)
            .with_on_draw_fg([scale, navy](RectangleType r) {
              const float cx = r.x + 128 * scale, cy = r.y + r.height / 2;
              afterhours::draw_ring_segment(cx, cy, 5 * scale, 7 * scale, -55, 245, 18, navy);
              afterhours::draw_line_ex({cx + 2 * scale, cy - 7 * scale}, {cx + 8 * scale, cy - 7 * scale}, 2 * scale, navy);
              afterhours::draw_line_ex({cx + 8 * scale, cy - 7 * scale}, {cx + 7 * scale, cy - 1 * scale}, 2 * scale, navy);
            })
            .with_debug_name("gw_reset")))
      reset();

    div(context, mk(root.ent()), box(scale, 40, 105, 1200, 74)
        .with_custom_background({255, 255, 255, 153}).with_corner_radius(14 * scale)
        .with_hard_shadow(0, 2 * scale, {133, 179, 209, 255})
        .with_debug_name("gw_question"));
    text(11, "DOES YOUR PERSON", 60, 132, 190, 20, 17, navy);
    pick(12, attributes, attribute_index, 266, 121, 245, 42, 19, white, {20, 62, 104, 255}, "gw_trait");
    pick(13, answers, answer_index, 527, 121, 92, 42, 19, white, {20, 62, 104, 255}, "gw_answer");
    if (button(context, mk(root.ent()), box(scale, 635, 120, 190, 44)
            .with_label("Ask question").with_font("Fredoka", pixels(18 * scale))
            .with_custom_background({236, 75, 70, 255}).with_custom_text_color(white)
            .with_alignment(TextAlignment::Center).with_text_inset(0, 0)
            .with_text_offset(-10 * scale, 0).with_corner_radius(9 * scale)
            .with_on_draw_fg([scale](RectangleType r) {
              afterhours::draw_rectangle({r.x + 9 * scale, r.y + r.height - 4 * scale,
                                          r.width - 18 * scale, 4 * scale}, {181, 44, 49, 255});
              const afterhours::Color white{255, 255, 255, 255};
              const float x = r.x + 168 * scale, cy = r.y + r.height / 2;
              afterhours::draw_line_ex({x - 12 * scale, cy}, {x, cy}, 2 * scale, white);
              afterhours::draw_line_ex({x - 6 * scale, cy - 6 * scale}, {x, cy}, 2 * scale, white);
              afterhours::draw_line_ex({x, cy}, {x - 6 * scale, cy + 6 * scale}, 2 * scale, white);
            })
            .with_debug_name("gw_ask")))
      ask_question();
    text(15, fmt::format("{} faces left", faces_left()), 1040, 131, 180, 22, 18, navy,
         TextAlignment::Right, "FredokaMockBold");
    div(context, mk(root.ent()), box(scale, 40, 192, 1200, 461)
        .with_on_draw_bg([scale](RectangleType r) { draw_board(r, scale); }).with_debug_name("gw_board"));

    for (int index = 0; index < kCount; ++index) {
      const int row = index / kCols;
      const int col = index % kCols;
      const float card_w = (1142.f - 7 * 17.f) / 8.f;
      const float x = 69.f + static_cast<float>(col) * (card_w + 17.f);
      const float y = 217.f + static_cast<float>(row) * 142.f;
      const bool eliminated = down[index];
      const bool candidate = note_index[index] == 3;
      div(context, mk(root.ent(), 90 + index), box(scale, x, y, card_w, 128)
          .with_custom_background({14, 78, 134, 255}).with_corner_radius(7 * scale)
          .with_ignore_pointer_events());
      const auto face_button =
          button(context, mk(root.ent(), 100 + index),
                 box(scale, x, y, card_w, 105.f)
                     .with_click_activation(ClickActivationMode::Release)
                     .with_accessible_name(std::string(eliminated ? "Restore " : "Eliminate ") +
                                           face(index).name)
                     .with_debug_name("gw_face_" + std::to_string(index)));
      const bool hot = context.was_hot(face_button.ent().id);
      face_button.ent().addComponentIfMissing<HasOnDraw>().bg =
          [eliminated, candidate, scale, hot](RectangleType r) {
            draw_portrait_panel(r, eliminated, scale, candidate, hot);
          };

      const float source_x = static_cast<float>(col) * 256.f;
      const float source_y = static_cast<float>(row) * 168.f;
      div(context, mk(root.ent(), 200 + index),
          box(scale, x, y, card_w, 105.f)
              .with_on_draw_fg([texture = portrait_texture, source_x, source_y,
                                eliminated, scale](RectangleType r) {
                const RectangleType card = flip_rect(r, eliminated);
                const float name_h = eliminated ? 9 * scale : 20 * scale;
                afterhours::draw_texture_pro(
                    texture, {source_x, source_y, 256.f, 168.f},
                    {card.x + 4 * scale, card.y, card.width - 8 * scale,
                     card.height - name_h},
                    {0.f, 0.f}, 0.f,
                    eliminated ? raylib::Color{255, 255, 255, 107} : raylib::WHITE);
              })
              .with_ignore_pointer_events());
      div(context, mk(root.ent(), 300 + index),
          box(scale, x + (eliminated ? card_w * .04f + 4 : 4.f),
              y + (eliminated ? 96.f : 85.f),
              (eliminated ? card_w * .92f : card_w) - 8.f, eliminated ? 9.f : 20.f)
              .with_custom_background(
                  eliminated ? afterhours::Color{255, 247, 220, 107}
                             : afterhours::Color{255, 247, 220, 255})
              .with_ignore_pointer_events());
      std::string upper = face(index).name;
      for (char &ch : upper) ch = static_cast<char>(std::toupper(ch));
      text(400 + index, upper, x + 4.f, y + (eliminated ? 93.f : 86.f), card_w - 8.f,
           eliminated ? 13.f : 20.f, eliminated ? 11.f : 14.f,
           eliminated ? afterhours::Color{36, 46, 55, 160}
                      : afterhours::Color{36, 46, 55, 255},
           TextAlignment::Center, "Fredoka", .7f);
      if (face_button) {
        down[index] = !down[index];
        feedback = down[index] ? std::string(face(index).name) + " flipped down"
                               : std::string(face(index).name) + " restored";
      }

      pick(500 + index, notes, note_index[index], x, y + 109, card_w, 22, 11,
           {7, 70, 121, 255}, {212, 233, 246, 255}, "gw_note_" + std::to_string(index), true);
    }

    text(701, feedback, 48, 679, 700, 20, 16, {54, 95, 130, 255});
    text(700, "Click a face to flip it down.", 882, 679, 350, 20, 16,
         {54, 95, 130, 255}, TextAlignment::Right);
  }
};

REGISTER_EXAMPLE_SCREEN(guess_who_lab, "Stress Tests",
                        "26 dropdowns playing guess who, with drawn faces",
                        GuessWhoLab)
