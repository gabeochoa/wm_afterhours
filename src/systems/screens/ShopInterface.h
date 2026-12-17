#pragma once

#include "../../external.h"
#include "../../input_mapping.h"
#include "../ExampleScreenRegistry.h"
#include <afterhours/ah.h>
#include <afterhours/src/plugins/files.h>
#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <string>
#include <vector>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

struct ShopInterfaceScreen : ScreenSystem<UIContext<InputAction>> {
  bool closed = false;
  size_t selected_tab = 0;
  size_t selected_item = 1;
  int player_gold = 3750;
  // Empty until the player does something. The basket already says how
  // many items it holds, so seeding this just repeats it in the footer.
  std::string status;
  bool loaded = false;
  raylib::Texture2D coin_texture{};

  struct ShopItem {
    std::string name;
    std::string category;
    std::string icon;
    int price;
    int stock;
    std::string description;
    afterhours::Color icon_color;
  };

  struct CartItem {
    size_t item_index;
    int quantity;
  };

  std::vector<ShopItem> buy_items = {
      {"Iron Sword",
       "Weapon",
       "",
       250,
       5,
       "A sturdy blade for beginners.",
       {116, 84, 47, 255}},
      {"Health Potion",
       "Consumable",
       "p",
       50,
       20,
       "Restores 50 HP instantly.",
       {217, 73, 87, 255}},
      {"Mana Potion",
       "Consumable",
       "b",
       75,
       15,
       "Restores 30 MP instantly.",
       {80, 125, 190, 255}},
      {"Leather Armor",
       "Armor",
       "",
       180,
       8,
       "Light protection for adventurers.",
       {141, 100, 56, 255}},
      {"Fire Scroll",
       "Magic",
       "",
       320,
       3,
       "Casts Fireball. Deals 25 damage.",
       {116, 84, 47, 255}},
      {"Torch",
       "Tool",
       "",
       15,
       50,
       "Lights dark areas for 10 minutes.",
       {119, 82, 41, 255}},
      {"Antidote",
       "Consumable",
       "g",
       35,
       12,
       "Cures poison status.",
       {116, 168, 90, 255}},
      {"Steel Shield",
       "Armor",
       "",
       400,
       2,
       "Blocks 15% incoming damage.",
       {124, 92, 51, 255}},
  };

  std::vector<CartItem> cart = {{1, 3}, {5, 2}};

  // The mock's own palette, named once. Static so the draw helpers below
  // can reach it without an instance. The *_clear entries keep their hue at
  // zero alpha, because a gradient into transparent black darkens as it
  // fades and CSS, which interpolates premultiplied, doesn't.
  static constexpr afterhours::Color bg{48, 42, 32, 255};
  static constexpr afterhours::Color bg_stripe{51, 44, 35, 255};
  static constexpr afterhours::Color bg_glow{118, 100, 69, 85};
  static constexpr afterhours::Color bg_glow_clear{118, 100, 69, 0};
  static constexpr afterhours::Color parchment{221, 200, 162, 255};
  static constexpr afterhours::Color parchment_light{233, 213, 175, 255};
  static constexpr afterhours::Color paper_hi{245, 227, 184, 255};
  static constexpr afterhours::Color panel_glow{255, 237, 199, 102};
  static constexpr afterhours::Color panel_glow_clear{255, 237, 199, 0};
  static constexpr afterhours::Color panel_border{155, 121, 80, 255};
  static constexpr afterhours::Color panel_outline{44, 28, 18, 255};
  static constexpr afterhours::Color panel_inset{242, 220, 175, 255};
  static constexpr afterhours::Color panel_shadow{0, 0, 0, 17};
  static constexpr afterhours::Color nav_bg{186, 162, 122, 255};
  static constexpr afterhours::Color nav_rule{164, 138, 96, 255};
  static constexpr afterhours::Color tab_divider{154, 129, 91, 255};
  static constexpr afterhours::Color tab_bar{110, 73, 41, 255};
  static constexpr afterhours::Color tab_ink{56, 34, 20, 255};
  static constexpr afterhours::Color tab_muted{101, 76, 49, 255};
  static constexpr afterhours::Color tagline{108, 86, 59, 255};
  static constexpr afterhours::Color listhead{126, 102, 71, 255};
  static constexpr afterhours::Color row_muted{122, 101, 73, 255};
  static constexpr afterhours::Color row_rule{173, 148, 118, 71};
  static constexpr afterhours::Color row_outline{136, 96, 47, 255};
  static constexpr afterhours::Color note{129, 107, 75, 255};
  static constexpr afterhours::Color ink{73, 51, 33, 255};
  static constexpr afterhours::Color muted{119, 94, 61, 255};
  static constexpr afterhours::Color gold{196, 164, 95, 255};
  static constexpr afterhours::Color red{170, 77, 44, 255};
  static constexpr afterhours::Color cream{238, 219, 181, 255};
  static constexpr afterhours::Color header_muted{207, 189, 154, 255};
  static constexpr afterhours::Color top_text{208, 183, 135, 255};
  static constexpr afterhours::Color sun{238, 195, 104, 255};
  static constexpr afterhours::Color ornament{183, 149, 88, 255};
  static constexpr afterhours::Color gold_small{198, 176, 134, 255};
  static constexpr afterhours::Color category_text{139, 101, 55, 255};
  static constexpr afterhours::Color art_glow{184, 148, 88, 102};
  static constexpr afterhours::Color art_glow_clear{184, 148, 88, 0};
  static constexpr afterhours::Color cart_count{129, 104, 68, 255};
  static constexpr afterhours::Color cart_quantity{134, 107, 70, 255};
  static constexpr afterhours::Color basket_rule{169, 139, 98, 255};
  static constexpr afterhours::Color remaining_text{121, 96, 65, 255};
  static constexpr afterhours::Color footer_text{196, 179, 151, 255};
  static constexpr afterhours::Color wood{128, 91, 46, 255};
  static constexpr afterhours::Color wood_top{130, 97, 55, 255};
  static constexpr afterhours::Color wood_bottom{103, 71, 34, 255};
  static constexpr afterhours::Color wood_border{76, 50, 26, 255};
  static constexpr afterhours::Color wood_inset{182, 146, 90, 255};
  static constexpr afterhours::Color wood_shadow{56, 44, 28, 255};
  static constexpr afterhours::Color wood_text{255, 237, 193, 255};
  static constexpr afterhours::Color wood_hover{255, 237, 193, 38};
  static constexpr afterhours::Color icon_dark{112, 83, 46, 255};
  static constexpr afterhours::Color flask_glass{221, 234, 203, 128};
  static constexpr afterhours::Color flask_edge{81, 53, 33, 255};
  static constexpr afterhours::Color flask_cork{162, 119, 68, 255};
  static constexpr afterhours::Color flask_shine{255, 248, 216, 255};
  static constexpr afterhours::Color torch_flame{225, 157, 61, 255};
  static constexpr afterhours::Color clear{0, 0, 0, 0};

