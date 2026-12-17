#pragma once

#include "../../external.h"
#include "../../input_mapping.h"
#include "../ExampleScreenRegistry.h"
#include <afterhours/ah.h>
#include <afterhours/src/plugins/files.h>
#include <afterhours/src/plugins/modal.h>
#include <afterhours/src/plugins/ui/text_input/text_input.h>
#include <algorithm>
#include <array>
#include <cctype>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

struct MediaLibraryGrid : ScreenSystem<UIContext<InputAction>> {
  struct Item {
    const char *title;
    const char *kind;
    int year;
    int mins;
    int art;   // Original library icon category.
    int stars; // 1..5
    const char *blurb;
    const char *credit;
  };

  static constexpr Item ITEMS[24] = {
      {"Harbour Lights", "Feature", 2019, 118, 0, 4,
       "A lighthouse keeper counts the ships home.", "dir. Ana Weir"},
      {"The Long Ascent", "Feature", 2021, 141, 0, 5,
       "Two climbers, one rope, and a closing season.", "dir. Piet Oskarsson"},
      {"Salt and Iron", "Series", 2020, 46, 3, 3,
       "A shipyard town votes on its own closure.", "6 episodes"},
      {"Cold Orbit", "Feature", 2018, 96, 4, 4,
       "The relay station stops answering.", "dir. Mira Halvorsen"},
      {"Field Recordings", "Album", 2022, 52, 1, 5,
       "Tape loops gathered across four winters.", "The Quiet Hours"},
      {"Nine Winters", "Series", 2017, 51, 3, 2,
       "A family ledger, read one year at a time.", "9 episodes"},
      {"Paper Kingdoms", "Feature", 2023, 107, 0, 4,
       "A mapmaker invents a country and sells it.", "dir. Owen Cassidy"},
      {"Static Bloom", "Album", 2021, 38, 1, 3,
       "Guitar through a broken spring reverb.", "Lantern Field"},
      {"The Quiet Wire", "Series", 2022, 44, 3, 5,
       "A switchboard operator hears too much.", "8 episodes"},
      {"Ledger of Hours", "Feature", 2016, 133, 4, 3,
       "One clerk, forty years, the same desk.", "dir. Tomas Rey"},
      {"Brass Season", "Album", 2020, 61, 1, 4,
       "A marching band recorded in an empty pool.", "Northsound Nine"},
      {"Understory", "Series", 2024, 39, 3, 4,
       "What grows back after the loggers leave.", "5 episodes"},
      {"Ember Coast", "Feature", 2015, 89, 0, 2,
       "A wildfire season told from the water.", "dir. Lise Marchand"},
      {"Signal Garden", "Album", 2023, 47, 1, 5,
       "Modular synths tuned to birdsong.", "Ivy Constant"},
      {"Tin Almanac", "Series", 2019, 55, 3, 3,
       "Twelve months in a hardware shop.", "12 episodes"},
      {"Northbound", "Feature", 2022, 124, 4, 5,
       "A night train, a stolen case, no plan.", "dir. Ruth Okonkwo"},
      {"Glass Meridian", "Feature", 2020, 101, 0, 3,
       "The greenhouse outlives everyone in it.", "dir. Sander Vos"},
      {"Low Tide Choir", "Album", 2018, 44, 1, 4,
       "Voices recorded on the flats at dawn.", "Harbourmouth"},
      {"The Fifth Room", "Series", 2021, 48, 3, 4,
       "Four doors are mapped. The fifth is not.", "7 episodes"},
      {"Ash and Amber", "Feature", 2024, 112, 2, 5,
       "A glassblower and the fire she keeps.", "dir. Nadia Ferro"},
      {"Quarry Songs", "Album", 2017, 57, 1, 2,
       "Percussion cut from stone and echo.", "Deepcut Ensemble"},
      {"Every Lit Window", "Series", 2023, 42, 5, 4,
       "One building, one night, thirty stories.", "10 episodes"},
      {"Meridian Fault", "Feature", 2019, 95, 4, 3,
       "The survey crew disagrees about the line.", "dir. Cole Adeyemi"},
      {"Slow Cartography", "Album", 2025, 63, 1, 5,
       "Ambient pieces named after old roads.", "Fen and Ridge"},
  };

  enum class Section { Library, Movies, Television, Music, Watchlist };
  enum class View { Recommended, Library, Collections };
  enum class Overlay { None, Player, Server, Settings, Profile };
  Section section = Section::Library;
  View view = View::Recommended;
  Overlay overlay = Overlay::None;
  int page = 0, selected = 0, media_filter = 0, sort = 0;
  bool list_view = false, playing = false, loaded = false;
  float progress = 0, scale = 1;
  int playing_item = 0;
  std::string query, previous_query;
  std::array<bool, 24> watchlist{};
  std::array<raylib::Texture2D, 7> art{};
  std::array<afterhours::EntityID, 6> tile_ids{{-1, -1, -1, -1, -1, -1}};
  const afterhours::Color ink{239, 241, 244, 255}, muted{178, 184, 194, 255};
  const afterhours::Color gold{227, 170, 42, 255}, transparent{0, 0, 0, 0};

