#pragma once

#include "../../plugins/screen_kit/screen_scaffold.h"

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// imm::alert. The caller owns visibility, so each level keeps a bool here
// and a dismissed alert leaves a placeholder with its own restore button.
// Text sizes to itself and wraps, while the icon, close target, and padding
// scale with the screen's spacing mode.
struct AlertLab : ScreenSystem<UIContext<InputAction>> {
  std::array<bool, 4> showing{{true, true, true, true}};
  std::string last = "Nothing dismissed yet";

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto theme = Theme{};
    apply_wm_defaults(theme);
    auto frame = begin_screen(
        context, entity, theme,
        ScreenOptions{.bg_name = "alert_lab_bg", .lab_defaults = true});
    const float s = frame.s;

    // A fresh config matters more here than anywhere else in these labs.
    // frame.layout sets a transparent background and sharp corners, and
    // alert only applies its tinted fill when the caller left the
    // background alone, so reusing the scaffold box would erase the levels.
    auto alert_box = [&](float x, float y, const std::string &title,
                         const std::string &name) {
      auto config = ComponentConfig{}
                        .with_size({pixels(560 * s), children()})
                        .with_absolute_position(x * s, y * s)
                        .with_debug_name(name);
      if (!title.empty())
        config.with_label(title);
      return config;
    };

    const float titled_h = 64.f;
    const float message_h = 56.f;
    const float grid_y = 160.f;
    const float section_y = grid_y + 2.f * titled_h + 36.f;
    const float below_y = section_y + 36.f;

    frame.text("Alert lab", 48, 24, 600, 42, 32,
               {.name = "alert_lab_title", .bold = true});
    frame.text("imm::alert, an inline callout rather than a toast. The "
               "level picks the icon, tint, and left border from the theme.",
               48, 70, 1184, 26, 18, {.muted = true});

    if (frame.button("Restore all", 48, 104, 160,
                   {.name = "alert_restore_all", .primary = true})) {
      showing = {{true, true, true, true}};
      last = "Restored all four alerts";
    }
    if (frame.button("Dismiss all", 224, 104, 160, {.name = "alert_dismiss_all"})) {
      showing = {{false, false, false, false}};
      last = "Dismissed all four alerts";
    }
    int visible = 0;
    for (bool shown : showing)
      visible += shown ? 1 : 0;
    frame.text("Showing " + std::to_string(visible) + " of 4 levels. " +
                   last + ".",
               408, 112, 824, 24, 17,
               {.name = "alert_status", .muted = true});

    struct Level {
      AlertLevel level;
      const char *label;
      const char *slug;
      const char *title;
      const char *message;
    };
    static constexpr std::array<Level, 4> levels{{
        {AlertLevel::Info, "Info", "info", "Changes saved",
         "Your draft is up to date."},
        {AlertLevel::Success, "Success", "success", "Upload complete",
         "12 files are ready to share."},
        {AlertLevel::Warning, "Warning", "warning", "Storage almost full",
         "Only 2 GB remains on this drive."},
        {AlertLevel::Error, "Error", "error", "Couldn't send",
         "Check the address and try again."},
    }};

    for (int i = 0; i < 4; ++i) {
      const auto &level = levels[static_cast<size_t>(i)];
      const float x = i % 2 == 0 ? 48.f : 672.f;
      const float y = grid_y + static_cast<float>(i / 2) * (titled_h + 16.f);
      const int id = 20 + i * 10;
      if (showing[static_cast<size_t>(i)]) {
        // True only on the frame the close target is clicked, so hiding
        // the alert is entirely this screen's job.
        if (alert(context, mk(frame.root.ent(), id), level.message,
                  alert_box(x, y, level.title,
                            "alert_" + std::string(level.slug)),
                  level.level, true)) {
          showing[static_cast<size_t>(i)] = false;
          last = "Dismissed the " + std::string(level.slug) + " alert";
        }
        continue;
      }
      frame.panel(x, y, 560, titled_h,
                  "alert_" + std::string(level.slug) + "_placeholder");
      frame.text(std::string(level.label) + " alert dismissed", x + 24,
                 y + 28, 400, 28, 18, {.muted = true, .key = i});
      if (frame.button("Restore it", x + 24, y + titled_h - 52, 170,
                       {.name = "alert_" + std::string(level.slug) +
                                "_restore"})) {
        showing[static_cast<size_t>(i)] = true;
        last = "Restored the " + std::string(level.slug) + " alert";
      }
    }

    frame.text("Pinned and other shapes", 48, section_y, 460, 30, 20,
               {.bold = true});

    // Non-dismissible: the widget builds no close target at all.
    alert(context, mk(frame.root.ent(), 71),
          "This one has no close button, so it stays put.",
          alert_box(48, below_y, "Pinned notice", "alert_pinned"),
          AlertLevel::Info, false);

    // No label, so the message is the only text. Also pinned, since the
    // grid above already shows what dismissal does.
    alert(context, mk(frame.root.ent(), 72),
          "A message on its own, with no title.",
          alert_box(672, below_y, "", "alert_message_only"),
          AlertLevel::Success, false);

    // Disabled keeps the x on screen but gives it no click listener.
    auto disabled_config =
        alert_box(672, below_y + message_h + 16, "", "alert_disabled");
    disabled_config.with_disabled(true);
    alert(context, mk(frame.root.ent(), 73),
          "Disabled, so the x does nothing.", disabled_config,
          AlertLevel::Warning, true);

    frame.text("Long messages wrap and grow the alert. The icon, padding, "
               "and close target scale with the screen, and the close "
               "target has an accessible name.",
               48, below_y + 2.f * message_h + 32.f, 1184, 24, 16,
               {.muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(alert_lab, "System Demos",
                        "imm::alert: four levels, dismissal and restore, "
                        "pinned, disabled",
                        AlertLab)
