#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// A repository browser over imm::virtual_tree. The screen hands over every
// row in preorder, collapsed branches included, and the tree builds one
// window of them. Collapsed is a set the screen owns, selection is a path,
// and picking a changed file reveals it through branches nobody opened.
struct VirtualTreeLab : ScreenSystem<UIContext<InputAction>> {
  std::vector<VirtualTreeRow> rows;
  VirtualTreeState state;
  std::string opened;
  size_t built = 0;

  static constexpr float ROW_HEIGHT = 28.f;
  static constexpr const char *TARGET = "src/plugins/ui/tree_view.h";

  VirtualTreeLab() { reset(); }

  void add_dir(const std::string &path, int depth, bool collapsed = true) {
    const size_t slash = path.rfind('/', path.size() - 2);
    rows.push_back(
        {path,
         path.substr(slash == std::string::npos ? 0 : slash + 1,
                     path.size() -
                         (slash == std::string::npos ? 0 : slash + 1) - 1),
         depth, true, true});
    if (collapsed)
      state.collapsed.insert(path);
  }

  void add_file(const std::string &path, int depth) {
    rows.push_back(
        {path, path.substr(path.rfind('/') + 1), depth, false, true});
  }

  void add_files(const std::string &parent, int depth,
                 std::initializer_list<const char *> names) {
    for (const char *name : names)
      add_file(parent + name, depth);
  }

  // A directory full of files whose names are prefix_stem pairs.
  void add_generated(const std::string &parent, int depth,
                     std::initializer_list<const char *> prefixes,
                     std::initializer_list<const char *> stems,
                     const char *ext) {
    for (const char *prefix : prefixes)
      for (const char *stem : stems)
        add_file(std::format("{}{}_{}{}", parent, prefix, stem, ext), depth);
  }

  void build_rows() {
    rows.push_back({"section:repo", "REPOSITORY", 0, false, false});

    add_dir("apps/", 0, false);
    for (const char *app :
         {"atlas", "bistro", "cartographer", "dunes", "ember", "fjord",
          "greenhouse", "harbor", "inkwell", "juniper", "kiln", "lantern",
          "mosaic", "nightmarket", "orchard", "puffin", "quarry", "relay"}) {
      const std::string base = std::format("apps/{}/", app);
      add_dir(base, 1);
      for (const char *part : {"screens", "systems", "assets"}) {
        add_dir(std::format("{}{}/", base, part), 2);
        add_generated(std::format("{}{}/", base, part), 3,
                      {"main", "panel", "list", "detail"},
                      {"view", "model", "input"}, ".h");
      }
      add_files(base, 2, {"main.cpp", "README.md"});
    }

    add_dir("docs/", 0);
    for (const char *topic :
         {"animation", "architecture", "input", "layout", "performance",
          "plugins", "rendering", "testing"}) {
      add_dir(std::format("docs/{}/", topic), 1);
      add_generated(std::format("docs/{}/", topic), 2,
                    {"getting_started", "deep_dive", "recipes", "faq"},
                    {"basics", "advanced", "notes"}, ".md");
    }
    add_files("docs/", 1, {"architecture.md", "plugins.md", "README.md"});

    add_dir("examples/", 0, false);
    for (const char *example :
         {"breakout", "calendar", "chat",     "dashboard", "editor",
          "farm",     "gallery",  "habits",   "inventory", "journal",
          "kanban",   "library",  "music",    "notes",     "paint",
          "quiz",     "racing",   "settings", "terminal",  "todo",
          "weather",  "wiki",     "workshop", "yard"}) {
      const std::string base = std::format("examples/{}/", example);
      add_dir(base, 1);
      add_generated(base, 2, {"app", "screen", "data", "theme", "input"},
                    {"main", "detail", "list", "form"}, ".h");
      add_file(base + "main.cpp", 2);
    }

    add_dir("resources/", 0);
    for (const char *kind : {"icons", "portraits", "tiles", "ui"}) {
      add_dir(std::format("resources/{}/", kind), 1);
      add_generated(std::format("resources/{}/", kind), 2,
                    {"amber", "birch", "cedar", "dune", "ember", "fern",
                     "granite", "harbor", "indigo", "juniper", "kelp", "linen"},
                    {"arrow", "badge", "card", "dot", "frame", "glyph",
                     "handle", "inset", "knob", "label", "mark", "rail"},
                    ".png");
    }

    add_dir("src/", 0);
    for (const char *part : {"core", "ecs", "graphics", "input"}) {
      add_dir(std::format("src/{}/", part), 1);
      add_generated(std::format("src/{}/", part), 2,
                    {"arena", "batch", "cache", "dispatch", "events", "handles",
                     "pool", "queue"},
                    {"impl", "types", "util"}, ".h");
    }
    add_dir("src/plugins/", 1);
    for (const char *part : {"animation", "audio", "files", "input"}) {
      add_dir(std::format("src/plugins/{}/", part), 2);
      add_generated(std::format("src/plugins/{}/", part), 3,
                    {"clip", "curve", "mixer", "player", "store", "stream"},
                    {"impl", "types"}, ".h");
    }
    add_dir("src/plugins/ui/", 2);
    add_dir("src/plugins/ui/text_input/", 3);
    add_files("src/plugins/ui/text_input/", 4,
              {"caret.h", "editing.h", "rendering.h", "utils.h"});
    add_files("src/plugins/ui/", 3,
              {"components.h", "context.h", "imm_virtual_list.h", "menu.h",
               "rendering.h", "source_selection.h", "systems.h", "theme.h",
               "tree_view.h", "utilities.h", "widget_state.h",
               "window_chrome.h"});
    add_files("src/", 1, {"ah.h", "graphics.h", "main.cpp"});

    add_dir("tests/", 0, false);
    add_generated("tests/", 1,
                  {"animation", "border", "clip", "divider", "focus",
                   "hit_priority", "layout", "menu", "scroll", "slider", "text",
                   "tree", "virtual_list", "virtual_tree", "window"},
                  {"drag", "geometry", "input", "paint", "state"}, "_test.cpp");
    add_file("tests/virtual_tree_test.cpp", 1);

    add_dir("tools/", 0);
    for (const char *tool : {"capture", "lint", "release", "screenshots"}) {
      add_dir(std::format("tools/{}/", tool), 1);
      add_generated(std::format("tools/{}/", tool), 2,
                    {"check", "report", "run"}, {"main", "util"}, ".py");
    }
    add_dir("vendor/", 0);
    for (const char *lib :
         {"argon",  "basalt", "citrus", "delta",  "eider",   "flint",
          "garnet", "halide", "ion",    "jasper", "krypton", "lumen",
          "mica",   "nickel", "onyx",   "pumice", "quartz",  "radium",
          "sable",  "topaz",  "umber",  "velvet", "wolfram", "zephyr"}) {
      const std::string base = std::format("vendor/{}/", lib);
      add_dir(base, 1);
      for (const char *part : {"include", "src", "tests", "docs"}) {
        add_dir(std::format("{}{}/", base, part), 2);
        add_generated(std::format("{}{}/", base, part), 3,
                      {"arena", "buffer", "codec", "stream", "table", "vector"},
                      {"impl", "types", "util", "detail"}, ".h");
      }
    }
    add_files("", 0, {"CHANGELOG.md", "README.md", "makefile"});
  }

