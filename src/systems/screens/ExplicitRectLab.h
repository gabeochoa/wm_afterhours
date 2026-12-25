#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <fmt/format.h>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

struct ExplicitRectLab : ScreenSystem<UIContext<InputAction>> {
  float volume = 0.65f;
  bool fullscreen = true;
  bool vsync = false;
  size_t language = 1;

  ~ExplicitRectLab() override { // reset() doesn't clear it; context is shared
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
    // No header action: the slider must be first for focus.
    lab::header(frame, "Explicit rects, first ring",
                "Absolute controls placed with with_rect, and a column of "
                "labels pinned to one edge.",
                {.title_name = "explicit_rect_title"});

    auto panel = frame.panel(0, 140, 560, 424, "explicit_panel");
    frame.text(panel.ent(), "Controls from an export", 24, 16, 512, 32, 25,
               {.name = "explicit_panel_title"});
    auto slider_result = slider(
        context, mk(panel.ent(), 10), volume,
        ComponentConfig{}
            .with_label("Volume")
            .with_margin(Margin::all(pixels(30))) // rect must not offset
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
    constexpr std::array LABELS{"M", "Master", "Music volume",
                                "Mouse sensitivity",
                                "Monitor (restart required)",
                                "Master volume for every speaker in the bar"};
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

    // Last frame's layout: what the solver did, not what we asked.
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
    auto readout_column =
        [&](float x, float w, float label_w, const char *prefix,
            std::initializer_list<std::pair<std::string, std::string>> rows,
            std::source_location loc = std::source_location::current()) {
          // Caller location: readout keys restart at 0 in every column.
          lab::readouts(frame, x, 600, w, std::vector(rows),
                        {.row_h = 26, .label_w = label_w, .name_prefix = prefix},
                        loc);
        };
    readout_column(20, 340, 80, "explicit_rect",
           {{"Slider", rect_text(slider_result.cmp().rect())},
            {"Nested", rect_text(nested_result.cmp().rect())}});
    readout_column(380, 340, 100, "explicit_rect_b",
           {{"Checkbox", rect_text(checkbox_result.cmp().rect())},
            {"Dropdown", rect_text(dropdown_result.cmp().rect())}});
    readout_column(740, 384, 120, "explicit_edge",
           {{"Div rect x",
             fmt::format("{:.0f} for six, spread {:.1f}px", div_x, rect_spread)},
            {"Text origin x",
             fmt::format("{:.1f} for six, spread {:.1f}px", text_x, text_spread)}});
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
