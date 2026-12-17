#pragma once

#include "../../external.h"
#include "../../input_mapping.h"
#include "../ExampleScreenRegistry.h"
#include "DialogPresentation.h"
#include <afterhours/ah.h>
#include <afterhours/src/plugins/files.h>
#include <afterhours/src/plugins/ui/text_input/text_input.h>
#include <algorithm>
#include <array>
#include <bitset>
#include <cctype>
#include <cmath>
#include <string>
#include <vector>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

struct SecureTunnelMockup : ScreenSystem<UIContext<InputAction>> {
  enum struct Link { Off, Dialing, Up };

  struct Server {
    const char *place;
    const char *country;
    const char *tag;
    int ms;
  };

  bool show_details = false;
  std::string details_title;
  std::string details_body;
  bool wants_up = false;
  Link link = Link::Off;
  float dialing_for = 0.f;
  size_t server_idx = 1;
  bool picked_server = false;
  std::string search_query;
  size_t protocol_idx = 0;
  std::string local_status = "Waiting for a connection";
  bool texture_loaded = false;
  raylib::Texture2D map_texture{};

  static constexpr float DIAL_SECONDS = 1.2f;
  static constexpr std::array<Server, 6> servers{{
      {"Reykjavik", "Iceland", "is-01", 14},
      {"Lisbon", "Portugal", "pt-04", 27},
      {"Montreal", "Canada", "ca-02", 41},
      {"Fortaleza", "Brazil", "br-01", 96},
      {"Wellington", "New Zealand", "nz-03", 178},
      {"Cape Town", "South Africa", "za-01", 204},
  }};
  static constexpr std::array<const char *, 3> protocols{{"WireGuard", "OpenVPN", "IKEv2"}};
  static constexpr std::array<Vector2Type, 6> server_points{{
      {324.90f, 50.33f}, {351.21f, 111.71f}, {218.77f, 95.34f},
      {290.80f, 214.18f}, {729.27f, 304.84f}, {407.86f, 287.05f},
  }};

  ComponentConfig box(float scale, float x, float y, float w, float h) const {
    return ComponentConfig{}
        .with_size({pixels(w * scale), pixels(h * scale)})
        .with_absolute_position(x * scale, y * scale)
        .with_background(Theme::Usage::None).with_corner_radius(0);
  }

  void load_texture_if_needed() {
    if (texture_loaded)
      return;
    texture_loaded = true;
    map_texture = afterhours::load_texture(afterhours::files::get_resource_path(
        "images", "secure_tunnel/world_map.png").string().c_str());
    if (map_texture.id != 0)
      afterhours::set_texture_filter(map_texture, raylib::TEXTURE_FILTER_BILINEAR);
  }

  static void paint(raylib::Texture2D texture, RectangleType r) {
    if (texture.id == 0)
      return;
    afterhours::draw_texture_pro(texture,
                           {0, 0, static_cast<float>(texture.width),
                            static_cast<float>(texture.height)},
                           // Tint the Natural Earth land from its sampled
                           // (188,200,218) toward the mock's (169,189,220).
                           r, {0, 0}, 0.f, afterhours::Color{229, 241, 255, 255});
  }

  static const char *state_word(Link l) {
    if (l == Link::Dialing)
      return "Negotiating";
    if (l == Link::Up)
      return "Tunnel up";
    return "Not connected";
  }

  std::string hero_title() const {
    if (link == Link::Up)
      return "Your connection\nis protected.";
    if (link == Link::Dialing)
      return "Connecting\nsecurely.";
    return "Your connection\nis unprotected.";
  }

  std::string connect_label() const {
    if (link == Link::Up)
      return "Disconnect";
    if (link == Link::Dialing)
      return "Connecting...";
    return "Quick connect";
  }

  std::string selected_route() const {
    const auto &s = servers[server_idx];
    return std::string(s.place) + " - " + s.tag;
  }

  static std::string lowercase(std::string value) {
    for (char &c : value)
      c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return value;
  }

  bool server_visible(size_t i) const {
    if (search_query.empty())
      return true;
    const std::string q = lowercase(search_query);
    const std::string place = lowercase(servers[i].place);
    const std::string country = lowercase(servers[i].country);
    return place.find(q) != std::string::npos || country.find(q) != std::string::npos;
  }

  int visible_server_count() const {
    int count = 0;
    for (size_t i = 0; i < servers.size(); ++i)
      if (server_visible(i))
        ++count;
    return count;
  }

