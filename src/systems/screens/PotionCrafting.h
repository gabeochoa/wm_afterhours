#pragma once

#include "../../external.h"
#include "../../input_mapping.h"
#include "../../theme_presets.h"
#include "../ExampleScreenRegistry.h"
#include <afterhours/ah.h>
#include <afterhours/src/plugins/files.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <initializer_list>
#include <string>
#include <vector>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

struct PotionCraftingScreen : ScreenSystem<UIContext<InputAction>> {
  struct Ingredient {
    const char *name;
    const char *art;
    int count;
    const char *note;
  };
  struct Recipe {
    const char *name;
    const char *effect;
    const char *description;
    const char *art;
    std::array<std::pair<size_t, int>, 2> required;
    int seconds;
  };
  std::array<Ingredient, 6> ingredients{{
      {"Moonpetal", "moonpetal", 5,
       "Moonpetal restores balance. Gather it under a clear night sky."},
      {"Fire Root", "fire_root", 3,
       "Fire Root warms the mixture. Handle its glowing roots with care."},
      {"Sea Salt", "sea_salt", 12,
       "Sea Salt steadies the mixture. Add Star Dust only after the water "
       "turns clear."},
      {"Honey Dew", "honey_dew", 8,
       "Honey Dew softens bitter remedies. One drop goes a long way."},
      {"Shadow Moss", "shadow_moss", 2,
       "Shadow Moss binds volatile mixtures. Keep the jar away from sunlight."},
      {"Star Dust", "star_dust", 1,
       "Star Dust awakens the final brew. Sprinkle gently and stir clockwise."},
  }};
  const std::array<Recipe, 4> recipes{{
      {"Healing Potion",
       "Restores 50 HP",
       "A little comfort for a weary traveler.",
       "healing",
       {{{0, 2}, {3, 1}}},
       30},
      {"Mana Elixir",
       "Restores 30 MP",
       "The remedy for an exhausted mind.",
       "mana",
       {{{2, 3}, {5, 1}}},
       45},
      {"Fire Bomb",
       "Deals 25 fire damage",
       "A spark best kept safely in its bottle.",
       "fire",
       {{{1, 2}, {4, 1}}},
       60},
      {"Antidote",
       "Cures poison",
       "A fresh start, one careful drop at a time.",
       "antidote",
       {{{0, 1}, {2, 2}}},
       20},
  }};
  size_t selected_recipe = 1;
  size_t selected_tab = 0;
  int selected_ingredient = -1;
  int potions_brewed = 47;
  float brew_progress = 0;
  std::string last_brew;
  std::string message;
  std::array<raylib::Texture2D, 10> art{};
  bool art_loaded = false;

