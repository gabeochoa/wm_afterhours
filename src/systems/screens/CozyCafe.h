#pragma once

#include "../../external.h"
#include "../../artwork_atlas.h"
#include "../../artwork_frames.h"
#include "../../input_mapping.h"
#include "../../theme_presets.h"
#include "../ExampleScreenRegistry.h"
#include <afterhours/ah.h>
#include <afterhours/src/plugins/ui/menu.h>
#include <afterhours/src/plugins/files.h>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

struct CozyCafeScreen : ScreenSystem<UIContext<InputAction>> {
  // Game state
  float music_volume = 0.7f;
  size_t selected_special = 0;
  int gold_coins = 1347;
  int customers_today = 23;
  int opened_tool = -1;
  std::string status_message = "Guildmate23: need help with the recipe?";

  // Loaded textures
  artwork::Atlas atlas;
  artwork::Sprite star_filled_tex{};
  artwork::Sprite star_empty_tex{};
  artwork::Sprite flower_tex{};
  artwork::Sprite icon_inventory_tex{};
  artwork::Sprite icon_crafting_tex{};

  void load_textures_if_needed() {
    atlas.load("cafe.png");
    star_filled_tex = atlas.sprite(artwork::cafe_frames[0]);
    star_empty_tex = atlas.sprite(artwork::cafe_frames[1]);
    flower_tex = atlas.sprite(artwork::cafe_frames[2]);
    icon_inventory_tex = atlas.sprite(artwork::cafe_frames[3]);
    icon_crafting_tex = atlas.sprite(artwork::cafe_frames[4]);
  }

  std::vector<std::string> daily_specials = {"Lavender Latte", "Honey Toast",
                                             "Matcha Cake"};

  // Colors matching the inspiration exactly
  afterhours::Color kraft_bg{154, 126, 87, 255};       // Kraft paper tan
  afterhours::Color kraft_frame{160, 130, 100, 255};   // Darker kraft border
  afterhours::Color cream_surface{255, 250, 240, 255}; // Warm cream white
  afterhours::Color brown_border{118, 83, 56, 255};    // Panel border brown
  afterhours::Color brown_header{130, 105, 85, 255};   // Title bar brown
  afterhours::Color sage_header{145, 175, 150, 255};   // Customers header sage
  afterhours::Color pink_btn{233, 174, 172, 255};      // Lavender Latte pink
  afterhours::Color mint_btn{182, 201, 152, 255};      // Honey Toast mint
  afterhours::Color tan_btn{216, 184, 135, 255};       // Matcha Cake tan
  afterhours::Color rose_btn{235, 180, 175, 255};      // Serve Next rose
  afterhours::Color dark_text{112, 82, 56, 255};       // Dark sepia text
  afterhours::Color badge_red{199, 131, 112, 255};     // Coral notification badge
  afterhours::Color cream_text{255, 246, 220, 255};    // Painted heading/button fill
  afterhours::Color text_stroke{107, 78, 53, 255};     // Its brown stroke
  afterhours::Color paper_surface{250, 238, 205, 255};
  afterhours::Color panel_left{199, 177, 140, 255};
  afterhours::Color panel_right{173, 189, 155, 255};
  afterhours::Color chat_bg{142, 118, 83, 255};
  afterhours::Color wait_sage{169, 186, 143, 255};
  afterhours::Color wait_rose{229, 170, 160, 255};
  afterhours::Color bar_sage{154, 172, 124, 255};
  afterhours::Color bar_rose{202, 151, 128, 255};
  afterhours::Color petal_pink{224, 178, 158, 62};
  afterhours::Color petal_cream{255, 251, 216, 92};

  struct Customer {
    std::string name;
    std::string order;
    int wait_time;
    float progress;
  };

  std::vector<Customer> waiting_customers = {
      {"Emma", "Cappuccino", 2, 0.5f},
      {"Oliver", "Croissant", 5, 0.14f},
  };

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    load_textures_if_needed();

    const float screen_w = context.screen_width > 0.f
                               ? context.screen_width
                               : Settings::get().get_screen_width();
    const float screen_h = context.screen_height > 0.f
                               ? context.screen_height
                               : Settings::get().get_screen_height();
    const float scale = std::min(screen_w / 1280.f, screen_h / 720.f);
    const float offset_x = (screen_w - 1280.f * scale) / 2;
    const float offset_y = (screen_h - 720.f * scale) / 2;
    auto ax = [=](float v) { return offset_x + v * scale; };
    auto ay = [=](float v) { return offset_y + v * scale; };
    auto px = [=](float v) { return pixels(v * scale); };

