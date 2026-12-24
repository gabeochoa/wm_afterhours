#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <format>
#include <string>
#include <vector>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// A document app whose path is six segments deep and whose toolbar only
// has 360px for it. The widget decides what survives — home, the parent
// and the current file, with the middle behind a "..." that still lists
// what it hid — and the chevrons step sideways into sibling folders and
// files, which is most of what a breadcrumb is for.
//
// The sibling dropdown starts open through the widget's own
// HasBreadcrumbState, the same fields its chevron sets, because a
// collapsed trail with two chevrons doesn't show the second half of the
// feature. Everything after that is ordinary input, and the page below
// follows the path so a pick that changed nothing would be obvious.
struct WpBreadcrumbOverflowLab : ScreenSystem<UIContext<InputAction>> {
  static std::vector<BreadcrumbItem> deep_path() {
    return {
        {.label = "Home"},
        {.label = "Documents"},
        {.label = "Writing"},
        {.label = "Quarterly reports"},
        {.label = "Drafts", .siblings = {"Archive", "Drafts", "Published"}},
        {.label = "Tuesday notes",
         .siblings = {"Monday notes", "Tuesday notes", "Wednesday notes",
                      "Appendix"}},
    };
  }

  std::vector<BreadcrumbItem> items = deep_path();
  size_t current = 5;
  bool pose_dropdown = true;
  bool shared = false;

