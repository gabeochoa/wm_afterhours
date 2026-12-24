#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/plugins/modal.h>
#include <afterhours/src/plugins/ui/menu.h>
#include <array>
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// A relink dialog with its file menu open and an app-owned branch picker
// over both. The picker is the point: the library knows about modals and
// menus, so the screen registers its own panel in the same dismissal stack
// and Escape peels picker, menu, dialog, one per press.
struct DismissalStackLab : ScreenSystem<UIContext<InputAction>> {
  bool dialog_open = true;
  bool menu_open = true;
  bool picker_open = true;
  bool picker_was_open = false;
  bool seeded = false;
  afterhours::EntityHandle picker_restore = afterhours::EntityHandle::invalid();
  int branch = 1;
  static constexpr std::array<const char *, 3> BRANCHES{
      "main", "floatinghotel/fh-106", "release/12-24"};

  std::string status_text() const {
    if (!dialog_open)
      return "Open: nothing";
    std::string open = "Open: relink dialog";
    if (menu_open)
      open += ", file menu";
    if (picker_open)
      open += ", branch picker";
    return open;
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    // The shortcut is how the picker can join over an open menu at all. A
    // footer click is an outside press, so it dismisses the menu first.
    if (dialog_open && afterhours::input::is_key_pressed(raylib::KEY_B))
      picker_open = true;

    auto frame = begin_screen(context, entity, theme_presets::ocean_navy(),
                              ScreenOptions{
                                  .bg_name = "dismissal_bg",
                                  .centered_stage = true,
                                  .stage_width = 1280,
                                  .lab_defaults = true,
                              });
    const float s = frame.s;
    lab::header(frame, "Dismissal stack",
                "One stack for the dialog, the file menu, and the app's "
                "branch picker. Escape peels one layer.",
                {.title_name = "dismissal_title", .x = 68});

    // The repository list the dialog came from.
    frame.panel(68, 140, 760, 500, "dismissal_repos");
    frame.text("Repositories", 96, 162, 400, 32, 24,
               {.name = "dismissal_repos_title", .bold = true});
    struct Repo {
      const char *name;
      const char *detail;
    };
    constexpr std::array<Repo, 4> REPOS{{
        {"floatinghotel", "moved to ~/code/floatinghotel"},
        {"afterhours", "main  ·  2 modified files"},
        {"cartographer", "main  ·  clean"},
        {"wm_afterhours", "main  ·  1 stash"},
    }};
    for (int i = 0; i < 4; ++i) {
      const float y = 216 + static_cast<float>(i) * 78;
      div(context,
          mk(frame.root.ent(),
             ScreenFrame::identity(std::format("dismissal_repo_{}", i), {})),
          frame.layout(96, y, 704, 64)
              .with_custom_background(i == 0 ? frame.theme.primary
                                             : frame.theme.surface)
              .with_corner_radius(8 * s)
              .with_debug_name(std::format("dismissal_repo_{}", i)));
      frame.text(
          REPOS[i].name, 118, y + 7, 400, 28, 20,
          {.name = std::format("dismissal_repo_name_{}", i), .bold = true});
      frame.text(
          REPOS[i].detail, 118, y + 35, 500, 24, 16,
          {.name = std::format("dismissal_repo_detail_{}", i), .muted = true});
    }
    if (frame.button("Relink floatinghotel…", 96, 550, 270,
                     {.name = "dismissal_open_dialog", .height = 44}))
      dialog_open = true;
    frame.panel(852, 140, 360, 500, "dismissal_side");
    frame.text("This repository", 880, 162, 300, 32, 24,
               {.name = "dismissal_side_title", .bold = true});
    const std::array<std::pair<std::string, std::string>, 4> FACTS{{
        {"Branches", "14"},
        {"Stashes", "3"},
        {"Open reviews", "6"},
        {"Worktrees", "2"},
    }};
    lab::readouts(frame, 880, 220, 304, FACTS,
                  {.row_h = 36, .size = 18, .label_w = 180});

    if (auto dialog =
            afterhours::modal(context, mk(entity, 7101), dialog_open,
                              afterhours::ModalConfig{}
                                  .with_size(pixels(780 * s), pixels(450 * s))
                                  .with_title("Relink repository")
                                  .with_show_close_button(false)
                                  .with_closed_by(afterhours::ClosedBy::Any))) {
      dialog.ent().get<UIComponentDebug>().set("dismissal_dialog");
      auto &panel = dialog.ent();

      div(context, mk(panel, ScreenFrame::identity("dismissal_path_panel", {})),
          frame.layout(4, 56, 724, 68)
              .with_custom_background(frame.theme.raised_surface())
              .with_border(frame.theme.control_border(), 1)
              .with_corner_radius(8 * s)
              .with_debug_name("dismissal_path_panel"));
      frame.text(panel, "~/code/floatinghotel", 24, 64, 500, 28, 20,
                 {.name = "dismissal_path", .bold = true});
      frame.text(panel, std::format("Branch: {}", BRANCHES[branch]), 24, 92,
                 500, 24, 16, {.name = "dismissal_branch", .muted = true});

      div(context, mk(panel, ScreenFrame::identity("dismissal_file", {})),
          frame.layout(4, 142, 724, 48)
              .with_custom_background(frame.theme.primary)
              .with_corner_radius(6 * s)
              .with_debug_name("dismissal_file"));
      frame.text(panel, "src/renderer.cpp", 24, 151, 400, 28, 18,
                 {.name = "dismissal_file_name"});
      frame.text(panel, "Modified", 596, 151, 112, 28, 16,
                 {.name = "dismissal_file_state", .muted = true});
      frame.text(panel, "src/scheduler.cpp", 24, 202, 400, 28, 18,
                 {.name = "dismissal_file_name_2", .muted = true});

      if (frame.button(panel, "File actions", 4, 366, 170,
                       {.name = "dismissal_open_menu", .height = 42}))
        menu_open = true;
      if (frame.button(panel, "Choose branch  (B)", 188, 366, 220,
                       {.name = "dismissal_open_picker", .height = 42}))
        picker_open = true;
      if (frame.button(
              panel, "Relink", 588, 366, 140,
              {.name = "dismissal_relink", .primary = true, .height = 42})) {
        picker_open = menu_open = dialog_open = false;
      }

      // The picker's holder builds before the menu, its contents after,
      // so the stack's pruning always sees a live owner.
      auto holder = div(context, mk(panel, 7301),
                        ComponentConfig{}.with_size({pixels(0), pixels(0)}));

      // The library's own menu, anchored on the file row in screen space.
      const std::vector<MenuItem> items = {
          MenuItem{.label = "Open in Finder"},
          MenuItem{.label = "Copy path", .shortcut = "Cmd+C"}, MenuItem::sep(),
          MenuItem{.label = "Stage file"},
          MenuItem{.label = "Remove from list", .disabled = true}};
      auto menu_pair = mk(panel, 7201);
      if (!seeded) {
        // Loading a screen resets the context, stack included, but the
        // menu entity keeps was_open_last_frame from the last visit. The
        // menu then checks focus before the picker has joined the new
        // stack and dismisses itself on the first frame. ContextMenuLab
        // carries the same reset for its reopen path.
        auto &menu_holder = deref(menu_pair).first;
        if (menu_holder.has<HasMenuState>())
          menu_holder.get<HasMenuState>().was_open_last_frame = false;
        seeded = true;
      }
      context_menu(
          context, menu_pair, items,
          Vector2Type{(frame.origin_x + 350) * s, (frame.origin_y + 332) * s},
          menu_open,
          ComponentConfig{}
              .with_size({pixels(300 * s), pixels(40 * s)})
              .with_font("AtkinsonMock", pixels(18 * s))
              .with_custom_text_color(frame.theme.font)
              .with_background(Theme::Usage::Surface)
              .with_border(frame.theme.control_border(), 1)
              .with_render_layer(50)
              .with_debug_name("dismissal_file_menu"));

      // The app panel. Registering it every frame keeps its place in the
      // stack; only the top layer takes Escape or an outside press.
      if (picker_open) {
        auto picker =
            div(context, mk(holder.ent(), 0),
                frame.layout(380, 138, 336, 196)
                    .with_custom_background(frame.theme.raised_surface())
                    .with_border(frame.theme.accent, 2)
                    .with_corner_radius(10 * s)
                    .with_render_layer(1200)
                    .with_debug_name("dismissal_picker"));
        context.push_dismissal_layer(holder.ent().id, picker.ent().id);
        frame.text(picker.ent(), "Branch picker", 20, 14, 280, 30, 20,
                   {.name = "dismissal_picker_title", .bold = true});
        for (int i = 0; i < 3; ++i) {
          const float y = 56 + static_cast<float>(i) * 44;
          if (button(context, mk(picker.ent(), 10 + i),
                     frame.layout(14, y, 308, 38)
                         .with_label(BRANCHES[i])
                         .with_font("AtkinsonMock", pixels(17 * s))
                         .with_custom_background(i == branch
                                                     ? frame.theme.primary
                                                     : frame.theme.surface)
                         .with_custom_text_color(frame.theme.font)
                         .with_alignment(TextAlignment::Left)
                         .with_text_inset(12 * s, 0)
                         .with_corner_radius(6 * s)
                         .with_render_layer(1201)
                         .with_debug_name(
                             std::format("dismissal_branch_{}", i)))) {
            branch = i;
            picker_open = false;
            context.remove_dismissal_layer(holder.ent().id);
            context.restore_focus(picker_restore);
          }
        }
        if (!picker_was_open) {
          picker_restore = context.capture_focus();
          context.set_focus(picker.ent().id);
        } else if (context.dismissal_escape(holder.ent().id)) {
          picker_open = false;
          context.remove_dismissal_layer(holder.ent().id);
          context.restore_focus(picker_restore);
        } else if (context.dismissal_outside_press(
                       holder.ent().id,
                       is_point_inside_entity_tree(picker.ent().id,
                                                   context.mouse.pos))) {
          picker_open = false;
          context.remove_dismissal_layer(holder.ent().id);
        }
      }
    } else {
      menu_open = picker_open = false;
    }
    picker_was_open = picker_open;

    frame.text(status_text(), 68, 668, 800, 28, 18,
               {.name = "dismissal_status", .muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(dismissal_stack_lab, "System Demos",
                        "Escape peels a dialog, menu and app panel one at "
                        "a time",
                        DismissalStackLab)