  void advance(float dt) {
    if (!wants_up) {
      link = Link::Off;
      dialing_for = 0.f;
      return;
    }
    if (link == Link::Off) {
      link = Link::Dialing;
      dialing_for = 0.f;
    }
    if (link == Link::Dialing) {
      dialing_for += dt;
      if (dialing_for >= DIAL_SECONDS)
        link = Link::Up;
    }
  }

  void toggle_connection() {
    if (wants_up) {
      wants_up = false;
      link = Link::Off;
      dialing_for = 0.f;
      local_status = "Disconnected locally";
      return;
    }
    wants_up = true;
    link = Link::Dialing;
    dialing_for = 0.f;
    local_status = "Dialing tunnel";
  }

  static void draw_map_background(RectangleType r) {
    afterhours::draw_rectangle_gradient_v(r, afterhours::Color{248, 251, 255, 255},
                                          afterhours::Color{231, 237, 246, 255});

  }

  static void draw_rail_icon(RectangleType r, int icon, bool active) {
    const auto ink = active || icon == 0 ? afterhours::Color{255, 255, 255, 255}
                                         : afterhours::Color{152, 168, 197, 255};
    const float cx = r.x + r.width * .5f, cy = r.y + r.height * .5f;
    const float s = r.width / 45.f;
    const auto line = [&](float ax, float ay, float bx, float by, float t = 2) {
      afterhours::draw_line_ex({cx + ax * s, cy + ay * s}, {cx + bx * s, cy + by * s},
                               t * s, ink);
    };
    if (icon == 0) { // the mock's half-filled logo triangle, at 36px
      afterhours::draw_triangle({cx, cy - 15 * s}, {cx - 16 * s, cy + 13 * s},
                                {cx + 16 * s, cy + 13 * s}, ink);
      afterhours::draw_triangle({cx, cy - 15 * s}, {cx, cy + 13 * s},
                                {cx + 16 * s, cy + 13 * s},
                                afterhours::Color{28, 39, 67, 255});
      line(0, -15, 16, 13); line(-16, 13, 16, 13);
    } else if (icon == 1) {
      afterhours::draw_ring(cx, cy, 10 * s, 12 * s, 40, ink);
      afterhours::draw_circle(static_cast<int>(cx), static_cast<int>(cy), 4 * s, ink);
    } else if (icon == 2) {
      afterhours::draw_poly_lines_ex({cx, cy}, 6, 12 * s, 30.f, 2 * s, ink);
    } else if (icon == 3) {
      line(-12, -6, 10, -6); line(5, -12, 12, -6); line(5, 0, 12, -6);
      line(12, 7, -10, 7); line(-5, 1, -12, 7); line(-5, 13, -12, 7);
    } else if (icon == 4) {
      afterhours::draw_rectangle_lines_ex({cx - 9 * s, cy - 12 * s, 18 * s, 24 * s},
                                          2 * s, ink);
      for (int i = 0; i < 4; ++i) line(-5, -6 + i * 5.f, 5, -6 + i * 5.f, 1.5f);
    } else {
      afterhours::draw_ring(cx, cy, 5 * s, 8 * s, 32, ink);
      for (int i = 0; i < 8; ++i) {
        const float a = static_cast<float>(i) * 0.7853982f;
        afterhours::draw_line_ex({cx + std::cos(a) * 9 * s, cy + std::sin(a) * 9 * s},
                                 {cx + std::cos(a) * 13 * s, cy + std::sin(a) * 13 * s},
                                 3 * s, ink);
      }
    }
  }

  // A drawn chevron or arrow, since the bundled faces carry neither.
  static void draw_chevron(RectangleType r, afterhours::Color ink, int dir = 0) {
    const float cx = r.x + r.width * .5f, cy = r.y + r.height * .5f;
    const float s = r.height / 20.f;
    if (dir == 1) { // down
      afterhours::draw_line_ex({cx - 5 * s, cy - 2 * s}, {cx, cy + 3 * s}, 1.8f * s, ink);
      afterhours::draw_line_ex({cx, cy + 3 * s}, {cx + 5 * s, cy - 2 * s}, 1.8f * s, ink);
    } else if (dir == 2) { // up-right
      afterhours::draw_line_ex({cx - 4 * s, cy + 4 * s}, {cx + 4 * s, cy - 4 * s}, 1.8f * s, ink);
      afterhours::draw_line_ex({cx - 1 * s, cy - 4 * s}, {cx + 4 * s, cy - 4 * s}, 1.8f * s, ink);
      afterhours::draw_line_ex({cx + 4 * s, cy - 4 * s}, {cx + 4 * s, cy + 1 * s}, 1.8f * s, ink);
    } else {
      afterhours::draw_line_ex({cx - 2 * s, cy - 6 * s}, {cx + 3 * s, cy}, 1.8f * s, ink);
      afterhours::draw_line_ex({cx + 3 * s, cy}, {cx - 2 * s, cy + 6 * s}, 1.8f * s, ink);
    }
  }

