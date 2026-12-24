#pragma once

#include "../../artwork_atlas.h"
#include "../../artwork_frames.h"
#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/image.h>
#include <afterhours/src/plugins/files.h>
#include <cmath>
#include <format>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// AH #756 (sprite ink) and #852 (inner texture alignment, stepper
// neighbors) on art WM already ships. ImageShowcase hand-codes these
// icons' visible bounds; here the library measures icons.png once at load,
// so asking for a 48px mark is arithmetic instead of build, measure,
// repeat.
struct SpriteTextureLab : ScreenSystem<UIContext<InputAction>> {
  artwork::Atlas atlas;
  std::optional<afterhours::Image> cpu_pixels;
  std::array<std::optional<afterhours::SpriteInk>, 5> inks;
  std::array<std::optional<afterhours::SpriteInk>, 5> readback;
  raylib::Texture2D gear{};
  bool loaded = false;
  size_t selected = 2; // trophy: its ink sits well inside the cell
  size_t role = 1;
  bool styled_neighbors = true;
  std::vector<std::string> roles{"Healer", "Warrior", "Mage", "Rogue"};

  ~SpriteTextureLab() override {
    if (gear.id != 0 && afterhours::graphics::is_window_ready())
      afterhours::unload_texture(gear);
  }

  void load() {
    if (loaded)
      return;
    loaded = true;
    atlas.load("icons.png");
    cpu_pixels = afterhours::load_image(
        afterhours::files::get_resource_path("atlases", "icons.png"));
    if (cpu_pixels) {
      for (size_t i = 0; i < inks.size(); ++i) {
        inks[i] = afterhours::sprite_ink(*cpu_pixels, artwork::icons_frames[i]);
        readback[i] = afterhours::sprite_ink(
            atlas.sprite(artwork::icons_frames[i]).texture,
            artwork::icons_frames[i]);
      }
    }
    const auto dir = afterhours::files::get_resource_path(
                         "kenney/kenney_game-icons/PNG/White/2x/", "")
                         .string();
    gear = afterhours::load_texture((dir + "gear.png").c_str());
  }

