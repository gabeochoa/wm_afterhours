#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <array>
#include <bitset>
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

struct RoundedDefaultLab : ScreenSystem<UIContext<InputAction>> {
  bool pronounced = true;

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{
            .bg_name = "rounded_default_bg",
            .centered_stage = true,
            .stage_width = 1144,
            .lab_defaults = true,
        });
    const float s = frame.s;
    const float roundness = pronounced ? 0.60f : 0.25f;
    const auto action = lab::header(
        frame, "Rounded corners by default",
        "One rectangle through the raw draw calls, with the corner mask "
        "left off, emptied, or cut in half.",
        {.title_name = "rounded_default_title", .action_w = 170});
    if (frame.button(pronounced ? "Less round" : "More round", action.x,
                     action.y, action.w,
                     {.name = "rounded_default_toggle", .height = action.h}))
      pronounced = !pronounced;

    const auto amber = frame.theme.warning;
    const auto ink = frame.theme.focus;
    const auto bounds_ink = frame.theme.font_muted;
    const auto well =
        afterhours::colors::mix(frame.theme.surface, frame.theme.background,
                                0.5f);

    const auto host = [&](const std::string &name, float x, float y, float w,
                          float h, float inset_x, float inset_y, int key,
                          auto paint) {
      div(context, mk(frame.root.ent(), key),
          frame.layout(x, y, w, h)
              .with_custom_background(well)
              .with_ignore_pointer_events()
              .with_debug_name(name)
              .with_on_draw_fg(
                  [paint, bounds_ink, inset_x, inset_y, s](RectangleType r) {
                    const RectangleType rect{r.x + inset_x * s,
                                             r.y + inset_y * s,
                                             r.width - 2 * inset_x * s,
                                             r.height - 2 * inset_y * s};
                    afterhours::draw_rectangle_lines(rect, bounds_ink);
                    paint(rect);
                  }));
    };

    struct Specimen {
      const char *title;
      const char *name;
      const char *tail; // what follows the roundness in the real call
      const char *note;
    };
    constexpr std::array<Specimen, 3> fills{{
        {"No mask given", "rounded_default_none", ", 12, amber)",
         "All four corners round."},
        {"Explicit empty mask", "rounded_default_empty", ", 12, amber, {})",
         "Square, because you asked."},
        {"Top corners only", "rounded_default_top", ", 12, amber, top)",
         "Top round, bottom square."},
    }};
    const std::bitset<4> top{0b1100};

    const auto cards = lab::grid(0, 138, 3, 3, 368, 292, 388);
    for (int i = 0; i < 3; ++i) {
      const auto card = lab::card(
          frame, cards[i], fills[i].title,
          {.name = std::format("rounded_default_card_{}", i), .key = i * 8});
      host(fills[i].name, card.x + 24, card.y + 50, 320, 168, 16, 14,
           i * 8 + 2, [i, roundness, amber, top](RectangleType rect) {
             if (i == 0)
               afterhours::draw_rectangle_rounded(rect, roundness, 12, amber);
             else if (i == 1)
               afterhours::draw_rectangle_rounded(rect, roundness, 12, amber,
                                                  std::bitset<4>{});
             else
               afterhours::draw_rectangle_rounded(rect, roundness, 12, amber,
                                                  top);
           });
      frame.text(std::format("(rect, {:.2f}f{}", roundness, fills[i].tail),
                 card.x + 24, card.y + 228, 320, 24, 17,
                 {.name = std::format("rounded_default_call_{}", i),
                  .muted = true,
                  .key = i * 8 + 3});
      frame.text(fills[i].note, card.x + 24, card.y + 254, 320, 24, 18,
                 {.key = i * 8 + 4});
    }

    constexpr std::array<Specimen, 3> forms{{
        {"Outline, no mask", "rounded_default_outline", "",
         "The outline defaults the same way."},
        {"Rotated form, no angle", "rounded_default_rotated", "",
         "All corners, and no rotation."},
        {"Rotated form, 14 degrees", "rounded_default_turned", "",
         "An angle still turns it."},
    }};
    const auto lower = lab::grid(0, 446, 3, 3, 368, 250, 388);
    for (int i = 0; i < 3; ++i) {
      const auto card = lab::card(
          frame, lower[i], forms[i].title,
          {.name = std::format("rounded_default_form_{}", i),
           .key = 100 + i * 8});
      host(forms[i].name, card.x + 24, card.y + 50, 320, 148,
           i == 2 ? 40.f : 24.f, i == 2 ? 32.f : 20.f, 102 + i * 8,
           [i, roundness, amber, ink](RectangleType rect) {
             if (i == 0)
               afterhours::draw_rectangle_rounded_lines(rect, roundness, 12,
                                                        ink);
             else if (i == 1)
               afterhours::draw_rectangle_rounded_rotated(rect, roundness,
                                                          12, amber);
             else
               // The angle sits after the mask, so spell the mask out.
               afterhours::draw_rectangle_rounded_rotated(
                   rect, roundness, 12, amber, std::bitset<4>().set(), 14.f);
           });
      frame.text(forms[i].note, card.x + 24, card.y + 208, 320, 24, 18,
                 {.key = 103 + i * 8});
    }
  }
};

REGISTER_EXAMPLE_SCREEN(rounded_default_lab, "System Demos",
                        "rounded rectangles with the corner mask left off, "
                        "emptied, halved, outlined and rotated",
                        RoundedDefaultLab)
