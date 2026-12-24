#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <array>
#include <format>
#include <string>
#include <vector>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// A branch menu with the rows a plain label could not express: a destructive
// Delete, a commit the caller draws at its own height, and stable names.
struct MenuItemsLab : ScreenSystem<UIContext<InputAction>> {
  struct Branch {
    std::string name;
    std::string detail;
  };

  std::vector<Branch> branches{
      {"main", "e0a9b82 · 1h ago"},
      {"floating/focus-return", "f140479 · 2h ago"},
      {"carto/label-fit", "35ba32d · 3h ago"},
      {"release/1.4", "91c2aa0 · yesterday"},
  };
  size_t selected = 1;
  bool menu_open = true;
  bool tracking = false;
  float menu_x = 404;
  float menu_y = 238;
  std::string status = "Menu open on floating/focus-return";

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(context, entity, theme_presets::sage_natural(),
                              ScreenOptions{.bg_name = "menu_items_bg",
                                            .centered_stage = true,
                                            .stage_width = 1144,
                                            .lab_defaults = true});
    const float s = frame.s;
    const auto &theme = frame.theme;
    const auto action =
        lab::header(frame, "Menu items",
                    "Right-click a branch. The commit row draws itself.",
                    {.title_name = "menu_items_title", .action_w = 190});
    if (frame.button("Branch menu", action.x, action.y, action.w,
                     {.name = "menu_items_reopen", .height = action.h}) &&
        !menu_open) {
      menu_x = 404;
      menu_y = 238;
      menu_open = true;
    }

    frame.panel(0, 140, 470, 500, "menu_items_branches");
    frame.text("Branches", 20, 158, 300, 30, 24, {.bold = true});
    frame.text(std::format("{} local", branches.size()), 360, 162, 90, 26, 17,
               {.muted = true, .alignment = TextAlignment::Right});
    for (size_t i = 0; i < branches.size(); ++i) {
      const float y = 202 + static_cast<float>(i) * 68;
      const bool active = i == selected;
      auto row =
          button(context, mk(frame.root.ent(), 100 + static_cast<int>(i)),
                 frame.layout(16, y, 438, 58)
                     .with_custom_background(
                         active ? afterhours::colors::mix(theme.surface,
                                                          theme.primary, 0.24f)
                                : afterhours::colors::mix(
                                      theme.surface, theme.background, 0.35f))
                     .with_corner_radius(8 * s)
                     .with_debug_name(std::format("menu_items_branch_{}", i)));
      if (row) {
        selected = i;
        status = std::format("Selected {}", branches[i].name);
      }
      if (context.is_right_click(row.ent().id)) {
        selected = i;
        menu_x = context.mouse.pos.x / s - frame.origin_x;
        menu_y = context.mouse.pos.y / s - frame.origin_y;
        menu_open = true;
        status = std::format("Menu open on {}", branches[i].name);
      }
      frame.text(branches[i].name, 34, y + 7, 400, 27, 20,
                 {.bold = active, .key = 200 + static_cast<int>(i)});
      frame.text(branches[i].detail, 34, y + 33, 400, 22, 15,
                 {.muted = true, .key = 300 + static_cast<int>(i)});
    }
    if (branches.empty())
      frame.text("No branches left", 20, 214, 400, 28, 19, {.muted = true});

    frame.panel(494, 140, 650, 500, "menu_items_commits");
    frame.text("Recent commits", 518, 158, 360, 30, 24, {.bold = true});
    static constexpr std::array<std::array<const char *, 2>, 5> COMMITS{{
        {"Return focus by identity, not by entity", "f140479 · context.h"},
        {"Let a layout probe see whether the label fit",
         "35ba32d · rendering.h"},
        {"Let a row tooltip follow its label", "fea9b9f · tooltip.h"},
        {"Decode the formats stb cannot", "8ce0057 · image.h"},
        {"Prove a bold run is the size of a label", "c92d199 · tests"},
    }};
    for (size_t i = 0; i < COMMITS.size(); ++i) {
      const float y = 208 + static_cast<float>(i) * 76;
      div(context, mk(frame.root.ent(), 400 + static_cast<int>(i)),
          frame.layout(518, y, 602, 62)
              .with_custom_background(afterhours::colors::mix(
                  theme.surface, theme.background, 0.35f))
              .with_corner_radius(8 * s)
              .with_ignore_pointer_events());
      frame.text(COMMITS[i][0], 538, y + 8, 560, 27, 19,
                 {.key = 500 + static_cast<int>(i)});
      frame.text(COMMITS[i][1], 538, y + 36, 560, 22, 15,
                 {.muted = true, .key = 600 + static_cast<int>(i)});
    }
    frame.text(status, 0, 662, 1144, 28, 19, {.name = "menu_items_status"});

