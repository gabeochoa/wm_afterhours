#pragma once

#include "../../external.h"
#include "../../input_mapping.h"
#include "../ExampleScreenRegistry.h"
#include <afterhours/ah.h>
#include <afterhours/src/plugins/files.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

struct EmpireTycoonScreen : ScreenSystem<UIContext<InputAction>> {
  int64_t cash = 1250980;
  size_t selected_tab = 0;
  size_t selected_project = 0;
  bool milestone_rewarded = false;
  float happiness_pct = 0.85f;
  float resources_pct = 0.60f;
  float milestone_pct = 0.65f;
  bool texture_loaded = false;
  bool new_project_started = false;
  raylib::Texture2D park_texture{};
  std::array<raylib::Texture2D, 9> icons{};
  std::string chat_status = "GlobalChat: New area unlocked!";

  struct Production {
    std::string name;
    int rate;
  };

  struct Project {
    std::string name;
    int progress;
    std::string note;
  };

  std::vector<Production> production = {
      {"Toys", 5200}, {"Snacks", 3800}, {"Gadgets", 3100}};
  std::vector<Project> projects = {
      {"New Rollercoaster", 80, "Expand the fun"},
      {"Expand", 35, "More room to grow"},
      {"Develop Robot Mascot", 10, "3,100/min"},
  };

  const afterhours::Color white{255, 253, 244, 255};
  const afterhours::Color ink{49, 69, 97, 255};
  const afterhours::Color stroke{48, 72, 103, 255};
  const afterhours::Color panel_blue{105, 196, 237, 255};
  const afterhours::Color panel_edge{52, 83, 116, 255};
  const afterhours::Color card_bg{244, 252, 255, 255};
  const afterhours::Color yellow{255, 220, 78, 255};
  const afterhours::Color yellow_dark{244, 166, 46, 255};
  const afterhours::Color green{118, 179, 211, 255};
  const afterhours::Color card_edge{116, 164, 191, 255};
  const afterhours::Color selected_edge{244, 196, 62, 255};

  std::array<std::string, 5> tabs = {"Rides", "Food Stalls", "Upgrades",
                                     "Blueprint", "Finance"};
  std::array<std::string, 3> tools = {"Shop", "Settings", "Leaderboard"};

  void load_texture_if_needed() {
    if (texture_loaded)
      return;
    texture_loaded = true;
    park_texture = afterhours::load_texture(
        afterhours::files::get_resource_path("images", "empire_tycoon/park.png")
            .string()
            .c_str());
    const std::array<const char *, 9> names{
        "coin_star", "rides",    "food",        "upgrades", "finance",
        "shop",      "settings", "leaderboard", "arrow"};
    for (size_t i = 0; i < names.size(); ++i) {
      icons[i] = afterhours::load_texture(
          afterhours::files::get_resource_path(
              "images", std::string("empire_tycoon/") + names[i] + ".png")
              .string()
              .c_str());
      afterhours::set_texture_filter(icons[i], raylib::TEXTURE_FILTER_BILINEAR);
    }
  }

  static void paint(raylib::Texture2D texture, RectangleType r) {
    if (texture.id == 0)
      return;
    afterhours::draw_texture_pro(texture,
                           {0, 0, static_cast<float>(texture.width),
                            static_cast<float>(texture.height)},
                           r, {0, 0}, 0, raylib::WHITE);
  }

  ComponentConfig box(float scale, float x, float y, float w, float h) const {
    return ComponentConfig{}
        .with_size({pixels(w * scale), pixels(h * scale)})
        .with_absolute_position(x * scale, y * scale)
        .with_background(Theme::Usage::None);
  }

  std::string format_money(int64_t amt) const {
    std::string s = std::to_string(amt);
    std::string result;
    int count = 0;
    for (int i = static_cast<int>(s.size()) - 1; i >= 0; --i) {
      if (count > 0 && count % 3 == 0)
        result = "," + result;
      result = s[static_cast<size_t>(i)] + result;
      ++count;
    }
    return "$" + result;
  }

  static std::string format_rate(int rate) {
    std::string s = std::to_string(rate);
    std::string result;
    int count = 0;
    for (int i = static_cast<int>(s.size()) - 1; i >= 0; --i) {
      if (count > 0 && count % 3 == 0)
        result = "," + result;
      result = s[static_cast<size_t>(i)] + result;
      ++count;
    }
    return result;
  }

