#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <array>
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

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
    const auto scaled_padding = [](float x, float y) {
      return Padding{.top = h720(y),
                     .left = w1280(x),
                     .bottom = h720(y),
                     .right = w1280(x)};
    };

    // No margins: a percent size subtracts its own margins.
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

    auto footer = div(context, mk(panel.ent(), 4),
                      ComponentConfig{}
                          .with_size({percent(1.f), children()})
                          .with_flex_direction(FlexDirection::Row)
                          .with_no_wrap()
                          .with_gap(w1280(16.f))
                          .with_debug_name("ross_shop_footer"));
    div(context, mk(footer.ent(), 0),
        ComponentConfig{}
            .with_label(std::format("{}: {}", bought ? "Bought" : "Selected",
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