    if (branches.empty()) {
      menu_open = false;
      return;
    }
    selected = std::min(selected, branches.size() - 1);

    MenuItem checkout{.label = "Checkout branch", .shortcut = "Return"};
    checkout.debug_name = "menu_checkout_branch";
    MenuItem commit;
    commit.label = "Latest commit: Return focus by identity";
    commit.debug_name = "menu_latest_commit";
    commit.height = 72 * s;
    commit.render_row = [&](afterhours::Entity &row, bool highlighted) {
      div(context, mk(row, 0),
          frame.layout(14, 8, 306, 28)
              .with_label("Return focus by identity")
              .with_font(frame.font, pixels(19 * s))
              .with_font_weight(afterhours::colors::FontWeight::Bold)
              .with_custom_text_color(highlighted ? theme.primary : theme.font)
              .with_alignment(TextAlignment::Left)
              .with_ignore_pointer_events()
              .with_debug_name("menu_latest_commit_title"));
      div(context, mk(row, 1),
          frame.layout(14, 40, 360, 24)
              .with_label("f140479 · context.h · +273 -2")
              .with_font(frame.font, pixels(15 * s))
              .with_custom_text_color(theme.font_muted)
              .with_alignment(TextAlignment::Left)
              .with_ignore_pointer_events());
      div(context, mk(row, 2),
          frame.layout(320, 9, 56, 24)
              .with_label("HEAD")
              .with_font(frame.font, pixels(13 * s))
              .with_custom_background(theme.primary)
              .with_custom_text_color(theme.surface)
              .with_corner_radius(6 * s)
              .with_alignment(TextAlignment::Center)
              .with_ignore_pointer_events());
    };
    MenuItem track = MenuItem::check("Track upstream", tracking);
    track.debug_name = "menu_track_upstream";
    MenuItem pull{.label = "Pull", .shortcut = "Cmd+P"};
    pull.debug_name = "menu_pull";
    MenuItem rename{.label = "Rename branch…", .shortcut = "F2"};
    rename.debug_name = "menu_rename_branch";
    MenuItem remove = MenuItem::destructive_item("Delete branch…", "Cmd+Del");
    remove.debug_name = "menu_delete_branch";
    MenuItem force{.label = "Force push", .disabled = true};
    force.debug_name = "menu_force_push";

    std::vector<MenuItem> items{checkout, commit, track};
    if (tracking)
      items.push_back(pull);
    items.push_back(rename);
    items.push_back(MenuItem::sep());
    items.push_back(remove);
    items.push_back(force);

    // No custom hover on the menu config: it would replace the destructive
    // row's own error-tinted hover.
    const int picked =
        context_menu(context, mk(frame.root.ent(), 900), items,
                     Vector2Type{(frame.origin_x + menu_x) * s,
                                 (frame.origin_y + menu_y) * s},
                     menu_open,
                     ComponentConfig{}
                         .with_size({pixels(400 * s), pixels(46 * s)})
                         .with_font(frame.font, pixels(19 * s))
                         .with_background(Theme::Usage::Surface)
                         .with_border(theme.control_border(), 2 * s)
                         .with_debug_name("menu_items_menu"));
    if (picked < 0 || picked >= static_cast<int>(items.size()))
      return;
    const std::string &name = items[static_cast<size_t>(picked)].debug_name;
    const std::string branch = branches[selected].name;
    if (name == "menu_track_upstream") {
      tracking = !tracking;
      status = tracking ? std::format("{} tracks its upstream", branch)
                        : std::format("{} no longer tracks upstream", branch);
    } else if (name == "menu_delete_branch") {
      branches.erase(branches.begin() + static_cast<long>(selected));
      selected = 0;
      status = std::format("Deleted {}", branch);
    } else if (name == "menu_latest_commit") {
      status = "Opened f140479 · Return focus by identity";
    } else if (name == "menu_rename_branch") {
      status = std::format("Rename {}", branch);
    } else if (name == "menu_pull") {
      status = std::format("Pulled {}", branch);
    } else {
      status = std::format("Checked out {}", branch);
    }
  }
};

REGISTER_EXAMPLE_SCREEN(menu_items_lab, "System Demos",
                        "destructive, named and caller-drawn menu items",
                        MenuItemsLab)
