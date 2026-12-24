#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/plugins/ui/layout_inspector.h>
#include <array>
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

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
    const auto text = [&](int key, const std::string &label, float h,
                          float size, bool muted = false,
                          const char *name = nullptr, bool wrap = false) {
      auto config = ComponentConfig{}
                        .with_label(label)
                        .with_size({percent(1.f), pixels(h * s)})
                        .with_font(frame.font, pixels(size * s));
      if (wrap)
        config.with_font_size(pixels(size * s))
            .with_text_overflow(TextOverflow::Wrap);
      if (muted)
        config.with_text_color(Theme::Usage::FontMuted);
      if (name)
        config.with_debug_name(name);
      div(context, mk(shop.ent(), key), config);
    };
    text(0, "Art shop", 38, 30, false, "ross_final_title");
    text(1,
         "One button carries with_translate(392, 36). "
         "Click any of them to inspect it.",
         24, 18, true);

    const std::array<std::pair<const char *, int>, 4> stock = {{
        {"Canvas roll", 40}, {"Fan brush", 25}, {"Titanium white", 18},
        {"Wooden easel", 120}}};
    afterhours::EntityID selected_id = -1;
    for (int i = 0; i < 4; ++i) {
      auto config = ComponentConfig{}
                        .with_label(std::format("{}  ·  {} coins", stock[i].first,
                                             stock[i].second))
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

    std::string readout = "…";
    if (auto opt = UICollectionHolder::getEntityForID(selected_id);
        opt.has_value()) {
      const auto layout = opt.asE().get<UIComponent>().rect();
      const auto drawn = final_rect(opt.asE());
      readout = std::format("{} — layout {:.0f}, {:.0f}  ·  final {:.0f}, "
                            "{:.0f}  ·  {:.0f} x {:.0f}",
                            stock[selected].first, layout.x, layout.y, drawn.x,
                            drawn.y, drawn.width, drawn.height);
    }
    text(20, readout, 30, 19, false, "ross_final_readout");
    text(21,
         "Dashed is where layout put it. The solid outline is where it "
         "drew, and the inspector prints both.",
         48, 18, true, nullptr, true);

    // Last child: the inspector draws over the shop, pointer ignored.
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