    UIStylingDefaults::get().set_default_font("GaeguMock", px(18));
    Theme theme;
    theme.font = dark_text;
    theme.darkfont = cream_surface;
    theme.font_muted = afterhours::Color{100, 85, 70, 255};
    theme.background = kraft_bg;
    theme.surface = cream_surface;
    theme.primary = brown_header;
    theme.secondary = sage_header;
    theme.accent = rose_btn;
    theme.error = badge_red;
    theme.corner_radius = 8.f * scale;
    context.set_theme(theme);

    auto outline = [=](float radius, float thickness, afterhours::Color color) {
      return [=](RectangleType rect) {
        const float width = thickness * scale;
        rect.x += width / 2;
        rect.y += width / 2;
        rect.width -= width;
        rect.height -= width;
        const float roundness = std::clamp(
            2 * (radius * scale - width / 2) / std::min(rect.width, rect.height),
            0.f, 1.f);
        afterhours::draw_rectangle_rounded_lines_ex(rect, roundness, 24, width,
                                                   color);
      };
    };
    const float board_map_s = 700.f / 1048.f;
    auto mx = [=](float x) { return 290.f + (x - 116.f) * board_map_s; };
    // The board mapping squeezes widths into the portrait stage, which is
    // fine for the paper and panels but turns every circle into an ellipse.
    // Anything that should stay square, and the controls and text inside
    // those panels, use sbox stage pixels instead.
    auto box = [&](float x, float y, float w, float h,
                   afterhours::Color color, float radius = 0.f) {
      return ComponentConfig{}
          .with_size({px(w * board_map_s), px(h)})
          .with_absolute_position(ax(mx(x)), ay(y))
          .with_custom_background(color)
          .with_corner_radius(radius * scale);
    };
    auto sbox = [&](float x, float y, float w, float h,
                    afterhours::Color color, float radius = 0.f) {
      return ComponentConfig{}
          .with_size({px(w), px(h)})
          .with_absolute_position(ax(x), ay(y))
          .with_custom_background(color)
          .with_corner_radius(radius * scale);
    };
    // Sizes here are real now; the old 0.82 factor made the header land
    // near 13px and hid what every call site actually asked for.
    auto label = [&](int id, const std::string &value, float x, float y,
                     float w, float h, float size,
                     afterhours::Color color, const char *name = "",
                     const char *font = "GaeguMock",
                     TextAlignment alignment = TextAlignment::Left,
                     float stroke = 0.f,
                     TextOverflow overflow = TextOverflow::Clip) {
      div(context, mk(entity, id),
          sbox(x, y, w, h, {0, 0, 0, 0})
              .with_label(value)
              .with_font(font, px(size))
              .with_custom_text_color(color)
              .with_text_stroke(text_stroke, stroke * scale)
              .with_alignment(alignment)
              .with_text_overflow(overflow)
              .with_letter_spacing(0)
              .with_ignore_pointer_events()
              .with_debug_name(name));
    };
    auto image = [&](int id, const artwork::Sprite &image,
                     float x, float y, float w, float h, const char *name) {
      if (image.texture.id == 0) return;
      sprite(context, mk(entity, id), image.texture, image.source,
             sbox(x, y, w, h, {0, 0, 0, 0})
                 .with_ignore_pointer_events()
                 .with_debug_name(name));
    };
    // Pill depth from the mock: a pale capsule along the top inside edge.
    // Callers pair it with a soft under-shadow and their own outline.
    auto pill_highlight = [=](RectangleType r) {
      afterhours::draw_rectangle_rounded(
          {r.x + 20 * scale, r.y + 4 * scale, r.width - 40 * scale,
           9 * scale},
          1.f, 12, {255, 255, 255, 94}, RoundedCorners().all_round());
    };
    // The mock's double panel border: the heavy outline plus a fine inset
    // line following the same corners.
    auto panel_border = [=](RectangleType r) {
      outline(36, 3, brown_border)(r);
      outline(31, 1.5f, {116, 83, 56, 150})(
          {r.x + 7 * scale, r.y + 7 * scale, r.width - 14 * scale,
           r.height - 14 * scale});
    };

