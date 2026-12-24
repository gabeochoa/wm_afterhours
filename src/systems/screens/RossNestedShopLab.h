#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <array>
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// The break-ross shop as a WM consumer, built through imm:: rather than
// by including the vendor example. One absolute panel owns the size;
// everything inside it is ordinary flow, so percent buttons read the
// column's content area, the items column expands into what the title
// and footer leave, and the footer is only as tall as its children.
//
// The tree keeps the vendor's w1280/h720 sizing, which is the point:
// resizing rescales each axis, and no number here was tuned for one
// window. Buying something is real state, not a pose, so the badge and
// summary have to agree about what happened.
struct RossNestedShopLab : ScreenSystem<UIContext<InputAction>> {
  int selected = 1;
  int coins = 240;
  bool bought = false;

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(context, entity, theme_presets::neon_dark(),
                              ScreenOptions{
                                  .bg_name = "ross_shop_bg",
                                  .lab_defaults = true,
                              });
    // Padding resolves each side against its own axis, so the horizontal
    // sides want w1280 and the vertical sides h720.
    const auto scaled_padding = [](float x, float y) {
      return Padding{.top = h720(y),
                     .left = w1280(x),
                     .bottom = h720(y),
                     .right = w1280(x)};
    };

    // The absolute panel. Its size is definite on both axes, which is
    // what lets the percent and expand children inside it mean
    // anything. No margins: a percent size subtracts its own margins,
    // and the panel would quietly stop being 64% of the screen.
    auto panel = div(context, mk(frame.root.ent(), 1),
                     ComponentConfig{}
                         .with_size({percent(0.64f), percent(0.82f)})
                         .with_absolute_position(w1280(230.f), h720(64.f))
                         .with_flex_direction(FlexDirection::Column)
                         .with_no_wrap()
                         .with_padding(scaled_padding(24.f, 24.f))
                         .with_gap(h720(12.f))
                         .with_background(Theme::Usage::Surface)
                         .with_border(frame.theme.subtle_border(), 1.f)
                         .with_corner_radius(16.f)
                         .with_debug_name("ross_shop_panel"));

    div(context, mk(panel.ent(), 0),
        ComponentConfig{}
            .with_label("Ross's art shop")
            .with_size({percent(0.70f), h720(42.f)})
            .with_font_size(h720(32.f))
            .with_debug_name("ross_shop_title"));
    div(context, mk(panel.ent(), 1),
        ComponentConfig{}
            .with_label("Fresh supplies for the next painting")
            .with_size({percent(1.f), h720(24.f)})
            .with_font_size(h720(18.f))
            .with_text_color(Theme::Usage::FontMuted)
            .with_debug_name("ross_shop_subtitle"));

    // Anchored to the trailing edge of the panel's content box. It takes
    // no part in the column: absolute children contribute to neither
    // the stacking nor a children()-sized parent.
    div(context, mk(panel.ent(), 2),
        ComponentConfig{}
            .with_label(std::format("{} coins", coins))
            .with_size({w1280(132.f), h720(36.f)})
            .with_absolute_position(AbsoluteAnchor::TrailingTop, pixels(0.f),
                                    pixels(0.f))
            .with_font_size(h720(18.f))
            .with_alignment(TextAlignment::Center)
            .with_custom_background(frame.theme.warning)
            .with_custom_text_color(frame.theme.darkfont)
            .with_corner_radius(18.f)
            .with_debug_name("ross_shop_coins"));

    // expand() height, because children() here would shrink-wrap the
    // buttons and let the footer float up into the middle of the panel.
    auto items = div(context, mk(panel.ent(), 3),
                     ComponentConfig{}
                         .with_size({percent(1.f), expand()})
                         .with_flex_direction(FlexDirection::Column)
                         .with_no_wrap()
                         .with_padding(scaled_padding(16.f, 14.f))
                         .with_gap(h720(10.f))
                         .with_custom_background(frame.theme.raised_surface())
                         .with_corner_radius(12.f)
                         .with_debug_name("ross_shop_items"));

    const std::array<std::pair<const char *, int>, 5> stock = {{
        {"Canvas roll", 40},
        {"Fan brush", 25},
        {"Titanium white", 18},
        {"Prussian blue", 18},
        {"Wooden easel", 120},
    }};
    for (int i = 0; i < static_cast<int>(stock.size()); ++i) {
      // percent(1) is exactly the column's content width at any
      // resolution. The loop index goes to mk(), or one call site would
      // hand back the same entity five times.
      if (button(context, mk(items.ent(), i),
                 ComponentConfig{}
                     .with_label(std::format("{}  ·  {} coins", stock[i].first,
                                             stock[i].second))
                     .with_size({percent(1.f), h720(62.f)})
                     .with_font_size(h720(20.f))
                     .with_background(i == selected
                                          ? Theme::Usage::Primary
                                          : Theme::Usage::Secondary)
                     .with_corner_radius(10.f)
                     .with_debug_name(std::format("ross_shop_item_{}", i)))) {
        selected = i;
        bought = false;
      }
    }

    // children() height: changing the checkout button moves the items
    // column rather than clipping anything. Inside, the summary expands
    // into whatever the button doesn't take.
    auto footer = div(context, mk(panel.ent(), 4),
                      ComponentConfig{}
                          .with_size({percent(1.f), children()})
                          .with_flex_direction(FlexDirection::Row)
                          .with_no_wrap()
                          .with_gap(w1280(16.f))
                          .with_debug_name("ross_shop_footer"));
    div(context, mk(footer.ent(), 0),
        ComponentConfig{}
            .with_label(bought ? std::format("Bought: {}",
                                             stock[selected].first)
                               : std::format("Selected: {}",
                                             stock[selected].first))
            .with_size({expand(), h720(50.f)})
            .with_font_size(h720(19.f))
            .with_text_color(Theme::Usage::FontMuted)
            .with_debug_name("ross_shop_summary"));
    if (button(context, mk(footer.ent(), 1),
               ComponentConfig{}
                   .with_label("Check out")
                   .with_size({w1280(170.f), h720(50.f)})
                   .with_font_size(h720(20.f))
                   .with_background(Theme::Usage::Success)
                   .with_corner_radius(10.f)
                   .with_debug_name("ross_shop_checkout"))) {
      if (coins >= stock[selected].second) {
        coins -= stock[selected].second;
        bought = true;
      }
    }
  }
};

REGISTER_EXAMPLE_SCREEN(ross_nested_shop_lab, "System Demos",
                        "the break-ross shop: an absolute panel holding a "
                        "column of percent buttons",
                        RossNestedShopLab)
