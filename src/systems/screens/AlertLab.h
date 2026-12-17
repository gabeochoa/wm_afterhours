#pragma once

#include "../../external.h"
#include "../../input_mapping.h"
#include "../../plugins/screen_kit/screen_scaffold.h"
#include "../../theme_presets.h"
#include "../ExampleScreenRegistry.h"
#include "../shapes.h"
#include <afterhours/ah.h>
#include <array>
#include <string>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// imm::alert. The caller owns visibility, so each level keeps a bool here
// and a dismissed alert leaves a placeholder with its own restore button.
// Heights need care: the icon, close target, padding, and the 50px label
// rows inside the widget are all unscaled, so a titled alert is 124px tall
// and a message-only one is 74px whatever the screen does.
struct AlertLab : ScreenSystem<UIContext<InputAction>> {
  std::array<bool, 4> showing{{true, true, true, true}};
  std::string last = "Nothing dismissed yet";

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto theme = Theme{};
    apply_wm_defaults(theme);
    auto frame = begin_screen(context, entity, theme,
                              ScreenOptions{.bg_name = "alert_lab_bg"});
    const float s = frame.s;
    UIStylingDefaults::get().set_grid_snapping(false);
    UIStylingDefaults::get().set_default_font("AtkinsonMock", pixels(20 * s));

    auto text = [&](int id, const std::string &label, float x, float y,
                    float w, float h, float size,
                    const std::string &name = "", bool muted = false,
                    bool bold = false) {
      auto config = frame.layout(x, y, w, h)
                        .with_label(label)
                        .with_font("AtkinsonMock", pixels(size * s))
                        .with_custom_text_color(muted ? theme.font_muted
                                                      : theme.font)
                        .with_text_overflow(TextOverflow::Wrap)
                        .with_ignore_pointer_events()
                        .with_debug_name(name);
      if (bold)
        config.with_font_weight(afterhours::colors::FontWeight::Bold);
      return div(context, mk(frame.root.ent(), id), config);
    };
    auto control = [&](int id, const std::string &label, float x, float y,
                       float w, const std::string &name,
                       bool primary = false) {
      return button(context, mk(frame.root.ent(), id),
                    frame.layout(x, y, w, 40)
                        .with_label(label)
                        .with_font("AtkinsonMock", pixels(17 * s))
                        .with_background(primary ? Theme::Usage::Primary
                                                 : Theme::Usage::Secondary)
                        .with_corner_radius(8 * s)
                        .with_debug_name(name));
    };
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

    // Design units for the widget's unscaled heights. A titled alert is
    // 50 + 50 of label rows inside 24 of padding, and a message on its own
    // leaves 50 inside the same padding.
    const float titled_h = 124.f / s;
    const float message_h = 74.f / s;
    const float grid_y = 160.f;
    const float section_y = grid_y + 2.f * titled_h + 36.f;
    const float below_y = section_y + 36.f;

    text(0, "Alert lab", 48, 24, 600, 42, 32, "alert_lab_title", false, true);
    text(1,
         "imm::alert, an inline callout rather than a toast. The level picks "
         "the icon, tint, and left border from the theme.",
         48, 70, 1184, 26, 18, "", true);

    if (control(2, "Restore all", 48, 104, 160, "alert_restore_all", true)) {
      showing = {{true, true, true, true}};
      last = "Restored all four alerts";
    }
    if (control(3, "Dismiss all", 224, 104, 160, "alert_dismiss_all")) {
      showing = {{false, false, false, false}};
      last = "Dismissed all four alerts";
    }
    int visible = 0;
    for (bool shown : showing)
      visible += shown ? 1 : 0;
    text(4,
         "Showing " + std::to_string(visible) + " of 4 levels. " + last + ".",
         408, 112, 824, 24, 17, "alert_status", true);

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
      div(context, mk(frame.root.ent(), id + 1),
          shapes::card(theme)
              .with_size({pixels(560 * s), pixels(titled_h * s)})
              .with_absolute_position(x * s, y * s)
              .with_corner_radius(12 * s)
              .with_ignore_pointer_events()
              .with_debug_name("alert_" + std::string(level.slug) +
                               "_placeholder"));
      text(id + 2, std::string(level.label) + " alert dismissed", x + 24,
           y + 28, 400, 28, 18, "", true);
      if (control(id + 3, "Restore it", x + 24, y + titled_h - 64, 170,
                  "alert_" + std::string(level.slug) + "_restore")) {
        showing[static_cast<size_t>(i)] = true;
        last = "Restored the " + std::string(level.slug) + " alert";
      }
    }

    text(70, "Pinned and other shapes", 48, section_y, 460, 30, 20, "",
         false, true);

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

    text(80,
         "The close target is a clickable div, not a button, but Tab and "
         "Enter still reach it. Its icon, padding, and text rows don't "
         "scale with the screen.",
         48, below_y + 2.f * message_h + 32.f, 1184, 24, 16, "", true);
  }
};

REGISTER_EXAMPLE_SCREEN(alert_lab, "System Demos",
                        "imm::alert: four levels, dismissal and restore, "
                        "pinned, disabled",
                        AlertLab)