    // ========== BACKGROUND AND PAPER BOARD ==========
    div(context, mk(entity),
        ComponentConfig{}
            .with_size({pixels(screen_w), pixels(screen_h)})
            .with_corner_radius(0)
            .with_on_draw_bg([](RectangleType r) {
              afterhours::draw_rectangle_gradient_v(r, {157, 131, 94, 255},
                                                    {137, 109, 76, 255});
            })
            .with_background(Theme::Usage::None)
            .with_debug_name("cafe_background"));
    div(context, mk(entity),
        box(116, 15, 1048, 690, paper_surface, 38)
            .with_soft_shadow(0, 6 * scale, 0, {110, 83, 52, 45})
            .with_on_draw_fg([scale, outline, pink = petal_pink,
                              cream = petal_cream](RectangleType r) {
              // Grain, petals, and the corner tape, all deterministic so
              // screenshots don't shimmer between runs. The mock layers a
              // turbulence filter here; a few dozen low-alpha marks get
              // most of the warmth without new art.
              for (int i = 0; i < 140; ++i) {
                const float x = r.x + static_cast<float>((i * 173) % 660 + 20) * scale;
                const float y = r.y + static_cast<float>((i * 97) % 650 + 20) * scale;
                afterhours::draw_circle(static_cast<int>(x), static_cast<int>(y),
                                        1.2f * scale, {150, 120, 82, 26});
              }
              for (int i = 0; i < 30; ++i) {
                const float x = r.x + static_cast<float>((i * 197) % 640 + 30) * scale;
                const float y = r.y + static_cast<float>((i * 109) % 630 + 30) * scale;
                afterhours::draw_ellipse(
                    static_cast<int>(x), static_cast<int>(y),
                    static_cast<float>(i % 3 + 3) * scale,
                    static_cast<float>(i % 6 + 4) * scale,
                    i % 4 == 0 ? pink : cream);
              }
              afterhours::draw_rectangle_pro(
                  {r.x + 682 * scale, r.y + 678 * scale, 63 * scale, 21 * scale},
                  {31.5f * scale, 10.5f * scale}, -43.f, {248, 232, 188, 150});
              outline(38, 4, {107, 78, 52, 255})(r);
            })
            .with_debug_name("paper_board"));

    // ========== HEADER ==========
    // Title with flower symbol
    // Flower icon
    image(9, flower_tex, 306, 40, 38, 38, "flower_icon");
    label(10, "Blossom Cafe", 346, 30, 272, 58, 44, cream_text,
          "cafe_title", "GaeguMock", TextAlignment::Left, 2.f);
    // Neither source has a coin in the gold pill; the text carries it.
    div(context, mk(entity),
        sbox(628, 42, 140, 52, {255, 247, 222, 255}, 16)
            .with_on_draw_fg(outline(16, 2, brown_border))
            .with_debug_name("gold_pill"));
    label(21, "Gold: " + std::to_string(gold_coins), 638, 52, 120, 32,
          22, dark_text, "gold_text", "GaeguMock", TextAlignment::Center);
    div(context, mk(entity),
        sbox(782, 37, 190, 68, {255, 247, 222, 255}, 16)
            .with_on_draw_fg(outline(16, 2, brown_border))
            .with_debug_name("rating_box"));
    label(31, "Rating:", 790, 44, 70, 26, 20, dark_text, "rating_value");
    for (int i = 0; i < 5; ++i) {
      image(33 + i, i < 4 ? star_filled_tex : star_empty_tex,
            864.f + i * 19.f, 47, 18, 18, "rating_star");
    }
    label(32, "Customers Served: " + std::to_string(customers_today),
          782, 76, 190, 24, 17, dark_text, "served_text", "GaeguMock",
          TextAlignment::Center);

