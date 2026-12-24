#pragma once

#include "../../external.h"
#include "../../input_mapping.h"
#include "../../settings.h"
#include "../../theme_presets.h"
#include "../ExampleScreenRegistry.h"
#include <afterhours/ah.h>
#include <afterhours/src/plugins/ui/text_input/text_input.h>
#include <array>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

struct SplitPaneLab : ScreenSystem<UIContext<InputAction>> {
  // The ratios and limits live here; the native panes enforce the limits while dragging.
  float sidebar_ratio = 0.28f;
  float preview_ratio = 0.62f;
  int focused_pane = 1;
  std::array<std::string, 3> drafts{"Notes", "Preview draft",
                                    "Details draft"};
  std::array<int, 3> sent{0, 0, 0};

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    context.theme = afterhours::ui::theme_presets::neon_dark();
    const float s = std::min(context.screen_width / 1280.f, context.screen_height / 720.f);
    const float left = (context.screen_width - 1280 * s) / 2;
    const float top = (context.screen_height - 720 * s) / 2;
    const auto white = afterhours::Color{235, 240, 250, 255};
    const auto muted = afterhours::Color{183, 198, 222, 255};
    const auto bar = afterhours::Color{104, 130, 177, 255};
    const auto panel_a = afterhours::Color{46, 56, 80, 255};
    const auto panel_b = afterhours::Color{28, 34, 50, 255};
    const auto panel_c = afterhours::Color{18, 21, 32, 255};
    UIStylingDefaults::get().set_default_font("AtkinsonMock", pixels(20 * s));
    div(context, mk(entity), ComponentConfig{}
        .with_size({pixels(context.screen_width), pixels(context.screen_height)})
        .with_absolute_position(0, 0).with_custom_background(panel_c).with_corner_radius(0));
    auto root = div(context, mk(entity), ComponentConfig{}
        .with_size({pixels(1280 * s), pixels(720 * s)})
        .with_absolute_position(left, top).with_transparent_bg().with_skip_grid_snap(true)
        .with_debug_name("sp_root"));
    auto box = [&](float x, float y, float w, float h) {
      return ComponentConfig{}.with_size({pixels(w * s), pixels(h * s)})
          .with_absolute_position(x * s, y * s).with_transparent_bg()
          .with_corner_radius(0).with_skip_grid_snap(true);
    };
    auto text = [&](int id, std::string value, float x, float y, float w, float h,
                    float size, afterhours::Color color, const char *debug = "", bool bold = false) {
      div(context, mk(root.ent(), id), box(x, y, w, h).with_label(value)
          .with_font(bold ? "AtkinsonMockBold" : "AtkinsonMock", pixels(size * s))
          .with_alignment(TextAlignment::Left).with_custom_text_color(color)
          .with_ignore_pointer_events().with_debug_name(debug));
    };
    text(0, "Split panes", 48, 10, 620, 40, 36, white, "sp_title", true);
    text(1, "Drag either divider. Preview and Details share the right pane.", 530, 54, 698, 26, 17, muted);
    auto preset = [&](int id, const char *label, float x, float w, const char *debug) {
      return button(context, mk(root.ent(), id), box(x, 20, w, 36).with_label(label)
          .with_font("AtkinsonMock", pixels(18 * s)).with_custom_background(bar)
          .with_custom_text_color(white).with_corner_radius(6 * s).with_debug_name(debug));
    };
    if (preset(10, "Reset 28% / 62%", 728, 180, "sp_reset")) {
      sidebar_ratio = 0.28f;
      preview_ratio = 0.62f;
    }
    if (preset(11, "Narrow sidebar", 916, 148, "sp_narrow")) sidebar_ratio = 0.15f;
    if (preset(12, "Tall preview", 1072, 156, "sp_tall")) preview_ratio = 0.85f;