  static void draw_coin(RectangleType r) {
    const float cx = r.x + r.width * .5f;
    const float cy = r.y + r.height * .5f;
    afterhours::draw_circle(static_cast<int>(cx), static_cast<int>(cy),
                            r.width * .48f,
                            afterhours::Color{171, 116, 44, 255});
    afterhours::draw_circle(static_cast<int>(cx), static_cast<int>(cy),
                            r.width * .41f,
                            afterhours::Color{255, 206, 86, 255});
  }

  // The Blueprint tab has no icon in the atlas, so it gets a drawn one: a
  // tilted sheet with grid lines and a simple coaster outline, white on
  // blueprint blue. Points rotate around the sheet's centre together.
  static void draw_blueprint(RectangleType r, float scale) {
    const float cx = r.x + r.width / 2;
    const float cy = r.y + r.height / 2;
    const float a = -8.f * 3.14159f / 180.f;
    const auto p = [&](float x, float y) {
      return Vector2Type{
          cx + (x * std::cos(a) - y * std::sin(a)) * scale,
          cy + (x * std::sin(a) + y * std::cos(a)) * scale};
    };
    afterhours::draw_rectangle_pro({cx, cy, 50 * scale, 38 * scale},
                                   {25 * scale, 19 * scale}, -8.f,
                                   {120, 170, 215, 255});
    const afterhours::Color line{235, 248, 255, 255};
    const afterhours::Color faint{205, 232, 250, 170};
    for (int i = -2; i <= 2; ++i) {
      afterhours::draw_line_ex(p(static_cast<float>(i) * 10, -19),
                               p(static_cast<float>(i) * 10, 19), 1 * scale,
                               faint);
      afterhours::draw_line_ex(p(-25, static_cast<float>(i) * 8),
                               p(25, static_cast<float>(i) * 8), 1 * scale,
                               faint);
    }
    // Coaster hills and their supports.
    const std::array<Vector2Type, 7> ride{p(-20, 8), p(-13, -8), p(-6, 4),
                                          p(1, -12), p(8, 2),  p(14, -5),
                                          p(20, 8)};
    for (size_t i = 0; i + 1 < ride.size(); ++i)
      afterhours::draw_line_ex(ride[i], ride[i + 1], 2.2f * scale, line);
    for (const float x : {-13.f, 1.f, 14.f})
      afterhours::draw_line_ex(p(x, x == 1.f ? -12.f : -6.f), p(x, 12),
                               1.6f * scale, line);
    afterhours::draw_line_ex(p(-21, 12), p(21, 12), 1.6f * scale, line);
    const std::array<Vector2Type, 4> sheet{p(-25, -19), p(25, -19), p(25, 19),
                                           p(-25, 19)};
    for (size_t i = 0; i < sheet.size(); ++i)
      afterhours::draw_line_ex(sheet[i], sheet[(i + 1) % sheet.size()],
                               2 * scale, {64, 104, 140, 255});
  }

  static void draw_gauge(RectangleType r, float pct, afterhours::Color fill, bool resource) {
    const float cx = r.x + r.width * .5f;
    const float cy = r.y + r.height * .93f;
    const float radius = r.width * .44f;
    afterhours::draw_circle_sector({cx, cy}, radius, 180.f, 360.f, 48,
                                   afterhours::Color{74, 118, 143, 255});
    afterhours::draw_circle_sector({cx, cy}, radius, 180.f, 180.f + 180.f * pct,
                                   48, fill);
    afterhours::draw_circle_sector_lines({cx, cy}, radius, 180.f, 360.f, 48,
                                         afterhours::Color{52, 77, 112, 255});
    afterhours::draw_circle_sector({cx, cy}, radius * .86f, 180.f, 360.f, 48,
                                   afterhours::Color{140, 189, 216, 255});
    float face = radius * .27f;
    float fy = cy - face;
    afterhours::draw_circle(static_cast<int>(cx), static_cast<int>(fy), face,
                            fill);
    afterhours::draw_circle_lines(static_cast<int>(cx), static_cast<int>(fy),
                                  face, afterhours::Color{52, 77, 112, 255});
    const afterhours::Color symbol{42, 66, 83, 255};
    if (resource) {
      for (int tooth = 0; tooth < 8; ++tooth) {
        const float angle = static_cast<float>(tooth) * 45.f;
        afterhours::draw_rectangle_pro({cx, fy, face * .43f, face * 1.45f},
                                 {face * .215f, face * 1.1f}, angle, symbol);
      }
      afterhours::draw_circle(static_cast<int>(cx), static_cast<int>(fy), face * .72f, symbol);
      afterhours::draw_circle(static_cast<int>(cx), static_cast<int>(fy), face * .32f, fill);
    } else {
      afterhours::draw_circle(static_cast<int>(cx - face * .35f),
                              static_cast<int>(fy - face * .2f), face * .09f, symbol);
      afterhours::draw_circle(static_cast<int>(cx + face * .35f),
                              static_cast<int>(fy - face * .2f), face * .09f, symbol);
      for (int part = 0; part < 12; ++part) {
        const float a = (30.f + part * 10.f) * 3.14159f / 180.f;
        const float b = a + 10.f * 3.14159f / 180.f;
        afterhours::draw_line_ex({cx + std::cos(a) * face * .55f, fy + std::sin(a) * face * .55f},
                                 {cx + std::cos(b) * face * .55f, fy + std::sin(b) * face * .55f},
                                 std::max(1.f, face * .1f), symbol);
      }
    }
    for (int i = 0; i <= 8; ++i) {
      const float a =
          (180.f + 180.f * static_cast<float>(i) / 8.f) * 3.14159f / 180.f;
      const float x1 = cx + std::cos(a) * radius * .82f;
      const float y1 = cy + std::sin(a) * radius * .82f;
      const float x2 = cx + std::cos(a) * radius;
      const float y2 = cy + std::sin(a) * radius;
      afterhours::draw_line_ex({x1, y1}, {x2, y2}, 2.f,
                               afterhours::Color{52, 77, 112, 185});
    }
  }

