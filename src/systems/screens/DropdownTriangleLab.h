#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

struct DropdownTriangleLab : ScreenSystem<UIContext<InputAction>> {
  const std::vector<std::string> fonts{"Helvetica", "Georgia", "Courier"};
  const std::vector<std::string> displays{"Georgia", "Helvetica", "Courier"};
  const std::vector<std::string> templates{
      "Harbour letter, second draft with editor notes", "Plain letter",
      "Invoice"};
  const std::vector<std::string> lists{"Normal", "Bulleted", "Numbered"};
  const std::vector<std::string> styles{"Body", "Heading", "Quote", "Code"};
  size_t font = 0;
  size_t display = 0;
  size_t templ = 0;
  size_t list = 0;
  size_t style = 0;
  bool posed = false;

  // Dropdowns name their insides alike; prefix them, inset and ellipsize.
  static void name_insides(ElementResult result, const std::string &name,
                           float s) {
    const auto renamed = [&](afterhours::Entity &child) {
      if (!child.has<UIComponentDebug>())
        return;
      const std::string old = child.get<UIComponentDebug>().name();
      std::string next;
      if (old == "option 1")
        next = name + "_trigger";
      else if (old.starts_with("dropdown_"))
        next = name + old.substr(std::string("dropdown").size());
      if (!next.empty())
        child.get<UIComponentDebug>().set(next);
      if (child.has<HasLabel>()) {
        if (old == "dropdown_value")
          child.get<HasLabel>().text_overflow = TextOverflow::Ellipsis;
        if (old == "option 1" || old.starts_with("dropdown_opt_"))
          child.get<HasLabel>().text_x_offset = 12 * s;
      }
    };
    for (const auto child_id : result.cmp().children) {
      auto &child = UICollectionHolder::getEntityForIDEnforce(child_id);
      renamed(child);
      if (!child.has<UIComponent>())
        continue;
      for (const auto grand_id : child.get<UIComponent>().children)
        renamed(UICollectionHolder::getEntityForIDEnforce(grand_id));
    }
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(
        context, entity, theme_presets::cozy_kraft(),
        ScreenOptions{
            .bg_name = "dropdown_triangle_bg",
            .centered_stage = true,
            .stage_width = 1144,
            .lab_defaults = true,
        });
    const float s = frame.s;
    const auto face = afterhours::colors::mix(frame.theme.surface,
                                              frame.theme.background, .55f);
    const auto field = [&](float x, float y, float w, float h, float size,
                           const std::string &name) {
      return frame.layout(x, y, w, h)
          .with_font("AtkinsonMock", pixels(size * s))
          .with_custom_background(face)
          .with_custom_text_color(frame.ink)
          .with_border(frame.theme.primary, 1.f)
          .with_alignment(TextAlignment::Left)
          .with_render_layer(10)
          .with_debug_name(name);
    };
    lab::header(frame, "Dropdown triangles",
                "The library draws the mark and layout reserves its room. "
                "A string opts out.",
                {.title_name = "dropdown_triangle_title"});

    lab::section(frame, {0, 140, 560, 556}, "",
                 {.name = "dropdown_triangle_closed_panel", .radius = 0});
    frame.text("Closed", 20, 156, 300, 32, 24);
    const auto label = [&](const std::string &text, float y, int key) {
      frame.text(text, 20, y, 520, 24, 17, {.muted = true, .key = key});
    };
    const auto drop = [&](int key, const std::vector<std::string> &options,
                          size_t &index, float x, float y, float w, float h,
                          float size, const char *name,
                          bool string_mark = false) {
      auto config = field(x, y, w, h, size, name);
      if (string_mark)
        config.with_dropdown_indicators(" v", " ^");
      auto result = dropdown(context, mk(frame.root.ent(), key), options,
                             index, config);
      name_insides(result, name, s);
      return result;
    };
    label("Font, 18 px", 198, 10);
    drop(100, fonts, font, 20, 226, 520, 44, 18, "drop_font");
    label("Display font, 29 px", 292, 11);
    drop(101, displays, display, 20, 320, 520, 66, 29, "drop_display");
    label("Template, with a name that doesn't fit", 408, 12);
    drop(102, templates, templ, 20, 436, 310, 44, 18, "drop_template");
    label("List style, string opt-out", 502, 13);
    drop(103, lists, list, 20, 530, 380, 44, 18, "drop_list", true);
    frame.text(std::format("Font: {} · display: {}", fonts[font],
                           displays[display]),
               20, 602, 520, 28, 19, {.name = "dropdown_triangle_fonts"});
    frame.text("The long name stops before the mark. The string below it "
               "is glued to the value, the way it used to be.",
               20, 640, 520, 48, 16, {.muted = true});

    lab::section(frame, {584, 140, 560, 556}, "",
                 {.name = "dropdown_triangle_open_panel", .radius = 0});
    frame.text("Open", 604, 156, 300, 32, 24);
    frame.text("Paragraph style, 22 px", 604, 198, 520, 24, 17,
               {.muted = true});
    auto style_result = drop(104, styles, style, 604, 226, 520, 54, 22,
                             "drop_style");
    // Real state, flipped once; then the person owns it.
    if (!posed) {
      style_result.ent().get<HasDropdownState>().on = true;
      posed = true;
    }
    frame.text(std::format("Paragraph style: {}", styles[style]), 604, 512,
               520, 28, 19, {.name = "dropdown_triangle_style_readout"});
    frame.text("The tray takes the room under the trigger, and the mark "
               "points up while it's there. Choosing a style closes it in "
               "the same frame the value changes.",
               604, 552, 520, 76, 17, {.muted = true});
    frame.text(std::format("List: {}", lists[list]), 604, 656, 520, 28, 19,
               {.name = "dropdown_triangle_list_readout"});
  }
};

REGISTER_EXAMPLE_SCREEN(dropdown_triangle_lab, "System Demos",
                        "drawn dropdown triangles at two sizes, open and "
                        "closed, with the string opt-out",
                        DropdownTriangleLab)
