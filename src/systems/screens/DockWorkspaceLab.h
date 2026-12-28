#pragma once

#include "../../plugins/screen_kit/screen_scaffold.h"
#include <afterhours/src/plugins/dock_workspace/dock_workspace.h>
#include <format>
#include <map>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

struct DockWorkspaceLab : ScreenSystem<UIContext<InputAction>> {
  using Ctx = UIContext<InputAction>;
  afterhours::dock::Workspace<Ctx> ws;
  std::map<std::string, int> clicks;
  bool ready = false;

  void build_layout() {
    using afterhours::dock::Node;
    ws.doc.root = Node::splitv(false, {0.24f, 0.50f, 0.26f},
                               Node::leaf("files"),
                               Node::tabs({"editor", "notes", "build"}, 0),
                               Node::leaf("preview"));
    ws.doc.floating.clear();
    ws.reset_camera_history();
  }

  void for_each_with(afterhours::Entity &entity, Ctx &context,
                     float dt) override {
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{.bg_name = "dock_lab_bg",
                      .centered_stage = true,
                      .stage_width = 1280,
                      .lab_defaults = true});
    const float s = frame.s;

    if (!ready) {
      ready = true;
      struct Panel { const char *id, *title, *body; afterhours::Color color; };
      const Panel panels[]{
          {"files", "Files", "src/\n  main.cpp\n  ui.cpp\nnotes.md\nbuild.log", frame.theme.secondary},
          {"editor", "Editor", "int main() {\n  return run();\n}", frame.theme.primary},
          {"notes", "Notes", "The camera remembers\nwhere it has been.", frame.theme.accent},
          {"build", "Build", "3 targets\n0 warnings worth reading", frame.theme.warning},
          {"preview", "Preview",
           "Drag a header onto me.\nThe preview says what\nwill happen first.", frame.theme.success}};
      for (const Panel &panel : panels) {
        const std::string id = panel.id, body = panel.body;
        ws.defs[id] = {
            .title = panel.title,
            .color = panel.color,
            .draw = [this, id, body](Ctx &ctx, afterhours::Entity &parent,
                                     RectangleType content, float) {
              div(ctx, mk(parent, 0),
                  ComponentConfig{}
                      .with_size({pixels(std::max(content.width - 24.f, 40.f)),
                                  pixels(120.f)})
                      .with_absolute_position(12.f, 12.f)
                      .with_label(body)
                      .with_font("AtkinsonMock", pixels(16.f))
                      .with_custom_text_color(ctx.theme.font_muted)
                      .with_text_overflow(TextOverflow::Wrap)
                      .with_ignore_pointer_events()
                      .with_debug_name("dock_lab_body_" + id));
              if (button(ctx, mk(parent, 1),
                         ComponentConfig{}
                             .with_size({pixels(170.f), pixels(36.f)})
                             .with_absolute_position(12.f, 150.f)
                             .with_label(std::format("Clicked {}", clicks[id]))
                             .with_font("AtkinsonMock", pixels(15.f))
                             .with_background(Theme::Usage::Secondary)
                             .with_corner_radius(8.f)
                             .with_debug_name("dock_lab_click_" + id)))
                ++clicks[id];
            },
            .min_w = 170.f,
            .min_h = 130.f};
      }
      ws.style.font = frame.font;
      build_layout();
    }

    frame.text("Dock workspace", 48, 24, 520, 42, 32,
               {.name = "dock_lab_title", .bold = true});
    frame.text("Drag tabs and headers, pull a divider, then frame a panel.",
               48, 70, 700, 28, 17,
               {.name = "dock_lab_subtitle", .muted = true});

    // Screen coordinates, so the workspace hangs off entity, not the stage.
    const float ox = frame.origin_x * s;
    const float oy = frame.origin_y * s;
    ws.toolbar(context, entity, ox + 730 * s, oy + 34 * s,
               [this] { build_layout(); }, s);
    ws.render(context, entity,
              {ox + 48 * s, oy + 112 * s, 1184 * s, 500 * s}, dt);

    frame.text(ws.dragging && ws.drag_moved
                   ? std::format("Drop preview: {}", ws.drop_label())
                   : std::format("Focused: {}",
                                 ws.focused.empty() ? "nothing" : ws.focused),
               48, 628, 700, 26, 17, {.name = "dock_lab_status"});
    frame.text(afterhours::dock::serialize_doc(ws.doc), 48, 660, 1184, 26, 15,
               {.name = "dock_lab_layout", .muted = true});
    frame.text("Panel state lives here, keyed by id, so the click counts "
               "survive every move.",
               48, 688, 900, 24, 15, {.name = "dock_lab_note", .muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(dock_workspace_lab, "System Demos",
                        "the promoted dock workspace plugin, outside Trellis",
                        DockWorkspaceLab)