    // Switchers take no focus: outside every scope.
    const std::array<std::array<const char *, 2>, 3> panes{{
        {{"Sidebar", "sidebar"}}, {{"Preview", "preview"}}, {{"Details", "details"}}}};
    text(2, "Keyboard", 48, 54, 90, 24, 17, muted);
    bool switched = false;
    for (int i = 0; i < 3; ++i) {
      if (button(context, mk(root.ent(), 30 + i),
                 box(142.f + static_cast<float>(i) * 118.f, 50, 110, 28)
                     .with_label(panes[i][0])
                     .with_font("AtkinsonMock", pixels(17 * s))
                     .with_custom_background(i == focused_pane ? bar : panel_a)
                     .with_custom_text_color(white)
                     .with_corner_radius(6 * s)
                     .with_takes_focus(false)
                     .with_skip_tabbing(true)
                     .with_debug_name(std::string("sp_show_") +
                                      panes[i][1]))) {
        focused_pane = i;
        switched = true;
      }
    }

    // The limits go to the widget so it pins mid drag; clamping after the call
    // let the bar overshoot and snap back on alternate frames.
    auto [sidebar, vbar, content] = hsplit_pane(context, mk(root.ent()), sidebar_ratio,
        box(48, 84, 1180, 560).with_custom_background(panel_c).with_debug_name("sp_outer"), 0.15f, 0.55f);
    // restyle carries colour but not roundness -- roundness only lands
    // alongside an explicit corner set, so it is not worth passing here.
    vbar.restyle(context, ComponentConfig{}.with_custom_background(bar));
    vbar.ent().addComponentIfMissing<HasOnDraw>().fg = [white](RectangleType r) {
          afterhours::draw_rectangle({r.x + 1, r.y + r.height / 2 - 16, std::max(1.f, r.width - 2), 32}, white);
        };
    vbar.ent().get<UIComponentDebug>().set("sp_vertical_divider");
    sidebar.restyle(context, ComponentConfig{}.with_custom_background(panel_a));
    auto [preview, hbar, details] = vsplit_pane(context, mk(content.ent()), preview_ratio,
        ComponentConfig{}.with_debug_name("sp_inner"), 0.2f, 0.85f);
    hbar.restyle(context, ComponentConfig{}.with_custom_background(bar));
    hbar.ent().addComponentIfMissing<HasOnDraw>().fg = [white](RectangleType r) {
          afterhours::draw_rectangle({r.x + r.width / 2 - 16, r.y + 1, 32, std::max(1.f, r.height - 2)}, white);
        };
    hbar.ent().get<UIComponentDebug>().set("sp_horizontal_divider");
    preview.restyle(context, ComponentConfig{}.with_custom_background(panel_b));
    details.restyle(context, ComponentConfig{}.with_custom_background(panel_a));