    // ========== LEFT PANEL: Today's Specials ==========
    // Center content to better match square inspiration on widescreen
    div(context, mk(entity),
        box(149, 125, 465, 390, panel_left, 36)
            .with_soft_shadow(4 * scale, 7 * scale, 0, {110, 83, 52, 55})
            .with_on_draw_fg(panel_border)
            .with_debug_name("specials_panel"));
    label(100, "Today's Specials", 312, 132, 311, 60, 38, cream_text,
          "specials_title", "GaeguMock", TextAlignment::Center, 2.f);
    div(context, mk(entity),
        box(166, 203, 429, 292, {255, 249, 227, 255}, 22)
            .with_on_draw_fg(outline(22, 2, {158, 130, 91, 255}))
            .with_debug_name("specials_inner"));
    const afterhours::Color menu_colors[] = {pink_btn, mint_btn, tan_btn};
    const char *descriptions[] = {"", "", ""};
    // Full pills with real gaps between them, which also closes the dead
    // cream band that used to sit under Promote.
    for (size_t i = 0; i < daily_specials.size(); ++i) {
      const bool selected = i == selected_special;
      const float y = 224.f + static_cast<float>(i) * 67.f;
      if (button(context, mk(entity, 110 + static_cast<int>(i)),
                 sbox(346, y, 241, 52, menu_colors[i], 26)
                     .with_label(daily_specials[i])
                     .with_font("GaeguMock", px(30))
                     .with_custom_text_color(cream_text)
                     .with_text_stroke(text_stroke, 1.6f * scale)
                     .with_alignment(TextAlignment::Center)
                     .with_soft_shadow(0, 4 * scale, 0, {164, 140, 102, 90})
                     .with_on_draw_fg([=](RectangleType r) {
                       pill_highlight(r);
                       outline(26, selected ? 3.5f : 2.5f, brown_border)(r);
                     })
                     .with_debug_name("special_" + std::to_string(i)))) {
        selected_special = i;
      }
      label(130 + static_cast<int>(i), "", 346, y + 8, 241, 33, 30, dark_text, "special_name", "GaeguMock");
      label(140 + static_cast<int>(i), descriptions[i], 356, y + 31,
            220, 20, 15, dark_text, "special_description");
    }
    auto promote = button(context, mk(entity, 120),
               sbox(346, 428, 241, 47, {241, 229, 198, 255}, 14)
                   .with_label("Promote Special")
                   .with_font("GaeguMock", px(26))
                   .with_custom_text_color(cream_text)
                   .with_text_stroke(text_stroke, 1.4f * scale)
                   .with_alignment(TextAlignment::Center)
                   .with_soft_shadow(0, 3 * scale, 0, {164, 140, 102, 80})
                   .with_on_draw_fg([=](RectangleType r) {
                     pill_highlight(r);
                     outline(14, 2.5f, brown_border)(r);
                     // The mock's little clock, in the space the label leaves.
                     const float cx = r.x + r.width - 24 * scale;
                     const float cy = r.y + r.height / 2;
                     afterhours::draw_circle(static_cast<int>(cx),
                                             static_cast<int>(cy), 13 * scale,
                                             {255, 249, 227, 255});
                     afterhours::draw_circle_lines(static_cast<int>(cx),
                                                   static_cast<int>(cy),
                                                   13 * scale, {119, 91, 62, 255});
                     afterhours::draw_line_ex({cx, cy}, {cx, cy - 8 * scale},
                                              2.5f * scale, {119, 91, 62, 255});
                     afterhours::draw_line_ex({cx, cy}, {cx + 6 * scale, cy + 3 * scale},
                                              2.5f * scale, {119, 91, 62, 255});
                   })
                   .with_debug_name("promote_special"));
    promote.ent().get<HasLabel>().text_x_offset = -16 * scale;
    if (promote) {
      gold_coins += 25;
      status_message = daily_specials[selected_special] + " promoted";
    }
    label(121, "", 356, 476, 220, 18, 17, dark_text, "promotion_reward");

    // ========== RIGHT PANEL: Customers ==========
    div(context, mk(entity, 200),
        box(644, 125, 490, 390, panel_right, 36)
            .with_soft_shadow(4 * scale, 7 * scale, 0, {110, 83, 52, 55})
            .with_on_draw_fg(panel_border)
            .with_debug_name("customers_panel"));
    label(201, "Customers", 643, 132, 327, 60, 38, cream_text,
          "customers_title", "GaeguMock", TextAlignment::Center, 2.f);
    label(203, "", 850, 149, 100, 29, 22, dark_text, "waiting_count");
    div(context, mk(entity, 202),
        box(661, 203, 453, 292, {255, 249, 227, 255}, 22)
            .with_on_draw_fg(outline(22, 2, {158, 130, 91, 255}))
            .with_debug_name("customers_inner"));