  static void outline(RectangleType r, float radius, float thickness,
                      afterhours::Color color) {
    afterhours::draw_rectangle_rounded_lines_ex(
        r, 2.f * radius / std::min(r.width, r.height), 16, thickness, color);
  }

  static void draw_panel(RectangleType r) {
    afterhours::draw_rectangle_rounded(r, .23f, 16,
                                       afterhours::Color{104, 197, 238, 255},
                                       std::bitset<4>().set());
    afterhours::draw_rectangle_rounded_lines_ex(
        r, .23f, 16, 3.f, afterhours::Color{52, 83, 116, 255});
    afterhours::draw_rectangle_rounded_lines_ex(
        {r.x + 7.f, r.y + 7.f, r.width - 14.f, r.height - 14.f}, .20f, 16, 3.f,
        afterhours::Color{200, 245, 255, 220});
  }

  void speed_up() {
    cash += 25000;
    happiness_pct = std::min(1.0f, happiness_pct + 0.02f);
    resources_pct = std::min(1.0f, resources_pct + 0.04f);
    milestone_pct = static_cast<float>(std::min(100, static_cast<int>(std::lround(milestone_pct * 100)) + 5)) / 100.f;
    for (auto &item : production)
      item.rate += 400;
    for (auto &project : projects)
      project.progress = std::min(100, project.progress + 5);
    chat_status = "Production boosted!";
    if (!milestone_rewarded && milestone_pct >= 1.f) {
      milestone_rewarded = true;
      cash += 50000;
      chat_status = "Milestone complete! +$50,000 reward";
    }
  }

  void prioritize() {
    if (projects.empty() || cash < 5000) return;
    auto &project = projects[selected_project];
    if (project.progress >= 100) return;
    project.progress = std::min(100, project.progress + 10);
    cash -= 5000;
    chat_status = project.name + " prioritized";
  }

  void new_project() {
    if (cash < 12000) return;
    if (new_project_started && projects.back().progress >= 100) return;
    cash -= 12000;
    if (!new_project_started) {
      new_project_started = true;
      projects.back() = {"Sky Garden", 5, "A garden in the sky"};
      chat_status = "New project started";
    } else {
      projects.back().progress = std::min(100, projects.back().progress + 5);
      chat_status = "Sky Garden expanded";
    }
    selected_project = projects.size() - 1;
  }