  ComponentConfig box(float scale, float x, float y, float w, float h) const {
    return ComponentConfig{}
        .with_size({pixels(w * scale), pixels(h * scale)})
        .with_absolute_position(x * scale, y * scale)
        .with_background(Theme::Usage::None)
        .with_corner_radius(0.f);
  }

  std::string format_gold(int amount) const {
    std::string s = std::to_string(std::max(0, amount));
    std::string result;
    int count = 0;
    for (int i = static_cast<int>(s.size()) - 1; i >= 0; --i) {
      if (count > 0 && count % 3 == 0)
        result = "," + result;
      result = s[static_cast<size_t>(i)] + result;
      ++count;
    }
    return result;
  }

  // Every category, not just Consumable. The old ternary left a weapon
  // reading "Weapon" next to a potion's "CONSUMABLE".
  static std::string uppercase(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(), [](char c) {
      return static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    });
    return text;
  }

  int get_cart_total() const {
    int total = 0;
    for (const auto &ci : cart)
      total += buy_items[ci.item_index].price * ci.quantity;
    return total;
  }

  int get_cart_item_count() const {
    int count = 0;
    for (const auto &ci : cart)
      count += ci.quantity;
    return count;
  }

  void add_selected_to_cart() {
    if (selected_tab != 0) {
      status = "Selling is closed for now.";
      return;
    }
    if (selected_item >= buy_items.size())
      return;
    auto &item = buy_items[selected_item];
    if (item.stock <= 0)
      return;
    for (auto &ci : cart) {
      if (ci.item_index == selected_item) {
        ++ci.quantity;
        --item.stock;
        status = "Added " + item.name;
        return;
      }
    }
    cart.push_back({selected_item, 1});
    --item.stock;
    status = "Added " + item.name;
  }

  void remove_selected_from_cart() {
    auto it =
        std::find_if(cart.begin(), cart.end(), [this](const CartItem &item) {
          return item.item_index == selected_item;
        });
    if (it == cart.end()) {
      status = "This item is not in your basket.";
      return;
    }
    ++buy_items[selected_item].stock;
    status = "Removed " + buy_items[selected_item].name;
    if (--it->quantity == 0)
      cart.erase(it);
  }

  void purchase_cart() {
    const int total = get_cart_total();
    if (total <= 0) {
      status = "Your basket is empty.";
      return;
    }
    if (total > player_gold) {
      status = "Not enough gold.";
      return;
    }
    player_gold -= total;
    cart.clear();
    status = "Thank you, adventurer!";
  }

  static void fill_fan(Vector2Type center,
                       const std::vector<Vector2Type> &points,
                       afterhours::Color color) {
    for (size_t i = 0; i < points.size(); ++i)
      afterhours::draw_triangle(center, points[i],
                                points[(i + 1) % points.size()], color);
  }

  // Stripes on a 13px pitch, tilted the mock's 2 degrees, under the warm
  // glow at 40%/20%. The old version striped flat and then darkened the
  // bottom third with a second gradient the mock doesn't have. The scissor
  // keeps both inside the letterboxed root.
  static void draw_shop_background(RectangleType r) {
    const float s = r.width / 1280.f;
    afterhours::begin_scissor_mode(static_cast<int>(r.x), static_cast<int>(r.y),
                                   static_cast<int>(r.width),
                                   static_cast<int>(r.height));
    afterhours::draw_rectangle(r, bg);
    const float tilt = r.width * .0349f;
    for (float y = r.y - tilt - 13.f * s; y < r.y + r.height + tilt;
         y += 13.f * s) {
      const Vector2Type stripe[4] = {{r.x, y + 8.f * s + tilt},
                                     {r.x + r.width, y + 8.f * s},
                                     {r.x + r.width, y + 13.f * s},
                                     {r.x, y + 13.f * s + tilt}};
      afterhours::draw_quad(stripe, bg_stripe);
    }
    afterhours::draw_circle_gradient(static_cast<int>(r.x + r.width * .4f),
                                     static_cast<int>(r.y + r.height * .2f),
                                     610.f * s, bg_glow, bg_glow_clear);
    afterhours::end_scissor_mode();
  }

  // A 4px border with a dark outline outside it, the inset line, the glow
  // falling from the top edge, and 0 8px 15px of shadow approximated with
  // five stacked rects. Thicknesses scale, which they didn't before.
  static void draw_parchment(RectangleType r, float s) {
    for (int i = 5; i >= 1; --i) {
      const float spread = static_cast<float>(i) * 3.f * s;
      afterhours::draw_rectangle({r.x - spread, r.y + 8.f * s - spread,
                                  r.width + spread * 2.f,
                                  r.height + spread * 2.f},
                                 panel_shadow);
    }
    afterhours::draw_rectangle({r.x - s, r.y - s, r.width + 2.f * s,
                                r.height + 2.f * s},
                               panel_outline);
    afterhours::draw_rectangle(r, panel_border);
    const RectangleType inner{r.x + 4.f * s, r.y + 4.f * s, r.width - 8.f * s,
                              r.height - 8.f * s};
    afterhours::draw_rectangle(inner, parchment);
    afterhours::begin_scissor_mode(static_cast<int>(inner.x),
                                   static_cast<int>(inner.y),
                                   static_cast<int>(inner.width),
                                   static_cast<int>(inner.height));
    afterhours::draw_circle_gradient(
        static_cast<int>(r.x + r.width * .5f), static_cast<int>(inner.y),
        std::max(r.width, r.height) * .78f, panel_glow, panel_glow_clear);
    afterhours::end_scissor_mode();
    afterhours::draw_rectangle_outline(inner, panel_inset, 2.f * s);
  }

  // One wood button for both actions. Purchase used to be a flat dark block
  // with a gold border, so it read as a cheaper control than Add.
  static void draw_wood_button(RectangleType r, float s, bool faded = false) {
    const afterhours::Color faded_top{122, 102, 78, 255};
    const afterhours::Color faded_bottom{99, 83, 63, 255};
    afterhours::draw_rectangle({r.x, r.y + 2.f * s, r.width, r.height},
                               wood_shadow);
    afterhours::draw_rectangle(r, wood_border);
    const RectangleType inner{r.x + s, r.y + s, r.width - 2.f * s,
                              r.height - 2.f * s};
    afterhours::draw_rectangle_gradient_v(
        inner, faded ? faded_top : wood_top,
        faded ? faded_bottom : wood_bottom);
    afterhours::draw_rectangle_outline(inner, wood_inset, 2.f * s);
  }

  // The mock's ornament isn't in the font atlas, so draw the four-pointed
  // star it puts on each side of the title.
  static void draw_ornament(RectangleType r) {
    const float cx = r.x + r.width * .5f;
    const float cy = r.y + r.height * .5f;
    const float waist_x = r.width * .13f;
    const float waist_y = r.height * .13f;
    fill_fan({cx, cy},
             {{cx, r.y},
              {cx + waist_x, cy - waist_y},
              {r.x + r.width, cy},
              {cx + waist_x, cy + waist_y},
              {cx, r.y + r.height},
              {cx - waist_x, cy + waist_y},
              {r.x, cy},
              {cx - waist_x, cy - waist_y}},
             ornament);
  }

  // The mock's potion() SVG, sampled rather than approximated: coordinates
  // below are its own 200x200 viewBox, so the body keeps the round, flat
  // bottom the two triangles here used to bring to a point. Both fills are
  // star-shaped about the centre I fan them from.
  static void draw_potion(RectangleType r, afterhours::Color liquid) {
    const float size = std::min(r.width, r.height);
    const float u = size / 200.f;
    const float ox = r.x + (r.width - size) * .5f;
    const float oy = r.y + (r.height - size) * .5f;
    const auto at = [ox, oy, u](float x, float y) {
      return Vector2Type{ox + x * u, oy + y * u};
    };
    const auto cubic = [](std::vector<Vector2Type> &points, Vector2Type a,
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
    };
    const auto stroke = [](const std::vector<Vector2Type> &points, size_t first,
                           float thickness, afterhours::Color color) {
      for (size_t i = first; i < points.size(); ++i)
        afterhours::draw_line_ex(points[i], points[(i + 1) % points.size()],
                                 thickness, color);
    };

    std::vector<Vector2Type> glass{at(83, 47), at(117, 47), at(117, 74)};
    cubic(glass, at(117, 74), at(117, 84), at(165, 116), at(165, 148));
    cubic(glass, at(165, 148), at(165, 173), at(143, 186), at(100, 186));
    cubic(glass, at(100, 186), at(57, 186), at(35, 173), at(35, 148));
    cubic(glass, at(35, 148), at(35, 116), at(83, 84), at(83, 74));
    fill_fan(at(100, 122), glass, flask_glass);

    // The surface dips in the middle. Its quadratic is written here as the
    // equivalent cubic, and so is the highlight further down.
    std::vector<Vector2Type> fill{at(49, 131)};
    cubic(fill, at(49, 131), at(83, 138), at(117, 138), at(151, 131));
    cubic(fill, at(151, 131), at(170, 168), at(146, 177), at(100, 177));
    cubic(fill, at(100, 177), at(54, 177), at(30, 168), at(49, 131));
    fill_fan(at(100, 156), fill, liquid);

    const Vector2Type big = at(117, 123);
    const Vector2Type small = at(95, 105);
    afterhours::draw_circle(static_cast<int>(big.x), static_cast<int>(big.y),
                            8.f * u, liquid);
    afterhours::draw_circle(static_cast<int>(small.x),
                            static_cast<int>(small.y), 4.f * u, liquid);

    std::vector<Vector2Type> shine{at(56, 149)};
    cubic(shine, at(56, 149), at(53, 159), at(59, 165), at(74, 167));
    for (size_t i = 0; i + 1 < shine.size(); ++i)
      afterhours::draw_line_ex(shine[i], shine[i + 1], 7.f * u, flask_shine);
    afterhours::draw_line_ex(at(91, 58), at(91, 79), 7.f * u, flask_shine);

    // From the second point, so the neck doesn't get a lid under the cork.
    // Closing the path draws the left side of the neck.
    stroke(glass, 1, std::max(1.2f, 6.f * u), flask_edge);
    afterhours::draw_line_ex(at(77, 39), at(83, 47), std::max(1.2f, 6.f * u),
                             flask_edge);
    afterhours::draw_line_ex(at(123, 39), at(117, 47),
                             std::max(1.2f, 6.f * u), flask_edge);
    const RectangleType cork{ox + 78.f * u, oy + 16.f * u, 45.f * u, 22.f * u};
    afterhours::draw_rectangle(cork, flask_cork);
    afterhours::draw_rectangle_outline(cork, flask_edge,
                                       std::max(1.f, 5.f * u));
  }

  static void draw_item_art(RectangleType r, size_t index,
                            afterhours::Color color) {
    if (index == 1 || index == 2 || index == 6) {
      draw_potion(r, color);
      return;
    }
    const afterhours::Color dark = icon_dark;
    const float cx = r.x + r.width * .5f;
    const float cy = r.y + r.height * .5f;
    if (index == 0) {
      afterhours::draw_line_ex({cx - r.width * .22f, cy + r.height * .22f},
                               {cx + r.width * .18f, cy - r.height * .25f}, r.width * .08f,
                               dark);
      afterhours::draw_line_ex({cx - r.width * .05f, cy + r.height * .04f},
                               {cx + r.width * .2f, cy + r.height * .25f}, r.width * .07f,
                               dark);
      afterhours::draw_line_ex({cx - r.width * .20f, cy + r.height * .25f},
                               {cx - r.width * .28f, cy + r.height * .34f}, r.width * .08f,
                               dark);
    } else if (index == 3) {
      afterhours::draw_rectangle({cx - r.width * .23f, cy - r.height * .25f,
                                  r.width * .46f, r.height * .46f},
                                 color);
      afterhours::draw_rectangle_outline({cx - r.width * .23f,
                                          cy - r.height * .25f, r.width * .46f,
                                          r.height * .46f},
                                         dark, std::max(1.5f, r.width * .025f));
      afterhours::draw_rectangle({cx - r.width * .13f, cy + r.height * .21f,
                                  r.width * .26f, r.height * .12f},
                                 dark);
    } else if (index == 4) {
      afterhours::draw_rectangle({cx - r.width * .26f, cy - r.height * .30f,
                                  r.width * .52f, r.height * .60f},
                                 cream);
      for (int i = 0; i < 5; ++i) {
        const float y =
            cy - r.height * .20f + static_cast<float>(i) * r.height * .1f;
        afterhours::draw_line_ex({cx - r.width * .20f, y},
                                 {cx + r.width * .20f, y}, std::max(1.f, r.width * .018f), dark);
      }
      afterhours::draw_rectangle_outline({cx - r.width * .26f,
                                          cy - r.height * .30f, r.width * .52f,
                                          r.height * .60f},
                                         dark, std::max(1.f, r.width * .02f));
    } else if (index == 5) {
      afterhours::draw_line_ex({cx, cy + r.height * .28f},
                               {cx, cy - r.height * .20f},
                               std::max(3.f, r.width * .07f), dark);
      afterhours::draw_circle(
          static_cast<int>(cx), static_cast<int>(cy - r.height * .28f),
          r.width * .14f, torch_flame);
    } else {
      afterhours::draw_poly({cx, cy}, 5, r.width * .34f, -18.f, color);
      afterhours::draw_poly_lines_ex({cx, cy}, 5, r.width * .34f, -18.f, std::max(1.5f, r.width * .025f),
                                     dark);
    }
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    const float screen_w =
        context.screen_width > 0.f
            ? context.screen_width
            : static_cast<float>(Settings::get().get_screen_width());
    const float screen_h =
        context.screen_height > 0.f
            ? context.screen_height
            : static_cast<float>(Settings::get().get_screen_height());
    const float scale = std::min(screen_w / 1280.f, screen_h / 720.f);
    // CSS letter-spacing, given that the renderer already adds a pixel of
    // its own between glyphs. Passing the CSS number straight through
    // tracks every label a pixel per character too wide.
    const auto tracking = [scale](float css_px) {
      return css_px * scale - 1.f;
    };

    if (!loaded) {
      loaded = true;
      coin_texture = afterhours::load_texture(
          afterhours::files::get_resource_path("images", "icon_coin_small.png")
              .string()
              .c_str());
      afterhours::set_texture_filter(coin_texture,
                                     raylib::TEXTURE_FILTER_BILINEAR);
    }

    if (!closed && context.pressed(InputAction::WidgetDown))
      selected_item = (selected_item + 1) % buy_items.size();
    if (!closed && context.pressed(InputAction::WidgetUp))
      selected_item = (selected_item + buy_items.size() - 1) % buy_items.size();
    if (context.pressed(InputAction::WidgetRight))
      selected_tab = 1;
    if (context.pressed(InputAction::WidgetLeft))
      selected_tab = 0;
    if (!closed && afterhours::input::is_key_pressed(raylib::KEY_X))
      add_selected_to_cart();
    if (!closed && afterhours::input::is_key_pressed(raylib::KEY_Y))
      remove_selected_from_cart();
    if (afterhours::input::is_key_pressed(raylib::KEY_ESCAPE) ||
        afterhours::input::is_key_pressed(raylib::KEY_B))
      closed = !closed;

    Theme theme;
    theme.font = ink;
    theme.darkfont = cream;
    theme.font_muted = muted;
    theme.background = bg;
    theme.surface = parchment;
    theme.primary = wood;
    theme.secondary = gold;
    theme.accent = gold;
    theme.error = red;
    theme.roundness = 0.f;
    theme.segments = 8;
    context.theme = theme;
    context.scaling_mode = ScalingMode::Proportional;
    UIStylingDefaults::get().set_grid_snapping(false);
    UIStylingDefaults::get().set_default_font("Garamond", pixels(17.f * scale));

    // The fill is custom-drawn, so the widget's own background stays clear
    // and hover arrives as a wash over the wood rather than replacing it.
    const auto wood_button = [this, scale, &tracking](
                                 float x, float y, float w, float h,
                                 const std::string &label, const char *name,
                                 bool faded = false) {
      return box(scale, x, y, w, h)
          .with_label(label)
          .with_on_draw_bg([scale, faded](RectangleType r) {
            draw_wood_button(r, scale, faded);
          })
          .with_custom_background(clear)
          .with_custom_hover_bg(wood_hover)
          .with_font("Garamond", pixels(26.f * scale))
          .with_letter_spacing(tracking(.5f))
          .with_custom_text_color(wood_text)
          .with_alignment(TextAlignment::Center)
          .with_debug_name(name);
    };

    auto root = div(
        context, mk(entity),
        box(scale, 0, 0, 1280, 720)
            .with_absolute_position((screen_w - 1280 * scale) / 2, (screen_h - 720 * scale) / 2)
            .with_on_draw_bg([](RectangleType r) { draw_shop_background(r); })
            .with_debug_name("shop_root"));
    if (closed) {
      div(context, mk(root.ent()),
          box(scale, 390, 260, 500, 80)
              .with_label("Shop closed")
              .with_font("Garamond", pixels(42.f * scale))
              .with_custom_text_color(cream)
              .with_alignment(TextAlignment::Center));
      if (button(context, mk(root.ent()),
                 wood_button(490, 365, 300, 48, "Return to shop",
                             "shop_reopen")))
        closed = false;
      return;
    }

    // Small labels are Archivo throughout. Its sizes run about 1.25x the
    // mock's CSS here and Garamond about 1.3x, which is what makes the
    // rendered text the same size rather than the nominal one.
    div(context, mk(root.ent()),
        box(scale, 38, 20, 560, 26)
            .with_label("WILLOWBROOK · MARKET DISTRICT")
            .with_font("ArchivoMock", pixels(15.f * scale))
            .with_letter_spacing(tracking(2.f))
            .with_custom_text_color(top_text)
            .with_debug_name("shop_location"));
    // The sun comes after the day, not before it.
    div(context, mk(root.ent()),
        box(scale, 1090, 20, 122, 26)
            .with_label("Day 12")
            .with_font("ArchivoMockBold", pixels(15.f * scale))
            .with_letter_spacing(tracking(2.f))
            .with_custom_text_color(top_text)
            .with_alignment(TextAlignment::Right)
            .with_debug_name("shop_day"));
    div(context, mk(root.ent()),
        box(scale, 1222, 23, 20, 20)
            .with_on_draw_fg([scale](RectangleType r) {
              const Vector2Type center{r.x + r.width / 2, r.y + r.height / 2};
              afterhours::draw_circle(static_cast<int>(center.x),
                                      static_cast<int>(center.y), 5.f * scale,
                                      sun);
              for (int i = 0; i < 8; ++i) {
                const float a = static_cast<float>(i) * .7853982f;
                afterhours::draw_line_ex(
                    {center.x + std::cos(a) * 7.5f * scale,
                     center.y + std::sin(a) * 7.5f * scale},
                    {center.x + std::cos(a) * 10.f * scale,
                     center.y + std::sin(a) * 10.f * scale},
                    1.6f * scale, sun);
              }
            })
            .with_ignore_pointer_events());
    // 28px ornaments with the mock's 20px either side of the title, which
    // measures about 236px in Garamond 56. The welcome line is a block
    // below, so it stays flush with the left margin.
    for (int i = 0; i < 2; ++i)
      div(context, mk(root.ent(), 15 + i),
          box(scale, i == 0 ? 38.f : 340.f, 88, 24, 28)
              .with_on_draw_fg(
                  [](RectangleType r) { draw_ornament(r); })
              .with_ignore_pointer_events());
    div(context, mk(root.ent()),
        box(scale, 84, 73, 260, 58)
            .with_label("General Store")
            .with_font("Garamond", pixels(56.f * scale))
            .with_custom_text_color(cream)
            .with_debug_name("shop_title"));
    div(context, mk(root.ent()),
        box(scale, 38, 129, 470, 26)
            .with_label("“Welcome, adventurer! Browse my finest wares.”")
            .with_font("Garamond", pixels(22.f * scale))
            .with_custom_text_color(header_muted)
            .with_debug_name("shop_quote"));

    // The coin purse is a 40px art column and a 120px text column ending on
    // the right margin, and the coin itself is the repo's own 30px asset.
    sprite(context, mk(root.ent()), coin_texture,
           box(scale, 1082, 96, 30, 30)
               .with_ignore_pointer_events()
               .with_debug_name("shop_coin_icon"));
    div(context, mk(root.ent()),
        box(scale, 1122, 78, 120, 48)
            .with_label(format_gold(player_gold))
            .with_font("Garamond", pixels(43.f * scale))
            .with_text_stroke(cream, .4f * scale)
            .with_custom_text_color(cream)
            .with_alignment(TextAlignment::Left)
            .with_debug_name("shop_gold"));
    div(context, mk(root.ent()),
        box(scale, 1122, 126, 120, 20)
            .with_label("YOUR GOLD")
            .with_font("ArchivoMock", pixels(13.f * scale))
            .with_letter_spacing(tracking(2.f))
            .with_custom_text_color(gold_small));

    div(context, mk(root.ent()),
        box(scale, 38, 163, 750, 500)
            .with_on_draw_bg(
                [scale](RectangleType r) { draw_parchment(r, scale); })
            .with_debug_name("shop_wares"));
    // A 54px nav whose last 2px are its bottom rule, so the tabs stretch
    // to 52 and the list head starts under the rule.
    div(context, mk(root.ent()),
        box(scale, 42, 167, 742, 54)
            .with_custom_background(nav_bg)
            .with_on_draw_fg([scale](RectangleType r) {
              afterhours::draw_rectangle(
                  {r.x, r.y + r.height - 2.f * scale, r.width, 2.f * scale},
                  nav_rule);
            })
            .with_ignore_pointer_events()
            .with_debug_name("shop_nav"));

    const std::array<const char *, 2> tab_labels = {{"Buy", "Sell"}};
    const std::array<float, 2> tab_x = {{42.f, 151.f}};
    const std::array<float, 2> tab_w = {{109.f, 105.f}};
    for (size_t i = 0; i < tab_labels.size(); ++i) {
      const bool active = selected_tab == i;
      if (button(context, mk(root.ent(), 110 + static_cast<int>(i)),
                 box(scale, tab_x[i], 167, tab_w[i], 52)
                     .with_label(tab_labels[i])
                     .with_custom_background(active ? parchment_light : nav_bg)
                     .with_corner_radius(0.f)
                     // The active bar runs across the top of the tab. Drawing
                     // it and the divider on the button itself keeps the
                     // focus ring, which paints after the widget, on top.
                     .with_on_draw_fg([scale, active](RectangleType r) {
                       if (active)
                         afterhours::draw_rectangle(
                             {r.x, r.y, r.width, 4.f * scale}, tab_bar);
                       afterhours::draw_rectangle(
                           {r.x + r.width - scale, r.y, scale, r.height},
                           tab_divider);
                     })
                     .with_font("Garamond", pixels(33.f * scale))
                     .with_custom_text_color(active ? tab_ink : tab_muted)
                     .with_alignment(TextAlignment::Center)
                     .with_debug_name("shop_tab_" + std::to_string(i)))) {
        selected_tab = i;
      }
    }
    // margin:auto 20px auto auto, so the tagline ends 20px from the nav's
    // right edge instead of centring over the panel. There's no Garamond
    // italic in the repo, so it stays upright.
    div(context, mk(root.ent()),
        box(scale, 464, 167, 300, 52)
            .with_label(selected_tab == 0 ? "Goods for the road ahead"
                                          : "Selling is closed for now.")
            .with_font("Garamond", pixels(23.f * scale))
            .with_custom_text_color(tagline)
            .with_alignment(TextAlignment::Right)
            .with_ignore_pointer_events()
            .with_debug_name("shop_tab_note"));

    const std::array<const char *, 4> headers = {
        {"ITEM", "TYPE", "STOCK", "PRICE"}};
    const std::array<float, 4> header_x = {{116.f, 382.f, 518.f, 650.f}};
    const std::array<float, 4> header_w = {{245.f, 136.f, 110.f, 100.f}};
    // The native column spread stays. The mock's own row grid leaves 124px
    // dead at the right and puts TYPE 59px from the values under it.
    for (size_t i = 0; i < headers.size(); ++i) {
      div(context, mk(root.ent(), 130 + static_cast<int>(i)),
          box(scale, header_x[i], 224, header_w[i], 28)
              .with_label(headers[i])
              .with_font("ArchivoMock", pixels(13.f * scale))
              .with_letter_spacing(tracking(1.6f))
              .with_custom_text_color(listhead)
              .with_alignment(i >= 2 ? TextAlignment::Right
                                     : TextAlignment::Left));
    }

    for (size_t i = 0; i < buy_items.size(); ++i) {
      auto &item = buy_items[i];
      const bool active = i == selected_item;
      const float y = 255.f + static_cast<float>(i) * 46.f;
      if (button(context, mk(root.ent(), 200 + static_cast<int>(i)),
                 box(scale, 53, y, 720, 46)
                     .with_label("")
                     .with_custom_background(active ? paper_hi : clear)
                     .with_border(active ? row_outline : clear,
                                  active ? 2.f * scale : 0.f)
                     .with_corner_radius(0.f)
                     .with_on_draw_fg([scale, active](RectangleType r) {
                       if (active)
                         afterhours::draw_rectangle(
                             {r.x, r.y, 5.f * scale, r.height}, row_outline);
                       else
                         afterhours::draw_rectangle(
                             {r.x, r.y + r.height - scale, r.width, scale},
                             row_rule);
                     })
                     .with_debug_name("shop_item_" + std::to_string(i)))) {
        selected_item = i;
      }
      div(context, mk(root.ent(), 300 + static_cast<int>(i)),
          box(scale, 66, y + 4, 36, 38)
              .with_on_draw_fg(
                  [index = i, color = item.icon_color](RectangleType r) {
                    draw_item_art(r, index, color);
                  })
              .with_ignore_pointer_events()
              .with_debug_name("shop_icon_" + std::to_string(i)));
      // Every cell gets the same box, so they share a baseline whatever
      // their font size happens to be.
      div(context, mk(root.ent(), 400 + static_cast<int>(i)),
          box(scale, 116, y + 8, 245, 30)
              .with_label(item.name)
              .with_font("Garamond", pixels(25.f * scale))
              .with_text_stroke(ink, .35f * scale)
              .with_custom_text_color(ink)
              .with_alignment(TextAlignment::Left)
              .with_ignore_pointer_events()
              .with_debug_name("shop_name_" + std::to_string(i)));
      div(context, mk(root.ent(), 500 + static_cast<int>(i)),
          box(scale, 382, y + 8, 136, 30)
              .with_label(item.category)
              .with_font("Garamond", pixels(18.f * scale))
              .with_custom_text_color(row_muted)
              .with_alignment(TextAlignment::Left)
              .with_ignore_pointer_events());
      // Low stock is red text on the row. The pill this replaces lifted the
      // number above every other stock value in the column.
      div(context, mk(root.ent(), 600 + static_cast<int>(i)),
          box(scale, 518, y + 8, 110, 30)
              .with_label(std::to_string(item.stock) +
                          (item.stock < 4 ? " left" : ""))
              .with_font("Garamond", pixels(18.f * scale))
              .with_custom_text_color(item.stock < 4 ? red : row_muted)
              .with_alignment(TextAlignment::Right)
              .with_ignore_pointer_events()
              .with_debug_name("shop_stock_" + std::to_string(i)));
      div(context, mk(root.ent(), 700 + static_cast<int>(i)),
          box(scale, 650, y + 8, 100, 30)
              .with_label(std::to_string(item.price) + " G")
              .with_font("Garamond", pixels(25.f * scale))
              .with_text_stroke(ink, .35f * scale)
              .with_custom_text_color(ink)
              .with_alignment(TextAlignment::Right)
              .with_ignore_pointer_events());
    }

    div(context, mk(root.ent()),
        box(scale, 73, 634, 680, 22)
            .with_label(
                "All goods inspected by the Willowbrook Merchants’ Guild.")
            .with_font("Garamond", pixels(17.f * scale))
            .with_custom_text_color(note)
            .with_alignment(TextAlignment::Center));

    // 230 and 252 with 18 between them. The 209/277 split this replaces
    // cramped the detail and left a dead band above the basket's total.
    auto &sel = buy_items[selected_item];
    div(context, mk(root.ent()),
        box(scale, 812, 163, 430, 230)
            .with_on_draw_bg(
                [scale](RectangleType r) { draw_parchment(r, scale); })
            .with_debug_name("shop_detail"));
    // 15px of padding and a 130px art column, so the art box is 116x124
    // with its own glow behind it and the text starts at 957.
    div(context, mk(root.ent()),
        box(scale, 827, 195, 116, 124)
            .with_on_draw_fg([index = selected_item,
                              color = sel.icon_color](RectangleType r) {
              afterhours::begin_scissor_mode(static_cast<int>(r.x),
                                             static_cast<int>(r.y),
                                             static_cast<int>(r.width),
                                             static_cast<int>(r.height));
              afterhours::draw_circle_gradient(
                  static_cast<int>(r.x + r.width * .5f),
                  static_cast<int>(r.y + r.height * .5f), r.width * .62f,
                  art_glow, art_glow_clear);
              afterhours::end_scissor_mode();
              draw_item_art(r, index, color);
            })
            .with_ignore_pointer_events()
            .with_debug_name("shop_detail_art"));
    div(context, mk(root.ent()),
        box(scale, 957, 190, 270, 18)
            .with_label(uppercase(sel.category))
            .with_font("ArchivoMock", pixels(13.f * scale))
            .with_letter_spacing(tracking(1.5f))
            .with_custom_text_color(category_text)
            .with_debug_name("shop_detail_category"));
    div(context, mk(root.ent()),
        box(scale, 957, 210, 270, 38)
            .with_label(sel.name)
            .with_font("Garamond", pixels(33.f * scale))
            .with_text_stroke(ink, .4f * scale)
            .with_custom_text_color(ink)
            .with_debug_name("shop_detail_name"));
    div(context, mk(root.ent()),
        box(scale, 957, 248, 270, 42)
            .with_label(sel.description)
            .with_font("Garamond", pixels(20.f * scale))
            .with_text_overflow(TextOverflow::Wrap)
            .with_custom_text_color(ink)
            .with_debug_name("shop_detail_description"));
    div(context, mk(root.ent()),
        box(scale, 957, 292, 270, 34)
            .with_label(std::to_string(sel.price) + " G")
            .with_font("Garamond", pixels(29.f * scale))
            .with_text_stroke(ink, .4f * scale)
            .with_custom_text_color(ink)
            .with_debug_name("shop_detail_price"));
    if (button(context, mk(root.ent()),
               wood_button(827, 336, 400, 42,
                           selected_tab == 0 ? "+ Add to cart"
                                             : "Sell selected",
                           "shop_add_cart"))) {
      add_selected_to_cart();
    }

    div(context, mk(root.ent()), box(scale, 812, 411, 430, 252)
        .with_on_draw_bg(
            [scale](RectangleType r) { draw_parchment(r, scale); })
        .with_debug_name("shop_basket"));
    // Dropping the invented "Line total" caption is what lets the steppers
    // fit 252px alongside the title rule the mock draws under its h2.
    div(context, mk(root.ent()), box(scale, 834, 426, 220, 36)
        .with_label("Your basket").with_font("Garamond", pixels(33 * scale))
        .with_text_stroke(ink, .35f * scale).with_custom_text_color(ink)
        .with_debug_name("shop_basket_title"));
    div(context, mk(root.ent()), box(scale, 1056, 432, 164, 24)
        .with_label(std::to_string(get_cart_item_count()) + " items")
        .with_font("ArchivoMock", pixels(16 * scale))
        .with_custom_text_color(cart_count)
        .with_alignment(TextAlignment::Right).with_debug_name("shop_cart_count"));
    div(context, mk(root.ent()), box(scale, 834, 466, 386, 1)
        .with_custom_background(basket_rule).with_ignore_pointer_events());
    auto basket_rows = div(context, mk(root.ent()), box(scale, 834, 472, 386, 70)
        .with_flex_direction(FlexDirection::Column).with_overflow(Overflow::Scroll, Axis::Y)
        .with_debug_name("shop_basket_rows"));
    int basket_action = 0;
    size_t action_item = 0;
    for (const auto &ci : cart) {
      const auto &item = buy_items[ci.item_index];
      const int id = static_cast<int>(ci.item_index);
      auto row = div(context, mk(basket_rows.ent(), id), ComponentConfig{}
          .with_size({pixels(386 * scale), pixels(34 * scale)})
          .with_background(Theme::Usage::None).with_corner_radius(0));
      // "Health Potion × 3", with the quantity muted the way the mock's
      // <small> is. The steppers stay, since they're working controls.
      div(context, mk(row.ent(), 0), box(scale, 0, 3, 172, 28)
          .with_styled_label({{item.name, ink},
                              {" × " + std::to_string(ci.quantity),
                               cart_quantity}})
          .with_font("Garamond", pixels(22 * scale))
          .with_custom_text_color(ink).with_debug_name("shop_cart_item_" + std::to_string(id)));
      div(context, mk(row.ent(), 2), box(scale, 244, 3, 106, 28)
          .with_label(std::to_string(item.price * ci.quantity) + " G")
          .with_font("Garamond", pixels(22 * scale)).with_text_stroke(ink, .4f * scale)
          .with_custom_text_color(ink).with_alignment(TextAlignment::Right));
      const auto quantity_button = [&](int key, float x, const char *caption,
                                       const std::string &name, int action) {
        if (!button(context, mk(row.ent(), key), box(scale, x, 3, 28, 28)
            .with_label(caption).with_font("Garamond", pixels(20 * scale))
            .with_custom_background(parchment_light).with_border(panel_border, scale)
            .with_corner_radius(3 * scale).with_custom_text_color(ink)
            .with_debug_name(name + std::to_string(id)))) return;
        basket_action = action;
        action_item = ci.item_index;
      };
      quantity_button(3, 176, "-", "shop_minus_", -1);
      quantity_button(4, 208, "+", "shop_plus_", 1);
      quantity_button(5, 358, "x", "shop_remove_", 2);
    }
    if (cart.empty())
      div(context, mk(basket_rows.ent()), ComponentConfig{}
          .with_size({pixels(386 * scale), pixels(34 * scale)}).with_label("Your basket is empty.")
          .with_font("Garamond", pixels(20 * scale)).with_custom_text_color(note));
    if (basket_action != 0) selected_item = action_item;
    if (basket_action == 1) add_selected_to_cart();
    if (basket_action == -1) remove_selected_from_cart();
    if (basket_action == 2) {
      auto it = std::find_if(cart.begin(), cart.end(), [action_item](const CartItem &item) {
        return item.item_index == action_item;
      });
      if (it != cart.end()) {
        buy_items[action_item].stock += it->quantity;
        status = "Removed " + buy_items[action_item].name;
        cart.erase(it);
      }
    }
    div(context, mk(root.ent()), box(scale, 834, 546, 386, 1)
        .with_custom_background(basket_rule).with_ignore_pointer_events());
    div(context, mk(root.ent()), box(scale, 834, 550, 120, 32)
        .with_label("Total").with_font("Garamond", pixels(30 * scale))
        .with_custom_text_color(ink));
    div(context, mk(root.ent()), box(scale, 1094, 550, 126, 32)
        .with_label(std::to_string(get_cart_total()) + " G")
        .with_font("Garamond", pixels(30 * scale)).with_text_stroke(ink, .4f * scale)
        .with_custom_text_color(ink).with_alignment(TextAlignment::Right).with_debug_name("shop_total"));
    div(context, mk(root.ent()), box(scale, 834, 584, 386, 20)
        .with_label(get_cart_total() > player_gold ? "Not enough gold for this basket" :
            "Gold remaining: " + format_gold(player_gold - get_cart_total()) + " G")
        .with_font("ArchivoMock", pixels(15 * scale))
        .with_custom_text_color(get_cart_total() > player_gold ? red
                                                               : remaining_text)
        .with_debug_name("shop_remaining"));
    // Faded rather than disabled when there's nothing to buy, so the button
    // still answers with the reason instead of going silent.
    if (button(context, mk(root.ent()),
               wood_button(834, 610, 386, 36,
                           cart.empty() ? "Basket empty" : "Purchase goods",
                           "shop_purchase",
                           cart.empty() || get_cart_total() > player_gold)))
      purchase_cart();

    // The circled letters aren't in the atlas either, so each prompt is a
    // drawn ring with the letter centred in the same box. The x positions
    // come from measuring the labels in Archivo 16, which is what makes
    // placing them by hand reliable here.
    const auto key_prompt = [&](afterhours::Entity &parent, int id, float x,
                                float y, const char *letter, const char *label,
                                float w, const char *name) {
      div(context, mk(parent, id),
          box(scale, x, y, 20, 20)
              .with_label(letter)
              .with_on_draw_bg([](RectangleType r) {
                afterhours::draw_ring(r.x + r.width * .5f, r.y + r.height * .5f,
                                      r.width * .42f, r.width * .5f, 32,
                                      footer_text);
              })
              .with_font("ArchivoMockBold", pixels(12.f * scale))
              .with_custom_text_color(footer_text)
              .with_alignment(TextAlignment::Center)
              .with_ignore_pointer_events());
      div(context, mk(parent, id + 1),
          box(scale, x + 26, y - 2, w, 24)
              .with_label(label)
              .with_font("ArchivoMock", pixels(16.f * scale))
              .with_letter_spacing(tracking(.4f))
              .with_custom_text_color(footer_text)
              .with_ignore_pointer_events()
              .with_debug_name(name));
    };
    key_prompt(root.ent(), 900, 38, 684, "A", "Select", 52,
               "shop_footer_left");
    key_prompt(root.ent(), 902, 122, 684, "X", "Add to cart", 78,
               "shop_footer_add");
    key_prompt(root.ent(), 904, 233, 684, "Y", "Remove", 60,
               "shop_footer_remove");
    // Leave stays a real button, with the prompt inside it.
    auto leave = button(context, mk(root.ent()),
                        box(scale, 1148, 680, 94, 28)
                            .with_label("")
                            .with_custom_background(clear)
                            .with_custom_hover_bg(wood_hover)
                            .with_corner_radius(3.f * scale)
                            .with_debug_name("shop_leave"));
    key_prompt(leave.ent(), 0, 2, 4, "B", "Leave shop", 66,
               "shop_footer_leave");
    if (leave)
      closed = true;
    div(context, mk(root.ent()),
        box(scale, 364, 682, 552, 24)
            .with_label(status)
            .with_font("ArchivoMock", pixels(16.f * scale))
            .with_letter_spacing(tracking(.4f))
            .with_custom_text_color(header_muted)
            .with_alignment(TextAlignment::Center)
            .with_ignore_pointer_events()
            .with_debug_name("shop_status"));
  }
};

REGISTER_EXAMPLE_SCREEN(shop_interface, "Game Mockups",
                        "RPG general store with buy/sell and cart",
                        ShopInterfaceScreen)