    // Scope is a full-size child; sizes from ratios, not first-frame rects.
    struct PaneFocus {
      bool composer = false;
      bool send = false;
    };
    auto build_pane = [&](ElementResult pane, int index, float w, float h) {
      const size_t i = static_cast<size_t>(index);
      const auto debug = [&](const char *suffix) {
        return std::string("sp_") + panes[i][1] + suffix;
      };
      auto scope_config = box(0, 0, w, h).with_focus_scope().with_debug_name(
          debug("_scope"));
      if (index == focused_pane)
        scope_config.with_border(white, 2.f * s);
      auto scope = div(context, mk(pane.ent(), 0), scope_config);
      if (index == focused_pane)
        context.set_active_focus_scope(scope.id());

      auto pane_text = [&](int id, std::string value, float x, float y,
                           float tw, float th, float size,
                           afterhours::Color color, std::string debug = "",
                           bool bold = false, bool centre = false) {
        div(context, mk(scope.ent(), id),
            box(x, y, tw, th)
                .with_label(value)
                .with_font(bold ? "AtkinsonMockBold" : "AtkinsonMock",
                           pixels(size * s))
                .with_alignment(centre ? TextAlignment::Center
                                       : TextAlignment::Left)
                .with_custom_text_color(color)
                .with_ignore_pointer_events()
                .with_debug_name(debug));
      };
      pane_text(0, panes[i][0], 12, 8, std::max(0.f, w - 24), 30, 24, white,
                debug("_label"), true);
      auto field = text_input(
          context, mk(scope.ent(), 1), drafts[i],
          box(12, 46, std::max(56.f, w - 100.f), 36)
              .with_font("AtkinsonMock", pixels(17 * s))
              .with_custom_background(panel_c)
              .with_custom_text_color(white)
              .with_border(bar, 1.f)
              .with_debug_name(debug("_input")));
      auto &state =
          field.ent().get<afterhours::text_input::HasTextInputState>();
      auto send = button(
          context, mk(scope.ent(), 2),
          box(w - 76, 46, 64, 36)
              .with_label("Send")
              .with_font("AtkinsonMock", pixels(17 * s))
              .with_custom_background(bar)
              .with_custom_text_color(white)
              .with_corner_radius(6 * s)
              .with_debug_name(debug("_send")));
      if (send && !state.text().empty()) {
        sent[i]++;
        state.storage.clear();
        state.cursor_position = 0;
        state.selection_anchor.reset();
        state.scroll_offset_x = 0;
        drafts[i].clear();
      }
      if (h > 140)
        pane_text(3,
                  sent[i] == 0 ? "Nothing sent yet"
                               : fmt::format("Sent {}", sent[i]),
                  12, 94, std::max(0.f, w - 24), 24, 16, muted,
                  debug("_sent"));
      if (h > 180) {
        const auto r = pane.cmp().rect();
        pane_text(4,
                  r.width > 24 * s
                      ? fmt::format("{:.0f} × {:.0f} px", r.width, r.height)
                      : "",
                  12, (h - 30) / 2 + 36, std::max(0.f, w - 24), 30, 24,
                  muted, debug("_size"), false,
                  true);
      }
      return PaneFocus{state.is_focused, context.has_focus(send.id())};
    };

    const float sidebar_w = 1180.f * sidebar_ratio;
    const float content_w = 1180.f - sidebar_w - 4.f;
    const float preview_h = 560.f * preview_ratio;
    const std::array<PaneFocus, 3> focus{
        build_pane(sidebar, 0, sidebar_w, 560),
        build_pane(preview, 1, content_w, preview_h),
        build_pane(details, 2, content_w, 560.f - preview_h - 4.f)};
    // Never follow focus on a switch frame: it is stale.
    std::string keyboard = "Keyboard: outside the panes";
    for (int i = 0; i < 3; ++i) {
      const PaneFocus &pane = focus[i];
      if (!pane.composer && !pane.send)
        continue;
      if (!switched)
        focused_pane = i;
      keyboard = fmt::format("Keyboard: {} {}", panes[i][0],
                             pane.composer ? "composer" : "Send");
    }

    const auto content_rect = content.cmp().rect();
    const float details_share = content_rect.height > 0 ? 100.f * details.cmp().rect().height / content_rect.height : 0.f;
    text(20, fmt::format("Sidebar width: {:.0f}% of workspace", sidebar_ratio * 100), 48, 650, 380, 24, 18, white, "sp_readout");
    text(21, fmt::format("Preview height: {:.0f}% of right pane", preview_ratio * 100), 442, 650, 402, 24, 18, white, "sp_preview_ratio");
    text(22, fmt::format("Details height: {:.1f}% of right pane", details_share), 846, 650, 382, 24, 18, white, "sp_details_ratio");
    text(23, "Sidebar limit 15–55%", 48, 677, 380, 22, 16, muted);
    text(24, "Preview limit 20–85%", 442, 677, 380, 22, 16, muted);
    text(25, "Details take the rest after the 4 px divider.", 846, 677, 382, 22, 16, muted);
    text(26, keyboard + " · Tab stays in the pane · white grips mark the 4 px dividers",
         48, 700, 1180, 20, 15, muted, "sp_keyboard");
  }
};

REGISTER_EXAMPLE_SCREEN(split_pane_lab, "System Demos",
                        "Resizable split panes that remember focus per pane",
                        SplitPaneLab)
