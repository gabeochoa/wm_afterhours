#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/plugins/ui/layout_inspector.h>
#include <array>
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// The real LayoutInspector over a shop list whose fan brush button
// carries a flow translate. Layout never heard about that translate, so
// the dashed box is where the solver put the button and the solid
// outline is where it drew; the panel prints both rects because
// final_rect() composes the same transforms the renderer does.
//
// WM doesn't register the inspector as a render system, so this screen
// poses it the way the vendor capture does: enabled, with selected_id
// set, drawn by its own once() from an on_draw_over that runs after
// layout. That means the inspector's click picker isn't running here —
// clicking a stock button sets selected_id instead, which still proves
// the drawn pixels are the ones that take the click.
struct RossFinalRectLab : ScreenSystem<UIContext<InputAction>> {
  int selected = 1;

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(context, entity, theme_presets::neon_dark(),
                              ScreenOptions{
                                  .bg_name = "ross_final_bg",
                                  .lab_defaults = true,
                              });
    const float s = frame.s;

    auto shop = div(context, mk(frame.root.ent(), 1),
                    ComponentConfig{}
                        .with_size({pixels(820 * s), pixels(616 * s)})
                        .with_absolute_position(44 * s, 52 * s)
                        .with_flex_direction(FlexDirection::Column)
                        .with_no_wrap()
                        .with_padding(Padding::all(pixels(28 * s)))
                        .with_gap(pixels(14 * s))
                        .with_background(Theme::Usage::Surface)
                        .with_border(frame.theme.subtle_border(), 1.f)
                        .with_corner_radius(16 * s)
                        .with_debug_name("ross_final_shop"));
    div(context, mk(shop.ent(), 0),
        ComponentConfig{}
            .with_label("Art shop")
            .with_size({percent(1.f), pixels(38 * s)})
            .with_font(frame.font, pixels(30 * s))
            .with_debug_name("ross_final_title"));
    div(context, mk(shop.ent(), 1),
        ComponentConfig{}
            .with_label("One button carries with_translate(392, 36). "
                        "Click any of them to inspect it.")
            .with_size({percent(1.f), pixels(24 * s)})
            .with_font(frame.font, pixels(18 * s))
            .with_text_color(Theme::Usage::FontMuted));

    const std::array<const char *, 4> stock = {
        "Canvas roll  ·  40 coins", "Fan brush  ·  25 coins",
        "Titanium white  ·  18 coins", "Wooden easel  ·  120 coins"};
    const std::array<const char *, 4> names = {"Canvas roll", "Fan brush",
                                               "Titanium white",
                                               "Wooden easel"};
    afterhours::EntityID selected_id = -1;
    for (int i = 0; i < 4; ++i) {
      auto config = ComponentConfig{}
                        .with_label(stock[i])
                        .with_size({pixels(330 * s), pixels(60 * s)})
                        .with_font(frame.font, pixels(19 * s))
                        .with_background(i == 1 ? Theme::Usage::Success
                                                : Theme::Usage::Secondary)
                        .with_corner_radius(10 * s)
                        .with_debug_name(std::format("ross_final_item_{}", i));
      if (i == 1)
        config.with_translate(392 * s, 36 * s);
      auto result = button(context, mk(shop.ent(), 10 + i), config);
      if (result)
        selected = i;
      if (i == selected)
        selected_id = result.ent().id;
    }

    // The same two rects the inspector prints, as screen text: the e2e
    // can assert a label, and a drawn debug panel isn't one. Both come
    // from the library — cmp.rect() and final_rect() — never from the
    // numbers this screen happened to pass in.
    std::string readout = "…";
    if (auto opt = UICollectionHolder::getEntityForID(selected_id);
        opt.has_value()) {
      const auto layout = opt.asE().get<UIComponent>().rect();
      const auto drawn = final_rect(opt.asE());
      readout = std::format("{} — layout {:.0f}, {:.0f}  ·  final {:.0f}, "
                            "{:.0f}  ·  {:.0f} x {:.0f}",
                            names[selected], layout.x, layout.y, drawn.x,
                            drawn.y, drawn.width, drawn.height);
    }
    div(context, mk(shop.ent(), 20),
        ComponentConfig{}
            .with_label(readout)
            .with_size({percent(1.f), pixels(30 * s)})
            .with_font(frame.font, pixels(19 * s))
            .with_debug_name("ross_final_readout"));
    div(context, mk(shop.ent(), 21),
        ComponentConfig{}
            .with_label("Dashed is where layout put it. The solid outline "
                        "is where it drew, and the inspector prints both.")
            .with_size({percent(1.f), pixels(48 * s)})
            .with_font(frame.font, pixels(18 * s))
            .with_font_size(pixels(18 * s))
            .with_text_overflow(TextOverflow::Wrap)
            .with_text_color(Theme::Usage::FontMuted));

    // Last child, ignores the pointer, and draws over what's under it.
    // once() reads the context singleton and the selected entity itself,
    // so the panel, ghost and outline are all vendor pixels.
    div(context, mk(frame.root.ent(), 99),
        ComponentConfig{}
            .with_size({pixels(context.screen_width),
                        pixels(context.screen_height)})
            .with_absolute_position(0.f, 0.f)
            .with_background(Theme::Usage::None)
            .with_corner_radius(0)
            .with_skip_grid_snap()
            .with_ignore_pointer_events()
            .with_debug_name("ross_final_inspector_host")
            .with_on_draw_over([selected_id](RectangleType) {
              LayoutInspector<InputAction> inspector(
                  InputAction::ToggleUILayoutDebug);
              inspector.enabled = true;
              inspector.selected_id = selected_id;
              inspector.once(0.f);
            }));
  }
};

REGISTER_EXAMPLE_SCREEN(ross_final_rect_lab, "System Demos",
                        "the layout inspector pointing at a translated "
                        "button's pixels",
                        RossFinalRectLab)