  void load() {
    if (loaded) return;
    for (size_t i = 0; i < art.size(); ++i) {
      const std::string name = i == 6 ? "background" : "poster_" + std::to_string(i);
      art[i] = afterhours::load_texture(afterhours::files::get_resource_path("images",
          "media_library/" + name + ".png").string().c_str());
      afterhours::set_texture_filter(art[i], raylib::TEXTURE_FILTER_BILINEAR);
    }
    loaded = true;
  }
  static std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return s;
  }
  static std::string upper(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char ch) { return static_cast<char>(std::toupper(ch)); });
    return s;
  }
  std::vector<int> matching() const {
    std::vector<int> ids;
    for (int i = 0; i < 24; ++i) {
      const auto &item = ITEMS[i];
      if (section == Section::Movies && item.kind[0] != 'F') continue;
      if (section == Section::Television && item.kind[0] != 'S') continue;
      if (section == Section::Music && item.kind[0] != 'A') continue;
      if (section == Section::Watchlist && !watchlist[i]) continue;
      if (media_filter > 0 && item.kind[0] != std::array<char, 4>{' ', 'F', 'S', 'A'}[media_filter]) continue;
      const auto haystack = lower(fmt::format("{} {} {} {} {}", item.title, item.kind, item.year, item.blurb, item.credit));
      if (!query.empty() && haystack.find(lower(query)) == std::string::npos) continue;
      ids.push_back(i);
    }
    if (sort != 0 || view == View::Library)
      std::stable_sort(ids.begin(), ids.end(), [this](int a, int b) {
        if (sort == 1) return ITEMS[a].year > ITEMS[b].year;
        if (sort == 2) return ITEMS[a].stars > ITEMS[b].stars;
        return std::string(ITEMS[a].title) < ITEMS[b].title;
      });
    return ids;
  }
  ComponentConfig box(float x, float y, float w, float h) const {
    return ComponentConfig{}.with_size({pixels(w * scale), pixels(h * scale)})
        .with_absolute_position(x * scale, y * scale).with_background(Theme::Usage::None)
        .with_corner_radius(0);
  }
  ElementResult label(UIContext<InputAction> &c, afterhours::Entity &p, int id,
                      const std::string &text, float x, float y, float w, float h,
                      float size, afterhours::Color color, const std::string &name = "",
                      bool strong = false, TextAlignment align = TextAlignment::Left) {
    return div(c, mk(p, id), box(x, y, w, h).with_label(text)
        .with_font(strong ? "AtkinsonMockBold" : "AtkinsonMock", pixels(size * scale))
        .with_custom_text_color(color).with_alignment(align).with_text_inset(0, 0)
        .with_ignore_pointer_events().with_debug_name(name));
  }
  // The bundled faces carry none of the mock's icon glyphs, so each control
  // draws its own. Coordinates are in design units around the given centre.
  static void draw_icon(const std::string &name, float cx, float cy, float s,
                        afterhours::Color color, bool on = false) {
    const auto line = [&](float ax, float ay, float bx, float by, float t = 1.8f) {
      afterhours::draw_line_ex({cx + ax * s, cy + ay * s}, {cx + bx * s, cy + by * s}, t * s, color);
    };
    const auto rect = [&](float x, float y, float w, float h) {
      afterhours::draw_rectangle({cx + x * s, cy + y * s, w * s, h * s}, color);
    };
    if (name == "home") {
      line(-8, 0, 0, -8); line(0, -8, 8, 0); line(-6, -1, -6, 8); line(6, -1, 6, 8);
      line(-6, 8, 6, 8); rect(-2, 2, 4, 6);
    } else if (name == "pulse") {
      line(-9, 0, -4, 0); line(-4, 0, -1, -7); line(-1, -7, 3, 7); line(3, 7, 6, 0); line(6, 0, 9, 0);
    } else if (name == "gear") {
      afterhours::draw_ring(cx, cy, 3 * s, 5.5f * s, 28, color);
      for (int i = 0; i < 8; ++i) {
        const float a = i * .7853982f;
        afterhours::draw_line_ex({cx + std::cos(a) * 6.5f * s, cy + std::sin(a) * 6.5f * s},
                                 {cx + std::cos(a) * 9.5f * s, cy + std::sin(a) * 9.5f * s}, 3 * s, color);
      }
    } else if (name == "grid") {
      for (int i = 0; i < 4; ++i) rect(i % 2 ? 2 : -7, i / 2 ? 2 : -7, 5, 5);
    } else if (name == "play") {
      afterhours::draw_triangle({cx - 4 * s, cy - 7 * s}, {cx - 4 * s, cy + 7 * s},
                                {cx + 7 * s, cy}, color);
    } else if (name == "tv") {
      afterhours::draw_rectangle_lines_ex({cx - 8 * s, cy - 6 * s, 16 * s, 11 * s}, 1.8f * s, color);
      line(-4, 9, 4, 9);
    } else if (name == "music") {
      line(2, -8, 2, 5); line(2, -8, 8, -6); line(8, -6, 8, 3);
      afterhours::draw_ellipse(static_cast<int>(cx - s), static_cast<int>(cy + 6 * s), 4 * s, 3 * s, color);
      afterhours::draw_ellipse(static_cast<int>(cx + 5 * s), static_cast<int>(cy + 4 * s), 4 * s, 3 * s, color);
    } else if (name == "heart") {
      afterhours::draw_circle_v({cx - 4 * s, cy - 2 * s}, 4.5f * s, color);
      afterhours::draw_circle_v({cx + 4 * s, cy - 2 * s}, 4.5f * s, color);
      afterhours::draw_triangle({cx - 8 * s, cy}, {cx + 8 * s, cy}, {cx, cy + 9 * s}, color);
    } else if (name == "list") {
      for (int i = 0; i < 3; ++i) { rect(-8, -7 + i * 6, 3, 3); rect(-2, -7 + i * 6, 10, 3); }
    } else if (name == "chevron") {
      line(-4, -2, 0, 3); line(0, 3, 4, -2);
    } else if (name == "plus") {
      if (on) { line(-7, 0, -2, 6, 2.4f); line(-2, 6, 8, -6, 2.4f); }
      else { rect(-1.2f, -8, 2.4f, 16); rect(-8, -1.2f, 16, 2.4f); }
    }
  }
  ElementResult action(UIContext<InputAction> &c, afterhours::Entity &p, int id,
                       const std::string &text, float x, float y, float w, float h,
                       const std::string &name, bool active = false, bool filled = false,
                       float size = 13, const std::string &icon = "", float icon_x = -1,
                       const std::string &tip = "") {
    const bool modal_action = name.starts_with("ml_overlay_");
    const bool left = name.starts_with("ml_nav_") || name == "ml_filter" || name == "ml_sort";
    auto config = box(x, y, w, h).with_label(text)
        .with_font("AtkinsonMock", pixels(size * scale))
        .with_alignment(left ? TextAlignment::Left : TextAlignment::Center).with_text_inset(0, 0)
        .with_custom_text_color(filled ? afterhours::Color{35, 37, 37, 255} : active ? gold : muted)
        .with_custom_background(filled ? gold : active && name.starts_with("ml_nav_") ? afterhours::Color{57, 55, 49, 255}
                                : name == "ml_queue" ? afterhours::Color{255, 255, 255, 13} : transparent)
        .with_corner_radius((name.starts_with("ml_page_") ? 13 : name == "ml_profile" ? 15 : 4) * scale)
        .with_disabled(overlay != Overlay::None && !modal_action)
        .with_click_activation(ClickActivationMode::Release)
        .with_debug_name(name);
    if (!tip.empty()) config.with_tooltip(tip).with_accessible_name(tip);
    auto result = button(c, mk(p, id), config);
    if (name.starts_with("ml_nav_")) result.ent().get<HasLabel>().text_x_offset = 45 * scale;
    if (name == "ml_play") result.ent().get<HasLabel>().text_x_offset = 9 * scale;
    if (!icon.empty() || (active && name.starts_with("ml_nav_")))
      result.ent().addComponentIfMissing<HasOnDraw>().fg =
          [name, icon, icon_x, active, s = scale,
           color = filled ? afterhours::Color{35, 37, 37, 255} : active ? gold : muted,
           gold = gold](RectangleType r) {
            if (active && name.starts_with("ml_nav_"))
              afterhours::draw_rectangle({r.x, r.y, 3 * s, r.height}, gold);
            if (!icon.empty())
              draw_icon(icon, icon_x >= 0 ? r.x + icon_x * s : r.x + r.width / 2,
                        r.y + r.height / 2, s, color, active);
          };
    return result;
  }
  void image(UIContext<InputAction> &c, afterhours::Entity &p, int i,
             float x, float y, float w, float h) {
    div(c, mk(p), box(x, y, w, h).with_ignore_pointer_events()
        .with_on_draw_bg([texture = art[i]](RectangleType r) {
          afterhours::draw_texture_pro(texture, {0, 0, static_cast<float>(texture.width),
              static_cast<float>(texture.height)}, r, {0, 0}, 0, raylib::WHITE);
        }));
  }
  void poster(UIContext<InputAction> &c, afterhours::Entity &p, int id, int item,
              float x, float y, float w, float h, bool active, bool play = false,
              bool detail = false) {
    auto frame = div(c, mk(p, id), box(x, y, w, h).with_custom_background({40, 43, 46, 255})
        .with_corner_radius(2 * scale)
        .with_soft_shadow(0, (detail ? 10 : 5) * scale, (detail ? 22 : 9) * scale,
                          detail ? afterhours::Color{0, 0, 0, 119} : afterhours::Color{0, 0, 0, 102})
        // Outline, play circle and unwatched corner go over the whole
        // subtree; drawn as the frame's own primitives, the opaque artwork
        // child painted straight over them.
        .with_on_draw_over([active, play, detail, s = scale](RectangleType r) {
          if (active)
            afterhours::draw_rectangle_lines_ex(
                {r.x - 5 * s, r.y - 5 * s, r.width + 10 * s, r.height + 10 * s}, 3 * s,
                {226, 170, 43, 255});
          if (!detail)
            afterhours::draw_triangle({r.x + r.width - 14 * s, r.y}, {r.x + r.width, r.y},
                                      {r.x + r.width, r.y + 14 * s}, {230, 173, 39, 255});
          if (play) {
            const float cx = r.x + r.width / 2, cy = r.y + r.height / 2;
            afterhours::draw_circle(static_cast<int>(cx), static_cast<int>(cy), 20.5f * s,
                                    {0, 0, 0, 119});
            afterhours::draw_ring(cx, cy, 18.5f * s, 20.5f * s, 44, {255, 255, 255, 170});
            draw_icon("play", cx + s, cy, s, {255, 255, 255, 255});
          }
        })
        .with_ignore_pointer_events().with_debug_name("ml_poster_" + std::to_string(item)));
    const float unit = std::min(w / 200, h / 260), ox = (w - unit * 200) / 2;
    image(c, frame.ent(), item % 6, ox, 0, unit * 200, unit * 260);
    const bool dark = item % 6 == 1 || item % 6 == 4 || item % 6 == 5;
    const float ty = item % 6 == 4 ? 33 : 212;
    if (unit >= .5f) div(c, mk(frame.ent()), box(ox + 8 * unit, ty * unit, 184 * unit, 25 * unit)
        .with_label(upper(ITEMS[item].title)).with_font("AtkinsonMockBold", pixels((std::string(ITEMS[item].title).size() > 15 ? 13 : 17) * unit * scale))
        .with_custom_text_color(dark ? afterhours::Color{40, 56, 60, 255} : afterhours::Color{246, 236, 219, 255})
        .with_alignment(TextAlignment::Center).with_ignore_pointer_events());
    if (unit >= .9f) div(c, mk(frame.ent(), 2), box(ox + 10 * unit, (ty + 29) * unit, 180 * unit, 10 * unit)
        .with_label(ITEMS[item].kind[0] == 'A' ? upper(ITEMS[item].credit) : "A FILM TO GET LOST IN")
        .with_font("AtkinsonMock", pixels(5.5f * unit * scale))
        .with_custom_text_color(dark ? muted : afterhours::Color{182, 191, 194, 255})
        .with_alignment(TextAlignment::Center).with_ignore_pointer_events());
  }

  void for_each_with(afterhours::Entity &entity, UIContext<InputAction> &c, float dt) override {
    load(); scale = std::min(c.screen_width / 1280.f, c.screen_height / 720.f);
    Theme theme; theme.font = ink; theme.darkfont = ink; theme.background = {32, 33, 35, 255};
    theme.surface = {40, 43, 46, 255}; theme.primary = gold; theme.accent = gold; theme.corner_radius = 0; theme.roundness = 0;
    c.set_theme(theme); c.scaling_mode = ScalingMode::Proportional;
    UIStylingDefaults::get().set_default_font("AtkinsonMock", pixels(20 * scale));
    if (playing && overlay == Overlay::Player) {
      const float duration = ITEMS[playing_item].mins * 60.f;
      progress = std::min(progress + std::min(dt, .1f), duration);
      if (progress >= duration) playing = false;
    }
    auto root = div(c, mk(entity), box(0, 0, 1280, 720).with_absolute_position((c.screen_width - 1280 * scale) / 2, (c.screen_height - 720 * scale) / 2).with_debug_name("ml_bg"));
    auto &p = root.ent(); image(c, p, 6, 0, 0, 1280, 720);
    div(c, mk(p, 0), box(0, 0, 1280, 66).with_custom_background({23, 24, 25, 232}));
    label(c, p, 1, "media", 25, 16, 110, 36, 29, {238, 238, 238, 255}, "ml_brand", true);
    div(c, mk(p, 2), box(108, 18, 20, 32).with_ignore_pointer_events()
        .with_on_draw_fg([s = scale](RectangleType r) {
          afterhours::draw_line_ex({r.x + 4 * s, r.y + 4 * s}, {r.x + 16 * s, r.y + 16 * s}, 5 * s, {229, 167, 33, 255});
          afterhours::draw_line_ex({r.x + 16 * s, r.y + 16 * s}, {r.x + 4 * s, r.y + 28 * s}, 5 * s, {229, 167, 33, 255});
        }));
    auto input = text_input(c, mk(p, 3), query, box(233, 17, 362, 32)
        .with_custom_background({50, 51, 53, 255}).with_custom_text_color({204, 204, 204, 255})
        .with_placeholder("Search your library").with_placeholder_color(muted)
        .with_accessible_name("Search library")
        .with_font("AtkinsonMock", pixels(12 * scale)).with_corner_radius(4 * scale)
        .with_padding(Padding{.top = pixels(4 * scale), .left = pixels(40 * scale),
                              .bottom = pixels(4 * scale), .right = pixels(12 * scale)})
        .with_disabled(overlay != Overlay::None).with_debug_name("ml_search"));
    (void)input;
    div(c, mk(p, 9), box(245, 25, 16, 16).with_ignore_pointer_events()
        .with_on_draw_fg([s = scale, color = muted](RectangleType r) {
          afterhours::draw_ring(r.x + 6.5f * s, r.y + 6.5f * s, 4.5f * s, 6.5f * s, 32, color);
          afterhours::draw_line_ex({r.x + 11 * s, r.y + 11 * s}, {r.x + 15.5f * s, r.y + 15.5f * s}, 2 * s, color);
        }));
    if (query != previous_query) { previous_query = query; page = 0; }
    if (action(c, p, 5, "", 1096, 15, 36, 36, "ml_home", false, false, 13, "home", -1, "Home")) { section = Section::Library; view = View::Recommended; media_filter = 0; page = 0; }
    if (action(c, p, 6, "", 1134, 15, 36, 36, "ml_server", false, false, 13, "pulse", -1, "Server")) overlay = Overlay::Server;
    if (action(c, p, 7, "", 1172, 15, 36, 36, "ml_settings", false, false, 13, "gear", -1, "Settings")) overlay = Overlay::Settings;
    {
      auto profile = action(c, p, 8, "G", 1225, 18, 30, 30, "ml_profile", false, false, 13, "", -1, "Guest account");
      profile.ent().addComponentIfMissing<afterhours::HasColor>(transparent).set({181, 117, 76, 255});
      profile.ent().get<HasLabel>().explicit_text_color = afterhours::Color{248, 232, 219, 255};
      if (profile) overlay = Overlay::Profile;
    }
    div(c, mk(p), box(0, 66, 202, 654).with_custom_background({25, 26, 28, 102}));
    label(c, p, 11, "YOUR MEDIA", 28, 94, 152, 14, 11, muted, "", true);
    const std::array<const char *, 5> sections{"Library", "Movies", "TV Shows", "Music", "Watchlist"};
    const std::array<const char *, 5> nav_icons{"grid", "play", "tv", "music", "heart"};
    for (int i = 0; i < 5; ++i) {
      const bool active = static_cast<int>(section) == i;
      if (action(c, p, 20 + i, sections[i], 12, 123 + i * 44, 178, 40, "ml_nav_" + std::to_string(i), active,
                 false, 13, nav_icons[i], 26)) {
        section = static_cast<Section>(i); page = 0; media_filter = 0;
        if (view == View::Collections) view = View::Recommended;
      }
    }
    div(c, mk(p, 40), box(27, 361, 148, 1).with_custom_background({255, 255, 255, 18}));
    label(c, p, 41, "SERVER", 28, 384, 152, 14, 11, muted, "", true);
    div(c, mk(p, 44), box(27, 417, 8, 8).with_ignore_pointer_events()
        .with_on_draw_fg([](RectangleType r) { afterhours::draw_circle_v({r.x + r.width / 2, r.y + r.height / 2}, r.width / 2, {132, 201, 156, 255}); }));
    label(c, p, 42, "Home server", 45, 413, 140, 15, 12, {190, 195, 200, 255});
    label(c, p, 43, "All systems online", 45, 435, 142, 14, 11, muted);
    auto ids = matching();
    const int total = static_cast<int>(ids.size()), page_count = std::max(1, (total + 5) / 6);
    page = std::clamp(page, 0, page_count - 1);
    if (!ids.empty() && std::find(ids.begin(), ids.end(), selected) == ids.end()) selected = ids[0];
    label(c, p, 50, sections[static_cast<int>(section)], 228, 90, 300, 32, 26, ink, "ml_title");
    label(c, p, 51, std::to_string(total),
          228 + std::array<float, 5>{110, 92, 118, 82, 128}[static_cast<int>(section)],
          101, 80, 15, 12, muted, "ml_count");
    const std::array<const char *, 3> views{"Recommended", "Library", "Collections"};
    const std::array<float, 3> view_x{228, 352, 430}, view_w{100, 54, 80};
    div(c, mk(p, 59), box(228, 166, 683, 1).with_custom_background({255, 255, 255, 18}));
    for (int i = 0; i < 3; ++i) {
      if (action(c, p, 60 + i, views[i], view_x[i], 138, view_w[i], 28, "ml_view_" + std::to_string(i), static_cast<int>(view) == i, false, 12)) { view = static_cast<View>(i); page = 0; }
      if (static_cast<int>(view) == i) div(c, mk(p, 65 + i), box(view_x[i], 165, view_w[i], 2).with_custom_background({229, 173, 41, 255}));
    }
    const std::array<const char *, 4> kinds{"All media", "Features", "Series", "Albums"};
    const std::array<const char *, 3> sorts{"By title", "Newest", "Rating"};
    if (action(c, p, 70, kinds[media_filter], 228, 174, 104, 32, "ml_filter", false, false, 11, "chevron", 76, "Filter by media type")) { media_filter = (media_filter + 1) % 4; page = 0; }
    if (action(c, p, 71, sorts[sort], 348, 174, 104, 32, "ml_sort", false, false, 11, "chevron", 62, "Sort order")) { sort = (sort + 1) % 3; page = 0; }
    if (action(c, p, 72, "", 851, 174, 30, 32, "ml_grid", !list_view, false, 13, "grid", -1, "Grid view")) list_view = false;
    if (action(c, p, 73, "", 883, 174, 30, 32, "ml_list", list_view, false, 13, "list", -1, "List view")) list_view = true;
    tile_ids.fill(-1);
    if (view == View::Collections) {
      for (int i = 0; i < 3; ++i) {
        const float x = 228 + i * 234;
        poster(c, p, 80 + i, i == 0 ? 0 : i == 1 ? 2 : 4, x, 214, 215, 260, false);
        if (action(c, p, 90 + i, kinds[i + 1], x, 486, 215, 36, "ml_collection_" + std::to_string(i))) {
          section = Section::Library; media_filter = i + 1; view = View::Recommended; page = 0;
        }
      }
    } else {
      for (int slot = 0; slot < 6 && page * 6 + slot < total; ++slot) {
        const int idx = ids[page * 6 + slot]; const auto &item = ITEMS[idx];
        const float x = list_view ? 228 : 228 + (slot % 3) * 234;
        const float y = list_view ? 214 + slot * 69 : 214 + (slot / 3) * 229;
        const float w = list_view ? 683 : 215, h = list_view ? 64 : 212;
        auto tile = button(c, mk(p, 100 + slot), box(x, y, w, h)
            .with_padding(Padding{.top = pixels(0), .left = pixels(0), .bottom = pixels(0), .right = pixels(0)})
            .with_custom_background(list_view && selected == idx ? afterhours::Color{57, 55, 49, 255} : transparent)
            .with_accessible_name(item.title)
            .with_disabled(overlay != Overlay::None).with_click_activation(ClickActivationMode::Release)
            .with_debug_name("ml_tile_" + std::to_string(slot)));
        tile.cmp().set_desired_padding(pixels(0), Axis::X).set_desired_padding(pixels(0), Axis::Y);
        tile_ids[slot] = tile.ent().id;
        if (overlay != Overlay::None) tile.ent().removeComponentIfExists<HasClickListener>();
        if (tile && overlay == Overlay::None) selected = idx;
        poster(c, tile.ent(), 0, idx, 0, 0, list_view ? 51 : 215, list_view ? 64 : 169,
               !list_view && selected == idx,
               !list_view && (selected == idx || c.was_hot(tile.ent().id)));
        label(c, tile.ent(), 1, item.title, list_view ? 69 : 0, list_view ? 10 : 181,
              list_view ? 405 : 215, 15, 12, {221, 221, 221, 255}, "ml_name_" + std::to_string(slot));
        label(c, tile.ent(), 2, std::to_string(item.year), list_view ? 69 : 0, list_view ? 36 : 201,
              76, 13, 11, muted, "ml_kind_" + std::to_string(slot));
        label(c, tile.ent(), 3, item.kind, list_view ? 438 : 115, list_view ? 24 : 201,
              100, 13, 11, muted, "", false,
              list_view ? TextAlignment::Left : TextAlignment::Right);
        if (list_view) label(c, tile.ent(), 4, fmt::format("{} min", item.mins), 550, 24, 115, 13, 11, muted);
      }
      if (ids.empty()) label(c, p, 115, section == Section::Watchlist ? "Your watchlist is empty. Choose Add to watchlist on a title." : "No titles match your search and filters.",
          228, 338, 645, 20, 13, muted, "ml_empty");
      label(c, p, 120, total == 0 ? "Showing 0 of 0" : fmt::format("Showing {}-{} of {}", page * 6 + 1, std::min(page * 6 + 6, total), total),
            228, 677, 435, 14, 11, muted, "ml_readout");
      for (int i = 0; i < page_count; ++i)
        if (action(c, p, 130 + i, std::to_string(i + 1),
                   911 - (page_count * 31 - 5) + i * 31, 671, 26, 26,
                   "ml_page_" + std::to_string(i), page == i, page == i, 11)) { page = i; selected = ids[i * 6]; }
    }
    int shown = selected;
    for (int slot = 0; slot < 6 && page * 6 + slot < total; ++slot)
      if (tile_ids[slot] >= 0 && c.was_hot(tile_ids[slot])) shown = ids[page * 6 + slot];
    if (!ids.empty()) build_detail(c, p, shown);
    build_overlay(c, p);
  }

  void build_detail(UIContext<InputAction> &c, afterhours::Entity &p, int shown) {
    const auto &item = ITEMS[shown];
    div(c, mk(p, 300), box(937, 66, 343, 654).with_custom_background({20, 23, 25, 85}).with_debug_name("ml_detail"));
    div(c, mk(p, 299), box(937, 66, 1, 654).with_custom_background({255, 255, 255, 18}));
    poster(c, p, 301, shown, 1009, 95, 198, 258, false, false, true);
    label(c, p, 302, item.title, 965, 378, 287, 29, 24, ink, "ml_detail_title");
    label(c, p, 303, fmt::format("{} · {} min · {}", item.year, item.mins, item.kind),
          965, 416, 287, 14, 11, muted, "ml_detail_meta");
    // Each star is native geometry, so the rating does not depend on a symbol font.
    div(c, mk(p, 304), box(965, 443, 136, 22).with_ignore_pointer_events()
        .with_on_draw_fg([stars = item.stars](RectangleType r) {
          const float s = r.height / 22;
          for (int i = 0; i < 5; ++i) {
            const raylib::Vector2 center{r.x + (10 + i * 25) * s, r.y + 11 * s};
            const auto color = i < stars ? raylib::Color{229, 174, 51, 255} : raylib::Color{87, 89, 91, 255};
            for (int point = 0; point < 10; ++point) {
              const float a = -1.57079633f + point * .62831853f, b = a + .62831853f;
              const float ra = (point % 2 ? 4 : 10) * s, rb = (point % 2 ? 10 : 4) * s;
              afterhours::draw_triangle(center, {center.x + std::cos(b) * rb, center.y + std::sin(b) * rb},
                  {center.x + std::cos(a) * ra, center.y + std::sin(a) * ra}, color);
            }
          }
        }).with_debug_name("ml_detail_stars"));
    div(c, mk(p, 305), box(965, 479, 287, 44).with_label(item.blurb)
        .with_font("AtkinsonMock", pixels(13 * scale)).with_line_height(pixels(21 * scale)).with_custom_text_color({180, 181, 183, 255})
        .with_text_overflow(TextOverflow::Wrap).with_ignore_pointer_events().with_debug_name("ml_detail_blurb"));
    label(c, p, 306, item.credit, 965, 530, 287, 14, 11, muted, "ml_detail_credit");
    if (action(c, p, 307, "Play", 965, 565, 140, 36, "ml_play", false, true, 13, "play", 42)) {
      playing_item = shown; progress = 0; playing = true; overlay = Overlay::Player;
    }
    if (action(c, p, 308, "", 1115, 565, 41, 36, "ml_queue", watchlist[shown], watchlist[shown], 13, "plus", -1, watchlist[shown] ? "In your watchlist" : "Add to watchlist")) watchlist[shown] = !watchlist[shown];

  }

  void build_overlay(UIContext<InputAction> &c, afterhours::Entity &p) {
    bool open = overlay != Overlay::None;
    auto panel = afterhours::modal(c, mk(p, 701), open, afterhours::ModalConfig{}
        .with_backdrop_color({0, 0, 0, 185}).with_render_layer(6)
        .with_show_close_button(false)
        .with_panel(box(300, 135, 680, 450)
            .with_custom_background({26, 29, 34, 255})
            .with_border({76, 83, 94, 255}, scale)
            .with_corner_radius(12 * scale).with_debug_name("ml_overlay")));
    if (!open) { overlay = Overlay::None; playing = false; return; }
    auto &q = panel.ent();
    const std::string heading = overlay == Overlay::Player ? ITEMS[playing_item].title :
        overlay == Overlay::Server ? "Home server" : overlay == Overlay::Settings ? "Library settings" : "Guest profile";
    label(c, q, 0, heading, 30, 24, 540, 49, 26, ink, "ml_overlay_title", true);
    if (action(c, q, 1, "Close", 572, 29, 80, 36, "ml_overlay_close")) { overlay = Overlay::None; playing = false; }
    if (overlay == Overlay::Player) {
      poster(c, q, 10, playing_item, 38, 94, 168, 218, false);
      label(c, q, 11, "Playback preview", 239, 102, 405, 31, 18, gold);
      label(c, q, 19, fmt::format("{}  /  {}  /  {} min", ITEMS[playing_item].kind,
            ITEMS[playing_item].year, ITEMS[playing_item].mins), 239, 140, 405, 28, 15, muted);
      div(c, mk(q, 12), box(239, 188, 400, 62).with_label(ITEMS[playing_item].blurb)
          .with_font("AtkinsonMock", pixels(18.75f * scale)).with_custom_text_color(muted).with_text_overflow(TextOverflow::Wrap));
      label(c, q, 13, playing ? "Playing preview" : "Preview paused", 239, 266, 400, 32, 19, ink, "ml_playback_state");
      label(c, q, 21, "Simulated playback. No media file attached.", 239, 300, 400, 26, 13, muted);
      const float length = ITEMS[playing_item].mins * 60.f;
      div(c, mk(q, 14), box(38, 343, 604, 6).with_custom_background({66, 68, 71, 255})
          .with_on_draw_fg([fraction = progress / length](RectangleType r) {
            r.width *= fraction; afterhours::draw_rectangle(r, {227, 170, 42, 255});
          }).with_debug_name("ml_progress"));
      label(c, q, 15, fmt::format("{}:{:02} / {}:00", static_cast<int>(progress) / 60, static_cast<int>(progress) % 60, ITEMS[playing_item].mins),
            38, 357, 312, 23, 12, muted, "ml_playback_time");
      if (action(c, q, 16, "-10 sec", 168, 387, 108, 40, "ml_overlay_rewind")) progress = std::max(0.f, progress - 10);
      if (action(c, q, 17, playing ? "Pause" : "Resume", 288, 387, 140, 40, "ml_overlay_pause", false, true)) playing = !playing;
      if (action(c, q, 18, "+10 sec", 440, 387, 108, 40, "ml_overlay_forward")) progress = std::min(length, progress + 10);
    } else if (overlay == Overlay::Server) {
      label(c, q, 20, "24 titles available in this local demo", 32, 106, 610, 38, 23, ink);
      label(c, q, 21, "No remote server is connected.", 32, 155, 610, 32, 17, muted);
      label(c, q, 22, "All metadata and poster illustrations are bundled locally.", 32, 199, 610, 32, 17, muted);
    } else if (overlay == Overlay::Settings) {
      label(c, q, 30, "Library layout", 32, 113, 286, 35, 21, ink);
      if (action(c, q, 31, list_view ? "List" : "Grid", 349, 110, 291, 40, "ml_overlay_layout", true)) list_view = !list_view;
      label(c, q, 32, "Sort order", 32, 180, 286, 35, 21, ink);
      const std::array<const char *, 3> sorts{"By title", "Newest", "Rating"};
      if (action(c, q, 33, sorts[sort], 349, 177, 291, 40, "ml_overlay_sort", true)) { sort = (sort + 1) % 3; page = 0; }
      label(c, q, 34, "Preferences are kept while this screen is open.", 32, 271, 610, 35, 16, muted);
    } else if (overlay == Overlay::Profile) {
      const int count = static_cast<int>(std::count(watchlist.begin(), watchlist.end(), true));
      label(c, q, 40, "Local guest", 32, 110, 610, 45, 28, ink);
      label(c, q, 41, fmt::format("{} {} saved to your watchlist", count, count == 1 ? "title" : "titles"), 32, 172, 610, 32, 18, gold);
      label(c, q, 42, "No account or network connection is required.", 32, 225, 610, 32, 17, muted);
      if (action(c, q, 43, "Open watchlist", 32, 318, 224, 42, "ml_overlay_watchlist", false, true)) {
        section = Section::Watchlist; media_filter = 0; page = 0; overlay = Overlay::None;
      }
    }
  }
};

REGISTER_EXAMPLE_SCREEN(media_library, "App Mockups", "Paged poster wall, only the current page is built", MediaLibraryGrid)