  // The mock's own palette, named once. Static so the draw helpers below
  // can reach it without an instance. The glow keeps its hue at zero
  // alpha, because a gradient into transparent black darkens as it fades
  // and CSS, which interpolates premultiplied, doesn't.
  static constexpr afterhours::Color paper_center{240, 228, 187, 255};
  static constexpr afterhours::Color paper_edge{201, 183, 141, 255};
  static constexpr afterhours::Color ruled{190, 171, 128, 85};
  static constexpr afterhours::Color ink{77, 67, 45, 255};
  static constexpr afterhours::Color sub_ink{136, 119, 81, 255};
  static constexpr afterhours::Color header_rule{140, 119, 77, 255};
  static constexpr afterhours::Color nav_rule{170, 151, 110, 255};
  static constexpr afterhours::Color tab_active{210, 191, 144, 255};
  static constexpr afterhours::Color tab_bar{107, 96, 58, 255};
  static constexpr afterhours::Color tab_ink{67, 52, 30, 255};
  static constexpr afterhours::Color tab_muted{121, 103, 67, 255};
  static constexpr afterhours::Color gold_fill{231, 217, 173, 255};
  static constexpr afterhours::Color gold_border{143, 121, 77, 255};
  static constexpr afterhours::Color book_rule{161, 139, 97, 255};
  static constexpr afterhours::Color brew_rule{189, 166, 117, 255};
  static constexpr afterhours::Color brew_glow{255, 244, 217, 85};
  static constexpr afterhours::Color brew_glow_clear{255, 244, 217, 0};
  static constexpr afterhours::Color recipe_active{234, 219, 178, 255};
  static constexpr afterhours::Color recipe_border{140, 119, 77, 255};
  static constexpr afterhours::Color recipe_shadow{192, 170, 119, 255};
  static constexpr afterhours::Color recipe_muted{128, 112, 77, 255};
  static constexpr afterhours::Color booknote_ink{145, 128, 91, 255};
  static constexpr afterhours::Color circle_ink{116, 101, 66, 41};
  static constexpr afterhours::Color hero_shadow{108, 97, 76, 68};
  static constexpr afterhours::Color shelf_dark{141, 114, 76, 255};
  static constexpr afterhours::Color shelf_light{155, 128, 88, 255};
  static constexpr afterhours::Color shelf_top{175, 151, 107, 255};
  static constexpr afterhours::Color shelf_bottom{102, 84, 58, 255};
  static constexpr afterhours::Color shelf_shadow{113, 91, 49, 13};
  static constexpr afterhours::Color progress_track{187, 170, 128, 255};
  static constexpr afterhours::Color progress_border{139, 128, 90, 255};
  static constexpr afterhours::Color progress_fill{118, 129, 77, 255};
  static constexpr afterhours::Color available_ink{106, 121, 70, 255};
  static constexpr afterhours::Color unavailable_ink{151, 62, 38, 255};
  static constexpr afterhours::Color brew_fill{119, 116, 72, 255};
  static constexpr afterhours::Color brew_faded{133, 129, 100, 255};
  static constexpr afterhours::Color brew_border{81, 75, 50, 255};
  static constexpr afterhours::Color brew_inset{160, 155, 104, 255};
  static constexpr afterhours::Color brew_shadow{152, 132, 89, 255};
  static constexpr afterhours::Color brew_text{237, 223, 182, 255};
  static constexpr afterhours::Color brew_hover{237, 223, 182, 32};
  static constexpr afterhours::Color brewtime_ink{131, 112, 76, 255};
  static constexpr afterhours::Color tile_fill{232, 217, 175, 255};
  static constexpr afterhours::Color tile_border{165, 141, 95, 255};
  static constexpr afterhours::Color tile_ink{102, 81, 55, 255};
  static constexpr afterhours::Color tile_active{249, 236, 199, 255};
  static constexpr afterhours::Color tile_active_border{82, 73, 43, 255};
  static constexpr afterhours::Color note_ink{131, 113, 75, 255};
  static constexpr afterhours::Color footer_rule{158, 135, 91, 255};
  static constexpr afterhours::Color footer_ink{124, 105, 70, 255};
  static constexpr afterhours::Color focus_accent{109, 82, 39, 255};
  static constexpr afterhours::Color clear{0, 0, 0, 0};

  bool can_brew(const Recipe &recipe) const {
    for (auto [index, count] : recipe.required)
      if (ingredients[index].count < count)
        return false;
    return true;
  }

  static afterhours::Color blend(afterhours::Color a, afterhours::Color b,
                                 float t) {
    const auto channel = [t](unsigned char from, unsigned char to) {
      return static_cast<unsigned char>(std::lround(
          static_cast<float>(from) +
          (static_cast<float>(to) - static_cast<float>(from)) * t));
    };
    return {channel(a.r, b.r), channel(a.g, b.g), channel(a.b, b.b),
            channel(a.a, b.a)};
  }

  // The mock's vignette is an ellipse that reaches the corners, so a
  // circle gradient would either leave the sides light or the top dark.
  // Concentric ellipses keep the shape, and 48 steps put each band under
  // a channel step. The ruled lines sit over it at the mock's 33% alpha;
  // the old version got lighter toward the bottom with alpha-8 lines,
  // which is why the render looked like flat cream.
  static void draw_paper(RectangleType r, float s) {
    afterhours::draw_rectangle(r, paper_edge);
    const int cx = static_cast<int>(std::lround(r.x + r.width * .5f));
    const int cy = static_cast<int>(std::lround(r.y + r.height * .5f));
    for (int i = 48; i >= 1; --i) {
      const float t = static_cast<float>(i) / 48.f;
      afterhours::draw_ellipse(cx, cy, r.width * .7071f * t,
                               r.height * .7071f * t,
                               blend(paper_center, paper_edge, t));
    }
    for (float y = 0; y < r.height; y += 4.f * s)
      afterhours::draw_rectangle({r.x, r.y + y, r.width, s}, ruled);
  }

  static void cubic(std::vector<Vector2Type> &points, Vector2Type a,
                    Vector2Type b, Vector2Type c, Vector2Type d) {
    for (int i = 1; i <= 12; ++i) {
      const float t = static_cast<float>(i) / 12.f;
      const float v = 1.f - t;
      points.push_back(
          {v * v * v * a.x + 3.f * v * v * t * b.x + 3.f * v * t * t * c.x +
               t * t * t * d.x,
           v * v * v * a.y + 3.f * v * v * t * b.y + 3.f * v * t * t * c.y +
               t * t * t * d.y});
    }
  }

