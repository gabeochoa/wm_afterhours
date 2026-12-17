#pragma once

#include "../../external.h"
#include "../../input_mapping.h"
#include "../../plugins/screen_kit/screen_scaffold.h"
#include "../../theme_presets.h"
#include "../ExampleScreenRegistry.h"
#include <afterhours/ah.h>
#include <afterhours/src/plugins/ui/form.h>
#include <algorithm>
#include <array>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

struct MixerFormLab : ScreenSystem<UIContext<InputAction>> {
  struct Channel {
    float level;
    int trim;
    bool muted;
    bool operator==(const Channel &) const = default;
  };
  static constexpr std::array<Channel, 3> defaults{{
      {.8f, 5, false}, {.6f, -4, false}, {.45f, 0, true}}};
  std::array<Channel, 3> draft = defaults, saved = defaults;
  bool limited = false, saved_limit = false;

  void for_each_with(afterhours::Entity &entity, UIContext<InputAction> &ctx,
                     float) override {
    Theme theme{};
    apply_wm_defaults(theme);
    auto frame = begin_screen(ctx, entity, theme);
    auto &root = frame.root.ent();
    const float s = frame.s;
    UIStylingDefaults::get().set_default_font("AtkinsonMock", pixels(20 * s));
    auto label = [&](int id, float x, float y, float w, const std::string &text,
                     float size, const std::string &name) {
      div(ctx, mk(root, id), frame.layout(x, y, w, 48).with_label(text)
          .with_font("AtkinsonMockBold", pixels(size * s)).with_debug_name(name));
    };
    label(1, 56, 42, 420, "Monitor mix", 36, "mix_title");
    // setting_row keeps a 44px label and a 200px slider at every scale.
    // Give the controls more of the card at 480p (see AFTERHOURS_GAPS.md).
    const float inset = s < .75f ? 10.f : 20.f;
    const float width = 376 - 2 * inset;
    const float min_height = 44 / s;
    afterhours::ui::form::toggle(ctx, mk(root, 2), "Limit trim to +/-2 dB", limited,
        frame.layout(804, 42, 420, std::max(52.f, min_height)).with_debug_name("mix_limit"));
    constexpr std::array names{"Dialogue", "Music", "Effects"};
    for (size_t i = 0; i < draft.size(); ++i) {
      auto &ch = draft[i];
      const float x = 56 + 396 * i;
      const int id = 10 + static_cast<int>(i) * 10;
      const auto prefix = fmt::format("channel_{}_", i);
      div(ctx, mk(root, id), frame.layout(x, 130, 376, 380)
          .with_background(Theme::Usage::Surface).with_corner_radius(12 * s)
          .with_ignore_pointer_events());
      label(id + 1, x + inset, 148, width, names[i], 28, prefix + "name");
      auto row = [&](float y, const char *field) {
        return frame.layout(x + inset, y, width, std::max(56.f, min_height))
            .with_debug_name(prefix + field)
            .with_font("AtkinsonMock", pixels(22 * s));
      };
      const int limit = limited ? 2 : 6;
      afterhours::ui::form::integer(ctx, mk(root, id + 2), "Trim", ch.trim,
                                   -limit, limit, row(212, "trim"));
      afterhours::ui::form::slider(ctx, mk(root, id + 3), "Level", ch.level, row(284, "level"));
      afterhours::ui::form::toggle(ctx, mk(root, id + 4), "Mute", ch.muted, row(356, "mute"));
      label(id + 5, x + inset, 434, width, fmt::format("{:+} dB   /   {:.0f}%   /   {}",
            ch.trim, ch.level * 100, ch.muted ? "Muted" : "Live"), 22, prefix + "reading");
    }
    auto action = [&](int id, float x, const char *text, const char *name) {
      return button(ctx, mk(root, id), frame.layout(x, 558, 180, 52)
          .with_label(text).with_font("AtkinsonMock", pixels(22 * s))
          .with_background(Theme::Usage::Secondary).with_debug_name(name));
    };
    if (action(50, 56, "Defaults", "mix_defaults")) {
      draft = defaults;
      limited = false;
    }
    if (action(51, 840, "Revert", "mix_revert")) {
      draft = saved;
      limited = saved_limit;
    }
    if (action(52, 1044, "Apply", "mix_apply")) {
      saved = draft;
      saved_limit = limited;
    }
    label(53, 272, 560, 460, draft == saved && limited == saved_limit
                                  ? "Mix applied" : "Unapplied changes",
          20, "mix_status");
  }
};

REGISTER_EXAMPLE_SCREEN(mixer_form_lab, "Stress Tests",
                        "Three-channel mixer with dynamic form limits and revert", MixerFormLab)