  // The stepper's labels, found the way a consumer inspecting it would.
  static void collect(afterhours::Entity &entity, const std::string &name,
                      std::vector<afterhours::Entity *> &out) {
    if (!entity.has<UIComponent>())
      return;
    for (const auto id : entity.get<UIComponent>().children) {
      auto child = UICollectionHolder::getEntityForID(id);
      if (!child)
        continue;
      if (child.asE().has<UIComponentDebug>() &&
          child.asE().get<UIComponentDebug>().name() == name)
        out.push_back(&child.asE());
      collect(child.asE(), name, out);
    }
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    load();
    auto frame = begin_screen(context, entity, theme_presets::neon_dark(),
                              ScreenOptions{.bg_name = "sprite_texture_bg",
                                            .centered_stage = true,
                                            .stage_width = 1144,
                                            .lab_defaults = true});
    const float s = frame.s;
    lab::header(frame, "Sprite ink and texture placement",
                "The cell isn't the mark. Measure it once, then ask for the "
                "size you want.",
                {.title_name = "sprite_texture_title"});

    lab::section(frame, {0, 140, 700, 368}, "Measured ink in icons.png",
                 {.name = "sprite_ink_panel"});
    const std::array<const char *, 5> names{"Gear", "Star", "Trophy", "Home",
                                            "Forward"};
    for (size_t i = 0; i < names.size(); ++i) {
      if (button(context, mk(frame.root.ent(), 100 + static_cast<int>(i)),
                 frame.layout(30 + static_cast<float>(i) * 128, 190, 116, 36)
                     .with_label(names[i])
                     .with_font("AtkinsonMock", pixels(17 * s))
                     .with_custom_background(i == selected
                                                 ? frame.theme.primary
                                                 : frame.theme.raised_surface())
                     .with_corner_radius(8 * s)
                     .with_debug_name(std::format("sprite_pick_{}", i))))
        selected = i;
    }
    const auto &ink = inks[selected];
    if (ink) {
      const auto spr = atlas.sprite(artwork::icons_frames[selected]);
      const RectangleType big{40, 242, 200, 200};
      div(context, mk(frame.root.ent(), 120),
          frame.layout(big.x, big.y, big.width, big.height)
              .with_custom_background(frame.theme.background)
              .with_ignore_pointer_events());
      sprite(context, mk(frame.root.ent(), 121), spr.texture, spr.source,
             frame.layout(big.x, big.y, big.width, big.height)
                 .with_ignore_pointer_events()
                 .with_debug_name("sprite_cell"));
      const RectangleType landed = ink->rendered_ink(big);
      const auto cell_line = frame.theme.control_border();
      const auto ink_line = afterhours::colors::lighten(frame.theme.accent, 0.5f);
      div(context, mk(frame.root.ent(), 122),
          frame.layout(big.x, big.y, big.width, big.height)
              .with_ignore_pointer_events()
              .with_on_draw_fg([landed, big, cell_line, ink_line,
                                s](RectangleType r) {
                const float k = r.width / big.width;
                afterhours::draw_rectangle_lines_ex(r, 2 * s, cell_line);
                afterhours::draw_rectangle_lines_ex(
                    {r.x + (landed.x - big.x) * k,
                     r.y + (landed.y - big.y) * k, landed.width * k,
                     landed.height * k},
                    2 * s, ink_line);
              }));
      // The friction-log question, three times: this much ink, centred.
      const std::array<float, 3> heights{24, 48, 96};
      const std::array<float, 3> centers{320, 430, 570};
      div(context, mk(frame.root.ent(), 130),
          frame.layout(260, 242, 420, 200)
              .with_ignore_pointer_events()
              .with_on_draw_fg([centers, cell_line, s](RectangleType r) {
                const float k = r.width / 420.f;
                for (const float cx : centers) {
                  const float x = r.x + (cx - 260) * k;
                  const float y = r.y + 98 * k;
                  afterhours::draw_line_ex({x - 44 * s, y}, {x + 44 * s, y},
                                           1 * s, cell_line);
                  afterhours::draw_line_ex({x, y - 64 * s}, {x, y + 64 * s},
                                           1 * s, cell_line);
                }
              }));
      for (size_t i = 0; i < heights.size(); ++i) {
        const RectangleType dest =
            ink->dest_for_ink_height(heights[i], {centers[i], 340});
        sprite(context, mk(frame.root.ent(), 140 + static_cast<int>(i)),
               spr.texture, spr.source,
               frame.layout(dest.x, dest.y, dest.width, dest.height)
                   .with_ignore_pointer_events()
                   .with_debug_name(std::format("sprite_asked_{}", i)));
        frame.text(std::format("{:.0f}px ink", heights[i]), centers[i] - 50,
                   412, 100, 24, 16,
                   {.muted = true,
                    .alignment = TextAlignment::Center,
                    .key = 160 + static_cast<int>(i)});
      }
      const bool same =
          readback[selected] &&
          readback[selected]->ink.x == ink->ink.x &&
          readback[selected]->ink.y == ink->ink.y &&
          readback[selected]->ink.width == ink->ink.width &&
          readback[selected]->ink.height == ink->ink.height;
      const bool gutter_empty =
          cpu_pixels && !afterhours::ink_bounds(
                        *cpu_pixels, RectangleType{102, 2, 2, 100});
      frame.text(std::format("{} ink: {:.0f},{:.0f} {:.0f}x{:.0f} inside "
                             "its 100x100 cell",
                             names[selected], ink->ink.x - ink->source.x,
                             ink->ink.y - ink->source.y, ink->ink.width,
                             ink->ink.height),
                 30, 452, 640, 26, 18, {.name = "sprite_ink_readout"});
      frame.text(std::format("Texture readback: {}. Empty gutter: {}.",
                             readback[selected]
                                 ? (same ? "the same rect" : "a different rect")
                                 : "unavailable here",
                             gutter_empty ? "no ink, as it should be" : "ink?!"),
                 30, 480, 640, 24, 16,
                 {.name = "sprite_ink_note", .muted = true});
    }

    lab::section(frame, {724, 140, 420, 368}, "Textures inside their box",
                 {.name = "texture_align_panel"});
    using Align = afterhours::texture_manager::HasTexture::Alignment;
    const std::array<std::pair<Align, const char *>, 4> aligns{{
        {Align::InnerLeft, "InnerLeft"},
        {Align::Center, "Center"},
        {Align::InnerRight, "InnerRight"},
        {Align::Left, "Left (beside the box)"},
    }};
    for (size_t i = 0; i < aligns.size(); ++i) {
      const float y = 190 + static_cast<float>(i) * 78;
      // position_texture is the one the renderer uses; the caption is its
      // answer for a 48px texture in this 260px box, not a number I typed.
      const auto placed = position_texture(
          gear, {48, 48}, {0, 0, 260, 48}, aligns[i].first);
      frame.text(std::format("{} - texture ends at {:.0f}px",
                             aligns[i].second, placed.x),
                 748, y, 380, 24, 17,
                 {.name = std::format("texture_align_note_{}", i),
                  .key = 220 + static_cast<int>(i)});
      image(context, mk(frame.root.ent(), 200 + static_cast<int>(i)),
            frame.layout(830, y + 26, 260, 48)
                .with_custom_background(frame.theme.background)
                .with_border(frame.theme.control_border(), 1.f)
                .with_texture(gear, aligns[i].first)
                .with_ignore_pointer_events()
                .with_debug_name(std::format("texture_align_{}", i)));
    }

    lab::section(frame, {0, 524, 1144, 176}, "Stepper neighbors",
                 {.name = "stepper_neighbor_panel"});
    frame.text("The values beside the current one can be smaller, tinted "
               "and faded. The current value doesn't move.",
               30, 578, 360, 54, 17, {.muted = true});
    const StepperNeighborStyle style =
        styled_neighbors
            ? StepperNeighborStyle{
                  .text_color = afterhours::colors::lighten(frame.theme.accent,
                                                             0.75f),
                  .font_size = pixels(15 * s),
                  .opacity = 0.55f}
            : StepperNeighborStyle{};
    auto step = stepper(context, mk(frame.root.ent(), 300), roles, role,
                        frame.layout(430, 578, 400, 60)
                            .with_font("AtkinsonMock", pixels(24 * s))
                            .with_custom_background(frame.theme.raised_surface())
                            .with_corner_radius(10 * s)
                            .with_debug_name("role_stepper"),
                        3, style);
    if (frame.button(styled_neighbors ? "Plain neighbors" : "Styled neighbors",
                     880, 588, 210,
                     {.name = "stepper_style_toggle", .height = 40}))
      styled_neighbors = !styled_neighbors;
    std::vector<afterhours::Entity *> neighbors;
    std::vector<afterhours::Entity *> current;
    collect(step.ent(), "stepper_neighbor", neighbors);
    collect(step.ent(), "stepper_value", current);
    if (!neighbors.empty() && !current.empty()) {
      const float neighbor_opacity =
          neighbors[0]->has<HasOpacity>()
              ? neighbors[0]->get<HasOpacity>().value
              : 1.f;
      frame.text(std::format("Neighbor {:.0f}px at {:.2f} opacity, current "
                             "{:.0f}px. Role: {}",
                             neighbors[0]->get<UIComponent>().font_size.value / s,
                             neighbor_opacity,
                             current[0]->get<UIComponent>().font_size.value / s,
                             roles[role]),
                 430, 652, 560, 26, 17,
                 {.name = "stepper_readout", .muted = true});
    }
  }
};

REGISTER_EXAMPLE_SCREEN(sprite_texture_lab, "Component Galleries",
                        "measured sprite ink in WM's own icon atlas, inner "
                        "texture alignment, and styled stepper neighbors",
                        SpriteTextureLab)
