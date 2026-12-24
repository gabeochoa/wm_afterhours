#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/plugins/modal.h>
#include <afterhours/src/plugins/toast.h>
#include <algorithm>
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// The overlays, moving: a menu and a popover grow out of their triggers,
// tooltips stay warm along a toolbar, toasts arrive and leave on fixed
// tracks, and a drawer slides over a dialog that steps back behind it.
// Slow motion stretches the durations the library exposes, because 200ms
// is the right length to use and the wrong length to inspect.
struct OverlayMotionLab : ScreenSystem<UIContext<InputAction>> {
  bool slow = false;
  float clock = 0.f;

  bool menu_open = false;
  bool popover_open = false;
  bool show_archived = false;
  std::string choice = "nothing yet";
  float menu_min_scale = 1.f;
  float menu_origin_x = -1.f;
  float menu_origin_y = -1.f;
  bool menu_faded = false;

  afterhours::EntityID tooltip_hovered = -1;
  float tooltip_since = 0.f;
  bool tooltip_recorded = true;
  std::string tooltip_cold = "not yet";
  std::string tooltip_warm = "not yet";

  bool toast_glide = false;
  float long_dwell = 0.f;
  int toasts_sent = 0;

  bool dialog_open = false;
  bool drawer_open = false;
  std::string dim_seen = "not stacked yet";
  float pushed_scale = 1.f;
  float drawer_travel = 0.f;
  bool backdrop_left_first = false;

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float dt) override {
    namespace motion = afterhours::motion;
    using toast = afterhours::toast;
    clock += dt;
    // Before anything is built: a query after the toast buttons would
    // miss the entities they just created, and the query says so loudly.
    const auto notices =
        afterhours::EntityQuery().whereHasComponent<toast::Toast>().gen();
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{.bg_name = "ov_bg",
                      .centered_stage = true,
                      .stage_width = 1144,
                      .lab_defaults = true});
    const float s = frame.s;

    // Tooltip motion is global in the library, since one tooltip shows at
    // a time. This screen sets it every frame it runs; WM has no
    // on-leave hook to hand it back with.
    tooltip_motion() =
        slow ? TooltipMotion{.enter_seconds = 0.55f,
                             .warm_seconds = 0.5f,
                             .from_scale = 0.88f}
             : TooltipMotion{};

    const auto action = lab::header(
        frame, "Overlay motion",
        "Menus, tooltips, toasts and modals, each with a presence track "
        "of its own.",
        {.title_name = "ov_title", .action_w = 200});
    if (frame.button(slow ? "Real speed" : "Slow motion", action.x, action.y,
                     action.w, {.name = "ov_slow", .height = action.h}))
      slow = !slow;

    const auto caption = [&](const std::string &text, float x, float y,
                             float w, const std::string &name) {
      frame.text(text, x, y, w, 48, 16, {.name = name, .muted = true});
    };
    const auto line = [&](const std::string &text, float x, float y, float w,
                          const std::string &name, bool muted = false) {
      frame.text(text, x, y, w, 24, 16, {.name = name, .muted = muted});
    };

    lab::section(frame, {0, 138, 364, 562}, "Menu and tooltips",
                 {.name = "ov_menu_panel"});
    lab::section(frame, {380, 138, 364, 562}, "Toasts",
                 {.name = "ov_toast_panel"});
    lab::section(frame, {760, 138, 384, 562}, "Dialog and drawer",
                 {.name = "ov_modal_panel"});

    // --- Menu, popover and a warm toolbar -----------------------------
    caption("The panel grows from its trigger, not from its own middle. "
            "Choosing a row closes at once; dismissing it fades.",
            20, 188, 324, "ov_menu_caption");
    const MenuMotion menu_motion =
        slow ? MenuMotion{.enter_seconds = 0.65f,
                          .exit_seconds = 0.5f,
                          .from_scale = 0.88f}
             : MenuMotion{};
    auto file_trigger = frame.button("File", 20, 244, 150,
                                     {.name = "ov_file", .height = 42});
    if (file_trigger)
      menu_open = !menu_open;
    auto filters_trigger = frame.button("Filters", 182, 244, 150,
                                        {.name = "ov_filters", .height = 42});
    if (filters_trigger)
      popover_open = !popover_open;

    frame.panel(20, 300, 324, 176, "ov_menu_well");
    line(menu_open || popover_open ? "" : "The menu lands here.", 40, 376,
         284, "ov_menu_well_line", true);

    const std::vector<MenuItem> items{
        MenuItem{"New", "Cmd+N", false, false},
        MenuItem{"Open...", "Cmd+O", false, false},
        MenuItem{"Save", "Cmd+S", false, false},
        MenuItem::sep(),
        MenuItem{"Revert", "", false, true},
    };
    auto menu_pair = mk(frame.root.ent(), 8101);
    const int chosen = menu_list(
        context, menu_pair, items, file_trigger.cmp().rect(), menu_open,
        overlay::Placement::Below,
        frame.layout(0, 0, 270, 38)
            .with_font(frame.font, pixels(18 * s))
            .with_debug_name("ov_menu"),
        menu_motion);
    if (chosen >= 0)
      choice = items[static_cast<size_t>(chosen)].label;
    {
      auto &state = deref(menu_pair).first.get<HasMenuState>();
      if (state.exiting)
        menu_faded = true;
      auto panel =
          afterhours::ui::UICollectionHolder::getEntityForID(state.panel);
      if (panel.valid() && panel.asE().has<HasUIModifiers>()) {
        const auto &mods = panel.asE().get<HasUIModifiers>();
        if (mods.scale < menu_min_scale) {
          menu_min_scale = mods.scale;
          menu_origin_x = mods.origin_x;
          menu_origin_y = mods.origin_y;
        }
      }
    }

    if (auto pop = popover(
            context, mk(frame.root.ent(), 8102), filters_trigger.cmp().rect(),
            popover_open, overlay::Placement::Below,
            ComponentConfig{}
                .with_size({pixels(270 * s), pixels(168 * s)})
                .with_font(frame.font, pixels(18 * s))
                .with_debug_name("ov_popover"),
            menu_motion)) {
      auto body = vstack(context, mk(pop.ent()),
                         ComponentConfig{}
                             .with_size({percent(1.f), percent(1.f)})
                             .with_padding(Padding::all(pixels(14 * s)))
                             .with_gap(pixels(8 * s))
                             .with_debug_name("ov_popover_body"));
      div(context, mk(body.ent(), 0),
          ComponentConfig{}
              .with_size({percent(1.f), pixels(28 * s)})
              .with_label("Which rows?")
              .with_font(frame.font, pixels(18 * s))
              .with_ignore_pointer_events()
              .with_debug_name("ov_popover_title"));
      checkbox(context, mk(body.ent(), 1), show_archived,
               ComponentConfig{}
                   .with_size({percent(1.f), pixels(38 * s)})
                   .with_label("Show archived")
                   .with_font(frame.font, pixels(17 * s))
                   .with_debug_name("ov_archived"));
      if (button(context, mk(body.ent(), 2),
                 ComponentConfig{}
                     .with_size({percent(1.f), pixels(40 * s)})
                     .with_label("Apply")
                     .with_font(frame.font, pixels(17 * s))
                     .with_background(Theme::Usage::Primary)
                     .with_corner_radius(8 * s)
                     .with_debug_name("ov_apply")))
        popover_open = false;
    }

    line("Toolbar", 20, 492, 200, "ov_toolbar_label");
    caption("The first tooltip waits half a second. Move along the row "
            "and the rest are already there.",
            20, 518, 324, "ov_tooltip_caption");
    const std::array<std::array<const char *, 3>, 4> tools{{
        {"Cut", "Cut the selection", "ov_tool_cut"},
        {"Copy", "Copy the selection", "ov_tool_copy"},
        {"Paste", "Paste what you copied", "ov_tool_paste"},
        {"Share", "Share this document", "ov_tool_share"},
    }};
    for (size_t i = 0; i < tools.size(); ++i)
      button(context, mk(frame.root.ent(), 8200 + static_cast<int>(i)),
             frame.layout(20 + static_cast<float>(i) * 82, 568, 76, 42)
                 .with_label(tools[i][0])
                 .with_font(frame.font, pixels(16 * s))
                 .with_background(Theme::Usage::Secondary)
                 .with_corner_radius(8 * s)
                 .with_tooltip(tools[i][1], 0.5f)
                 .with_debug_name(tools[i][2]));

    // Measure the tooltip wait rather than asserting it: how long the
    // state sat on an element before it started showing.
    std::string tooltip_now = "none";
    if (auto *state =
            afterhours::EntityHelper::get_singleton_cmp<TooltipState>()) {
      if (state->hovered != tooltip_hovered) {
        tooltip_hovered = state->hovered;
        tooltip_since = clock;
        tooltip_recorded = tooltip_hovered == -1;
      }
      if (state->is_showing()) {
        tooltip_now = state->text;
        if (!tooltip_recorded) {
          tooltip_recorded = true;
          const float waited = clock - tooltip_since;
          (waited > 0.2f ? tooltip_cold : tooltip_warm) =
              std::format("{:.2f}s", waited);
        }
      }
    }
    line(std::format("Menu choice: {}", choice), 20, 612, 324, "ov_choice");
    line(std::format("Tooltip: {}", tooltip_now), 20, 636, 324,
         "ov_tooltip_now", true);
    line(std::format("Cold {}, warm {}", tooltip_cold,
                     tooltip_warm),
         20, 660, 340, "ov_tooltip_waits");

    // --- Toasts --------------------------------------------------------
    caption("Presence, dwell and slot are separate tracks, so a leaving "
            "toast fades while the ones above glide into its place.",
            400, 188, 324, "ov_toast_caption");
    const toast::Motion toast_motion =
        slow ? toast::Motion{.enter_seconds = 0.75f,
                             .exit_seconds = 0.65f,
                             .slide_px = 36.f}
             : toast::Motion{};
    const auto send = [&](toast::Level level, const std::string &message,
                          toast::Options opts) {
      opts.motion = toast_motion;
      opts.swipe_dismiss = true;
      ++toasts_sent;
      return toast::send(context, level, message, opts);
    };
    if (frame.button("Send three toasts", 400, 244, 324,
                     {.name = "ov_toast_send", .primary = true, .height = 42})) {
      send(toast::Level::Success, "Draft saved", {.duration = 30.f});
      send(toast::Level::Info, "Export ready", {.duration = 30.f});
      send(toast::Level::Warning, "Pinned: swipe me away",
           {.pinned = true});
    }
    if (frame.button("Dismiss the middle one", 400, 294, 324,
                     {.name = "ov_toast_dismiss", .height = 42}))
      for (afterhours::Entity &notice : notices)
        if (notice.get<toast::Toast>().message.contains("Export ready"))
          notice.get<toast::Toast>().dismiss();
    if (frame.button("Long message, longer dwell", 400, 344, 324,
                     {.name = "ov_toast_long", .height = 42})) {
      auto notice = send(
          toast::Level::Info,
          "This export kept the original layers, so anyone opening it "
          "can still move things around.",
          {.duration = 3.f, .length_scaled_duration = true});
      long_dwell = notice.ent().get<toast::Toast>().duration;
    }
    if (frame.button("Clear toasts", 400, 394, 324,
                     {.name = "ov_toast_clear", .height = 42}))
      for (afterhours::Entity &notice : notices)
        notice.get<toast::Toast>().dismiss();

    int toast_count = 0;
    int pinned_count = 0;
    bool any_exiting = false;
    bool any_gliding = false;
    for (afterhours::Entity &notice : notices) {
      const auto &t = notice.get<toast::Toast>();
      if (t.is_expired())
        continue;
      ++toast_count;
      pinned_count += t.pinned ? 1 : 0;
      any_exiting = any_exiting || t.is_exiting();
      any_gliding = any_gliding || (!t.is_exiting() && t.slot_track.active());
    }
    toast_glide = toast_glide || (any_exiting && any_gliding);
    line(std::format("Toasts up: {} ({} pinned)", toast_count, pinned_count),
         400, 452, 324, "ov_toast_count");
    line(long_dwell > 0.f
             ? std::format("Long message dwells {:.1f}s, not 3.0s",
                           long_dwell)
             : "A pinned toast stays until you swipe it.",
         400, 478, 324, "ov_toast_dwell", true);
    frame.panel(400, 540, 324, 150, "ov_toast_well");
    if (!toast_count)
      line("Toasts land here.", 420, 606, 284, "ov_toast_well_line", true);
    line(toast_glide ? "Siblings glided while one faded: yes"
                     : "Siblings glided while one faded: not yet",
         400, 504, 324, "ov_toast_glide", true);

    // --- Dialog and drawer ---------------------------------------------
    caption("One dim covers both panels. The covered dialog steps back, "
            "and the drawer can be thrown out by its edge.",
            780, 188, 344, "ov_modal_caption");
    if (frame.button("Open the dialog", 780, 244, 344,
                     {.name = "ov_dialog_open", .primary = true, .height = 42}))
      dialog_open = true;
    if (frame.button("Open the drawer alone", 780, 294, 344,
                     {.name = "ov_drawer_open", .height = 42}))
      drawer_open = true;

    const float enter_s = slow ? 0.8f : 0.25f;
    const float exit_s = slow ? 0.7f : 0.20f;
    const auto panel_text = [&](afterhours::Entity &parent, int id,
                                const std::string &text, float w, float h,
                                float size, const std::string &name) {
      return div(context, mk(parent, id),
                 ComponentConfig{}
                     .with_size({pixels(w * s), pixels(h * s)})
                     .with_label(text)
                     .with_font(frame.font, pixels(size * s))
                     .with_custom_text_color(frame.muted)
                     .with_text_overflow(TextOverflow::Wrap)
                     .with_ignore_pointer_events()
                     .with_debug_name(name));
    };
    const auto panel_button = [&](afterhours::Entity &parent, int id,
                                  const std::string &label, float w,
                                  bool primary, const std::string &name) {
      return button(context, mk(parent, id),
                    ComponentConfig{}
                        .with_size({pixels(w * s), pixels(44 * s)})
                        .with_label(label)
                        .with_font(frame.font, pixels(17 * s))
                        .with_background(primary ? Theme::Usage::Primary
                                                 : Theme::Usage::Secondary)
                        .with_corner_radius(8 * s)
                        .with_debug_name(name));
    };

    auto dialog = afterhours::modal(
        context, mk(frame.root.ent(), 8301), dialog_open,
        afterhours::ModalConfig{}
            .with_title("Export settings")
            .with_size(h720(460), h720(272))
            .with_show_close_button(false)
            .with_motion(motion::ease(enter_s, motion::ease_out_strong()),
                         motion::ease(exit_s, motion::ease_out_strong()))
            .with_overlay_motion(afterhours::ModalMotion{
                .backdrop_exit_seconds = slow ? 0.35f : 0.15f}));
    if (dialog) {
      panel_text(dialog.ent(), 0,
                 "A centred dialog scales in from 0.96. Open the drawer "
                 "over it and this panel recedes instead of dimming twice.",
                 400, 72, 17, "ov_dialog_body");
      if (panel_button(dialog.ent(), 1, "Open the drawer over this", 400,
                       true, "ov_drawer_over"))
        drawer_open = true;
      if (panel_button(dialog.ent(), 2, "Close the dialog", 400, false,
                       "ov_dialog_close"))
        dialog_open = false;
    }
    auto drawer = afterhours::modal(
        context, mk(frame.root.ent(), 8302), drawer_open,
        afterhours::ModalConfig{}
            .with_title("Inspector")
            .with_size(h720(360), h720(720))
            .with_anchor(afterhours::ModalAnchor::Right)
            .with_show_close_button(false)
            .with_motion(motion::ease(enter_s, motion::ease_drawer()),
                         motion::ease(exit_s, motion::ease_drawer()))
            .with_overlay_motion(afterhours::ModalMotion{
                .drag_to_close = true,
                .backdrop_exit_seconds = slow ? 0.35f : 0.15f}));
    if (drawer) {
      panel_text(drawer.ent(), 0,
                 "This came through the right edge, opaque the whole way. "
                 "Drag the panel itself to the right and let go: it "
                 "leaves with the speed you gave it.",
                 300, 110, 17, "ov_drawer_body");
      if (panel_button(drawer.ent(), 1, "Close the drawer", 300, false,
                       "ov_drawer_close"))
        drawer_open = false;
    }

    // Read the panels back: modifiers and backdrop opacity are what the
    // library actually painted with.
    const auto &dialog_state = dialog.ent().get<afterhours::modal::Modal>();
    const auto &drawer_state = drawer.ent().get<afterhours::modal::Modal>();
    const auto backdrop_alpha = [](afterhours::EntityID id) {
      auto bd = afterhours::ui::UICollectionHolder::getEntityForID(id);
      return bd.valid() && bd.asE().has<HasOpacity>()
                 ? bd.asE().get<HasOpacity>().value
                 : -1.f;
    };
    const auto phase_name = [](afterhours::modal::Modal::Phase phase) {
      using Phase = afterhours::modal::Modal::Phase;
      return phase == Phase::Hidden    ? "hidden"
             : phase == Phase::Entering ? "entering"
             : phase == Phase::Visible  ? "visible"
                                         : "exiting";
    };
    if (dialog_state.presenting() && drawer_state.presenting() &&
        drawer_state.phase == afterhours::modal::Modal::Phase::Visible) {
      dim_seen = std::format("dialog {:.2f}, drawer {:.2f}",
                             backdrop_alpha(dialog_state.backdrop_entity),
                             backdrop_alpha(drawer_state.backdrop_entity));
      if (dialog.ent().has<HasUIModifiers>())
        pushed_scale =
            std::min(pushed_scale, dialog.ent().get<HasUIModifiers>().scale);
    }
    if (drawer.ent().has<HasUIModifiers>())
      drawer_travel = std::max(
          drawer_travel, std::abs(drawer.ent().get<HasUIModifiers>().translate_x));
    if (dialog_state.exiting() && !drawer_state.presenting() &&
        backdrop_alpha(dialog_state.backdrop_entity) < 0.10f)
      backdrop_left_first = true;

    line(std::format("Dialog {}, drawer {}", phase_name(dialog_state.phase),
                     phase_name(drawer_state.phase)),
         780, 380, 344, "ov_modal_phase");
    line(std::format("One dim: {}", dim_seen), 780, 414, 344, "ov_dim");
    line(pushed_scale < 1.f
             ? std::format("Covered dialog pushed to {:.2f}", pushed_scale)
             : "Covered dialog pushed to: not yet",
         780, 448, 344, "ov_pushed");
    line(std::format("Drawer travelled {:.0f}px through its edge",
                     drawer_travel),
         780, 482, 344, "ov_drawer_travel");
    line(backdrop_left_first ? "Backdrop left before the dialog: yes"
                             : "Backdrop left before the dialog: not yet",
         780, 516, 344, "ov_backdrop_first");
    caption("Escape and an outside click still belong to whichever panel "
            "is on top, including while the other one is leaving.",
            780, 560, 344, "ov_modal_note");

    line(menu_min_scale < 1.f
             ? std::format("Grew from {:.2f} at {:.2f}/{:.2f}; fade {}",
                           menu_min_scale, menu_origin_x, menu_origin_y,
                           menu_faded ? "seen" : "not yet")
             : "Menu grew from: not yet",
         20, 674, 340, "ov_menu_grew", true);
  }
};

REGISTER_EXAMPLE_SCREEN(overlay_motion_lab, "System Demos",
                        "menu, popover, tooltip, toast and modal presence "
                        "motion, with slow motion",
                        OverlayMotionLab)