    // The original has no row cards at all, just names, wait pills, and
    // small bars on the cream inner. The row element stays as transparent
    // bounds, and there's still no "Patience" caption: the design test
    // asserts its absence on purpose.
    for (size_t i = 0; i < waiting_customers.size(); ++i) {
      const auto &customer = waiting_customers[i];
      const float y = 220.f + static_cast<float>(i) * 92.f;
      const int id = 210 + static_cast<int>(i) * 20;
      const bool low = customer.progress < .35f;
      div(context, mk(entity, id),
          sbox(678, y, 258, 78, {0, 0, 0, 0})
              .with_ignore_pointer_events()
              .with_debug_name("customer_row_" + std::to_string(i)));
      div(context, mk(entity, id + 2),
          sbox(678, y + 8, 220, 32, {0, 0, 0, 0})
              .with_label(customer.name + " - " + customer.order)
              .with_font("GaeguMock", px(24))
              .with_letter_spacing(-.7f * scale)
              .with_custom_text_color(dark_text)
              .with_ignore_pointer_events().with_debug_name("cust_name"));
      label(id + 3, "", 678, y + 38, 180, 20, 19, dark_text, "cust_order");
      div(context, mk(entity, id + 12),
          sbox(888, y + 6, 48, 30,
               low ? wait_rose : wait_sage,
               7)
              .with_on_draw_fg(outline(7, 2, {124, 91, 60, 255}))
              .with_ignore_pointer_events());
      label(id + 4, std::to_string(customer.wait_time) + "m",
            888, y + 8, 48, 26, 20, dark_text, "customer_wait", "GaeguMock",
            TextAlignment::Center);
      label(id + 5, "", 678, y + 58, 90, 20, 17, dark_text, "patience_label");
      div(context, mk(entity, id + 6),
          sbox(728, y + 58, 170, 8, {211, 195, 158, 255}, 4)
              .with_on_draw_fg(outline(4, 1, {164, 147, 112, 255}))
              .with_debug_name("prog_bg_" + std::to_string(i)));
      if (customer.progress > 0) {
        div(context, mk(entity, id + 7),
            sbox(728, y + 58, 170 * customer.progress, 8,
                 low ? bar_rose : bar_sage,
                 4)
                .with_debug_name("prog_fill_" + std::to_string(i)));
      }
      label(id + 8, "", 902, y + 54, 40, 20, 17, dark_text, "patience_value");
    }
    if (button(context, mk(entity),
               sbox(686, 430, 239, 54,
                    waiting_customers.empty() ? panel_left : rose_btn, 27)
                   .with_label("Serve Next")
                   .with_font("GaeguMock", px(36))
                   .with_custom_text_color(cream_text)
                   .with_text_stroke(text_stroke, 1.8f * scale)
                   .with_alignment(TextAlignment::Center)
                   .with_disabled(waiting_customers.empty())
                   .with_soft_shadow(0, 4 * scale, 0, {164, 140, 102, 90})
                   .with_on_draw_fg([=](RectangleType r) {
                     pill_highlight(r);
                     outline(27, 2.5f, brown_border)(r);
                   })
                   .with_debug_name("serve_next"))) {
      ++customers_today;
      gold_coins += 12;
      status_message = "Served " + waiting_customers.front().name + "'s order";
      waiting_customers.erase(waiting_customers.begin());
    }
    label(251, "", 696, 486, 220, 16, 16, dark_text, "serve_reward");
    if (waiting_customers.empty()) {
      label(260, "All orders served", 664, 296, 284, 44, 30,
            dark_text, "queue_empty", "GaeguMock", TextAlignment::Center);
      label(261, "", 694, 344,
            224, 24, 18, dark_text, "queue_empty_detail");
    }

