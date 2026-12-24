#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

struct ClampedStepperLab : ScreenSystem<UIContext<InputAction>> {
  const std::vector<std::string> body_sizes{"9", "10", "11", "12", "14"};
  const std::vector<std::string> title_sizes{"18", "20", "24", "28", "32"};
  const std::vector<std::string> views{"Normal", "Outline", "Print"};
  size_t body = 0;
  size_t title = 4;
  size_t view = 0;
  int from_page = 1;
  int to_page = 12;
  int changes = 0;

  // The library names every arrow alike; five steppers need their own.
  static void name_arrows(ElementResult result, const std::string &name,
                          float s) {
    int direction = 0;
    for (const auto child_id : result.cmp().children) {
      auto &child = UICollectionHolder::getEntityForIDEnforce(child_id);
      if (!child.has<HasClickListener>())
        continue;
      child.get<UIComponent>().set_desired_width(pixels(48 * s));
      child.addComponentIfMissing<UIComponentDebug>(name)
          .set(name + (direction++ == 0 ? "_previous" : "_next"));
    }
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{
            .bg_name = "clamped_stepper_bg",
            .centered_stage = true,
            .stage_width = 1144,
            .lab_defaults = true,
        });
    const float s = frame.s;
    const auto face = afterhours::colors::lighten(frame.theme.surface, .15f);
    const auto field = [&](float x, float y, float w, const std::string &name,
                           float size = 23) {
      return frame.layout(x, y, w, 60)
          .with_font("AtkinsonMock", pixels(size * s))
          .with_custom_background(face)
          .with_bevel(BevelStyle::Sunken, frame.theme.font_muted,
                      frame.theme.background, 2.f)
          .with_debug_name(name);
    };
    lab::header(frame, "Clamped steppers",
                "Font sizes and page numbers stop at their ends. View "
                "modes still wrap.",
                {.title_name = "clamped_stepper_title"});

    lab::section(frame, {0, 140, 696, 556}, "",
                 {.name = "clamped_stepper_panel", .radius = 0});
    frame.text("Document settings", 20, 156, 500, 32, 24);
    frame.text("Both ends are already on screen, dead arrows and all.",
               20, 192, 656, 26, 17, {.muted = true});

    const auto track = [&](ElementResult result, const char *name) {
      if (result)
        ++changes;
      name_arrows(result, name, s);
    };
    const auto choice = [&](const char *label, float y, int key,
                            const std::vector<std::string> &options,
                            size_t &index, const char *name) {
      frame.text(label, 20, y + 14, 164, 30, 20, {.key = key});
      track(stepper(context, mk(frame.root.ent(), key + 90), options, index,
                    field(196, y, 380, name), 3, StepperEnds::Clamp),
            name);
    };
    const auto page = [&](const char *label, float y, int key, int &value,
                          const char *name) {
      frame.text(label, 20, y + 14, 164, 30, 20, {.key = key});
      track(integer_stepper(context, mk(frame.root.ent(), key + 90), value,
                            1, 12, field(196, y, 380, name),
                            StepperEnds::Clamp),
            name);
    };
    choice("Body size", 240, 10, body_sizes, body, "clamped_body");
    choice("Title size", 328, 11, title_sizes, title, "clamped_title");
    page("Print from", 416, 12, from_page, "clamped_from");
    page("Print to", 504, 13, to_page, "clamped_to");

    const auto end_note = [&](size_t index, size_t count, float y, int key) {
      frame.text(index == 0 ? "first size"
                            : index + 1 == count ? "last size" : "",
                 592, y, 104, 26, 17, {.muted = true, .key = key});
    };
    end_note(body, body_sizes.size(), 256, 20);
    end_note(title, title_sizes.size(), 344, 21);
    frame.text(std::format("Body {} pt, title {} pt, pages {} to {}",
                           body_sizes[body], title_sizes[title], from_page,
                           to_page),
               20, 600, 656, 28, 19, {.name = "clamped_stepper_summary"});
    frame.text(std::format("Changes reported: {}", changes), 20, 640, 656,
               28, 19, {.name = "clamped_stepper_changes", .muted = true});

    lab::section(frame, {720, 140, 424, 216}, "",
                 {.name = "clamped_stepper_wrap_panel", .radius = 0});
    frame.text("Still wraps", 740, 156, 300, 32, 24);
    track(stepper(context, mk(frame.root.ent(), 104), views, view,
                  field(740, 204, 384, "clamped_view", 20), 3),
          "clamped_view");
    frame.text(std::format("View: {}", views[view]), 740, 282, 384, 28, 19,
               {.name = "clamped_stepper_view_readout"});
    frame.text("Both neighbours are real destinations here.",
               740, 314, 384, 26, 16, {.muted = true});

    div(context, mk(frame.root.ent()),
        frame.layout(720, 372, 424, 324)
            .with_custom_background(face)
            .with_bevel(BevelStyle::Sunken, frame.theme.font_muted,
                        frame.theme.background, 2.f)
            .with_debug_name("clamped_stepper_well"));
    lab::section(frame, {744, 392, 376, 284}, "",
                 {.name = "clamped_stepper_page", .radius = 0});
    const float title_pt = std::stof(title_sizes[title]);
    const float body_pt = std::stof(body_sizes[body]);
    frame.text("Chapter four", 768, 416, 328, 44, title_pt, {.bold = true});
    frame.text("The harbour had gone quiet by the time Mara reached the "
               "end of the pier.",
               768, 468, 328, 150, body_pt * 1.6f, {.muted = true});
    frame.text("The preview follows the two size steppers.", 768, 636, 328, 24,
               15, {.muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(clamped_stepper_lab, "System Demos",
                        "steppers that stop at both ends, beside one that "
                        "still wraps",
                        ClampedStepperLab)
