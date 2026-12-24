#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <array>
#include <format>
#include <string>
#include <string_view>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

struct FocusGroupsLab : ScreenSystem<UIContext<InputAction>> {
  std::array<bool, 6> format{{true, false, false, false, false, false}};
  int page = 0;
  bool visual_order = false;
  std::string status = "Nothing opened or shared yet.";

  // Shared context: destruction is the cleanup both hosts share.
  ~FocusGroupsLab() override {
    if (auto *ctx = afterhours::EntityHelper::get_singleton_cmp<
            UIContext<InputAction>>())
      ctx->tab_order_mode = TabOrderMode::Tree;
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    context.tab_order_mode =
        visual_order ? TabOrderMode::Visual : TabOrderMode::Tree;
    auto frame = begin_screen(context, entity, theme_presets::neon_dark(),
                              ScreenOptions{.bg_name = "focus_groups_bg",
                                            .centered_stage = true,
                                            .stage_width = 1144,
                                            .lab_defaults = true});
    const float s = frame.s;
    lab::header(frame, "Focus groups",
                "One Tab stop for the toolbar, arrows inside it, and Tab "
                "comes back to the tool you left.",
                {.title_name = "focus_groups_title"});

    const auto outside = [&](int id, const std::string &label, float x, float y,
                             float w, const std::string &name) {
      return frame.button(label, x, y, w,
                          {.name = name, .height = 44, .key = id});
    };
    const auto group = [&](int id, float x, float y, float w, float h,
                           FlexDirection dir, float pad, const char *name,
                           bool no_wrap = false) {
      auto config = frame.layout(x, y, w, h)
                        .with_flex_direction(dir)
                        .with_focus_group()
                        .with_gap(pixels(8 * s))
                        .with_padding(Padding::all(pixels(pad * s)))
                        .with_custom_background(frame.theme.raised_surface())
                        .with_corner_radius(12 * s)
                        .with_debug_name(name);
      if (no_wrap)
        config.with_no_wrap();
      return div(context, mk(frame.root.ent(), id), config);
    };
    const auto member = [&](afterhours::Entity &parent, int i,
                            const char *label, float w, bool active,
                            const char *name, bool disabled = false) {
      return button(context, mk(parent, i),
                    ComponentConfig{}
                        .with_size({pixels(w * s), pixels(44 * s)})
                        .with_label(label)
                        .with_font(frame.font, pixels(17 * s))
                        .with_background(active ? Theme::Usage::Primary
                                                : Theme::Usage::Secondary)
                        .with_corner_radius(8 * s)
                        .with_disabled(disabled)
                        .with_skip_grid_snap()
                        .with_debug_name(name));
    };

    lab::section(frame, {0, 138, 1144, 300}, "Document toolbar",
                 {.name = "focus_groups_editor_panel"});
    lab::section(frame, {0, 454, 420, 242}, "Pages (column group)",
                 {.name = "focus_groups_pages_panel"});
    lab::section(frame, {444, 454, 700, 242}, "When position knows better",
                 {.name = "focus_groups_order_panel"});

    if (outside(10, "Open", 20, 204, 130, "focus_groups_open"))
      status = "Opened the harbor notes.";
    auto toolbar = group(11, 170, 192, 740, 68, FlexDirection::Row, 12,
                         "focus_groups_toolbar", true);
    constexpr std::array<const char *, 6> TOOLS{
        "Bold", "Italic", "Link", "Archived", "Quote", "Comment"};
    constexpr std::array<const char *, 6> TOOL_NAMES{
        "focus_groups_bold",     "focus_groups_italic", "focus_groups_link",
        "focus_groups_archived", "focus_groups_quote",  "focus_groups_comment"};
    for (int i = 0; i < 6; ++i)
      if (member(toolbar.ent(), i, TOOLS[i], 110, format[i], TOOL_NAMES[i],
                 i == 3))
        format[i] = !format[i];
    if (outside(12, "Share", 950, 204, 174, "focus_groups_share"))
      status = "Share link ready.";

    std::string focused = "none";
    if (auto opt = UICollectionHolder::getEntityForID(context.focus_id);
        opt.valid() && opt.asE().has<UIComponentDebug>()) {
      focused = opt.asE().get<UIComponentDebug>().name_value;
      constexpr std::string_view PREFIX = "focus_groups_";
      if (focused.starts_with(PREFIX))
        focused = focused.substr(PREFIX.size());
      if (focused.empty())
        focused = "unnamed";
    }
    frame.text(std::format("Focus: {}    Tab: Open, toolbar, Share. "
                           "Arrows walk the tools and skip Archived.",
                           focused),
               20, 276, 1104, 26, 17, {.name = "focus_groups_focus"});
    div(context, mk(frame.root.ent(), 20),
        frame.layout(20, 308, 1104, 112)
            .with_custom_background(frame.theme.raised_surface())
            .with_corner_radius(12 * s)
            .with_ignore_pointer_events()
            .with_debug_name("focus_groups_preview"));
    constexpr std::array<const char *, 3> PAGES{"Cover", "Notes", "Appendix"};
    frame.text("The harbor notes are ready for review.", 44, 324, 700, 34, 24,
               {.bold = format[0], .key = 21});
    const auto on = [&](int i) { return format[i] ? "on" : "off"; };
    frame.text(std::format("Page: {}    Bold {} / Italic {} / Link {} / "
                           "Quote {} / Comment {}",
                           PAGES[page], on(0), on(1), on(2), on(4), on(5)),
               44, 366, 900, 24, 16,
               {.name = "focus_groups_state", .muted = true});
    frame.text(status, 44, 392, 700, 22, 15,
               {.name = "focus_groups_status", .muted = true});

    auto pages = group(30, 20, 510, 190, 176, FlexDirection::Column, 10,
                       "focus_groups_pages");
    constexpr std::array<const char *, 3> PAGE_NAMES{
        "focus_groups_cover", "focus_groups_notes", "focus_groups_appendix"};
    for (int i = 0; i < 3; ++i)
      if (member(pages.ent(), i, PAGES[i], 170, i == page, PAGE_NAMES[i]))
        page = i;
    if (outside(31, "Add page", 236, 510, 164, "focus_groups_add_page"))
      status = "This lab keeps three pages.";
    frame.text("Up and Down move focus here. Enter chooses the page, "
               "because arrows aren't a selection hiding beside focus.",
               236, 570, 164, 110, 16, {.muted = true, .key = 32});

    if (outside(40, visual_order ? "Order: Visual" : "Order: Tree", 464, 510,
                190, "focus_groups_order_toggle"))
      visual_order = !visual_order;
    frame.text("Gamma was built first, then Alpha, then Beta. Tree order "
               "believes the source; Visual reads the row left to right.",
               680, 504, 444, 56, 16, {.muted = true, .key = 41});
    // Deliberately scrambled in the tree, tidy on screen.
    outside(42, "Gamma (built 1st)", 884, 596, 220, "focus_groups_gamma");
    outside(43, "Alpha (built 2nd)", 464, 596, 190, "focus_groups_alpha");
    outside(44, "Beta (built 3rd)", 674, 596, 190, "focus_groups_beta");
    frame.text(std::format("Tab order: {}", visual_order
                                                ? "Alpha, Beta, Gamma"
                                                : "Gamma, Alpha, Beta"),
               464, 658, 500, 24, 16,
               {.name = "focus_groups_order_state", .muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(focus_groups_lab, "System Demos",
                        "a toolbar and a page column as focus groups, "
                        "with tree and visual tab order",
                        FocusGroupsLab)