  static void draw_flag(RectangleType r, size_t i) {
    afterhours::draw_rectangle_rounded(r, .12f, 4, afterhours::Color{255, 255, 255, 255},
                                       std::bitset<4>().set());
    if (i == 0) {
      afterhours::draw_rectangle({r.x + 2.f, r.y + 2.f, r.width - 4.f, r.height - 4.f},
                                 afterhours::Color{28, 71, 142, 255});
      afterhours::draw_rectangle({r.x + 2.f, r.y + r.height * .43f, r.width - 4.f, 3.f},
                                 afterhours::Color{255, 255, 255, 255});
      afterhours::draw_rectangle({r.x + r.width * .40f, r.y + 2.f, 3.f, r.height - 4.f},
                                 afterhours::Color{255, 255, 255, 255});
      afterhours::draw_rectangle({r.x + 2.f, r.y + r.height * .48f, r.width - 4.f, 2.f},
                                 afterhours::Color{212, 43, 30, 255});
      afterhours::draw_rectangle({r.x + r.width * .45f, r.y + 2.f, 2.f, r.height - 4.f},
                                 afterhours::Color{212, 43, 30, 255});
    } else if (i == 1) {
      afterhours::draw_rectangle({r.x + 2.f, r.y + 2.f, r.width * .38f, r.height - 4.f},
                                 afterhours::Color{0, 102, 56, 255});
      afterhours::draw_rectangle({r.x + r.width * .40f, r.y + 2.f, r.width * .58f, r.height - 4.f},
                                 afterhours::Color{218, 43, 53, 255});
      afterhours::draw_circle(static_cast<int>(r.x + r.width * .47f), static_cast<int>(r.y + r.height * .5f),
                              r.height * .18f, afterhours::Color{255, 218, 92, 255});
    } else if (i == 2) {
      const auto red = afterhours::Color{215, 41, 58, 255};
      afterhours::draw_rectangle({r.x, r.y, r.width * .24f, r.height}, red);
      afterhours::draw_rectangle({r.x + r.width * .76f, r.y, r.width * .24f, r.height}, red);
      afterhours::draw_poly({r.x + r.width * .5f, r.y + r.height * .48f}, 5, r.height * .29f, -90, red);
      afterhours::draw_line_ex({r.x + r.width * .5f, r.y + r.height * .5f},
          {r.x + r.width * .5f, r.y + r.height * .86f}, r.width * .06f, red);
    } else if (i == 3) {
      afterhours::draw_rectangle({r.x + 2.f, r.y + 2.f, r.width - 4.f, r.height - 4.f},
                                 afterhours::Color{23, 154, 75, 255});
      afterhours::draw_poly({r.x + r.width * .5f, r.y + r.height * .5f}, 4,
                            r.height * .34f, 45.f, afterhours::Color{250, 220, 62, 255});
      afterhours::draw_circle(static_cast<int>(r.x + r.width * .5f), static_cast<int>(r.y + r.height * .5f),
                              r.height * .17f, afterhours::Color{44, 86, 170, 255});
    } else if (i == 4) {
      afterhours::draw_rectangle({r.x + 2.f, r.y + 2.f, r.width - 4.f, r.height * .48f},
                                 afterhours::Color{11, 42, 130, 255});
      afterhours::draw_rectangle({r.x + 2.f, r.y + r.height * .5f, r.width - 4.f, r.height * .48f},
                                 afterhours::Color{29, 35, 78, 255});
      afterhours::draw_circle(static_cast<int>(r.x + r.width * .72f), static_cast<int>(r.y + r.height * .33f),
                              r.height * .12f, afterhours::Color{214, 38, 48, 255});
    } else {
      afterhours::draw_rectangle({r.x + 2.f, r.y + 2.f, r.width - 4.f, r.height * .30f},
                                 afterhours::Color{220, 45, 45, 255});
      afterhours::draw_rectangle({r.x + 2.f, r.y + r.height * .35f, r.width - 4.f, r.height * .26f},
                                 afterhours::Color{24, 34, 30, 255});
      afterhours::draw_rectangle({r.x + 2.f, r.y + r.height * .66f, r.width - 4.f, r.height * .30f},
                                 afterhours::Color{35, 125, 62, 255});
      afterhours::draw_triangle({r.x + 2.f, r.y + 2.f}, {r.x + r.width * .48f, r.y + r.height * .5f},
                                {r.x + 2.f, r.y + r.height - 2.f}, afterhours::Color{255, 255, 255, 255});
    }
  }

