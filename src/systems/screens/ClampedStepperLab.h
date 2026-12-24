#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// A document's settings, where wrapping is a bug with an arrow on it.
// Body size sits on its first option and title size on its last, so both
// clamped ends are in the still: a dead arrow, and an empty neighbour
// slot where the other end would have promised a press that does nothing.
// The view stepper beside them keeps the default, because Normal,
// Outline and Print really do cycle.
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

  // The library names every arrow stepper_left / stepper_right, which is
  // fine for one stepper and useless for five. Rename them and give them
  // a target worth clicking; the paint stays the library's, so a disabled
  // end dims itself rather than being redrawn here.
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
    // Dark on purpose. The library paints a disabled label by darkening
    // it, so on the light document theme the dead arrow came out darker
    // than the live one and read as the emphasis.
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

    div(context, mk(frame.root.ent()),
        frame.layout(0, 140, 696, 556)
            .with_custom_background(frame.theme.surface)
            .with_debug_name("clamped_stepper_panel"));
    frame.text("Document settings", 20, 156, 500, 32, 24);
    frame.text("Both ends are already on screen, dead arrows and all.",
               20, 192, 656, 26, 17, {.muted = true});

    const auto row = [&](const std::string &label, float y, int key) {
      frame.text(label, 20, y + 14, 164, 30, 20, {.key = key});
    };
    row("Body size", 240, 10);
    auto body_result = stepper(context, mk(frame.root.ent(), 100), body_sizes,
                               body, field(196, 240, 380, "clamped_body"), 3,
                               StepperEnds::Clamp);
    if (body_result)
      ++changes;
    name_arrows(body_result, "clamped_body", s);
    row("Title size", 328, 11);
    auto title_result =
        stepper(context, mk(frame.root.ent(), 101), title_sizes, title,
                field(196, 328, 380, "clamped_title"), 3, StepperEnds::Clamp);
    if (title_result)
      ++changes;
    name_arrows(title_result, "clamped_title", s);
    row("Print from", 416, 12);
    auto from_result =
        integer_stepper(context, mk(frame.root.ent(), 102), from_page, 1, 12,
                        field(196, 416, 380, "clamped_from"),
                        StepperEnds::Clamp);
    if (from_result)
      ++changes;
    name_arrows(from_result, "clamped_from", s);
    row("Print to", 504, 13);
    auto to_result =
        integer_stepper(context, mk(frame.root.ent(), 103), to_page, 1, 12,
                        field(196, 504, 380, "clamped_to"), StepperEnds::Clamp);
    if (to_result)
      ++changes;
    name_arrows(to_result, "clamped_to", s);

    frame.text(body == 0 ? "first size" : body + 1 == body_sizes.size()
                                              ? "last size"
                                              : "",
               592, 256, 104, 26, 17, {.muted = true, .key = 20});
    frame.text(title == 0 ? "first size" : title + 1 == title_sizes.size()
                                               ? "last size"
                                               : "",
               592, 344, 104, 26, 17, {.muted = true, .key = 21});
    frame.text(std::format("Body {} pt, title {} pt, pages {} to {}",
                           body_sizes[body], title_sizes[title], from_page,
                           to_page),
               20, 600, 656, 28, 19, {.name = "clamped_stepper_summary"});
    // Worth its own line: a press at a clamped end reports no change
    // rather than a change to itself, which is what anyone saving on
    // changed needs to hear.
    frame.text(std::format("Changes reported: {}", changes), 20, 640, 656,
               28, 19, {.name = "clamped_stepper_changes", .muted = true});

    div(context, mk(frame.root.ent()),
        frame.layout(720, 140, 424, 216)
            .with_custom_background(frame.theme.surface)
            .with_debug_name("clamped_stepper_wrap_panel"));
    frame.text("Still wraps", 740, 156, 300, 32, 24);
    auto view_result =
        stepper(context, mk(frame.root.ent(), 104), views, view,
                field(740, 204, 384, "clamped_view", 20), 3);
    if (view_result)
      ++changes;
    name_arrows(view_result, "clamped_view", s);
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
    div(context, mk(frame.root.ent()),
        frame.layout(744, 392, 376, 284)
            .with_custom_background(frame.theme.surface)
            .with_debug_name("clamped_stepper_page"));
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
