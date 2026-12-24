#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <fmt/format.h>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// Geometry that already exists somewhere else. The controls on the left
// take with_rect directly -- slider, checkbox and dropdown, plus a
// checkbox nested in parent pixels -- and show_initial_focus puts the
// ring on the slider before anyone touches anything, without claiming an
// interaction happened. The column on the right is the plainer promise:
// six labels that have nothing in common but their first letter share one
// left edge.
struct ExplicitRectLab : ScreenSystem<UIContext<InputAction>> {
  float volume = 0.65f;
  bool fullscreen = true;
  bool vsync = false;
  size_t language = 1;

  // UIContext::reset() doesn't clear show_initial_focus yet, and the
  // context is shared. The cycler and the headless harness both destroy
  // the screen they replace, so the ring leaves with this one.
  ~ExplicitRectLab() override {
    if (auto *context = afterhours::EntityHelper::get_singleton_cmp<
            UIContext<InputAction>>())
      context->show_initial_focus = false;
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    context.show_initial_focus = true;
    context.grab_initial_focus = true;
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{
            .bg_name = "explicit_rect_bg",
            .centered_stage = true,
            .stage_width = 1144,
            .lab_defaults = true,
        });
    const float s = frame.s;
    // No header action: the slider has to be the first thing focus can
    // grab, because its ring is half the point of the screen.
    lab::header(frame, "Explicit rects, first ring",
                "Absolute controls placed with with_rect, and a column of "
                "labels pinned to one edge.",
                {.title_name = "explicit_rect_title"});

    auto panel = frame.panel(0, 140, 560, 424, "explicit_panel");
    frame.text(panel.ent(), "Controls from an export", 24, 16, 512, 32, 25,
               {.name = "explicit_panel_title"});
    // The slider carries a 30px margin into with_rect on purpose. A rect
    // is the whole placement, so the margin doesn't offset it.
    auto slider_result = slider(
        context, mk(panel.ent(), 10), volume,
        ComponentConfig{}
            .with_label("Volume")
            .with_margin(Margin::all(pixels(30)))
            .with_rect({24 * s, 68 * s, 512 * s, 48 * s})
            .with_debug_name("explicit_slider"));
    auto checkbox_result = checkbox(
        context, mk(panel.ent(), 11), fullscreen,
        ComponentConfig{}
            .with_label("Fullscreen")
            .with_rect({24 * s, 136 * s, 512 * s, 48 * s})
            .with_debug_name("explicit_checkbox"));
    const std::vector<std::string> languages{"English", "Deutsch",
                                             "Italiano"};
    auto dropdown_result = dropdown(
        context, mk(panel.ent(), 12), languages, language,
        ComponentConfig{}
            .with_label("Language")
            .with_rect({24 * s, 204 * s, 512 * s, 48 * s})
            .with_debug_name("explicit_dropdown"));

    auto group = div(context, mk(panel.ent(), 13),
                     ComponentConfig{}
                         .with_rect({24 * s, 276 * s, 512 * s, 128 * s})
                         .with_custom_background(frame.theme.surface)
                         .with_corner_radius(10 * s)
                         .with_debug_name("explicit_group"));
    frame.text(group.ent(), "A legacy panel, in its own pixels", 18, 12, 476,
               26, 18, {.name = "explicit_group_title", .muted = true});
    auto nested_result = checkbox(
        context, mk(group.ent(), 10), vsync,
        ComponentConfig{}
            .with_label("VSync")
            .with_rect({18 * s, 52 * s, 300 * s, 44 * s})
            .with_debug_name("explicit_nested"));