  // What the page says, keyed by where the trail ended up. Folders get a
  // sentence about what they hold rather than a document that isn't open.
  static std::pair<const char *, const char *> page_for(const std::string &at) {
    if (at == "Wednesday notes")
      return {"The numbers moved up, the appendix kept the detail, and "
              "two of the three open questions closed themselves on "
              "Wednesday morning.",
              "Still open: a date anyone believes."};
    if (at == "Monday notes")
      return {"First pass at the quarterly report. The opening argues "
              "with itself for two pages before it says anything.",
              "Superseded by Tuesday's draft, kept for the figures."};
    if (at == "Appendix")
      return {"The full export tables, the migration timings, and every "
              "caveat the summary was too short to carry.",
              "Nobody has to read this unless they disagree."};
    if (at == "Quarterly reports" || at == "Writing" || at == "Documents" ||
        at == "Home" || at == "Archive" || at == "Published" ||
        at == "Drafts")
      return {"A folder, not a document. The trail above is the way back "
              "in — the crumbs the bar couldn't fit are still under the "
              "ellipsis.",
              "Reset path returns to the deep trail."};
    return {"The draft went out on Tuesday, and most of what came back "
            "was about the opening. Two readers wanted the numbers "
            "earlier; one wanted them gone entirely. The compromise is a "
            "short summary above the argument, with the detail kept in an "
            "appendix nobody has to read unless they disagree.",
            "Still open: who owns the migration, whether the old export "
            "path can go in the same release, and a date anyone believes."};
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(context, entity, theme_presets::neon_dark(),
                              ScreenOptions{
                                  .bg_name = "wp_crumb_bg",
                                  .centered_stage = true,
                                  .stage_width = 1144,
                                  .lab_defaults = true,
                              });
    const float s = frame.s;
    const auto action = lab::header(
        frame, "Breadcrumb overflow",
        "A six-deep path in a 360px toolbar slot. The middle hides "
        "behind the ellipsis.",
        {.title_name = "wp_crumb_title", .action_w = 180});
    if (frame.button("Reset path", action.x, action.y, action.w,
                     {.name = "wp_crumb_reset", .height = action.h})) {
      items = deep_path();
      current = 5;
      shared = false;
      pose_dropdown = true;
    }

    // The window: a toolbar, then the page. The trail's slot is the
    // whole constraint, so it's a pinned width in a row with real
    // neighbours rather than a number floating on its own.
    auto window = div(context, mk(frame.root.ent(), 300),
                      frame.layout(0, 146, 1144, 538)
                          .with_background(Theme::Usage::Surface)
                          .with_border(frame.theme.subtle_border(), 1.f)
                          .with_corner_radius(14 * s)
                          .with_flex_direction(FlexDirection::Column)
                          .with_no_wrap()
                          .with_debug_name("wp_crumb_window"));
    auto bar = div(context, mk(window.ent(), 0),
                   ComponentConfig{}
                       .with_size({percent(1.f), pixels(64 * s)})
                       .with_flex_direction(FlexDirection::Row)
                       .with_no_wrap()
                       .with_align_items(AlignItems::Center)
                       .with_padding(Padding{.top = pixels(0),
                                             .left = pixels(20 * s),
                                             .bottom = pixels(0),
                                             .right = pixels(20 * s)})
                       .with_gap(pixels(16 * s))
                       .with_custom_background(frame.theme.raised_surface())
                       .with_corner_radius(14 * s)
                       .with_debug_name("wp_crumb_bar"));

    BreadcrumbConfig options;
    // The widget's own menu width clipped "Wednesday notes" at this font,
    // because its measurement and the menu rows' padding disagreed. A
    // consumer sizing its dropdown is the supported way out.
    options.menu.with_size({pixels(240 * s), pixels(36 * s)});
    // The app owns the path: rewrite the segment someone picked and drop
    // whatever used to hang below it.
    options.on_sibling = [this](size_t segment, size_t sibling) {
      items[segment].label = items[segment].siblings[sibling];
      items.resize(segment + 1);
    };
    auto trail = breadcrumbs(
        context, mk(bar.ent(), 0), items, current,
        ComponentConfig{}
            .with_size({pixels(360 * s), pixels(40 * s)})
            .with_font(frame.font, pixels(18 * s))
            .with_debug_name("wp_crumb_trail"),
        ">", options);
    if (pose_dropdown) {
      pose_dropdown = false;
      auto &state = trail.ent().get<HasBreadcrumbState>();
      state.menu_open = true;
      state.open_segment = static_cast<int>(current);
      state.open_hidden = -1;
    }

    div(context, mk(bar.ent(), 1),
        ComponentConfig{}.with_size({expand(), pixels(40 * s)}));
    div(context, mk(bar.ent(), 2),
        ComponentConfig{}
            .with_label(shared ? "Shared" : "Saved")
            .with_size({pixels(84 * s), pixels(40 * s)})
            .with_font(frame.font, pixels(17 * s))
            .with_text_color(Theme::Usage::FontMuted)
            .with_alignment(TextAlignment::Center)
            .with_debug_name("wp_crumb_saved"));
    if (button(context, mk(bar.ent(), 3),
               ComponentConfig{}
                   .with_label("Share")
                   .with_size({pixels(104 * s), pixels(40 * s)})
                   .with_font(frame.font, pixels(17 * s))
                   .with_background(Theme::Usage::Primary)
                   .with_corner_radius(9 * s)
                   .with_debug_name("wp_crumb_share")))
      shared = true;

    const std::string at = items[std::min(current, items.size() - 1)].label;
    const auto [body, closing] = page_for(at);
    frame.text(at, 56, 246, 760, 44, 32,
               {.name = "wp_crumb_doc_title", .bold = true});
    frame.text(std::format("Depth {} of {}  ·  {}", current + 1,
                           items.size(), at),
               56, 298, 760, 28, 17,
               {.name = "wp_crumb_depth", .muted = true});
    frame.text(body, 56, 346, 720, 150, 19,
               {.name = "wp_crumb_body", .muted = true});
    frame.text(closing, 56, 512, 720, 90, 19, {.muted = true, .key = 401});
  }
};

REGISTER_EXAMPLE_SCREEN(wp_breadcrumb_overflow_lab, "System Demos",
                        "a deep breadcrumb trail collapsed into a narrow "
                        "toolbar, with sibling dropdowns",
                        WpBreadcrumbOverflowLab)
