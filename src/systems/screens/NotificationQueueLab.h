#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/plugins/notifications_draw.h>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// notifications::Queue with its raw renderer, draw_queue: no UI toast, no
// theme box, and nothing in the panels knows this screen exists. The
// queue is rebuilt by replaying the same fixed posts and update(dt) calls
// every frame, so the expiry bars show real queue time without ever
// reading a wall clock. The default stage is the interesting one, just
// after the keyed MAYDAY replaced COMMS in place and jumped the queue.
struct NotificationQueueLab : ScreenSystem<UIContext<InputAction>> {
  int stage = 1;

  struct Built {
    afterhours::notifications::Queue queue;
    afterhours::notifications::Id comms_id = 0;
    afterhours::notifications::Id replaced_id = 0;
    float fed = 0.f;
  };

  static Built build(int stage) {
    namespace n = afterhours::notifications;
    Built built;
    built.queue.max_visible = 4;
    n::Queue &q = built.queue;
    built.comms_id = q.post({.sender = "COMMS",
                             .lines = {"Signal weak. Trying again."},
                             .priority = 0,
                             .key = "comms",
                             .duration = 0.f});
    q.post({.sender = "SYSTEM",
            .lines = {"Scanner ready"},
            .priority = 2,
            .duration = 8.f});
    q.post({.sender = "LAB",
            .lines = {"Sample logged"},
            .priority = 1,
            .duration = 8.f});
    q.post({.sender = "CREW",
            .lines = {"Shift change in ten minutes"},
            .priority = 1,
            .duration = 12.f});
    q.post({.sender = "STORES",
            .lines = {"Filters are running low"},
            .priority = 0,
            .duration = 6.f});
    q.update(4.f);
    built.fed = 4.f;
    if (stage >= 1)
      built.replaced_id = q.post({.sender = "COMMS",
                                  .lines = {"MAYDAY - ball loose in the lab.",
                                            "Seal the door."},
                                  .priority = 9,
                                  .key = "comms",
                                  .duration = 0.f});
    if (stage >= 2) {
      q.post({.sender = "AIRLOCK",
              .lines = {"Pressure falling on deck two"},
              .priority = 7,
              .duration = 6.f});
      q.update(2.f);
      built.fed += 2.f;
    }
    return built;
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    namespace n = afterhours::notifications;
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{.bg_name = "notification_queue_bg",
                      .centered_stage = true,
                      .stage_width = 1144,
                      .lab_defaults = true});
    const float s = frame.s;
    lab::header(frame, "Notification queue",
                "The queue keeps the books; draw_queue paints them with no "
                "UI plugin involved.",
                {.title_name = "notification_queue_title"});

    Built built = build(stage);
    const n::Queue &queue = built.queue;

    lab::section(frame, {0, 140, 760, 536}, "draw_queue",
                 {.name = "notification_panels_panel"});
    frame.text("max_visible 4 · permanent items get no expiry bar", 330, 159,
               406, 24, 16, {.muted = true});
    lab::section(frame, {784, 140, 360, 536}, "Queue",
                 {.name = "notification_queue_panel"});

    // draw_queue is called exactly as a game would call it, from the raw
    // draw hook. The height it reports isn't known until it paints, so
    // the caption below names the queue instead of echoing a guess.
    div(context, mk(frame.root.ent(), 40),
        frame.layout(24, 200, 712, 420)
            .with_ignore_pointer_events()
            .with_debug_name("notification_panels")
            .with_on_draw_fg([queue, s](RectangleType r) {
              n::DrawStyle style;
              style.font_size = 20.f * s;
              style.padding = 14.f * s;
              style.gap = 10.f * s;
              n::draw_queue(queue, r, style);
            }));
    frame.text("Stripes and bars are draw_queue's own: urgent at priority "
               "5+, bars from each item's elapsed time.",
               24, 634, 712, 26, 16, {.muted = true});

    const std::array<const char *, 3> stage_names{
        "Start: COMMS weak, four seconds in",
        "After the keyed MAYDAY replaced COMMS",
        "After AIRLOCK p7 and two more seconds"};
    frame.text(stage_names[static_cast<size_t>(stage)], 808, 196, 312, 48,
               17, {.name = "notification_stage"});
    if (stage < 2) {
      if (frame.button(stage == 0 ? "Replace COMMS (key=comms)"
                                  : "Post AIRLOCK p7, then 2 s",
                       808, 254, 312,
                       {.name = "notification_next", .height = 42}))
        ++stage;
    }
    if (frame.button("Start over", 808, stage < 2 ? 306.f : 254.f, 312,
                     {.name = "notification_reset", .height = 42}))
      stage = 0;

    const n::Item *current = queue.current();
    frame.text(fmt::format("size() {} · visible {} · queue time {:.2f} s",
                           queue.size(), queue.visible().size(), built.fed),
               808, 372, 312, 26, 17, {.name = "notification_size"});
    frame.text(
        current ? fmt::format("current: {} · p{} · id {}", current->sender(),
                              current->priority(), current->id)
                : "current: none",
        808, 402, 312, 26, 17, {.name = "notification_current"});
    frame.text(built.replaced_id
                   ? fmt::format("comms id {} -> {} (kept, not stacked)",
                                 built.comms_id, built.replaced_id)
                   : fmt::format("comms id {} · permanent", built.comms_id),
               808, 430, 312, 26, 16,
               {.name = "notification_comms_id", .muted = true});

    // The bookkeeping the panels don't show: who is hidden, and whether
    // waiting cost them any time.
    const auto visible = queue.visible();
    std::vector<std::string> lines;
    for (const n::Item *item : visible)
      lines.push_back(
          item->permanent()
              ? fmt::format("{} p{} · permanent", item->sender(),
                            item->priority())
              : fmt::format("{} p{} · {:.2f} s left", item->sender(),
                            item->priority(), item->remaining()));
    for (const n::Item &item : queue.items()) {
      bool shown = false;
      for (const n::Item *seen : visible)
        shown = shown || seen->id == item.id;
      if (!shown)
        lines.push_back(fmt::format("hidden {} · elapsed {:.2f} s",
                                    item.sender(), item.elapsed));
    }
    for (size_t i = 0; i < lines.size(); ++i)
      frame.text(lines[i], 808, 474.f + static_cast<float>(i) * 28.f, 312,
                 24, 16,
                 {.name = fmt::format("notification_row_{}", i),
                  .muted = lines[i].starts_with("hidden"),
                  .key = 300 + static_cast<int>(i)});
  }
};

REGISTER_EXAMPLE_SCREEN(notification_queue_lab, "System Demos",
                        "a raw notification queue with a keyed replacement",
                        NotificationQueueLab)