  static void draw_server_dots(RectangleType r, size_t selected) {
    const float sx = r.width / 740.f;
    const float sy = r.height / 350.f;
    for (size_t i = 0; i < server_points.size(); ++i) {
      const float x = r.x + server_points[i].x * sx;
      const float y = r.y + server_points[i].y * sy;
      const float radius = (i == selected ? 13.f : 7.f) * sx;
      if (i == selected)
        afterhours::draw_circle(static_cast<int>(x), static_cast<int>(y), 23 * sx,
            afterhours::Color{103, 137, 237, 44});
      afterhours::draw_circle(static_cast<int>(x), static_cast<int>(y),
          radius + (i == selected ? 4 : 3) * sx, afterhours::Color{255, 255, 255, 255});
      afterhours::draw_circle(static_cast<int>(x), static_cast<int>(y), radius,
          i == selected ? afterhours::Color{102, 133, 233, 255}
                        : afterhours::Color{92, 128, 176, 255});
    }
  }

  static void draw_shield(RectangleType r) {
    const auto ink = afterhours::Color{104, 135, 189, 255};
    // The mock's clip-path, filled rather than outlined.
    const std::array<Vector2Type, 6> points{{
        {r.x + r.width * .5f, r.y}, {r.x + r.width, r.y + r.height * .15f},
        {r.x + r.width * .90f, r.y + r.height * .72f},
        {r.x + r.width * .5f, r.y + r.height},
        {r.x + r.width * .10f, r.y + r.height * .72f}, {r.x, r.y + r.height * .15f}}};
    for (size_t i = 1; i + 1 < points.size(); ++i)
      afterhours::draw_triangle(points[0], points[i], points[i + 1],
                                afterhours::Color{217, 228, 244, 255});
    afterhours::draw_line_ex({r.x + r.width * .32f, r.y + r.height * .48f},
        {r.x + r.width * .47f, r.y + r.height * .62f}, r.width * .06f, ink);
    afterhours::draw_line_ex({r.x + r.width * .47f, r.y + r.height * .62f},
        {r.x + r.width * .72f, r.y + r.height * .34f}, r.width * .06f, ink);
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float dt) override {
    advance(dt);
    load_texture_if_needed();

    const float screen_w = context.screen_width > 0.f
                               ? context.screen_width
                               : static_cast<float>(Settings::get().get_screen_width());
    const float screen_h = context.screen_height > 0.f
                               ? context.screen_height
                               : static_cast<float>(Settings::get().get_screen_height());
    const float scale = std::min(screen_w / 1280.f, screen_h / 720.f);

    Theme theme;
    theme.font = {38, 54, 78, 255};
    theme.darkfont = {255, 255, 255, 255};
    theme.font_muted = {85, 102, 126, 255};
    theme.background = {237, 242, 249, 255};
    theme.surface = {255, 255, 255, 255};
    theme.primary = {62, 99, 219, 255};
    theme.secondary = {152, 168, 197, 255};
    theme.accent = {62, 99, 219, 255};
    theme.roundness = .04f;
    theme.segments = 8;
    context.theme = theme;
    context.scaling_mode = ScalingMode::Proportional;
    UIStylingDefaults::get().set_grid_snapping(false);
    UIStylingDefaults::get().set_default_font("AtkinsonMock", pixels(18.f * scale));

    auto root = div(context, mk(entity),
                    box(scale, 0, 0, 1280, 720)
                        .with_absolute_position((screen_w - 1280 * scale) / 2, (screen_h - 720 * scale) / 2)
                        .with_custom_background(afterhours::Color{237, 242, 249, 255})
                        .with_debug_name("tn_root"));

    const auto text = [&](int id, std::string label, float x, float y, float w, float h,
                          float size, afterhours::Color color,
                          TextAlignment align = TextAlignment::Left,
                          const std::string &debug = "", const char *font = "AtkinsonMock",
                          float spacing = 0) {
      div(context, mk(root.ent(), id),
          box(scale, x, y, w, h)
              .with_label(label)
              .with_font(font, pixels(size * scale))
              .with_line_height(pixels(size * 1.2f * scale))
              .with_custom_text_color(color)
              .with_alignment(align).with_text_inset(0, 0)
              .with_letter_spacing(spacing * scale).with_ignore_pointer_events()
              .with_debug_name(debug));
    };
    const auto rect = [&](int id, float x, float y, float w, float h, afterhours::Color fill,
                          const std::string &debug = "") {
      div(context, mk(root.ent(), id),
          box(scale, x, y, w, h)
              .with_custom_background(fill)
              .with_debug_name(debug));
    };

    const auto navy = afterhours::Color{28, 39, 67, 255};
    const auto rail_active = afterhours::Color{52, 70, 106, 255};
    const auto ink = afterhours::Color{38, 54, 78, 255};
    const auto muted = afterhours::Color{85, 102, 126, 255};
    const auto pale = afterhours::Color{237, 241, 255, 255};
    const auto blue = afterhours::Color{62, 99, 219, 255};

    const auto open_diagnostics = [&] {
      show_details = true;
      details_title = "Connection diagnostics";
      details_body = "State: " + std::string(state_word(link)) +
          "\nSelected route: " + selected_route() +
          "\nProtocol: " + protocols[protocol_idx] +
          "\nLowest latency: Reykjavik / 14 ms\n" + local_status;
    };
    // The map gradient runs the full height, behind the bottom bar too, and
    // goes down first so the sidebar's shadow can fall on it.
    div(context, mk(root.ent(), 200),
        box(scale, 422, 0, 858, 720)
            .with_on_draw_bg([](RectangleType r) { draw_map_background(r); })
            .with_debug_name("tn_map"));
    rect(10, 0, 0, 70, 720, navy, "tn_rail");
    const std::array<const char *, 6> rail_names{
        "Secure Tunnel", "VPN", "Protection", "Split routing", "Diagnostics", "Settings"};
    const std::array<float, 6> rail_y{19, 97, 156, 215, 274, 657};
    for (int i = 0; i < 6; ++i) {
      const bool active = i == 1;
      if (button(context, mk(root.ent(), 20 + i),
                 box(scale, 13, rail_y[i], 45, 45)
                     .with_label("")
                     .with_tooltip(rail_names[i]).with_accessible_name(rail_names[i])
                     .with_custom_background(active ? rail_active : afterhours::Color{0, 0, 0, 0})
                     .with_corner_radius(7.f * scale)
                     .with_on_draw_fg([i, active](RectangleType r) { draw_rail_icon(r, i, active); })
                     .with_debug_name("tn_rail_" + std::to_string(i)))) {
        const char *labels[6] = {"Secure Tunnel", "VPN", "Protection: not available",
                                 "Routing: not available", "Diagnostics selected", "Settings are not available right now"};
        local_status = labels[i];
        if (i == 4) open_diagnostics();
      }
    }

    div(context, mk(root.ent(), 30),
        box(scale, 70, 0, 352, 720)
            .with_custom_background(afterhours::Color{255, 255, 255, 255})
            .with_soft_shadow(5 * scale, 0, 20 * scale, afterhours::Color{18, 43, 66, 18})
            .with_debug_name("tn_sidebar"));
    text(31, "Secure Tunnel", 93, 20, 290, 27, 22, ink, TextAlignment::Left,
         "tn_title", "AtkinsonMockBold", -.6f);
    div(context, mk(root.ent(), 32), box(scale, 93, 66, 7, 7)
        .with_custom_background(link == Link::Up ? afterhours::Color{48, 160, 116, 255}
                                                 : afterhours::Color{199, 102, 84, 255})
        .with_roundness(1).with_ignore_pointer_events());
    text(33, state_word(link), 107, 62, 240, 16, 12, muted, TextAlignment::Left,
         "tn_state");
    text(34, hero_title(), 93, 84, 306, 60, 25, ink, TextAlignment::Left,
         "tn_hero", "AtkinsonMockBold", -.4f);
    if (button(context, mk(root.ent()),
               box(scale, 93, 157, 306, 44)
                   .with_label(connect_label())
                   .with_font("AtkinsonMockBold", pixels(14.f * scale))
                   .with_custom_text_color(afterhours::Color{255, 255, 255, 255})
                   .with_custom_background(link == Link::Up ? afterhours::Color{45, 144, 112, 255}
                                                            : blue)
                   .with_alignment(TextAlignment::Center)
                   .with_corner_radius(5.f * scale)
                   .with_debug_name("tn_connect"))) {
      toggle_connection();
    }
    text(36, std::string(picked_server ? "Selected server · " : "Fastest available server · ") +
                 servers[server_idx].place,
         93, 208, 306, 14, 11, muted, TextAlignment::Center, "tn_quick_place");
    auto search = text_input(context, mk(root.ent()), search_query,
                             box(scale, 93, 236, 306, 36)
                                 .with_font("AtkinsonMock", pixels(13.f * scale))
                                 .with_placeholder("Search locations")
                                 .with_accessible_name("Search VPN locations")
                                 .with_custom_text_color(afterhours::Color{85, 102, 126, 255})
                                 .with_custom_background(afterhours::Color{247, 248, 250, 255})
                                 .with_border(afterhours::Color{205, 212, 225, 255}, 1.f)
                                 // text_input reads padding, not text_inset, so
                                 // the inset left the magnifier on the placeholder.
                                 .with_padding(Padding{.top = pixels(5 * scale),
                                                       .left = pixels(35 * scale),
                                                       .bottom = pixels(5 * scale),
                                                       .right = pixels(11 * scale)})
                                 .with_corner_radius(5.f * scale)
                                 .with_debug_name("tn_search"));
    if (search) {
      local_status = search_query.empty() ? "Showing all 6 locations" :
                                            "Search filter applied locally";
    }
    div(context, mk(root.ent()),
        box(scale, 104, 246, 16, 16)
            .with_on_draw_fg([](RectangleType r) {
              const float s = r.width / 16.f;
              afterhours::draw_ring(r.x + 6.5f * s, r.y + 6.5f * s, 4.5f * s, 6 * s, 32,
                                    afterhours::Color{85, 102, 126, 255});
              afterhours::draw_line_ex({r.x + 11 * s, r.y + 11 * s}, {r.x + 15 * s, r.y + 15 * s},
                                       1.8f * s, afterhours::Color{85, 102, 126, 255});
            })
            .with_ignore_pointer_events());
    text(42, "ALL LOCATIONS", 97, 287, 180, 14, 11, muted,
         TextAlignment::Left, "tn_locations_label", "AtkinsonMock", 1.2f);
    text(43, std::to_string(visible_server_count()), 330, 287, 65, 14, 11, muted,
         TextAlignment::Right, "tn_locations_count");

    int visible_row = 0;
    for (size_t i = 0; i < servers.size(); ++i) {
      if (!server_visible(i))
        continue;
      const bool active = i == server_idx;
      const float y = 310.f + static_cast<float>(visible_row) * 46.f;
      ++visible_row;
      if (button(context, mk(root.ent(), 50 + static_cast<int>(i)),
                 box(scale, 93, y, 306, 46)
                     .with_label("")
                     .with_accessible_name(servers[i].place)
                     .with_custom_background(active ? pale : afterhours::Color{0, 0, 0, 0})
                     .with_corner_radius(5.f * scale)
                     .with_debug_name("tn_server_" + std::to_string(i)))) {
        server_idx = i;
        picked_server = true;
        local_status = std::string("Selected server - ") + servers[i].place;
      }
      div(context, mk(root.ent(), 80 + static_cast<int>(i)),
          box(scale, 102, y + 15, 24, 16)
              .with_on_draw_fg([i](RectangleType r) { draw_flag(r, i); })
              .with_ignore_pointer_events());
      text(90 + static_cast<int>(i), servers[i].place, 138, y + 6, 180, 16, 13,
           afterhours::Color{41, 58, 85, 255}, TextAlignment::Left,
           "tn_server_name_" + std::to_string(i), "AtkinsonMockBold");
      text(100 + static_cast<int>(i), servers[i].country, 138, y + 26, 180, 14, 11,
           muted, TextAlignment::Left, "tn_server_country_" + std::to_string(i));
      // Latency and chevron share one quiet right-hand line, as in the mock.
      text(110 + static_cast<int>(i), fmt::format("{} ms", servers[i].ms), 300, y + 16, 68, 14, 11,
           muted, TextAlignment::Right, "tn_server_ms_" + std::to_string(i));
      div(context, mk(root.ent(), 120 + static_cast<int>(i)), box(scale, 374, y + 13, 14, 20)
          .with_ignore_pointer_events()
          .with_on_draw_fg([muted](RectangleType r) { draw_chevron(r, muted); }));
    }
    if (visible_row == 0) {
      text(130, "No locations found", 102, 318, 240, 18, 13, muted, TextAlignment::Left,
           "tn_no_results", "AtkinsonMockBold");
      text(131, "Try city or country", 102, 340, 240, 14, 11,
           afterhours::Color{85, 102, 126, 255}, TextAlignment::Left,
           "tn_no_results_hint");
    }


    rect(140, 93, 591, 306, 1, afterhours::Color{229, 232, 240, 255}, "tn_protocol_rule");
    text(141, "Protocol", 98, 602, 144, 14, 11, muted,
         TextAlignment::Left, "tn_protocol_label");
    if (button(context, mk(root.ent(), 142),
               box(scale, 242, 590, 157, 38)
                   .with_label(protocols[protocol_idx])
                   .with_font("AtkinsonMock", pixels(11.f * scale))
                   .with_custom_text_color(afterhours::Color{72, 87, 116, 255})
                   .with_custom_background(afterhours::Color{0, 0, 0, 0})
                   .with_alignment(TextAlignment::Right).with_text_offset(-20 * scale, 0)
                   .with_tooltip("Protocol options").with_accessible_name("Protocol options")
                   .with_on_draw_fg([scale, muted](RectangleType r) {
                     draw_chevron({r.x + r.width - 16 * scale, r.y + 9 * scale,
                                   14 * scale, 20 * scale}, muted, 1);
                   })
                   .with_debug_name("tn_protocol"))) {
      protocol_idx = (protocol_idx + 1) % protocols.size();
      local_status = std::string("Protocol options - ") + protocols[protocol_idx];
    }

    div(context, mk(root.ent(), 208), box(scale, 449, 29, 20, 20)
        .with_ignore_pointer_events()
        .with_on_draw_fg([muted](RectangleType r) {
          const float s = r.width / 20.f, y = r.y + r.height / 2;
          const std::array<Vector2Type, 6> pts{{
              {r.x, y}, {r.x + 5 * s, y}, {r.x + 8 * s, y - 7 * s},
              {r.x + 12 * s, y + 7 * s}, {r.x + 15 * s, y}, {r.x + 20 * s, y}}};
          for (size_t i = 0; i + 1 < pts.size(); ++i)
            afterhours::draw_line_ex(pts[i], pts[i + 1], 1.8f * s, muted);
        }));
    text(201, "VPN", 475, 31, 120, 17, 14, muted, TextAlignment::Left, "tn_map_label");
    if (button(context, mk(root.ent()),
               box(scale, 1221, 23, 32, 32)
                   .with_label("GO")
                   .with_font("AtkinsonMockBold", pixels(11.f * scale))
                   .with_custom_text_color(afterhours::Color{84, 116, 157, 255})
                   .with_custom_background(afterhours::Color{219, 228, 243, 255})
                   .with_corner_radius(16.f * scale)
                   .with_alignment(TextAlignment::Center)
                   .with_tooltip("Account").with_accessible_name("Account")
                   .with_debug_name("tn_account"))) {
      show_details = true;
      details_title = "Account";
      details_body = "No account is signed in.";
    }
    div(context, mk(root.ent()),
        box(scale, 437, 141, 825, 390)
            .with_on_draw_fg([texture = map_texture, selected = server_idx](RectangleType r) {
              paint(texture, r);
              draw_server_dots(r, selected);
            })
            .with_debug_name("tn_world_map"));

    // No city labels: the selected card carries the only name on the map.
    // It follows the marker, tuned so Lisbon lands on the mock's 722,290.
    const float marker_x = 437 + server_points[server_idx].x * 825 / 740;
    const float marker_y = 141 + server_points[server_idx].y * 390 / 350;
    const float pin_x = std::clamp(marker_x - 107, 449.f, 1000.f);
    const float pin_y = std::clamp(marker_y + 25, 105.f, 440.f);
    div(context, mk(root.ent(), 210), box(scale, pin_x, pin_y, 262, 62)
        .with_custom_background(afterhours::Color{255, 255, 255, 255})
        .with_corner_radius(7 * scale)
        .with_soft_shadow(0, 6 * scale, 30 * scale, afterhours::Color{36, 55, 88, 48})
        .with_on_draw_fg([marker_x, pin_x, scale](RectangleType r) {
          const float caret = r.x + std::clamp(marker_x - pin_x, 18.f, 244.f) * scale;
          afterhours::draw_triangle({caret - 9 * scale, r.y}, {caret + 9 * scale, r.y},
                                    {caret, r.y - 9 * scale},
                                    afterhours::Color{255, 255, 255, 255});
        })
        .with_debug_name("tn_location_card"));
    div(context, mk(root.ent(), 211), box(scale, pin_x + 18, pin_y + 21, 28, 19)
        .with_on_draw_fg([idx = server_idx](RectangleType r) { draw_flag(r, idx); })
        .with_ignore_pointer_events());
    text(212, servers[server_idx].place, pin_x + 58, pin_y + 12, 170, 17, 14, ink,
         TextAlignment::Left, "tn_location_name", "AtkinsonMockBold");
    text(213, fmt::format("{} · {} · {} ms", servers[server_idx].country,
         servers[server_idx].tag, servers[server_idx].ms), pin_x + 58, pin_y + 35, 172, 14,
         11, muted, TextAlignment::Left, "tn_location_detail");
    div(context, mk(root.ent(), 209), box(scale, 0, 0, 1280, 720)
        .with_ignore_pointer_events()
        .with_on_draw_fg([pin_x, pin_y, scale](RectangleType r) {
          afterhours::draw_circle(
              static_cast<int>(r.x + (pin_x + 240) * scale),
              static_cast<int>(r.y + (pin_y + 31) * scale), 4.5f * scale,
              afterhours::Color{101, 128, 210, 255});
        }));

    // Centred in the map at the mock's width and bottom offset.
    const float card_x = 422 + (858 - 505) / 2.f, card_y = 720 - 111 - 101;
    div(context, mk(root.ent(), 220),
        box(scale, card_x, card_y, 505, 101)
            .with_custom_background(afterhours::Color{255, 255, 255, 186})
            .with_border(afterhours::Color{255, 255, 255, 255}, 1.f)
            .with_corner_radius(9.f * scale)
            .with_debug_name("tn_connection_card"));
    div(context, mk(root.ent(), 221),
        box(scale, card_x + 25, card_y + 24, 48, 53)
            .with_on_draw_fg([](RectangleType r) { draw_shield(r); })
            .with_ignore_pointer_events());
    text(222, link == Link::Up ? "You're connected securely." : "Privacy, wherever you go.",
         card_x + 92, card_y + 29, 390, 21, 17, ink, TextAlignment::Left, "tn_card_title",
         "AtkinsonMockBold");
    text(223, link == Link::Up ? std::string("Traffic is encrypted through ") + servers[server_idx].place + "."
                               : std::string("Connect to keep your internet traffic private."),
         card_x + 92, card_y + 57, 390, 15, 12, muted, TextAlignment::Left, "tn_card_copy");

    div(context, mk(root.ent(), 230), box(scale, 422, 648, 858, 72)
        .with_debug_name("tn_bottom"));
    rect(231, 422, 648, 858, 1, afterhours::Color{220, 228, 238, 255});
    text(232, "IP address", 451, 668, 124, 14, 11, muted);
    text(233, link == Link::Up ? "185.23.18.42" : "Not hidden", 451, 688, 154, 15, 12,
         muted, TextAlignment::Left, "tn_ip_value");
    text(234, "Connection", 554, 668, 200, 14, 11, muted);
    text(235, link == Link::Up ? servers[server_idx].tag : "No route", 554, 688, 200, 15,
         12, muted, TextAlignment::Left, "tn_route_value");
    if (button(context, mk(root.ent()), box(scale, 1101, 666, 150, 36)
        .with_label("View diagnostics").with_font("AtkinsonMock", pixels(11 * scale))
        .with_custom_text_color(muted).with_custom_background(afterhours::Color{0, 0, 0, 0})
        .with_alignment(TextAlignment::Right).with_text_offset(-16 * scale, 0)
        .with_on_draw_fg([scale, muted](RectangleType r) {
          draw_chevron({r.x + r.width - 14 * scale, r.y + 8 * scale, 14 * scale, 20 * scale},
                       muted, 2);
        })
        .with_debug_name("tn_diagnostics")))
      open_diagnostics();
    auto details = afterhours::modal::info(context, mk(entity), show_details,
        details_title, details_body, "Close");
    if (details) {
      const std::array<float, 1> widths{120};
      dialog_presentation::style(context, details.ent(), 620, 144, widths);
      details.ent().addComponentIfMissing<afterhours::HasColor>(navy).set(navy);
    }

  }
};

REGISTER_EXAMPLE_SCREEN(secure_tunnel, "App Mockups",
                        "Tunnel client: desktop VPN map and local simulation",
                        SecureTunnelMockup)