    // ========== MUSIC SLIDER ==========
    // Slider, track, and label all start at 318, in line with the chat box
    // under them; the group used to start in three different places.
    slider(context, mk(entity), music_volume,
           sbox(318, 534, 332, 36, {0, 0, 0, 0}, 18)
               .with_debug_name("music_slider"),
           SliderHandleValueLabelPosition::None);
    div(context, mk(entity),
        sbox(318, 545, 332, 14, {116, 81, 53, 255}, 7)
            .with_ignore_pointer_events()
            .with_debug_name("music_track"));
    if (music_volume > 0) {
      div(context, mk(entity),
          sbox(318, 545, 332 * music_volume, 14, {178, 196, 140, 255}, 7)
              .with_ignore_pointer_events()
              .with_debug_name("music_fill"));
    }
    div(context, mk(entity, 302),
        sbox(318, 545, 332, 14, {0, 0, 0, 0}, 7)
            .with_on_draw_fg(outline(7, 2, brown_border))
            .with_ignore_pointer_events());
    div(context, mk(entity),
        sbox(318 + 332 * music_volume - 14, 538, 28, 28, {187, 203, 149, 255}, 14)
            .with_on_draw_fg([=](RectangleType r) {
              afterhours::draw_circle(
                  static_cast<int>(r.x + 9 * scale),
                  static_cast<int>(r.y + r.height / 2), 6 * scale,
                  {218, 224, 173, 255});
              outline(14, 2.5f, brown_border)(r);
            })
            .with_ignore_pointer_events()
            .with_debug_name("music_handle"));
    label(303, "Music: " + std::to_string(static_cast<int>(
                                std::round(music_volume * 100))) + "%",
          318, 574, 170, 28, 24, cream_text, "music_label", "GaeguMock",
          TextAlignment::Left, 1.4f);

    // ========== CHAT BOX ==========
    label(399, "", 318, 575, 180, 27, 24, dark_text,
          "guild_chat_title", "GaeguMock");
    div(context, mk(entity),
        sbox(314, 605, 363, 78, chat_bg, 12)
            .with_on_draw_fg(outline(12, 2, brown_border))
            .with_debug_name("chat_box"));
    // Full messages with real ellipsis overflow, rather than strings the
    // source had already cut off with "...".
    const char *messages[] = {status_message.c_str(),
                             "DevTeam_Support: Check out the new update!"};
    for (int i = 0; i < 2; ++i) {
      const float y = 616.f + static_cast<float>(i) * 30.f;
      div(context, mk(entity, 405 + i),
          sbox(326, y + 2, 23, 23, i == 0 ? mint_btn : pink_btn, 11.5f)
              .with_label(i == 0 ? "G" : "D")
              .with_font("GaeguMock", px(14))
              .with_custom_text_color(dark_text)
              .with_alignment(TextAlignment::Center)
              .with_ignore_pointer_events());
      label(401 + i, messages[i], 357, y, 312, 27, 16, cream_surface,
            i == 0 ? "chat_status" : "chat_support", "ArchivoMock",
            TextAlignment::Left, 0.f, TextOverflow::Ellipsis);
    }

