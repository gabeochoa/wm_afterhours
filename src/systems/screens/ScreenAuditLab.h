#pragma once

#include "../../plugins/screen_kit/art_kit.h"
#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/plugins/ui/accessibility_bridge.h>
#include <afterhours/src/plugins/ui/layout_qa.h>
#include <array>
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// Three questions a screenshot cannot answer, asked of the frame that was
// actually laid out: which controls are fighting or buried, why the draws
// broke from each other, and what a screen reader would get. Every readout
// here comes from the library's own report, one frame behind the build.
struct ScreenAuditLab : ScreenSystem<UIContext<InputAction>> {
  bool broken = true;
  bool muted = true;
  bool wifi = false;
  float volume = 0.42f;
  int saves = 0;
  std::array<std::string, 3> audit_lines{"Auditing the laid-out tree...",
                                         " ", " "};
  std::array<std::string, 8> tree_lines{"Publishing the tree...", " ", " ",
                                        " ", " ", " ", " ", " "};

  static std::string element_line(
      const afterhours::ui::accessibility_bridge::Element &element,
      bool child) {
    std::string line =
        std::format("{}{} \"{}\"", child ? "  " : "",
                    afterhours::ui::accessible_role_name(element.role),
                    element.name);
    if (!element.value.empty())
      line += std::format(" = {}", element.value);
    line += std::format("  [{:.0f},{:.0f} {:.0f}x{:.0f}]", element.frame.x,
                        element.frame.y, element.frame.width,
                        element.frame.height);
    if (!element.enabled)
      line += " disabled";
    else if (element.pressable)
      line += " press";
    else if (element.adjustable)
      line += " adjust";
    return line;
  }

  // WM has no place to register PublishAccessibilityBridge after setup, so
  // this screen publishes at the end of its build instead. The children
  // exist again by then and the rects are last frame's layout, which is
  // why the readouts settle a frame after a change.
  void refresh_reports(afterhours::Entity &root,
                       UIContext<InputAction> &context) {
    const auto report = afterhours::ui::layout_qa::audit();
    std::array<std::string, 3> lines{" ", " ", " "};
    size_t at = 0;
    bool archive_accused = false;
    for (const auto &issue : report.issues) {
      const bool specimen = issue.element.starts_with("audit_") ||
                            issue.other.starts_with("audit_");
      if (issue.element == "audit_archive" || issue.other == "audit_archive")
        archive_accused = true;
      if (!specimen || at >= 2)
        continue;
      lines[at++] =
          std::format("[{}] {}{}{}: {}",
                      afterhours::ui::layout_qa::issue_kind_name(issue.kind),
                      issue.element, issue.other.empty() ? "" : " / ",
                      issue.other, issue.detail);
    }
    if (at == 0)
      lines[at++] = "No specimen issues.";
    lines[2] = std::format("Scanned {} elements. audit_archive is {}.",
                           report.scanned,
                           archive_accused ? "accused" : "clean");
    audit_lines = lines;

    afterhours::ui::accessibility_bridge::publish(context);
    std::array<std::string, 8> tree;
    tree.fill(" ");
    if (const auto *settings =
            afterhours::ui::accessibility_bridge::find_by_identifier(
                "audit_settings")) {
      size_t row = 0;
      tree[row++] = element_line(*settings, false);
      for (const auto &child : settings->children) {
        if (row >= tree.size())
          break;
        tree[row++] = element_line(child, true);
      }
    } else {
      // AH #1007 in a real app, as opposed to its harness. publish()
      // walks from the parentless entities and the builder returns at
      // once for anything that was not rendered; nothing ever queues
      // the UI root for render, so the whole screen is pruned. The
      // library test marks every entity rendered, which hides this.
      const bool root_rendered =
          root.has<UIComponent>() &&
          root.get<UIComponent>().was_rendered_to_screen;
      tree[0] = std::format(
          "publish() returned {} element(s) for this screen.",
          afterhours::ui::accessibility_bridge::element_count());
      tree[1] = std::format("ui_root was rendered: {}. Nothing queues it,",
                            root_rendered ? "yes" : "no");
      tree[2] = "so the builder prunes it and every widget under it.";
      tree[3] = "The library harness marks all entities rendered,";
      tree[4] = "which is why its settings page looks complete there.";
    }
    tree_lines = tree;
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    const auto stats = afterhours::ui::BatchedRenderer::last_stats();
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{.bg_name = "screen_audit_bg",
                      .centered_stage = true,
                      .stage_width = 1144,
                      .lab_defaults = true});
    const float s = frame.s;
    const auto &theme = frame.theme;
    const auto action = lab::header(
        frame, "Screen audit",
        "Layout, draw boundaries and the accessibility tree, from the "
        "real frame.",
        {.title_name = "screen_audit_title", .action_w = 200});
    if (frame.button(broken ? "Fix layout" : "Break it again", action.x,
                     action.y, action.w,
                     {.name = "audit_fix", .height = action.h}))
      broken = !broken;

    lab::section(frame, {0, 140, 564, 232}, "Layout QA",
                 {.name = "qa_panel"});
    const auto control = [&](const char *label, float x, float y,
                             const std::string &name, bool primary = false) {
      return static_cast<bool>(frame.button(
          label, x, y, 170,
          {.name = name, .primary = primary, .height = 42, .font_size = 18}));
    };
    control("Save", 20, 190, "audit_save", true);
    control("Cancel", broken ? 126 : 206, 190, "audit_cancel");
    control("Export", 20, 244, "audit_export");
    control("Archive", 206, 244, "audit_archive");
    if (broken)
      div(context,
          mk(frame.root.ent(), ScreenFrame::identity("audit_hud", {})),
          frame.layout(20, 236, 150, 62)
              .with_label("HUD")
              .with_font("AtkinsonMock", pixels(20 * s))
              .with_alignment(TextAlignment::Center)
              .with_custom_background(theme.accent)
              .with_custom_text_color(theme.font)
              .with_corner_radius(8 * s)
              .with_render_layer(5)
              .with_ignore_pointer_events()
              .with_debug_name("audit_hud"));
    for (size_t i = 0; i < audit_lines.size(); ++i)
      frame.text(audit_lines[i], 16, 302 + static_cast<float>(i) * 24, 540,
                 24, 15,
                 {.name = std::format("audit_line_{}", i),
                  .muted = i == 2,
                  .overflow = TextOverflow::Ellipsis});

