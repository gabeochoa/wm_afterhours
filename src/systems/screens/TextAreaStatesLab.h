#pragma once

#include "../../plugins/screen_kit/screen_scaffold.h"
#include <afterhours/src/plugins/ui/text_input/text_input.h>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// text_area in its three states (#158). The editable area takes typing; the
// readonly one focuses and selects but never edits; the disabled one takes
// neither focus nor edits and draws dimmed by the theme's disabled_opacity.
struct TextAreaStatesLab : ScreenSystem<UIContext<InputAction>> {
  std::string editable = "edit me";
  std::string readonly_text = "read only, select me";
  std::string disabled_text = "disabled, no focus";

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{.ink = afterhours::Color{235, 240, 250, 255},
                      .muted = afterhours::Color{167, 182, 206, 255},
                      .root_name = "tas_root",
                      .text_overflow = TextOverflow::Clip,
                      .lab_defaults = true});
    const float s = frame.s;
    const auto area = [&](int id, std::string &value, float y,
                          ComponentConfig config, const std::string &name) {
      text_area(context, mk(frame.root.ent(), id), value,
                ComponentConfig{config}
                    .with_size({pixels(560 * s), pixels(72 * s)})
                    .with_absolute_position(48 * s, y * s)
                    .with_font("AtkinsonMock", pixels(18 * s))
                    .with_custom_text_color(frame.ink)
                    .with_custom_background({29, 38, 56, 255})
                    .with_word_wrap(true)
                    .with_debug_name(name));
    };
    frame.text("Text area states", 48, 32, 560, 26, 26,
               {.name = "tas_title"});
    frame.text("Editable", 48, 84, 560, 26, 19, {.muted = true});
    area(2, editable, 116, ComponentConfig{}, "tas_editable");
    frame.text("Readonly: focus and select work, typing does not", 48, 208,
               560, 26, 19, {.muted = true});
    area(4, readonly_text, 240, ComponentConfig{}.with_readonly(),
         "tas_readonly");
    frame.text("Disabled: no focus, no edits, dimmed by "
               "theme.disabled_opacity",
               48, 332, 560, 26, 19, {.muted = true});
    area(6, disabled_text, 364, ComponentConfig{}.with_disabled(true),
         "tas_disabled");
  }
};

REGISTER_EXAMPLE_SCREEN(text_area_states_lab, "System Demos",
                        "text_area: editable, readonly and disabled states",
                        TextAreaStatesLab)