    auto labels_panel = frame.panel(584, 140, 560, 424, "div_edge_panel");
    frame.text(labels_panel.ent(), "One left edge", 24, 16, 512, 32, 25,
               {.name = "div_edge_title"});
    frame.text(labels_panel.ent(),
               "Fixed divs, TextAlignment::Left, no padding or inset "
               "overrides.",
               24, 52, 512, 24, 16,
               {.name = "div_edge_note", .muted = true});
    auto column = div(context, mk(labels_panel.ent(), 20),
                      frame.layout(24, 92, 512, 264)
                          .with_flex_direction(FlexDirection::Column)
                          .with_background(Theme::Usage::None)
                          .with_debug_name("div_edge_column"));
    constexpr std::array<const char *, 6> LABELS{
        "M",
        "Master",
        "Music volume",
        "Mouse sensitivity",
        "Monitor (restart required)",
        "Master volume for every speaker in the bar",
    };
    std::vector<afterhours::Entity *> divs;
    for (size_t i = 0; i < LABELS.size(); ++i)
      divs.push_back(
          &div(context, mk(column.ent(), static_cast<int>(i)),
               ComponentConfig{}
                   .with_label(LABELS[i])
                   .with_size({pixels(512 * s), pixels(44 * s)})
                   .with_alignment(TextAlignment::Left)
                   .with_custom_background(frame.theme.surface)
                   .with_debug_name(fmt::format("div_edge_{}", i)))
               .ent());
    frame.text(labels_panel.ent(),
               "Every label starts with the same M, so the rendered edge "
               "is the thing to compare.",
               24, 370, 512, 40, 16,
               {.name = "div_edge_caption", .muted = true});

    // Rects and text origins come back from last frame's layout, which is
    // the layout on screen. The readouts say what the solver did, not
    // what this file asked for.
    const auto rect_text = [](const RectangleType &r) {
      return fmt::format("{:.0f},{:.0f}  {:.0f} x {:.0f}", r.x, r.y, r.width,
                         r.height);
    };
    float div_x = divs.front()->get<UIComponent>().rect().x;
    float rect_spread = 0.f;
    float text_x = 0.f;
    float text_spread = 0.f;
    bool have_text = false;
    if (auto *fonts =
            afterhours::EntityHelper::get_singleton_cmp<FontManager>()) {
      for (afterhours::Entity *d : divs) {
        rect_spread = std::max(
            rect_spread, std::abs(d->get<UIComponent>().rect().x - div_x));
        if (const auto origin = resolved_text_origin(
                *d, *fonts, frame.theme, context.screen_height)) {
          if (!have_text) {
            text_x = origin->origin.x;
            have_text = true;
          }
          text_spread =
              std::max(text_spread, std::abs(origin->origin.x - text_x));
        }
      }
    }

    lab::section(frame, {0, 580, 1144, 112}, "",
                 {.name = "explicit_readouts"});
    const std::array<std::pair<std::string, std::string>, 2> left{{
        {"Slider", rect_text(slider_result.cmp().rect())},
        {"Nested", rect_text(nested_result.cmp().rect())},
    }};
    lab::readouts(frame, 20, 600, 340, left,
                  {.row_h = 26, .label_w = 80, .name_prefix = "explicit_rect"});
    const std::array<std::pair<std::string, std::string>, 2> middle{{
        {"Checkbox", rect_text(checkbox_result.cmp().rect())},
        {"Dropdown", rect_text(dropdown_result.cmp().rect())},
    }};
    lab::readouts(frame, 380, 600, 340, middle,
                  {.row_h = 26,
                   .label_w = 100,
                   .name_prefix = "explicit_rect_b"});
    const std::array<std::pair<std::string, std::string>, 2> right{{
        {"Div rect x",
         fmt::format("{:.0f} for six, spread {:.1f}px", div_x, rect_spread)},
        {"Text origin x",
         fmt::format("{:.1f} for six, spread {:.1f}px", text_x, text_spread)},
    }};
    lab::readouts(frame, 740, 600, 384, right,
                  {.row_h = 26, .label_w = 120, .name_prefix = "explicit_edge"});
    lab::status(
        frame,
        fmt::format("Volume {:.0f}%  -  fullscreen {}  -  {}  -  vsync {}  "
                    "-  has_interacted {}",
                    volume * 100.f, fullscreen ? "on" : "off",
                    languages.at(language), vsync ? "on" : "off",
                    context.has_interacted ? "true" : "false"),
        20, 658, 1104, "explicit_status");
  }
};

REGISTER_EXAMPLE_SCREEN(explicit_rect_lab, "System Demos",
                        "with_rect controls, a first-frame focus ring, and "
                        "left-aligned divs on one edge",
                        ExplicitRectLab)