  void reset() {
    // build_rows recorded the collapsed set; a reset has to restore it.
    rows.clear();
    state = VirtualTreeState{};
    build_rows();
    opened.clear();
    state.request_reveal(TARGET, true);
  }

  static const std::vector<std::pair<const char *, const char *>> &changed() {
    static const std::vector<std::pair<const char *, const char *>> FILES = {
        {"src/plugins/ui/tree_view.h", "+417"},
        {"src/plugins/ui/imm_virtual_list.h", "+22"},
        {"src/plugins/ui/source_selection.h", "+613"},
        {"tests/virtual_tree_test.cpp", "+494"},
        {"docs/plugins.md", "+9"},
    };
    return FILES;
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(context, entity, theme_presets::neon_dark(),
                              ScreenOptions{
                                  .bg_name = "vt_bg",
                                  .centered_stage = true,
                                  .stage_width = 1144,
                                  .lab_defaults = true,
                              });
    const float s = frame.s;
    const auto &theme = frame.theme;
    const auto action =
        lab::header(frame, "Repository files",
                    "Arrows move, Enter opens, typing jumps to a name.",
                    {.title_name = "vt_title", .action_w = 150});
    if (frame.button("Reset view", action.x, action.y, action.w,
                     {.name = "vt_reset", .height = action.h}))
      reset();

    const auto well =
        afterhours::colors::mix(theme.surface, theme.background, 0.55f);
    VirtualTreeConfig config;
    config.row_height = ROW_HEIGHT * s;
    config.indent_width = 20 * s;
    built = 0;
    config.render_row = [&](afterhours::Entity &row, size_t index,
                            const VirtualTreeRow &node,
                            const TreeRowInfo &info) {
      ++built;
      const bool section = !node.selectable;
      const float indent =
          (14 + static_cast<float>(std::max(0, info.depth)) * 20) * s;
      const auto background = info.selected ? theme.primary : well;
      const auto ink = info.selected ? theme.font
                       : section     ? frame.muted
                                     : frame.ink;
      const bool expandable = info.expandable;
      const bool expanded = info.expanded;
      const auto chevron = info.selected ? theme.font : frame.muted;
      auto line = div(
          context, mk(row, 0),
          ComponentConfig{}
              .with_size({percent(1.f), percent(1.f)})
              .with_skip_grid_snap(true)
              .with_label(node.label)
              .with_font("AtkinsonMock", pixels(17 * s))
              .with_alignment(TextAlignment::Left)
              .with_text_inset(indent + 18 * s, 0)
              .with_text_overflow(TextOverflow::Ellipsis)
              .with_custom_background(background)
              .with_custom_text_color(ink)
              .with_corner_radius(0)
              .with_ignore_pointer_events()
              .with_debug_name(node.id == TARGET
                                   ? "vt_target"
                                   : std::format("vt_row_{}", index))
              .with_on_draw_fg([=](RectangleType r) {
                if (!expandable)
                  return;
                afterhours::polyline::draw_chevron_in_rect(
                    RectangleType{r.x + indent, r.y + r.height / 2 - 5 * s,
                                  10 * s, 10 * s},
                    expanded ? afterhours::polyline::ChevronDirection::Down
                             : afterhours::polyline::ChevronDirection::Right,
                    2.f * s, chevron);
              }));
      (void)line;
      for (const auto &[path, stat] : changed()) {
        if (node.id != path)
          continue;
        div(context, mk(row, 1),
            ComponentConfig{}
                .with_size({pixels(70 * s), percent(1.f)})
                .with_absolute_position(432 * s, 0)
                .with_skip_grid_snap(true)
                .with_label(stat)
                .with_font("AtkinsonMock", pixels(15 * s))
                .with_alignment(TextAlignment::Right)
                .with_background(Theme::Usage::None)
                .with_custom_text_color(
                    info.selected ? theme.font
                                  : afterhours::colors::mix(theme.success,
                                                            theme.font, 0.35f))
                .with_corner_radius(0)
                .with_ignore_pointer_events());
      }
    };
    auto result =
        virtual_tree(context, mk(frame.root.ent()), rows, state, config,
                     frame.layout(0, 140, 540, 512)
                         .with_custom_background(well)
                         .with_corner_radius(10 * s)
                         .with_debug_name("vt_tree"));
    if (!result.activated_id.empty())
      opened = result.activated_id;

    // The detail side of the review: what's selected, then the changed
    // files, which reveal themselves when you pick one.
    frame.panel(564, 140, 580, 512, "vt_detail");
    const std::string selected =
        state.selected_id.empty() ? "Nothing selected" : state.selected_id;
    const std::string trimmed = selected.ends_with("/")
                                    ? selected.substr(0, selected.size() - 1)
                                    : selected;
    frame.text(trimmed.substr(trimmed.rfind('/') + 1), 592, 164, 520, 36, 28,
               {.name = "vt_selected_name", .bold = true});
    frame.text(selected, 592, 206, 520, 26, 17,
               {.name = "vt_selected_path", .muted = true});
    frame.text(
        opened.empty() ? "Press Enter to open the selected file."
                       : std::format("Opened {}", opened),
        592, 238, 520, 26, 17,
        {.name = "vt_opened",
         .color = afterhours::colors::mix(theme.primary, theme.font, 0.5f)});

    frame.text("Changed in this branch", 592, 292, 400, 30, 20, {.bold = true});
    float y = 332;
    int index = 0;
    for (const auto &[path, stat] : changed()) {
      const std::string label = std::format("{}   {}", path, stat);
      if (button(context,
                 mk(frame.root.ent(),
                    ScreenFrame::identity(std::format("vt_changed_{}", index),
                                          {})),
                 frame.layout(592, y, 524, 44)
                     .with_label(label)
                     .with_font("AtkinsonMock", pixels(16 * s))
                     .with_alignment(TextAlignment::Left)
                     .with_text_inset(16 * s, 0)
                     .with_custom_background(theme.raised_surface())
                     .with_custom_text_color(frame.ink)
                     .with_corner_radius(8 * s)
                     .with_debug_name(std::format("vt_changed_{}", index))))
        state.request_reveal(path, true);
      y += 54;
      ++index;
    }

    frame.text(std::format("{} rows · {} visible · {} built", rows.size(),
                           result.visible_count, built),
               0, 668, 540, 26, 17, {.name = "vt_counts", .muted = true});
    frame.text("Selection is a path the screen owns, not a row entity.", 564,
               668, 580, 26, 17, {.muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(virtual_tree_lab, "System Demos",
                        "a repository file tree that builds one window of "
                        "rows, with a keyboard controller",
                        VirtualTreeLab)