  // The alembic glyph isn't in the font atlas, so this strokes the mock's
  // own potion() curves in their 200x200 viewBox, the way ShopInterface
  // fills them. One ink colour and no fill, since the mark is a glyph.
  static void draw_flask_mark(RectangleType r) {
    const float u = std::min(r.width, r.height) / 200.f;
    const auto at = [r, u](float x, float y) {
      return Vector2Type{r.x + x * u, r.y + y * u};
    };
    std::vector<Vector2Type> glass{at(83, 47), at(117, 47), at(117, 74)};
    cubic(glass, at(117, 74), at(117, 84), at(165, 116), at(165, 148));
    cubic(glass, at(165, 148), at(165, 173), at(143, 186), at(100, 186));
    cubic(glass, at(100, 186), at(57, 186), at(35, 173), at(35, 148));
    cubic(glass, at(35, 148), at(35, 116), at(83, 84), at(83, 74));
    const float stroke = std::max(1.2f, 6.f * u);
    // From the second point, so the neck doesn't get a lid under the cork.
    for (size_t i = 1; i < glass.size(); ++i)
      afterhours::draw_line_ex(glass[i], glass[(i + 1) % glass.size()],
                               stroke, ink);
    std::vector<Vector2Type> surface{at(49, 131)};
    cubic(surface, at(49, 131), at(83, 138), at(117, 138), at(151, 131));
    for (size_t i = 0; i + 1 < surface.size(); ++i)
      afterhours::draw_line_ex(surface[i], surface[i + 1], stroke * .7f,
                               ink);
    afterhours::draw_circle_v(at(117, 123), 6.f * u, ink);
    afterhours::draw_circle_v(at(95, 105), 3.5f * u, ink);
    const RectangleType cork{r.x + 78.f * u, r.y + 16.f * u, 45.f * u,
                             22.f * u};
    afterhours::draw_rectangle_outline(cork, ink, std::max(1.f, 5.f * u));
  }

  // The alchemy circle at its SVG coordinates and 16% opacity: two outer
  // circles, the two triangles as the mock writes them, and the inner
  // circle. Rings rather than circle outlines, because the stroke has to
  // scale with the screen.
  static void draw_alchemy_circle(RectangleType r) {
    const float u = r.width / 200.f;
    const auto at = [r, u](float x, float y) {
      return Vector2Type{r.x + x * u, r.y + y * u};
    };
    const Vector2Type center = at(100, 100);
    for (float radius : {92.f, 81.f, 46.f})
      afterhours::draw_ring(center.x, center.y, (radius - .5f) * u,
                            (radius + .5f) * u, 96, circle_ink);
    const std::array<std::array<Vector2Type, 3>, 2> triangles{{
        {{at(100, 16), at(174, 144), at(26, 144)}},
        {{at(100, 183), at(74, 56), at(26, 56)}},
    }};
    for (const auto &triangle : triangles)
      for (size_t i = 0; i < triangle.size(); ++i)
        afterhours::draw_line_ex(triangle[i],
                                 triangle[(i + 1) % triangle.size()],
                                 std::max(1.f, u), circle_ink);
  }

  // A 380x17 shelf: stripes on a 6px pitch tilted the mock's 2 degrees
  // between a light top edge and a dark bottom one, over four stacked
  // rects for the soft shadow. The scissor keeps the tilt inside it.
  static void draw_shelf(RectangleType r, float s) {
    for (int i = 4; i >= 1; --i) {
      const float spread = static_cast<float>(i) * 1.5f * s;
      afterhours::draw_rectangle({r.x - spread, r.y + 7.f * s - spread,
                                  r.width + spread * 2.f,
                                  r.height + spread * 2.f},
                                 shelf_shadow);
    }
    const RectangleType inner{r.x, r.y + 4.f * s, r.width,
                              r.height - 8.f * s};
    afterhours::draw_rectangle(inner, shelf_dark);
    afterhours::begin_scissor_mode(static_cast<int>(inner.x),
                                   static_cast<int>(inner.y),
                                   static_cast<int>(inner.width),
                                   static_cast<int>(inner.height));
    const float tilt = r.width * .0349f;
    for (float y = inner.y - tilt - 6.f * s; y < inner.y + inner.height + tilt;
         y += 6.f * s) {
      const Vector2Type stripe[4] = {{r.x, y + 3.f * s + tilt},
                                     {r.x + r.width, y + 3.f * s},
                                     {r.x + r.width, y + 6.f * s},
                                     {r.x, y + 6.f * s + tilt}};
      afterhours::draw_quad(stripe, shelf_light);
    }
    afterhours::end_scissor_mode();
    afterhours::draw_rectangle({r.x, r.y, r.width, 4.f * s}, shelf_top);
    afterhours::draw_rectangle(
        {r.x, r.y + r.height - 4.f * s, r.width, 4.f * s}, shelf_bottom);
  }