    // ========== BOTTOM RIGHT: Icons with Badges ==========
    // Connected to right panel via consistent positioning
    // Bottom-right icon buttons - data-driven
    struct IconBtn {
      int id;
      artwork::Sprite *texture;
      const char *name;
      const char *badge;
      const char *detail;
    };
    const IconBtn tools[] = {{500, &icon_inventory_tex, "Inventory", "2", "2 notices"},
                             {510, nullptr, "Research", "!", "1 recipe note"},
                             {520, &icon_crafting_tex, "Crafting", nullptr, "No notices"}};
    for (size_t i = 0; i < 3; ++i) {
      const auto &tool = tools[i];
      const float x = 744.f + static_cast<float>(i) * 86.f;
      if (button(context, mk(entity, tool.id),
                 sbox(x, 584, 64, 62, {250, 237, 206, 255}, 14)
                     .with_soft_shadow(0, 3 * scale, 0, {164, 140, 102, 70})
                     .with_on_draw_fg(outline(14, 2, brown_border))
                     .with_debug_name(std::string("tool_") + tool.name))) {
        opened_tool = static_cast<int>(i);
        status_message = std::string(tool.name) + " opened";
      }
      if (i != 1) {
        image(tool.id + 1, *tool.texture, x + 6, 589, 52, 52, "tool_icon");
      } else {
        div(context, mk(entity, tool.id + 1),
            sbox(x + 8, 591, 48, 48, {0, 0, 0, 0})
                .with_ignore_pointer_events()
                .with_on_draw_fg([=](RectangleType r) {
                  afterhours::draw_rectangle_rounded(
                      {r.x, r.y, r.width, r.height}, .14f, 8,
                      {118, 83, 56, 255});
                  afterhours::draw_rectangle_rounded(
                      {r.x + 3 * scale, r.y + 3 * scale,
                       r.width - 6 * scale, r.height - 6 * scale},
                      .1f, 8, {255, 249, 227, 255});
                  afterhours::draw_line_ex({r.x + r.width / 2, r.y + 4 * scale},
                                     {r.x + r.width / 2, r.y + r.height - 4 * scale},
                                     2 * scale, {118, 83, 56, 255});
                  for (int line = 0; line < 3; ++line) {
                    const float y = r.y + (12.f + static_cast<float>(line) * 8.f) * scale;
                    afterhours::draw_line_ex({r.x + 7 * scale, y},
                                       {r.x + 16 * scale, y}, 2 * scale,
                                       {154, 172, 124, 255});
                    afterhours::draw_line_ex({r.x + 26 * scale, y},
                                       {r.x + 35 * scale, y}, 2 * scale,
                                       {154, 172, 124, 255});
                  }
                })
                .with_debug_name("research_book"));
      }
      if (tool.badge) {
        div(context, mk(entity, tool.id + 2),
            sbox(x + 48, 574, 28, 28, badge_red, 14)
                .with_label(tool.badge)
                .with_font("GaeguMock", px(19))
                .with_custom_text_color(cream_surface)
                .with_alignment(TextAlignment::Center)
                .with_on_draw_fg(outline(14, 2, {149, 113, 87, 255}))
                .with_ignore_pointer_events()
                .with_debug_name(std::string("notices_") + tool.name));
      }
      div(context, mk(entity, tool.id + 3),
          sbox(x - 12, 650, 88, 26, {0, 0, 0, 0})
              .with_label(tool.name)
              .with_font("GaeguMock", px(18))
              .with_custom_text_color(cream_text)
              .with_text_stroke(text_stroke, 1.2f * scale)
              .with_alignment(TextAlignment::Center)
              .with_ignore_pointer_events());
      div(context, mk(entity, tool.id + 4),
          sbox(x - 6, 678, 76, 18, {0, 0, 0, 0})
              .with_label("")
              .with_font("GaeguMock", px(15))
              .with_custom_text_color(dark_text)
              .with_alignment(TextAlignment::Center)
              .with_ignore_pointer_events());
    }
    bool tool_open = opened_tool >= 0;
    auto tool_panel = popover(context, mk(entity),
        {ax(310), ay(687), 360 * scale, 0}, tool_open,
        overlay::Placement::Above,
        ComponentConfig{}.with_size({px(360), px(112)})
            .with_custom_background(cream_surface).with_corner_radius(12 * scale)
            .with_render_layer(10).with_on_draw_fg(outline(12, 2, brown_border))
            .with_debug_name("tool_details"));
    if (!tool_open) { opened_tool = -1; return; }
    const auto &tool = tools[opened_tool];
    div(context, mk(tool_panel.ent()),
        ComponentConfig{}.with_size({px(260), px(28)}).with_absolute_position(pixels(12 * scale), pixels(5 * scale)).with_transparent_bg()
            .with_label(std::string(tool.name) + " opened")
            .with_font("GaeguMock", px(27))
            .with_custom_text_color(dark_text)
            .with_render_layer(11));
    const char *details[] = {"Pantry: stock check due\nStorage: shelf labels ready",
                              "Recipe notebook: try a lavender latte.",
                              "Your crafting station has no new notices."};
    div(context, mk(tool_panel.ent()),
        ComponentConfig{}.with_size({px(330), px(61)}).with_absolute_position(pixels(13 * scale), pixels(41 * scale)).with_transparent_bg()
            .with_label(details[opened_tool])
            .with_font("GaeguMock", px(18))
            .with_custom_text_color(dark_text)
            .with_render_layer(11));
    if (button(context, mk(tool_panel.ent(), 603),
               ComponentConfig{}.with_size({px(84), px(30)}).with_absolute_position(pixels(268 * scale), pixels(6 * scale)).with_custom_background(panel_left).with_corner_radius(8 * scale)
                   .with_label("Close")
                   .with_font("GaeguMock", px(17))
                   .with_custom_text_color(dark_text)
                   .with_alignment(TextAlignment::Center)
                   .with_render_layer(12)
                   .with_debug_name("tool_close"))) {
      opened_tool = -1;
    }
  }
};

REGISTER_EXAMPLE_SCREEN(cozy_cafe, "Game Mockups",
                        "Cozy cafe simulation game menu", CozyCafeScreen)