  void select_tab(size_t index) {
    selected_tab = index % tabs.size();
    chat_status = tabs[selected_tab] + " department selected";
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    UIStylingDefaults::get().default_font_name = "FredokaMockBold";
    load_texture_if_needed();
    const float screen_w =
        context.screen_width > 0.f
            ? context.screen_width
            : static_cast<float>(Settings::get().get_screen_width());
    const float screen_h =
        context.screen_height > 0.f
            ? context.screen_height
            : static_cast<float>(Settings::get().get_screen_height());
    // Square stage: the square ref (1024x1024) fits a centered 720x720
    // stage; park art shows in the side margins on wide windows.
    const float scale = std::min(screen_w / 720.f, screen_h / 720.f);

    if (context.pressed(InputAction::WidgetDown))
      select_tab(selected_tab + 1);
    if (context.pressed(InputAction::WidgetUp))
      select_tab(selected_tab + tabs.size() - 1);

    Theme theme;
    theme.font = ink;
    theme.darkfont = white;
    theme.font_muted = afterhours::Color{82, 115, 135, 255};
    theme.background = afterhours::Color{185, 226, 242, 255};
    theme.surface = card_bg;
    theme.primary = panel_blue;
    theme.secondary = panel_edge;
    theme.accent = yellow;
    theme.roundness = .14f;
    theme.segments = 14;
    context.set_theme(theme);
    context.scaling_mode = ScalingMode::Proportional;

    auto root =
        div(context, mk(entity, 0),
            ComponentConfig{}.with_size({pixels(screen_w), pixels(screen_h)}).with_corner_radius(0)
                .with_on_draw_bg([texture = park_texture](RectangleType r) {
                  afterhours::draw_rectangle(
                      r, afterhours::Color{185, 226, 242, 255});
                  paint(texture, r);
                })
                .with_debug_name("empire_root"));

    auto content = div(context, mk(root.ent()), ComponentConfig{}
        .with_size({pixels(720 * scale), pixels(720 * scale)})
        .with_absolute_position((screen_w - 720 * scale) / 2, (screen_h - 720 * scale) / 2)
        .with_background(Theme::Usage::None).with_corner_radius(0));

    auto icon = [&](int id, size_t index, float x, float y, float w, float h) {
      const auto texture = icons[index];
      sprite(context, mk(content.ent(), id), texture,
             {0, 0, (float)texture.width, (float)texture.height},
             box(scale, x, y, w, h).with_ignore_pointer_events());
    };

    auto dream = div(context, mk(content.ent()),
        box(scale, 12, 8, 300, 84)
            .with_label("DREAM")
            .with_font("FredokaMockBold", pixels(74.f * scale))
            .with_custom_text_color(white)
            .with_text_stroke(stroke, 3.5f * scale)
            .with_text_shadow(afterhours::Color{101, 185, 229, 255}, 0.f,
                              6.f * scale)
            .with_letter_spacing(-2.f * scale)
            .with_debug_name("empire_title_dream"));
    dream.ent().addComponentIfMissing<HasUIModifiers>().rotation = -3.f;
    auto incorporated = div(context, mk(content.ent()),
        box(scale, 12, 88, 330, 50)
            .with_label("INCORPORATED")
            .with_font("FredokaMockBold", pixels(40.f * scale))
            .with_custom_text_color(white)
            .with_text_stroke(stroke, 3.f * scale)
            .with_text_shadow(afterhours::Color{101, 185, 229, 255}, 0.f,
                              5.f * scale)
            .with_letter_spacing(-1.5f * scale)
            .with_debug_name("empire_title_incorporated"));
    incorporated.ent().addComponentIfMissing<HasUIModifiers>().rotation = -3.f;

    div(context, mk(content.ent()),
        box(scale, 382, 18, 322, 72)
            .with_custom_background(afterhours::Color{128, 211, 246, 245})
            .with_border(stroke, 3.f)
            .with_corner_radius(36.f * scale)
            .with_on_draw_fg([=, this](RectangleType r) {
              outline({r.x + 5 * scale, r.y + 5 * scale, r.width - 10 * scale,
                       r.height - 10 * scale},
                      31.f * scale, 3.f * scale, {183, 236, 255, 255});
              outline(r, 36.f * scale, 3.f * scale, stroke);
            })
            .with_debug_name("empire_cash_pill"));
    div(context, mk(content.ent()),
        box(scale, 388, 23, 62, 62)
            .with_on_draw_fg([](RectangleType r) { draw_coin(r); })
            .with_ignore_pointer_events()
            .with_debug_name("empire_coin"));
    // The coin_star icon the loader always fetched and nothing drew.
    icon(700, 0, 397, 32, 44, 44);

    div(context, mk(content.ent()),
        box(scale, 456, 30, 240, 50)
            .with_label(format_money(cash))
            .with_font("FredokaMockBold", pixels(40.f * scale))
            .with_custom_text_color(white)
            .with_text_stroke(stroke, 2.f * scale)
            .with_alignment(TextAlignment::Center)
            .with_letter_spacing(-1.f * scale)
            .with_debug_name("empire_cash"));

    struct Gauge {
      const char *label;
      float pct;
      afterhours::Color fill;
      float x;
    };
    std::array<Gauge, 2> gauges = {
        {{"Happiness", happiness_pct, afterhours::Color{164, 217, 110, 255},
          414.f},
         {"Resources", resources_pct, afterhours::Color{117, 210, 238, 255},
          566.f}}};
    for (size_t i = 0; i < gauges.size(); ++i) {
      const auto &g = gauges[i];
      div(context, mk(content.ent(), 30 + static_cast<int>(i) * 10),
          box(scale, g.x, 98, 128, 54)
              .with_on_draw_fg([pct = g.pct, fill = g.fill, resource = i == 1](RectangleType r) {
                draw_gauge(r, pct, fill, resource);
              })
              .with_ignore_pointer_events()
              .with_debug_name("empire_gauge_" + std::to_string(i)));
      div(context, mk(content.ent(), 31 + static_cast<int>(i) * 10),
          box(scale, g.x - 16, 154, 160, 28)
              .with_label(g.label + std::string(" ") +
                          std::to_string(static_cast<int>(std::lround(g.pct * 100.f))) + "%")
              .with_custom_background(afterhours::Color{184, 241, 255, 230})
              .with_border(stroke, 2.f)
              .with_corner_radius(13.f * scale)
              .with_font("FredokaMockBold", pixels(17.f * scale))
              .with_custom_text_color(ink)
              .with_alignment(TextAlignment::Center)
              .with_debug_name("empire_gauge_label_" + std::to_string(i)));
      for (int endpoint = 0; endpoint < 2; ++endpoint)
        div(context, mk(content.ent(), 32 + static_cast<int>(i) * 10 + endpoint),
            box(scale, g.x - 6 + endpoint * 108.f, 136, 26, 18)
                .with_label(endpoint == 0 ? "0" : "100").with_font("FredokaMockBold", pixels(13 * scale))
                .with_custom_text_color(ink).with_alignment(TextAlignment::Center).with_ignore_pointer_events());
    }

    div(context, mk(content.ent()),
        box(scale, 16, 192, 104, 380)
            .with_custom_background(afterhours::Color{191, 238, 255, 245})
            .with_border(stroke, 3.f)
            .with_corner_radius(20.f * scale)
            .with_on_draw_fg([=, this](RectangleType r) {
              outline(r, 20.f * scale, 3.f * scale, stroke);
            })
            .with_debug_name("empire_tabs_panel"));

    const std::array<afterhours::Color, 5> tab_colors = {{{114, 201, 237, 255},
                                                          {161, 216, 91, 255},
                                                          {233, 151, 194, 255},
                                                          {159, 213, 243, 255},
                                                          {255, 195, 85, 255}}};
    const std::array<int, 5> tab_icons = {1, 2, 3, -1, 4};
    for (size_t i = 0; i < tabs.size(); ++i) {
      const float y = 202.f + static_cast<float>(i) * 72.f;
      const bool active = i == selected_tab;
      if (button(context, mk(content.ent(), 100 + static_cast<int>(i)),
                 box(scale, 24, y, 88, 64)
                     .with_label("")
                     .with_custom_background(tab_colors[i])
                     .with_border(active ? afterhours::Color{255, 248, 181, 255}
                                         : afterhours::Color{72, 107, 131, 255},
                                  active ? 4.f : 2.f)
                     .with_corner_radius(4.f * scale)
                     .with_font("FredokaMockBold", pixels(15.f * scale))
                     .with_custom_text_color(ink)
                     .with_alignment(TextAlignment::Center)
                     .with_on_draw_fg([=, this](RectangleType r) {
                       outline(r, 4.f * scale, 2.f * scale, stroke);
                       if (active) outline({r.x + 5 * scale, r.y + 5 * scale, r.width - 10 * scale, r.height - 10 * scale},
                                           4 * scale, 3 * scale, {255, 253, 220, 255});
                     })
                     .with_debug_name("empire_tab_" + std::to_string(i)))) {
        select_tab(i);
      }

      if (tab_icons[i] >= 0)
        icon(710 + static_cast<int>(i), static_cast<size_t>(tab_icons[i]), 40, y + 3, 56, 38);
      else
        div(context, mk(content.ent(), 710 + static_cast<int>(i)),
            box(scale, 36, y + 2, 64, 40)
                .with_on_draw_fg([scale](RectangleType r) {
                  draw_blueprint(r, scale);
                })
                .with_ignore_pointer_events()
                .with_debug_name("empire_blueprint_icon"));
      // The label box runs the rail's full width: "Food Stalls" at 16px is
      // wider than the tile under it.
      div(context, mk(content.ent(), 720 + static_cast<int>(i)),
          box(scale, 16, y + 42, 104, 20)
              .with_label(tabs[i])
              .with_font("FredokaMockBold", pixels(16.f * scale))
              .with_custom_text_color(white)
              .with_text_stroke(stroke, 1.6f * scale)
              .with_ignore_pointer_events()
              .with_alignment(TextAlignment::Center));
      if (i == 2) {
        div(context, mk(content.ent(), 130),
            box(scale, 98, y + 2, 24, 24)
                .with_label("!")
                .with_custom_background(afterhours::Color{242, 108, 105, 255})
                .with_border(afterhours::Color{118, 62, 64, 255}, 2.f)
                .with_corner_radius(12.f * scale)
                .with_font("FredokaMockBold", pixels(20.f * scale))
                .with_custom_text_color(white)
                .with_alignment(TextAlignment::Center)
                .with_debug_name("empire_upgrade_badge"));
      }
    }

    // The dashboard now holds its actions, as the mock and the original
    // both do, instead of ending in empty blue with buttons below it.
    div(context, mk(content.ent()),
        box(scale, 134, 192, 570, 380)
            .with_on_draw_bg([](RectangleType r) { draw_panel(r); })
            .with_debug_name("empire_dashboard"));

    auto heading = [&](int id, float x, const char *label) {
      div(context, mk(content.ent(), id),
          box(scale, x, 208, 280, 34)
              .with_label(label)
              .with_font("FredokaMockBold", pixels(26.f * scale))
              .with_custom_text_color(white)
              .with_text_stroke(stroke, 1.8f * scale)
              .with_alignment(TextAlignment::Center));
    };
    heading(210, 141, "Production Overview");
    heading(211, 417, "Current Projects");

    div(context, mk(content.ent()),
        box(scale, 150, 248, 262, 204)
            .with_custom_background(card_bg)
            .with_border(afterhours::Color{93, 153, 184, 255}, 2.f)
            .with_corner_radius(14.f * scale)
            .with_on_draw_fg([=, this](RectangleType r) {
              outline(r, 14.f * scale, 2.f * scale, panel_edge);
            })
            .with_debug_name("empire_production_list"));
    for (size_t i = 0; i < production.size(); ++i) {
      const float y = 262.f + static_cast<float>(i) * 48.f;
      div(context, mk(content.ent(), 220 + static_cast<int>(i) * 3),
          box(scale, 167, y + 44, 228, 2)
              .with_custom_background(afterhours::Color{220, 238, 245, 255})
              .with_ignore_pointer_events());
      div(context, mk(content.ent(), 221 + static_cast<int>(i) * 3),
          box(scale, 167, y, 204, 40)
              .with_label(production[i].name + ": " +
                          format_rate(production[i].rate) + "/min")
              .with_font("FredokaMockBold", pixels(20.f * scale))
              .with_custom_text_color(ink)
              .with_alignment(TextAlignment::Left)
              .with_ignore_pointer_events()
              .with_debug_name("empire_prod_" + std::to_string(i)));
      icon(223 + static_cast<int>(i) * 3, 8, 372, y + 7, 26, 26);
    }
    div(context, mk(content.ent(), 240),
        box(scale, 160, 414, 242, 24)
            .with_label("All systems running smoothly")
            .with_font("FredokaMockBold", pixels(13.f * scale))
            .with_custom_text_color(afterhours::Color{121, 147, 156, 255})
            .with_alignment(TextAlignment::Center)
            .with_ignore_pointer_events());

    div(context, mk(content.ent(), 250),
        box(scale, 426, 248, 262, 204)
            .with_custom_background(card_bg)
            .with_border(afterhours::Color{93, 153, 184, 255}, 2.f)
            .with_corner_radius(14.f * scale)
            .with_on_draw_fg([=, this](RectangleType r) {
              outline(r, 14.f * scale, 2.f * scale, panel_edge);
            })
            .with_debug_name("empire_project_list"));
    // Articles, not rows: a header strip carrying the one title label the
    // tests need, a thin progress bar under it, then a quiet note.
    // Selection is a gold border rather than a ">" in the text.
    for (size_t i = 0; i < projects.size(); ++i) {
      const auto &p = projects[i];
      const float y = 254.f + static_cast<float>(i) * 68.f;
      const bool selected = i == selected_project;
      if (button(context, mk(content.ent(), 260 + static_cast<int>(i) * 6),
          box(scale, 436, y, 242, 60)
              .with_corner_radius(11.f * scale)
              .with_custom_background(card_bg)
              .with_on_draw_fg([scale, selected, progress = p.progress,
                                edge = card_edge,
                                gold = selected_edge](RectangleType r) {
                afterhours::draw_rectangle_rounded(
                    {r.x, r.y, r.width, 26 * scale}, .42f, 12,
                    {162, 223, 247, 255}, RoundedCorners().all_round());
                afterhours::draw_rectangle(
                    {r.x, r.y + 15 * scale, r.width, 11 * scale},
                    {162, 223, 247, 255});
                afterhours::draw_rectangle(
                    {r.x, r.y + 26 * scale, r.width, 5 * scale},
                    {219, 241, 250, 255});
                afterhours::draw_rectangle(
                    {r.x, r.y + 26 * scale,
                     r.width * static_cast<float>(progress) / 100.f,
                     5 * scale},
                    {116, 179, 211, 255});
                outline(r, 11.f * scale, selected ? 3.f * scale : 1.5f * scale,
                        selected ? gold : edge);
              })
              .with_debug_name("empire_project_" + std::to_string(i)))) {
        selected_project = i;
        chat_status = p.name + " selected";
      }
      div(context, mk(content.ent(), 261 + static_cast<int>(i) * 6),
          box(scale, 444, y + 1, 230, 24)
              .with_label(p.name + " - " + std::to_string(p.progress) + "%")
              .with_ignore_pointer_events()
              .with_font("FredokaMockBold", pixels(16.f * scale))
              .with_letter_spacing(-.4f * scale)
              .with_custom_text_color(white)
              .with_text_stroke(stroke, 1.2f * scale)
              .with_debug_name("empire_project_title_" + std::to_string(i)));
      div(context, mk(content.ent(), 262 + static_cast<int>(i) * 6),
          box(scale, 446, y + 36, 180, 20)
              .with_label(p.note)
              .with_ignore_pointer_events()
              .with_font("FredokaMockBold", pixels(15.f * scale))
              .with_custom_text_color(ink));
      icon(263 + static_cast<int>(i) * 6, 8, 646, y + 35, 22, 22);
    }

    const std::array<std::string, 3> actions{"Speed Up", "Prioritize", "New Project"};
    for (size_t i = 0; i < actions.size(); ++i) {
      const float x = 150.f + static_cast<float>(i) * 183.f;
      if (button(context, mk(content.ent(), 300 + static_cast<int>(i)),
                 box(scale, x, 472, 172, 72)
                     .with_label(actions[i])
                     .with_tooltip(i == 0 ? "Free boost: +$25,000; +400 items/min per line; +5% work per project; +2 happiness; +4 resources; +5 park development."
                                          : i == 1 ? "Spend $5,000 to add 10 percentage points of work to the selected project."
                                                   : "Spend $12,000 to start Sky Garden, or add 5 percentage points after it has started.")
                     .with_custom_background(yellow)
                     .with_disabled((i == 1 && (cash < 5000 || projects[selected_project].progress >= 100)) ||
                                    (i == 2 && (cash < 12000 || (new_project_started && projects.back().progress >= 100))))
                     .with_border(afterhours::Color{70, 89, 112, 255}, 3.f)
                     .with_corner_radius(15.f * scale)
                     .with_font("FredokaMockBold", pixels(26.f * scale))
                     .with_custom_text_color(white)
                     .with_text_stroke(stroke, 1.8f * scale)
                     .with_alignment(TextAlignment::Center)
                     .with_on_draw_fg([=, this](RectangleType r) {
                       // The mock's yellow gradient in the space the label
                       // leaves: a pale top, a deeper lower half at the
                       // edges, and the orange under-edge. Foreground bands
                       // stay clear of the centred text.
                       afterhours::draw_rectangle_rounded(
                           {r.x + 4 * scale, r.y + 4 * scale,
                            r.width - 8 * scale, 16 * scale},
                           .7f, 12, {255, 235, 134, 255},
                           RoundedCorners().all_round());
                       afterhours::draw_rectangle_rounded(
                           {r.x + 4 * scale, r.y + r.height - 18 * scale,
                            r.width - 8 * scale, 10 * scale},
                           .8f, 12, {255, 194, 64, 255},
                           RoundedCorners().all_round());
                       afterhours::draw_rectangle_rounded(
                           {r.x + 6 * scale, r.y + r.height - 9 * scale,
                            r.width - 12 * scale, 6 * scale},
                           1.f, 12, yellow_dark, RoundedCorners().all_round());
                       outline(r, 15.f * scale, 3.f * scale, stroke);
                     })
                     .with_debug_name("empire_action_" + std::to_string(i)))) {
        if (i == 0)
          speed_up();
        else if (i == 1)
          prioritize();
        else
          new_project();
      }
    }

    // A bordered speech bubble with the mock's little tail, its two lines
    // at a 28px pitch instead of drifting 52px apart.
    div(context, mk(content.ent(), 400), box(scale, 16, 592, 256, 80)
        .with_custom_background(card_bg).with_corner_radius(16 * scale)
        .with_on_draw_fg([=, this](RectangleType r) {
          afterhours::draw_rectangle_pro(
              {r.x + 2 * scale, r.y + 40 * scale, 18 * scale, 18 * scale},
              {9 * scale, 9 * scale}, 45.f, card_bg);
          afterhours::draw_line_ex({r.x - 9 * scale, r.y + 40 * scale},
                                   {r.x + 2 * scale, r.y + 29 * scale},
                                   2 * scale, {68, 84, 113, 255});
          afterhours::draw_line_ex({r.x - 9 * scale, r.y + 40 * scale},
                                   {r.x + 2 * scale, r.y + 51 * scale},
                                   2 * scale, {68, 84, 113, 255});
          outline(r, 16.f * scale, 2.f * scale, {68, 84, 113, 255});
        })
        .with_debug_name("empire_chat"));
    div(context, mk(content.ent(), 401), box(scale, 32, 606, 228, 24)
        .with_label(chat_status).with_font("ArchivoMockBold", pixels(15 * scale))
        .with_custom_text_color(ink).with_text_overflow(TextOverflow::Ellipsis)
        .with_ignore_pointer_events().with_debug_name("empire_chat_status"));
    div(context, mk(content.ent(), 402), box(scale, 32, 634, 228, 24)
        .with_label("DevTeam: Update v2.0 is live")
        .with_font("ArchivoMockBold", pixels(15 * scale))
        .with_custom_text_color(ink).with_ignore_pointer_events());
    div(context, mk(content.ent()), box(scale, 288, 596, 190, 32)
        .with_label("Next Milestone")
        .with_font("FredokaMockBold", pixels(23 * scale))
        .with_custom_text_color(white).with_text_stroke(stroke, 1.6f * scale)
        .with_alignment(TextAlignment::Center).with_debug_name("empire_milestone_title"));
    div(context, mk(content.ent()), box(scale, 288, 636, 190, 24)
        .with_custom_background({103, 93, 144, 255}).with_corner_radius(12 * scale)
        .with_on_draw_fg([=, this](RectangleType r) {
          outline({r.x - 4 * scale, r.y - 4 * scale, r.width + 8 * scale,
                   r.height + 8 * scale},
                  16.f * scale, 3.f * scale, {178, 233, 255, 255});
          outline(r, 12.f * scale, 2.f * scale, {65, 87, 119, 255});
        })
        .with_debug_name("empire_milestone_bar"));
    div(context, mk(content.ent()), box(scale, 290, 638, 186 * milestone_pct, 20)
        .with_custom_background(yellow).with_corner_radius(10 * scale)
        .with_ignore_pointer_events().with_debug_name("empire_milestone_fill"));
    div(context, mk(content.ent(), 410), box(scale, 288, 638, 190, 20)
        .with_label(std::to_string(
                        static_cast<int>(std::lround(milestone_pct * 100.f))) +
                    "%")
        .with_font("FredokaMockBold", pixels(14 * scale))
        .with_custom_text_color(ink).with_alignment(TextAlignment::Center)
        .with_ignore_pointer_events());

    const std::array<float, 3> tool_positions{488, 564, 640};
    for (size_t i = 0; i < tools.size(); ++i) {
      const float x = tool_positions[i];
      if (button(
              context, mk(content.ent(), 500 + static_cast<int>(i)),
              box(scale, x, 598, 49, 49)
                  .with_label("")
                  .with_custom_background(afterhours::Color{245, 194, 95, 255})
                  .with_corner_radius(24.5f * scale)
                  .with_on_draw_fg([=, this](RectangleType r) {
                    afterhours::draw_circle(
                        static_cast<int>(r.x + r.width / 2),
                        static_cast<int>(r.y + 10 * scale), 13 * scale,
                        {255, 236, 153, 200});
                    outline({r.x + 3 * scale, r.y + 3 * scale,
                             r.width - 6 * scale, r.height - 6 * scale},
                            21.5f * scale, 2.f * scale, {255, 253, 226, 255});
                    outline(r, 24.5f * scale, 2.f * scale, stroke);
                  })
                  .with_debug_name("empire_tool_" + std::to_string(i)))) {
        chat_status = tools[i] + " opened";
      }
      icon(730 + static_cast<int>(i), i + 5, x + 7.5f, 605.5f, 34, 34);

      div(context, mk(content.ent(), 510 + static_cast<int>(i)),
          box(scale, x - 25, 652, 99, 20)
              .with_label(tools[i])
              .with_font("FredokaMockBold", pixels(14.f * scale))
              .with_custom_text_color(white)
              .with_text_stroke(stroke, 1.4f * scale)
              .with_ignore_pointer_events()
              .with_alignment(TextAlignment::Center));
    }
  }
};

REGISTER_EXAMPLE_SCREEN(empire_tycoon, "Game Mockups",
                        "Bright cartoon tycoon game", EmpireTycoonScreen)
