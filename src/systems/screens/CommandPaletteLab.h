#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/plugins/command_picker/command_picker.h>
#include <array>
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// A document app with no console, using the palette overlay for its
// commands. They're ordinary callbacks -- Save writes the file, Export
// stays disabled until there's a saved document to export -- and the
// overlay groups what the ranking matched, previews the selection and
// steps the keyboard over headers and disabled rows.
struct CommandPaletteLab : ScreenSystem<UIContext<InputAction>> {
  afterhours::command_picker::Palette palette;
  // Open by default through the overlay's own state: the first frame
  // focuses its field, so the baseline is one an interactive run
  // reaches. Escape, an outside press and running a command close it.
  bool palette_open = true;
  bool saved = false;
  bool spelling_fixed = false;
  bool searched = false;
  bool line_numbers = true;
  int zoom = 100;
  std::string status = "Unsaved changes";

  CommandPaletteLab() { build_commands(); }

  // Rebuilt before each opening, the way the overlay asks: whether
  // Export can run depends on state the last command changed.
  void build_commands() {
    using Item = afterhours::command_picker::PaletteItem;
    palette.set_items(std::vector<Item>{
        {.id = "save",
         .label = "Save",
         .category = "File",
         .shortcut = "Ctrl+S",
         .description = "Write the document",
         .preview = "Writes the document back to winter-ferry.md, "
                    "keeping the undo history and the cursor where they "
                    "are. Export can run once there's a saved file.",
         .on_activate =
             [this] {
               saved = true;
               status = "Saved winter-ferry.md";
             }},
        {.id = "export-pdf",
         .label = "Export PDF",
         .category = "File",
         .description = "Needs a saved document",
         .preview = "Lays the saved document out as winter-ferry.pdf, "
                    "page numbers and all.",
         .on_activate =
             [this] { status = "Exported winter-ferry.pdf"; },
         .enabled = saved},
        {.id = "find",
         .label = "Find",
         .category = "Edit",
         .shortcut = "Ctrl+F",
         .description = "Search this document",
         .preview = "Highlights every match for harbor and counts them "
                    "in the status bar. The document doesn't move.",
         .on_activate =
             [this] {
               searched = true;
               status = "8 matches for harbor";
             }},
        {.id = "fix-spelling",
         .label = "Fix spelling",
         .category = "Edit",
         .description = "Correct the flagged words",
         .preview = "Fixes seprate, tommorrow and adress in place, and "
                    "clears the spelling marks.",
         .on_activate =
             [this] {
               spelling_fixed = true;
               status = "Spelling fixed";
             }},
        {.id = "line-numbers",
         .label = "Line numbers",
         .category = "View",
         .description = "Show or hide the gutter",
         .preview = "Toggles the numbers down the left of the page. "
                    "Wrapped lines keep the number they started with.",
         .on_activate =
             [this] {
               line_numbers = !line_numbers;
               status =
                   line_numbers ? "Line numbers on" : "Line numbers off";
             }},
        {.id = "zoom-in",
         .label = "Zoom in",
         .category = "View",
         .shortcut = "Ctrl+=",
         .description = "Make the text larger",
         .preview = "Raises the document's zoom by ten percent. The "
                    "palette keeps its own size, so its labels stay put.",
         .on_activate =
             [this] {
               zoom += 10;
               status = std::format("Zoom {}%", zoom);
             }},
    });
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    // No lab header: the overlay sits near the top of the screen by
    // design, so the honest consumer is the editor window itself.
    auto frame = begin_screen(context, entity, Theme{},
                              ScreenOptions{.bg_name = "palette_lab_bg",
                                            .centered_stage = true,
                                            .stage_width = 1144,
                                            .lab_defaults = true});
    const float s = frame.s;
    const auto &theme = frame.theme;

    div(context, mk(frame.root.ent()),
        frame.layout(0, 24, 1144, 672)
            .with_custom_background(theme.surface)
            .with_corner_radius(12 * s)
            .with_debug_name("palette_lab_window"));
    frame.text("winter-ferry.md", 20, 40, 400, 32, 22,
               {.name = "palette_lab_file", .bold = true});
    if (frame.button("Commands", 944, 36, 180,
                     {.name = "palette_lab_commands", .height = 44})) {
      build_commands();
      palette_open = true;
    }

    div(context, mk(frame.root.ent()),
        frame.layout(48, 104, 1048, 516)
            .with_custom_background(theme.background)
            .with_border(theme.control_border(), 1.f)
            .with_corner_radius(8 * s)
            .with_debug_name("palette_lab_page"));
    static constexpr std::array LINES{
        "The ferry left before the gulls had settled on the pilings.",
        "Mara counted the crates twice and still came up one short.",
        "By six the harbor lights were on, though the sky stayed pale.",
        "She wrote the count in pencil, in the margin of last week's list.",
        "A harbor seal surfaced beside the fuel dock and watched her work.",
        "", // the spelling line, whose words a command can fix
        "Tomas arrived with coffee and the keys to the smaller boat.",
        "He said the harbor master wanted the channel markers checked.",
        "They cast off slowly, because the tide was doing most of the work.",
        "From the water the harbor looked smaller than it felt on foot.",
        "The wind picked up just enough to make the flags useful again.",
        "The harbor ferry answered with two short blasts and a long one.",
        "Mara thought about the winter schedule and the people it "
        "stranded.",
    };
    static constexpr std::array HITS{2, 4, 7, 9, 11};
    const float body = 19.f * static_cast<float>(zoom) / 100.f;
    for (size_t i = 0; i < LINES.size(); ++i) {
      const float y = 132 + static_cast<float>(i) * 37;
      const std::string line =
          i == 5 ? (spelling_fixed
                        ? "The manifest listed separate crates for the island."
                        : "The manifest listed seprate crates for the island.")
                 : LINES[i];
      if (searched &&
          std::find(HITS.begin(), HITS.end(), static_cast<int>(i)) !=
              HITS.end())
        div(context, mk(frame.root.ent(), static_cast<int>(i)),
            frame.layout(72, y - 3, 1000, 34)
                .with_custom_background(
                    afterhours::colors::opacity_pct(theme.warning, 0.22f))
                .with_ignore_pointer_events());
      frame.text(line_numbers
                     ? std::format("{:>2}   {}", i + 1, line)
                     : line,
                 84, y, 980, 30, body,
                 {.name = std::format("palette_lab_line_{}", i),
                  .overflow = TextOverflow::Clip,
                  .key = static_cast<int>(i)});
    }

    frame.text(status, 20, 648, 700, 30, 19,
               {.name = "palette_lab_status"});
    frame.text(std::format("{}%", zoom), 964, 648, 160, 30, 19,
               {.name = "palette_lab_zoom",
                .muted = true,
                .alignment = TextAlignment::Right});

    // The overlay measures itself in screen pixels against the screen
    // height, so the panel the app states does the same instead of
    // borrowing the letterboxed stage scale.
    const float unit = context.screen_height / 720.f;
    afterhours::command_picker::PaletteConfig config;
    config.panel = ComponentConfig{}
                       .with_size({pixels(800 * unit), pixels(540 * unit)})
                       .with_font(frame.font, pixels(20 * unit))
                       .with_debug_name("palette_lab");
    config.placeholder = "Type a command";
    afterhours::command_picker::palette_overlay(
        context, mk(frame.root.ent()), palette, palette_open, config);
  }
};

REGISTER_EXAMPLE_SCREEN(command_palette_lab, "System Demos",
                        "a grouped command palette with a preview, over "
                        "a document",
                        CommandPaletteLab)