  // Olive-grey with a 2px border, an inset line and a 2/3 offset shadow.
  // Missing stock only fades the fill, so the button still answers with
  // the reason instead of going silent.
  static void draw_brew_button(RectangleType r, float s, bool ready) {
    afterhours::draw_rectangle({r.x + 2.f * s, r.y + 3.f * s, r.width,
                                r.height},
                               brew_shadow);
    afterhours::draw_rectangle(r, brew_border);
    const RectangleType inner{r.x + 2.f * s, r.y + 2.f * s,
                              r.width - 4.f * s, r.height - 4.f * s};
    afterhours::draw_rectangle(inner, ready ? brew_fill : brew_faded);
    afterhours::draw_rectangle_outline(inner, brew_inset, 2.f * s);
  }

  // The field note's four-pointed star, outlined the way the glyph is.
  static void draw_star(RectangleType r, float s) {
    const float cx = r.x + r.width * .5f;
    const float cy = r.y + r.height * .5f;
    const float waist_x = r.width * .13f;
    const float waist_y = r.height * .13f;
    const std::array<Vector2Type, 8> points{{
        {cx, r.y},
        {cx + waist_x, cy - waist_y},
        {r.x + r.width, cy},
        {cx + waist_x, cy + waist_y},
        {cx, r.y + r.height},
        {cx - waist_x, cy + waist_y},
        {r.x, cy},
        {cx - waist_x, cy - waist_y},
    }};
    for (size_t i = 0; i < points.size(); ++i)
      afterhours::draw_line_ex(points[i], points[(i + 1) % points.size()],
                               std::max(1.f, 1.2f * s), ink);
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    if (!art_loaded) {
      for (size_t i = 0; i < art.size(); ++i) {
        const auto name = i < recipes.size()
                              ? recipes[i].art
                              : ingredients[i - recipes.size()].art;
        art[i] = afterhours::load_texture(
            afterhours::files::get_resource_path(
                "images", std::string("potion_crafting/") + name + ".png")
                .string()
                .c_str());
      }
      art_loaded = true;
    }
    const float scale = std::min(context.screen_width / 1280.f, context.screen_height / 720.f);
    const float left = (context.screen_width / scale - 1280) / 2;
    const float top = (context.screen_height / scale - 720) / 2;
    // CSS letter-spacing, given that the renderer already adds a pixel of
    // its own between glyphs. Passing the CSS number straight through
    // tracks every label a pixel per character too wide.
    const auto tracking = [scale](float css_px) {
      return css_px * scale - 1.f;
    };
    // A label's width in design pixels, measured the way the renderer
    // will draw it. The tabs size to their words and the footer gaps stay
    // the mock's 26px whatever the faces actually measure.
    const auto measured = [scale](const char *font, const std::string &value,
                                  float size, float spacing) {
      return measure_text_line(value, font, size * scale, spacing).x / scale;
    };
    context.scaling_mode = ScalingMode::Proportional;
    Theme theme;
    theme.font = ink;
    theme.font_muted = sub_ink;
    theme.background = paper_center;
    theme.surface = tile_fill;
    theme.primary = brew_fill;
    theme.accent = focus_accent;
    theme.corner_radius = 0;
    context.set_theme(theme);
    // Font sizes below run about 1.3x the mock's CSS for Garamond and
    // 1.25x for Archivo, which is what makes the rendered text the same
    // size rather than the nominal one. Text boxes are the CSS line
    // boxes, since a single line centres in its box.
    auto root = div(context, mk(entity), ComponentConfig{}
        .with_size({pixels(context.screen_width), pixels(context.screen_height)})
        .with_corner_radius(0).with_custom_background(paper_center).with_debug_name("potion_bg")
        .with_on_draw_bg([scale](RectangleType r) { draw_paper(r, scale); }));
    const auto box = [scale, left, top](float x, float y, float w, float h) {
      return ComponentConfig{}.with_size({pixels(w * scale), pixels(h * scale)})
          .with_absolute_position((left + x) * scale, (top + y) * scale)
          .with_corner_radius(0).with_background(Theme::Usage::None);
    };
    const int section = static_cast<int>(selected_tab) * 1000;
    const auto eid = [section](int id) { return id < 40 ? id : id + section; };
    const auto text = [&](int id, float x, float y, float w, float h, const std::string &value,
                          float size, afterhours::Color color, const std::string &name = "",
                          TextAlignment align = TextAlignment::Left,
                          const char *font = "Garamond", float spacing = 0.f,
                          float line_h = 0.f) {
      auto config = box(x, y, w, h).with_label(value)
          .with_font(font, pixels(size * scale)).with_custom_text_color(color)
          .with_letter_spacing(spacing)
          .with_text_overflow(TextOverflow::Wrap).with_alignment(align)
          .with_ignore_pointer_events().with_debug_name(name);
      if (line_h > 0.f) config.with_line_height(pixels(line_h * scale));
      return div(context, mk(root.ent(), eid(id)), config);
    };
    const auto line = [&](int id, float x, float y, float w, float h, afterhours::Color color) {
      div(context, mk(root.ent(), eid(id)), box(x, y, w, h).with_custom_background(color)
          .with_ignore_pointer_events());
    };
    // The PNGs are the mock's own SVGs at 400x400, so they draw whole
    // into the CSS SVG box and keep their transparent margins. Cropping
    // the bottle to its bounds and painting extra flowers over the herbs
    // is what made every piece of art the wrong apparent size.
    const auto picture = [&](int id, size_t index, float x, float y, float w,
                             float h, const std::string &name = "",
                             bool shadow = false) {
      const float fit = std::min(w, h);
      auto config = box(x + (w - fit) / 2, y + (h - fit) / 2, fit, fit)
                        .with_ignore_pointer_events()
                        .with_debug_name(name);
      if (shadow) config.with_image_tint(hero_shadow);
      sprite(context, mk(root.ent(), eid(id)), art[index],
             RectangleType{0, 0, 400, 400}, config);
    };
    // 24/36 padding, a 73px header and a 56px nav. The flask mark takes
    // the glyph's 45px plus its 19px margin, so the title starts at 100.
    div(context, mk(root.ent()), box(24, 26, 68, 68)
        .with_on_draw_fg([](RectangleType r) { draw_flask_mark(r); })
        .with_ignore_pointer_events());
    text(2, 100, 28, 400, 14, "THE ART OF ALCHEMY", 13, ink, "",
         TextAlignment::Left, "ArchivoMock", tracking(3.f));
    text(3, 100, 42, 600, 50, "Alchemist’s Workshop", 48, ink, "potion_title");
    // A drawn coin and the number, with the mock's 8/22 padding. The
    // circled dot isn't in the atlas either.
    div(context, mk(root.ent()), box(1112, 32, 132, 56)
        .with_custom_background(gold_fill).with_border(gold_border, scale)
        .with_ignore_pointer_events());
    div(context, mk(root.ent()), box(1130, 48, 24, 24)
        .with_on_draw_fg([](RectangleType r) {
          const Vector2Type center{r.x + r.width / 2, r.y + r.height / 2};
          afterhours::draw_ring(center.x, center.y, r.width * .38f,
                                r.width * .46f, 40, ink);
          afterhours::draw_circle_v(center, r.width * .19f, ink);
        })
        .with_ignore_pointer_events());
    text(8, 1142, 32, 80, 56, "2,450", 36, ink, "potion_gold", TextAlignment::Right);
    line(6, 36, 96, 1208, 1, header_rule);
    line(7, 36, 152, 1208, 1, nav_rule);
    const std::array<std::string, 3> tabs{"Recipes", "Inventory", "Journal"};
    float tab_x = 36;
    for (size_t i = 0; i < tabs.size(); ++i) {
      // Content width with 24px either side and a 7px gap, not three
      // fixed cells. The active bar is the mock's inset bottom shadow,
      // drawn on the button so the focus ring stays on top of it.
      const float width = measured("Garamond", tabs[i], 26, 1.f) + 48;
      const bool active = i == selected_tab;
      auto config = box(tab_x, 102, width, 45).with_label(tabs[i])
          .with_font("Garamond", pixels(26 * scale))
          .with_custom_text_color(active ? tab_ink : tab_muted)
          .with_alignment(TextAlignment::Center)
          .with_debug_name("potion_tab_" + std::to_string(i));
      if (active)
        config.with_custom_background(tab_active)
            .with_on_draw_fg([scale](RectangleType r) {
              afterhours::draw_rectangle(
                  {r.x, r.y + r.height - 3.f * scale, r.width, 3.f * scale},
                  tab_bar);
            });
      if (button(context, mk(root.ent(), 10 + static_cast<int>(i)), config)) selected_tab = i;
      tab_x += width + 7;
    }
    text(30, 964, 113, 280, 23, "Wednesday, the 12th day of Autumn", 20, ink, "", TextAlignment::Right);
    // Archivo at the mock's scale, 26px gaps, and the level's 12 in the
    // bold face. There's no close route on this screen, so the right
    // side keeps the keyboard hints that do work instead of the mock's
    // Close workshop.
    line(31, 36, 655, 1208, 1, footer_rule);
    float footer_x = 36;
    const auto footer_item = [&](int id, const std::string &value,
                                 const char *font = "ArchivoMock",
                                 const std::string &name = "") {
      const float width = measured(font, value, 15, .4f * scale);
      text(id, footer_x, 665, width + 8, 20, value, 15, footer_ink, name,
           TextAlignment::Left, font, tracking(.4f));
      footer_x += width;
    };
    footer_item(32, "Alchemy level", "ArchivoMock", "potion_level");
    footer_x += measured("ArchivoMock", " ", 15, .4f * scale);
    footer_item(33, "12", "ArchivoMockBold", "potion_level_value");
    footer_x += 26;
    footer_item(34, "4 recipes known");
    footer_x += 26;
    footer_item(35, std::to_string(potions_brewed) + " potions brewed",
                "ArchivoMock", "potion_total");
    const std::array<std::string, 2> keys{"Tab", "Enter"};
    const std::array<std::string, 2> key_labels{"Move", "Choose"};
    const std::array<float, 2> chip_widths{
        measured("ArchivoMock", keys[0], 15, .4f * scale) + 16,
        measured("ArchivoMock", keys[1], 15, .4f * scale) + 16};
    const std::array<float, 2> key_label_widths{
        measured("ArchivoMock", key_labels[0], 15, .4f * scale),
        measured("ArchivoMock", key_labels[1], 15, .4f * scale)};
    float key_x = 1244 - (chip_widths[0] + 6 + key_label_widths[0] + 26 +
                          chip_widths[1] + 6 + key_label_widths[1]);
    for (size_t i = 0; i < keys.size(); ++i) {
      div(context, mk(root.ent(), 36 + static_cast<int>(i)),
          box(key_x, 664, chip_widths[i], 22)
              .with_custom_background(tile_fill)
              .with_border(tile_border, scale)
              .with_corner_radius(4 * scale)
              .with_ignore_pointer_events());
      text(36 + static_cast<int>(i) * 2, key_x, 664, chip_widths[i], 22,
           keys[i], 15, footer_ink, "", TextAlignment::Center, "ArchivoMock",
           tracking(.4f));
      key_x += chip_widths[i] + 6;
      text(37 + static_cast<int>(i) * 2, key_x, 665, key_label_widths[i] + 8,
           20, key_labels[i], 15, footer_ink, "", TextAlignment::Left,
           "ArchivoMock", tracking(.4f));
      key_x += key_label_widths[i] + 26;
    }
    if (selected_tab == 2) {
      text(40, 36, 173, 900, 36, "The alchemist’s journal", 35, ink, "potion_journal");
      text(41, 36, 225, 1100, 30, last_brew.empty() ? "No potions bottled today. The workbench is ready." : last_brew,
           26, ink, "potion_journal_entry");
      text(42, 36, 265, 1100, 22, "Each completed brew uses ingredients from your inventory.", 18, sub_ink);
      return;
    }
    const bool inventory = selected_tab == 1;
    if (inventory) {
      text(40, 36, 173, 900, 36, "Ingredient inventory", 35, ink, "potion_inventory");
      text(41, 36, 212, 1100, 22, "Select an ingredient for field notes. The leading mark identifies ingredients for " + std::string(recipes[selected_recipe].name) + ".", 18, sub_ink);
    } else {
      // Columns of 286/528/356 with 20px gaps from a 36px margin, so the
      // recipe book ends at 321 and the brewing column's lighter side
      // rules sit at 342 and 869. The gaps under the subtitles come down
      // a little from the CSS, because the mock's own columns overflow
      // their 488px and clip the brew time and the field note.
      // The column's warm glow at 50%/35%, scissored to it, with the
      // alchemy circle over the glow and everything else over that.
      div(context, mk(root.ent()), box(342, 167, 528, 488)
          .with_on_draw_bg([](RectangleType r) {
            afterhours::begin_scissor_mode(static_cast<int>(r.x),
                                           static_cast<int>(r.y),
                                           static_cast<int>(r.width),
                                           static_cast<int>(r.height));
            afterhours::draw_circle_gradient(
                static_cast<int>(r.x + r.width * .5f),
                static_cast<int>(r.y + r.height * .35f), r.width * .6f,
                brew_glow, brew_glow_clear);
            afterhours::end_scissor_mode();
          })
          .with_ignore_pointer_events());
      line(50, 321, 167, 1, 488, book_rule);
      line(51, 342, 167, 1, 488, brew_rule);
      line(52, 869, 167, 1, 488, brew_rule);
      text(53, 36, 173, 267, 36, "Recipe book", 35, ink);
      text(54, 36, 212, 267, 19, "Notes from a practiced hand", 18, sub_ink);
      for (size_t i = 0; i < recipes.size(); ++i) {
        const float y = 241 + 83.f * static_cast<float>(i);
        const int id = 100 + static_cast<int>(i) * 10;
        auto config = box(36, y, 267, 83).with_debug_name("potion_recipe_" + std::to_string(i));
        // A pale fill, a brown border and a 2px offset shadow drawn
        // behind the button. The fill used to be the background colour,
        // with an olive bar the mock doesn't have doing all the work.
        if (i == selected_recipe)
          config.with_custom_background(recipe_active)
              .with_border(recipe_border, scale)
              .with_on_draw_bg([scale](RectangleType r) {
                afterhours::draw_rectangle(
                    {r.x + 2.f * scale, r.y + 2.f * scale, r.width, r.height},
                    recipe_shadow);
              });
        if (button(context, mk(root.ent(), eid(id)), config)) {
          selected_recipe = i;
          brew_progress = 0;
          message.clear();
        }
        picture(id + 1, i, 37, y + 16, 52, 52);
        text(id + 2, 94, y + 9, 200, 27, recipes[i].name, 26, ink);
        text(id + 3, 94, y + 36, 200, 19, recipes[i].effect, 17, recipe_muted);
        text(id + 4, 94, y + 55, 200, 19, std::to_string(recipes[i].seconds) + "s to brew", 17, recipe_muted);
      }
      text(150, 36, 580, 267, 74, "“A steady hand.\nA patient heart.\nOne more drop.”",
           21, booknote_ink, "", TextAlignment::Center, "Garamond", 0.f, 20.f);
      const auto &active = recipes[selected_recipe];
      const bool available = can_brew(active);
      div(context, mk(root.ent(), eid(202)), box(467, 225, 275, 275)
          .with_on_draw_fg([](RectangleType r) { draw_alchemy_circle(r); })
          .with_ignore_pointer_events()
          .with_debug_name("potion_circle"));
      text(200, 342, 173, 528, 46, active.name, 44, ink, "potion_recipe_title", TextAlignment::Center);
      text(201, 342, 220, 528, 19, active.description, 18, sub_ink, "", TextAlignment::Center);
      // The 208px hero on its shelf, the bar, a 60px needed row, the
      // button and the time. The bottle's tinted copy underneath is the
      // mock's drop shadow.
      div(context, mk(root.ent()), box(416, 447, 380, 17)
          .with_on_draw_bg([scale](RectangleType r) { draw_shelf(r, scale); })
          .with_ignore_pointer_events()
          .with_debug_name("potion_shelf"));
      picture(204, selected_recipe, 505, 257, 208, 208, "", true);
      picture(203, selected_recipe, 502, 249, 208, 208, "potion_hero");
      const float brewed = brew_progress == 1 ? 1.f : .65f;
      div(context, mk(root.ent()), box(465, 477, 282, 8)
          .with_on_draw_bg([scale, brewed](RectangleType r) {
            afterhours::draw_rectangle(r, progress_border);
            const RectangleType track{r.x + scale, r.y + scale,
                                      r.width - 2.f * scale,
                                      r.height - 2.f * scale};
            afterhours::draw_rectangle(track, progress_track);
            afterhours::draw_rectangle(
                {track.x, track.y, track.width * brewed, track.height},
                progress_fill);
          })
          .with_ignore_pointer_events()
          .with_debug_name("potion_progress_bar"));
      // The caption carries the result once there is one, the way the
      // mock's script puts Ready to bottle there. That keeps the brew
      // time on screen and drops the invented line under the button.
      text(207, 362, 486, 488, 22,
           message.empty()
               ? (brew_progress == 1 ? "100% brewed" : "65% brewed")
               : message,
           17, ink, message.empty() ? "potion_progress" : "potion_message",
           TextAlignment::Center);
      // Two groups of about 170px around a plus, rather than the mock's
      // 100px, so the live owned count fits its line. The count itself
      // moves when a brew consumes it.
      for (size_t i = 0; i < active.required.size(); ++i) {
        const auto [index, count] = active.required[i];
        const auto &ingredient = ingredients[index];
        const float x = i == 0 ? 400.f : 642.f;
        const int id = 210 + static_cast<int>(i) * 10;
        const bool enough = ingredient.count >= count;
        picture(id + 1, index + 4, x, 515, 42, 52);
        text(id + 2, x + 50, 520, 120, 20,
             std::string(ingredient.name) + " × " + std::to_string(count), 17,
             ink, "potion_needed_" + std::to_string(i));
        text(id + 3, x + 50, 542, 120, 18,
             std::string(enough ? "✓ Available · " : "✗ Not enough · ") +
                 std::to_string(ingredient.count) + " owned",
             14, enough ? available_ink : unavailable_ink,
             "potion_required_" + std::to_string(i));
      }
      text(230, 591, 526, 30, 30, "+", 29, ink, "", TextAlignment::Center);
      // The fill is custom-drawn, so the widget's own background stays
      // clear and hover arrives as a wash over the olive.
      if (button(context, mk(root.ent()), box(498, 571, 216, 54)
          .with_label(available ? "Brew potion" : "Missing ingredients")
          .with_on_draw_bg([scale, available](RectangleType r) {
            draw_brew_button(r, scale, available);
          })
          .with_custom_background(clear)
          .with_custom_hover_bg(brew_hover)
          .with_font("Garamond", pixels(31 * scale))
          .with_custom_text_color(brew_text)
          .with_alignment(TextAlignment::Center).with_debug_name("potion_brew"))) {
        if (available) {
          for (auto [index, count] : active.required) ingredients[index].count -= count;
          ++potions_brewed;
          brew_progress = 1;
          last_brew = std::string(active.name) + " brewed. " + active.effect + ".";
          message = last_brew;
        } else {
          message = "Gather the missing ingredients before brewing.";
        }
      }
      text(232, 362, 631, 488, 20,
           std::to_string(active.seconds) + " seconds · Produces 1 potion",
           16, brewtime_ink, "potion_brewtime", TextAlignment::Center);
    }
    const float gx = inventory ? 36.f : 898.f;
    const float gy = inventory ? 252.f : 241.f;
    if (!inventory) {
      text(300, 898, 173, 340, 36, "Ingredients", 35, ink);
      text(301, 898, 212, 340, 19, "Gathered from near and far", 18, sub_ink);
    }
    for (size_t i = 0; i < ingredients.size(); ++i) {
      // 108x135 tiles with 8px gaps in the column's 340px of content.
      // The inventory tab isn't in the mock, so it spreads the same
      // tiles across the full margin instead of inventing a second look.
      const float x = gx + static_cast<float>(inventory ? i : i % 3) * (inventory ? 203.f : 116.f);
      const float y = gy + (inventory ? 0 : static_cast<float>(i / 3) * 143);
      const float width = inventory ? 192.f : 108.f;
      const float height = inventory ? 196.f : 135.f;
      const int id = 310 + static_cast<int>(i) * 10;
      bool required = false;
      for (const auto &[index, count] : recipes[selected_recipe].required) {
        if (index == i && count > 0) required = true;
      }
      const bool selected = selected_ingredient == static_cast<int>(i);
      if (button(context, mk(root.ent(), eid(id)), box(x, y, width, height)
          .with_custom_background(selected ? tile_active : tile_fill)
          .with_border(selected ? tile_active_border : tile_border,
                       (selected ? 2.f : 1.f) * scale)
          .with_debug_name("potion_ingredient_" + std::to_string(i)))) selected_ingredient = static_cast<int>(i);
      // The small green mark stays: it says which tiles the recipe uses,
      // and the mock's active fill is already taken by the selection.
      if (required) line(id + 5, x + 3, y + 3, 3, height - 6, available_ink);
      const float art_w = inventory ? 116.f : 77.f;
      picture(id + 1, i + 4, x + (width - art_w) / 2, y + (inventory ? 12 : 10),
              art_w, inventory ? 128.f : 85.f);
      text(id + 2, x + 4, y + (inventory ? 150 : 102), width - 8, 24,
           ingredients[i].name, inventory ? 22 : 18, tile_ink, "",
           TextAlignment::Center);
      // Plain text at top:5 right:6, not a badge the art has to duck.
      text(id + 3, x + width - 56, y + 5, 50, 19, "× " + std::to_string(ingredients[i].count),
           inventory ? 19 : 17, tile_ink,
           "potion_stock_" + std::to_string(i), TextAlignment::Right);
    }
    // Centred with 16px side padding, and the drawn star under the note.
    // The note names its ingredient in its first words, so the heading
    // doesn't have to repeat it.
    const float note_y = inventory ? 478.f : 533.f;
    const float note_width = inventory ? 1207.f : 340.f;
    const float note_inset = inventory ? 0.f : 16.f;
    line(380, gx, note_y, note_width, 1, book_rule);
    const auto &note = ingredients[selected_ingredient < 0 ? 2 : static_cast<size_t>(selected_ingredient)];
    text(381, gx + note_inset, note_y + 11, note_width - note_inset * 2, 27,
         "Alchemist’s note", 26, ink, "potion_note_title",
         TextAlignment::Center);
    text(382, gx + note_inset, note_y + 40, note_width - note_inset * 2, 40,
         note.note, 18, note_ink, "potion_field_note",
         TextAlignment::Center, "Garamond", 0.f, 19.f);
    div(context, mk(root.ent(), eid(383)),
        box(gx + note_width / 2 - 12, note_y + 84, 24, 24)
            .with_on_draw_fg([scale](RectangleType r) { draw_star(r, scale); })
            .with_ignore_pointer_events());
  }
};

REGISTER_EXAMPLE_SCREEN(
    potion_crafting, "Game Mockups",
    "Alchemy crafting workshop with recipes and ingredients",
    PotionCraftingScreen)