    lab::section(frame, {580, 140, 564, 232}, "Why the draws broke",
                 {.name = "draw_panel"});
    constexpr std::array<std::array<const char *, 3>, 4> CARDS{{
        {"icon_shop.png", "Ferry fare", "12 coins"},
        {"icon_happiness.png", "Harbour lunch", "8 coins"},
        {"icon_resources.png", "Rope and paint", "30 coins"},
        {"icon_settings.png", "Crane hire", "90 coins"},
    }};
    for (size_t i = 0; i < CARDS.size(); ++i) {
      const float x = 600 + static_cast<float>(i) * 136;
      div(context, mk(frame.root.ent(), 400 + static_cast<int>(i)),
          frame.layout(x, 190, 124, 104)
              .with_custom_background(theme.raised_surface())
              .with_corner_radius(10 * s)
              .with_ignore_pointer_events()
              .with_debug_name(std::format("draw_card_{}", i)));
      sprite(context, mk(frame.root.ent(), 410 + static_cast<int>(i)),
             art::texture(CARDS[i][0]),
             frame.layout(x + 14, 200, 42, 42)
                .with_ignore_pointer_events()
                .with_debug_name(std::format("draw_card_image_{}", i)));
      frame.text(CARDS[i][1], x + 12, 248, 104, 24, 16,
                 {.key = 420 + static_cast<int>(i)});
      frame.text(CARDS[i][2], x + 12, 270, 104, 22, 15,
                 {.muted = true, .key = 430 + static_cast<int>(i)});
    }
    const auto &b = stats.boundaries;
    frame.text(std::format("Last frame, whole screen: {} draws, {} binds, "
                           "{} same-state, longest run {}.",
                           stats.draws, stats.binds, b.same_state,
                           b.longest_same_state_run),
               600, 302, 540, 24, 16, {.name = "draw_stats"});
    frame.text(std::format("Reasons: texture {}, scissor {}, primitive {}, "
                           "layer {}, opaque {}.",
                           b.texture, b.scissor, b.primitive, b.layer,
                           b.opaque),
               600, 326, 540, 24, 16, {.name = "draw_reasons"});
    frame.text(std::format("{} distinct textures; {} draws sampled the "
                           "same thing as the one before.",
                           b.distinct_textures, b.same_texture_as_previous),
               600, 350, 540, 24, 15,
               {.name = "draw_textures", .muted = true});

    lab::section(frame, {0, 388, 1144, 272}, "Accessibility tree",
                 {.name = "at_panel"});
    auto settings = div(
        context, mk(frame.root.ent(), ScreenFrame::identity("audit_settings", {})),
        frame.layout(20, 432, 356, 216)
            .with_custom_background(theme.raised_surface())
            .with_corner_radius(10 * s)
            .with_accessible(AccessibleRole::Group, "Settings")
            .with_debug_name("audit_settings"));
    if (button(context, mk(settings.ent(), 1),
               frame.layout(16, 12, 150, 40)
                   .with_label("Save")
                   .with_font("AtkinsonMock", pixels(18 * s))
                   .with_background(Theme::Usage::Primary)
                   .with_corner_radius(8 * s)
                   .with_debug_name("at_save")))
      ++saves;
    button(context, mk(settings.ent(), 2),
           frame.layout(182, 12, 150, 40)
               .with_label("Delete")
               .with_font("AtkinsonMock", pixels(18 * s))
               .with_disabled(true)
               .with_corner_radius(8 * s)
               .with_debug_name("at_delete"));
    checkbox(context, mk(settings.ent(), 3), muted,
             frame.layout(16, 60, 300, 40)
                 .with_label("Mute")
                 .with_font("AtkinsonMock", pixels(18 * s))
                 .with_debug_name("at_mute"));
    toggle_switch(context, mk(settings.ent(), 4), wifi,
                  frame.layout(16, 106, 316, 42)
                      .with_label("Wi-Fi")
                      .with_font("AtkinsonMock", pixels(18 * s))
                      .with_debug_name("at_wifi"));
    slider(context, mk(settings.ent(), 5), volume,
           frame.layout(16, 152, 316, 34)
               .with_label("Volume")
               .with_debug_name("at_volume"));
    progress_bar(context, mk(settings.ent(), 6), 0.75f,
                 frame.layout(16, 188, 316, 24)
                     .with_label("Loading")
                     .with_debug_name("at_loading"));
    for (size_t i = 0; i < tree_lines.size(); ++i)
      frame.text(tree_lines[i], 400, 434 + static_cast<float>(i) * 26, 724,
                 26, 17,
                 {.name = std::format("at_line_{}", i),
                  .overflow = TextOverflow::Ellipsis});
    frame.text("No workaround here: this is publish() as a real WM screen "
               "gets it, and the AppKit adapter is not wired in either.",
               400, 630, 724, 24, 15, {.muted = true, .key = 450});

    refresh_reports(entity, context);
  }
};

REGISTER_EXAMPLE_SCREEN(screen_audit_lab, "System Demos",
                        "layout QA, draw-boundary reasons and the "
                        "published accessibility tree",
                        ScreenAuditLab)
