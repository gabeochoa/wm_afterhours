#pragma once

#include "../../external.h"
#include "../../input_mapping.h"
#include "../ExampleScreenRegistry.h"
#include <afterhours/ah.h>
#include <afterhours/src/plugins/files.h>
#include <afterhours/src/plugins/modal.h>
#include <afterhours/src/plugins/ui/text_input/text_input.h>
#include <array>
#include <cctype>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

struct AIMButtonStyle {
  afterhours::Color fill{212, 208, 200, 255};
  float size = 12;
  bool strong = false;
  TextAlignment align = TextAlignment::Center;
  float dx = 0, dy = 0;
  bool bottom = true;
};

struct AIMChatDemo : ScreenSystem<UIContext<InputAction>> {
  struct Message { std::string sender, text; bool bold = false; int color = 0; };
  struct Buddy {
    std::string name;
    std::vector<Message> messages;
    std::string draft;
    bool blocked = false;
    int warning = 0;
  };
  enum class Dialog { None, Warn, Block, Info, Help, Fonts, Clear, File, Edit, Insert, People, Start };
  std::array<Buddy, 4> buddies{{
      {"SmarterChild", {{"SmarterChild", "hey whats up"}, {"coolkid2001", "nm u?"},
                       {"SmarterChild", "just chillin. did u see that new movie?"}}},
      {"sk8ergirl88", {}}, {"xXguitarguyXx", {}}, {"Friends room", {}}}};
  size_t selected = 0, selected_buddy = 0;
  std::string my_name = "coolkid2001", message_input;
  bool chat_open = true, buddy_open = true, maximized = false, away = false;
  bool setup = false, bold = false, replace_composer = false, scroll_bottom = false;
  bool show_log = true;
  std::array<bool, 4> groups_open{true, false, false, false};
  enum class Glyph { None, Minimize, Maximize, Close, Down, Right, Color, Link,
                     Window, People, Document, Grid, Sun, Pawn, Warn, Block,
                     Mail, Start, Resize, Mnemonic };
  int color = 0, text_size = 15;
  Dialog dialog = Dialog::None;
  bool loaded = false;
  float scale = 1;
  std::array<raylib::Texture2D, 4> art{};
  const afterhours::Color ink{17, 17, 17, 255}, face{212, 208, 200, 255};
  const afterhours::Color white{255, 255, 255, 255}, blue{0, 0, 128, 255};
  const std::array<afterhours::Color, 3> message_colors{{{0, 0, 255, 255}, {180, 20, 20, 255}, {0, 110, 65, 255}}};

  void load() {
    if (loaded) return;
    const std::array<const char *, 4> names{"runner", "smiley", "computer", "folder"};
    for (size_t i = 0; i < art.size(); ++i) {
      art[i] = afterhours::load_texture(afterhours::files::get_resource_path("images",
          std::string("aim_chat/") + names[i] + ".png").string().c_str());
      afterhours::set_texture_filter(art[i], i >= 2 ? raylib::TEXTURE_FILTER_POINT : raylib::TEXTURE_FILTER_BILINEAR);
    }
    loaded = true;
  }
  ComponentConfig box(float x, float y, float w, float h) const {
    return ComponentConfig{}.with_size({pixels(w * scale), pixels(h * scale)})
        .with_absolute_position(x * scale, y * scale).with_background(Theme::Usage::None)
        .with_corner_radius(0);
  }
  // The mock's `2px outset #eee` / `2px inset #eee` (windows use #f7f7f7,
  // the status well 1px). A browser derives the shadow side from that base,
  // so keep the base as the light side and pair it with mid gray.
  static void bevel(RectangleType r, bool inset, float s, float t = 2,
                    afterhours::Color base = {238, 238, 238, 255},
                    bool bottom = true) {
    afterhours::Color light = base, dark{112, 112, 112, 255};
    if (inset) std::swap(light, dark);
    const float w = t * s;
    afterhours::draw_rectangle({r.x, r.y, r.width, w}, light);
    afterhours::draw_rectangle({r.x, r.y, w, r.height}, light);
    if (bottom) afterhours::draw_rectangle({r.x, r.y + r.height - w, r.width, w}, dark);
    afterhours::draw_rectangle({r.x + r.width - w, r.y, w, r.height}, dark);
  }
  static void window_shadow(RectangleType r, float s) {
    afterhours::draw_rectangle({r.x + 3 * s, r.y + 5 * s, r.width, r.height},
                               {0, 84, 82, 102});
  }
  ElementResult label(UIContext<InputAction> &c, afterhours::Entity &p, int id,
                      const std::string &text, float x, float y, float w, float h,
                      float size, afterhours::Color color, const std::string &name = "",
                      bool strong = false, int layer = 0,
                      TextAlignment align = TextAlignment::Left, bool shadow = false) {
    return div(c, mk(p, id), box(x, y, w, h).with_label(text)
        .with_font(strong ? "AtkinsonMockBold" : "AtkinsonMock", h720(size))
        .with_text_shadow(shadow ? afterhours::Color{0, 0, 0, 255} : afterhours::Color{0, 0, 0, 0},
                          scale, scale)
        .with_render_layer(layer)
        .with_custom_text_color(color).with_alignment(align)
        .with_ignore_pointer_events().with_debug_name(name));
  }
  static void draw_glyph(RectangleType r, Glyph glyph, float s, afterhours::Color color) {
    const float x = r.x + r.width / 2, y = r.y + r.height / 2;
    const auto line = [&](float ax, float ay, float bx, float by) {
      afterhours::draw_line_ex({x + ax * s, y + ay * s}, {x + bx * s, y + by * s}, s, color);
    };
    switch (glyph) {
    case Glyph::Minimize: line(-4, 4, 4, 4); line(-4, 3, 4, 3); return;
    case Glyph::Maximize:
      afterhours::draw_rectangle_lines_ex({x - 4 * s, y - 4 * s, 9 * s, 9 * s}, s, color);
      line(-4, -2, 5, -2); return;
    case Glyph::Close: line(-4, -4, 4, 4); line(-4, 4, 4, -4); return;
    case Glyph::Down:
      afterhours::draw_triangle({x - 4 * s, y - 2 * s}, {x, y + 3 * s}, {x + 4 * s, y - 2 * s}, color); return;
    case Glyph::Right:
      afterhours::draw_triangle({x - 2 * s, y - 4 * s}, {x - 2 * s, y + 4 * s}, {x + 3 * s, y}, color); return;
    case Glyph::Color:
      afterhours::draw_rectangle({r.x + 4 * s, r.y + r.height - 4 * s, r.width - 8 * s, 2 * s}, color); return;
    case Glyph::Link:
      afterhours::draw_rectangle_lines_ex({x - 7 * s, y - 2 * s, 9 * s, 6 * s}, s, color);
      afterhours::draw_rectangle_lines_ex({x - 1 * s, y - 5 * s, 9 * s, 6 * s}, s, color);
      line(-2, 1, 3, -2); return;
    // Period glyphs the bundled faces don't carry, drawn at the rect the
    // caller gives them so they scale with the window.
    case Glyph::Window:
      afterhours::draw_rectangle_lines_ex({x - 9 * s, y - 9 * s, 18 * s, 18 * s}, 2 * s, color);
      afterhours::draw_rectangle({x - 9 * s, y - 9 * s, 18 * s, 5 * s}, color);
      afterhours::draw_rectangle({x - 3 * s, y - 1 * s, 6 * s, 6 * s}, color); return;
    case Glyph::People:
      afterhours::draw_circle(static_cast<int>(x - 4 * s), static_cast<int>(y - 5 * s), 4 * s, color);
      afterhours::draw_circle(static_cast<int>(x + 6 * s), static_cast<int>(y - 5 * s), 3 * s, color);
      afterhours::draw_ellipse(static_cast<int>(x - 4 * s), static_cast<int>(y + 7 * s), 7 * s, 5 * s, color);
      afterhours::draw_ellipse(static_cast<int>(x + 7 * s), static_cast<int>(y + 7 * s), 5 * s, 4 * s, color); return;
    case Glyph::Document:
      afterhours::draw_rectangle_lines_ex({x - 7 * s, y - 10 * s, 14 * s, 20 * s}, 2 * s, color);
      line(-4, -4, 4, -4); line(-4, 0, 4, 0); line(-4, 4, 1, 4); return;
    case Glyph::Grid:
      afterhours::draw_rectangle_lines_ex({x - 9 * s, y - 9 * s, 18 * s, 18 * s}, 2 * s, color);
      line(0, -9, 0, 9); line(-9, 0, 9, 0); return;
    case Glyph::Sun:
      afterhours::draw_circle(static_cast<int>(x), static_cast<int>(y), 4 * s, {214, 154, 0, 255});
      for (int i = 0; i < 8; ++i) {
        const float a = i * 3.14159265f / 4, ca = std::cos(a), sa = std::sin(a);
        afterhours::draw_line_ex({x + 6 * ca * s, y + 6 * sa * s},
                                 {x + 8.5f * ca * s, y + 8.5f * sa * s}, 1.5f * s,
                                 {214, 154, 0, 255});
      }
      return;
    case Glyph::Pawn:
      afterhours::draw_circle(static_cast<int>(x), static_cast<int>(y - 5 * s), 3.5f * s, color);
      afterhours::draw_triangle({x - 2 * s, y - 2 * s}, {x - 5 * s, y + 5 * s},
                                {x + 5 * s, y + 5 * s}, color);
      afterhours::draw_triangle({x + 2 * s, y - 2 * s}, {x - 5 * s, y + 5 * s},
                                {x + 5 * s, y + 5 * s}, color);
      afterhours::draw_rectangle({x - 6 * s, y + 5 * s, 12 * s, 3 * s}, color); return;
    case Glyph::Warn:
      afterhours::draw_triangle({x, y - 9 * s}, {x - 9 * s, y + 8 * s},
                                {x + 9 * s, y + 8 * s}, {245, 197, 0, 255});
      afterhours::draw_triangle_lines({x, y - 9 * s}, {x - 9 * s, y + 8 * s},
                                      {x + 9 * s, y + 8 * s}, color);
      afterhours::draw_rectangle({x - s, y - 3 * s, 2 * s, 6 * s}, color);
      afterhours::draw_rectangle({x - s, y + 5 * s, 2 * s, 2 * s}, color); return;
    case Glyph::Block:
      afterhours::draw_ring(x, y, 6.5f * s, 9 * s, 32, {190, 30, 30, 255});
      afterhours::draw_line_ex({x - 6 * s, y + 6 * s}, {x + 6 * s, y - 6 * s},
                               2.5f * s, {190, 30, 30, 255}); return;
    case Glyph::Mail:
      afterhours::draw_rectangle({x - 9 * s, y - 6 * s, 18 * s, 13 * s}, {255, 255, 255, 255});
      afterhours::draw_rectangle_lines_ex({x - 9 * s, y - 6 * s, 18 * s, 13 * s}, s, color);
      line(-9, -6, 0, 2); line(9, -6, 0, 2); return;
    case Glyph::Start: {
      const std::array<afterhours::Color, 4> panes{{
          {0, 123, 58, 255}, {0, 150, 72, 255}, {0, 105, 50, 255}, {0, 135, 65, 255}}};
      for (int i = 0; i < 4; ++i)
        afterhours::draw_rectangle({x + (i % 2 ? 1 : -8) * s,
                                    y + (i / 2 ? 1 : -8) * s, 7 * s, 7 * s}, panes[i]);
      return;
    }
    case Glyph::Resize:
      for (int i = 0; i < 3; ++i)
        afterhours::draw_line_ex({r.x + r.width - (3 + i * 4) * s, r.y + r.height - 2 * s},
                                 {r.x + r.width - 2 * s, r.y + r.height - (3 + i * 4) * s},
                                 s, {128, 128, 128, 255});
      return;
    case Glyph::Mnemonic:
      afterhours::draw_rectangle({r.x + 5 * s, y + 7 * s, 8 * s, s}, color); return;
    case Glyph::None: return;
    }
  }
  ElementResult action(UIContext<InputAction> &c, afterhours::Entity &p, int id,
                       const std::string &text, float x, float y, float w, float h,
                       const std::string &name, bool down = false, bool disabled = false,
                       bool flat = false, Glyph glyph = Glyph::None,
                       AIMButtonStyle style = {}) {
    const bool modal_action = name.starts_with("aim_dialog_") ||
                              name.starts_with("aim_menu_action_") || name == "aim_demo_log";
    return button(c, mk(p, id), box(x, y, w, h).with_label(text)
        .with_font(style.strong ? "AtkinsonMockBold" : "AtkinsonMock", h720(style.size))
        .with_alignment(style.align).with_text_offset(style.dx * scale, style.dy * scale)
        .with_custom_text_color(ink).with_custom_background(style.fill)
        .with_on_draw_fg([down, flat, glyph, bottom = style.bottom, s = scale,
                          color = glyph == Glyph::Color ? message_colors[color]
                                : glyph == Glyph::Window || glyph == Glyph::People ||
                                          glyph == Glyph::Document || glyph == Glyph::Grid
                                      ? afterhours::Color{32, 61, 112, 255}
                                      : ink](RectangleType r) {
          if (!flat || down) bevel(r, down, s, 2, {238, 238, 238, 255}, bottom);
          RectangleType g = r;
          if (glyph == Glyph::Window || glyph == Glyph::People ||
              glyph == Glyph::Document || glyph == Glyph::Grid)
            g = {r.x, r.y, r.width, 26 * s};
          else if (glyph == Glyph::Warn || glyph == Glyph::Block || glyph == Glyph::Mail)
            g = {r.x + 4 * s, r.y + (r.height - 19 * s) / 2, 19 * s, 19 * s};
          else if (glyph == Glyph::Sun || glyph == Glyph::Start)
            g = {r.x + 4 * s, r.y + (r.height - 18 * s) / 2, 18 * s, 18 * s};
          draw_glyph(g, glyph, s, color);
        })
        .with_disabled(disabled || (dialog != Dialog::None && !modal_action)).with_click_activation(ClickActivationMode::Release)
        .with_debug_name(name));
  }
  void image(UIContext<InputAction> &c, afterhours::Entity &p, int id, int i,
             float x, float y, float w, float h) {
    div(c, mk(p, id), box(x, y, w, h).with_ignore_pointer_events()
        .with_on_draw_bg([texture = art[i]](RectangleType r) {
          afterhours::draw_texture_pro(texture, {0, 0, static_cast<float>(texture.width),
              static_cast<float>(texture.height)}, r, {0, 0}, 0, raylib::WHITE);
        }));
  }
  void title(UIContext<InputAction> &c, afterhours::Entity &p, const std::string &text,
             float w, bool conversation) {
    div(c, mk(p), box(5, 5, w - 10, 25)
        .with_on_draw_bg([](RectangleType r) {
          afterhours::draw_rectangle_gradient_h(r, raylib::Color{0, 0, 128, 255},
                                                raylib::Color{16, 132, 207, 255});
        }).with_ignore_pointer_events());
    label(c, p, 901, text, 10, 7, w - 90, 21, 13, white, "", true);
    const std::string prefix = conversation ? "aim_chat_" : "aim_buddy_";
    if (action(c, p, 902, "", w - 68, 8, 19, 19, prefix + "minimize", false, false, false, Glyph::Minimize)) {
      if (conversation) chat_open = false; else buddy_open = false;
    }
    if (action(c, p, 903, "", w - 47, 8, 19, 19, prefix + "maximize", false, !conversation, false, Glyph::Maximize))
      maximized = !maximized;
    if (action(c, p, 904, "", w - 26, 8, 19, 19, prefix + "close", false, false, false, Glyph::Close)) {
      if (conversation) chat_open = false; else buddy_open = false;
    }
  }
  void sync_composer(afterhours::Entity &e) {
    auto &st = e.get<afterhours::text_input::HasTextAreaState>();
    st.storage.data = message_input;
    st.cursor_position = message_input.size();
    st.clear_selection();
    st.rebuild_line_index();
  }
  void send_message(afterhours::Entity &e) {
    if (buddies[selected].blocked || dialog != Dialog::None) return;
    while (!message_input.empty() && std::isspace(static_cast<unsigned char>(message_input.back())))
      message_input.pop_back();
    if (message_input.empty()) return;
    buddies[selected].messages.push_back({my_name, message_input, bold, color});
    message_input.clear(); buddies[selected].draft.clear();
    sync_composer(e); scroll_bottom = true;
  }
  void choose(size_t i) {
    buddies[selected].draft = message_input;
    selected = i;
    if (i < 3) selected_buddy = i;
    message_input = buddies[i].draft;
    replace_composer = true; chat_open = true; scroll_bottom = true;
  }

  void for_each_with(afterhours::Entity &entity, UIContext<InputAction> &c, float) override {
    load(); scale = c.screen_height / 720.f;
    Theme theme; theme.font = ink; theme.darkfont = ink; theme.background = face;
    theme.surface = face; theme.secondary = white; theme.primary = blue; theme.accent = blue; theme.corner_radius = 0; theme.roundness = 0;
    c.set_theme(theme); c.scaling_mode = ScalingMode::Proportional;
    UIStylingDefaults::get().set_default_font("AtkinsonMock", h720(13));
    auto root = div(c, mk(entity), box(0, 0, 1280, 720).with_custom_background({0, 130, 128, 255}).with_debug_name("aim_desktop"));
    image(c, root.ent(), 0, 2, 39, 20, 40, 32);
    label(c, root.ent(), 1, "My Computer", 11, 57, 95, 17, 12, white, "", false, 0, TextAlignment::Center, true);
    image(c, root.ent(), 2, 3, 39, 113, 40, 32);
    label(c, root.ent(), 3, "My Documents", 8, 150, 101, 17, 12, white, "", false, 0, TextAlignment::Center, true);
    image(c, root.ent(), 4, 0, 34, 203, 50, 50);
    label(c, root.ent(), 5, "AOL Instant", 11, 258, 95, 17, 12, white, "", false, 0, TextAlignment::Center, true);
    label(c, root.ent(), 6, "Messenger", 11, 275, 95, 17, 12, white, "", false, 0, TextAlignment::Center, true);
    if (buddy_open) build_buddy(c, root.ent());
    if (chat_open) build_chat(c, root.ent());
    div(c, mk(root.ent()), box(0, 687, 1280, 33).with_custom_background({195, 195, 195, 255})
        .with_on_draw_fg([s = scale](RectangleType r) {
          afterhours::draw_rectangle({r.x, r.y, r.width, 2 * s}, {255, 255, 255, 255});
        }));
    if (action(c, root.ent(), 501, "Start", 3, 691, 72, 26, "aim_start", false, false, false,
               Glyph::Start, {.size = 14, .strong = true, .dx = 10})) dialog = Dialog::Start;
    // Only the front window's task is sunken; both tasks stay #d4d4d4.
    if (action(c, root.ent(), 502, buddies[selected].name + (selected == 3 ? " - Chat Room" : " - Instant Message"), 81, 691, 228, 25, "aim_restore_chat", chat_open, false, false, Glyph::None,
               {.fill = {212, 212, 212, 255}, .align = TextAlignment::Left, .dx = 33})) chat_open = true;
    if (action(c, root.ent(), 503, "Buddy List", 315, 691, 190, 25, "aim_restore_buddies", !chat_open && buddy_open, false, false, Glyph::None,
               {.fill = {212, 212, 212, 255}, .align = TextAlignment::Left, .dx = 33})) buddy_open = true;
    image(c, root.ent(), 505, 0, 89, 692, 20, 23);
    image(c, root.ent(), 506, 0, 323, 692, 20, 23);
    div(c, mk(root.ent()), box(1182, 691, 95, 26).with_ignore_pointer_events()
        .with_on_draw_fg([s = scale](RectangleType r) {
          bevel(r, true, s, 2, {221, 221, 221, 255});
          const float x = r.x + 13 * s, y = r.y + r.height / 2;
          afterhours::draw_rectangle({x, y - 3 * s, 4 * s, 6 * s}, {70, 70, 70, 255});
          afterhours::draw_triangle({x + 4 * s, y}, {x + 11 * s, y - 6 * s},
                                    {x + 11 * s, y + 6 * s}, {70, 70, 70, 255});
        }));
    label(c, root.ent(), 504, "2:03 PM", 1210, 694, 60, 20, 12, ink);
    build_dialog(c, root.ent());
  }

  void build_buddy(UIContext<InputAction> &c, afterhours::Entity &root) {
    auto panel = div(c, mk(root, 100), box(150, 58, 297, 566).with_custom_background(face)
        .with_on_draw_bg([s = scale](RectangleType r) { window_shadow(r, s); })
        .with_on_draw_fg([s = scale](RectangleType r) { bevel(r, false, s, 2, {247, 247, 247, 255}); }).with_debug_name("aim_buddy_window"));
    auto &p = panel.ent(); title(c, p, "AOL Instant Messenger", 297, false);
    const AIMButtonStyle menu{.size = 13, .align = TextAlignment::Left, .dx = 5};
    if (action(c, p, 0, "My AIM", 7, 32, 66, 23, "aim_my_menu", false, false, true, Glyph::None, menu)) dialog = Dialog::Fonts;
    if (action(c, p, 1, "People", 73, 32, 58, 23, "aim_people_menu", false, false, true, Glyph::None, menu)) { choose(selected_buddy); dialog = Dialog::People; }
    if (action(c, p, 2, "Help", 131, 32, 44, 23, "aim_help", false, false, true, Glyph::None, menu)) dialog = Dialog::Help;
    div(c, mk(p), box(5, 56, 287, 90).with_custom_background({226, 220, 202, 255}));
    image(c, p, 4, 0, 21, 64, 68, 76);
    label(c, p, 5, "AOL Instant", 92, 68, 190, 21, 18, {32, 41, 127, 255}, "", true);
    label(c, p, 6, "Messenger", 92, 89, 190, 21, 18, {32, 41, 127, 255}, "", true);
    label(c, p, 7, my_name, 92, 118, 180, 16, 12, {51, 51, 51, 255});
    div(c, mk(p), box(10, 183, 277, 214).with_custom_background(white)
        .with_on_draw_fg([s = scale](RectangleType r) { bevel(r, true, s); }));
    // No bottom edge on either tab, and the white active one sits a pixel
    // low so it merges into the well the way the mock's `top:1px` does.
    if (action(c, p, 8, "Buddy List", 10, setup ? 158 : 159, 92, 25, "aim_list", false, false, false,
               Glyph::None, {.fill = setup ? face : white, .bottom = false})) setup = false;
    if (action(c, p, 9, "List Setup", 102, setup ? 159 : 158, 93, 25, "aim_setup", false, false, false,
               Glyph::None, {.fill = setup ? white : face, .bottom = false})) { choose(selected_buddy); setup = true; }
    if (setup) label(c, p, 11, "Select a buddy to manage", 20, 192, 252, 22, 13, ink);
    else group(c, p, 0, "Buddies", "(3/8)", 192);
    if (setup || groups_open[0]) {
      for (size_t i = 0; i < 3; ++i) {
        const bool picked = selected_buddy == i;
        if (button(c, mk(p, 20 + static_cast<int>(i)), box(29, 217 + i * 23, 245, 21)
            .with_label("")
            .with_font("AtkinsonMock", h720(13)).with_custom_background(picked ? blue : white)
            .with_custom_text_color(picked ? white : ink).with_alignment(TextAlignment::Left)
            .with_disabled(dialog != Dialog::None)
            .with_click_activation(ClickActivationMode::Release).with_debug_name("aim_buddy_" + std::to_string(i)))) choose(i);
        div(c, mk(p, 60 + static_cast<int>(i)), box(32, 217 + i * 23, 16, 21)
            .with_ignore_pointer_events()
            .with_on_draw_fg([s = scale, color = buddies[i].blocked && !picked
                                                       ? afterhours::Color{128, 128, 128, 255}
                                                       : picked ? white : ink](RectangleType r) {
              draw_glyph(r, Glyph::Pawn, s, color);
            }));
        label(c, p, 70 + static_cast<int>(i), buddies[i].name + (buddies[i].blocked ? " (blocked)" : ""),
              50, 217 + i * 23, 220, 21, 13, picked ? white : ink);
      }
    }
    if (setup) {
      if (action(c, p, 30, buddies[selected].blocked ? "Unblock buddy" : "Block buddy", 28, 310, 245, 28, "aim_setup_block")) dialog = Dialog::Block;
      if (action(c, p, 31, "Buddy information", 28, 346, 245, 28, "aim_setup_info")) dialog = Dialog::Info;
    } else {
      group(c, p, 1, "Family", "(0/3)", 290);
      group(c, p, 2, "Co-Workers", "(0/4)", 313);
      group(c, p, 3, "Offline", "(12)", 336);
    }
    // Flat icons over labels, spread with space-around; the buttons stay
    // for their hit targets and focus rings.
    const std::array<const char *, 4> buttons{"IM", "Chat", "Info", "Setup"};
    const std::array<Glyph, 4> icons{Glyph::Window, Glyph::People, Glyph::Document, Glyph::Grid};
    for (int i = 0; i < 4; ++i)
      if (action(c, p, 40 + i, buttons[i], 16 + i * 67, 410, 64, 41, "aim_buddy_action_" + std::to_string(i),
                 false, false, true, icons[i], {.size = 11, .dy = 14})) {
        if (i == 0) choose(selected_buddy);
        else if (i == 1) { choose(3); setup = false; }
        else if (i == 2) { choose(selected_buddy); dialog = Dialog::Info; }
        else { choose(selected_buddy); setup = !setup; }
      }
    if (action(c, p, 50, away ? "Away - be right back" : "I'm Available", 12, 461, 273, 30, "aim_availability", true,
               false, false, Glyph::Sun, {.fill = white, .align = TextAlignment::Left, .dx = 27})) away = !away;
    div(c, mk(p), box(away ? 162 : 122, 465, 16, 22).with_ignore_pointer_events()
        .with_on_draw_fg([s = scale, color = ink](RectangleType r) { draw_glyph(r, Glyph::Down, s, color); }));
    div(c, mk(p), box(12, 502, 273, 50).with_custom_background({23, 66, 162, 255}));
    label(c, p, 52, "AOL", 24, 508, 72, 38, 30, white, "", true);
    label(c, p, 53, "You've got a friend.", 102, 518, 174, 18, 12, white);
  }

  void group(UIContext<InputAction> &c, afterhours::Entity &p, int index,
             const std::string &name, const std::string &count, float y) {
    const bool open = groups_open[index];
    if (button(c, mk(p, 100 + index), box(20, y, 254, 22).with_custom_background(white)
        .with_label("").with_disabled(dialog != Dialog::None)
        .with_click_activation(ClickActivationMode::Release).with_debug_name("aim_group_" + std::to_string(index)))) {
      if (index > 0)
        for (int other = 1; other < 4; ++other) groups_open[other] = false;
      groups_open[index] = !open;
    }
    div(c, mk(p, 110 + index), box(20, y, 16, 22).with_ignore_pointer_events()
        .with_on_draw_fg([open, s = scale, color = ink](RectangleType r) {
          draw_glyph(r, open ? Glyph::Down : Glyph::Right, s, color);
        }));
    label(c, p, 120 + index, name + " " + count, 34, y, 240, 22, 13, ink);
    if (!open || index == 0) return;
    label(c, p, 130 + index, name + ": all contacts offline", 20, 363, 260, 18, 11, ink);
  }

  void build_chat(UIContext<InputAction> &c, afterhours::Entity &root) {
    const float x = maximized ? 225 : 493, y = maximized ? 30 : 90;
    const float w = maximized ? 1020 : 636, h = maximized ? 630 : 551;
    auto window = div(c, mk(root), box(x, y, w, h).with_custom_background(face)
        .with_on_draw_bg([s = scale](RectangleType r) { window_shadow(r, s); })
        .with_on_draw_fg([s = scale](RectangleType r) { bevel(r, false, s, 2, {247, 247, 247, 255}); }).with_debug_name("aim_window"));
    auto &p = window.ent(); auto &buddy = buddies[selected];
    title(c, p, buddy.name + (selected == 3 ? " - Chat Room" : " - Instant Message"), w, true);
    const std::array<const char *, 4> menus{"File", "Edit", "Insert", "People"};
    const std::array<Dialog, 4> dialogs{Dialog::File, Dialog::Edit, Dialog::Insert, Dialog::People};
    const std::array<float, 4> menu_x{7, 47, 87, 141}, menu_w{40, 40, 54, 58};
    for (int i = 0; i < 4; ++i)
      if (action(c, p, i, menus[i], menu_x[i], 32, menu_w[i], 23, "aim_menu_" + std::to_string(i), false, selected == 3 && i == 3, true,
                 Glyph::Mnemonic, {.size = 13, .align = TextAlignment::Left, .dx = 5})) dialog = dialogs[i];
    image(c, p, 10, 1, 15, 66, 44, 44);
    div(c, mk(p, 15), box(15, 66, 44, 44).with_ignore_pointer_events()
        .with_on_draw_fg([s = scale](RectangleType r) {
          afterhours::draw_rectangle_lines_ex(r, s, {211, 186, 17, 255});
        }));
    label(c, p, 11, buddy.name, 71, 69, 235, 18, 14, selected == 3 ? ink : afterhours::Color{201, 0, 0, 255}, "", true);
    label(c, p, 12, selected == 3 ? "Local chat room" : buddy.blocked ? "Blocked" : "Available", 82, 93, 186, 15, 11, ink, "aim_buddy_status");
    div(c, mk(p, 13), box(72, 97, 7, 7).with_custom_background(buddy.blocked ? afterhours::Color{160, 160, 160, 255} : afterhours::Color{0, 140, 0, 255}).with_roundness(1));
    if (selected != 3) label(c, p, 14, fmt::format("Warning level: {}%", buddy.warning), 300, 80, w - 315, 16, 11, {75, 75, 75, 255}, "aim_warning_level", false, 0, TextAlignment::Right);
    auto history = vstack(c, mk(p), box(12, 121, w - 24, h - 336)
        .with_custom_background(white).with_padding(Padding{.top = pixels(9 * scale), .left = pixels(8 * scale),
              .bottom = pixels(8 * scale), .right = pixels(8 * scale)})
        .with_on_draw_fg([s = scale](RectangleType r) { bevel(r, true, s); })
        .with_overflow(dialog == Dialog::None ? Overflow::Scroll : Overflow::Hidden, Axis::Y).with_debug_name("chat_area"));
    if (history.ent().has<HasScrollView>()) {
      auto &scroll = history.ent().get<HasScrollView>();
      scroll.vertical_enabled = dialog == Dialog::None;
      scroll.horizontal_enabled = false;
    }
    int index = 0;
    for (const auto &message : buddy.messages) {
      const auto name_color = message.sender == my_name ? message_colors[message.color] : afterhours::Color{201, 0, 0, 255};
      div(c, mk(history.ent(), index++), ComponentConfig{}
          .with_size({percent(1), Size{Dim::Text, 0, 1}})
          .with_styled_label({TextSpan{message.sender + ": ", name_color, afterhours::colors::FontWeight::Bold},
                              TextSpan{message.text, ink,
                                       message.bold ? afterhours::colors::FontWeight::Bold : afterhours::colors::FontWeight::Regular}})
          .with_font("AtkinsonMock", h720(15)).with_line_height(pixels(20 * scale))
          .with_text_overflow(TextOverflow::Wrap).with_alignment(TextAlignment::Left)
          .with_margin(Margin{.bottom = pixels(9 * scale)}).with_background(Theme::Usage::None)
          .with_ignore_pointer_events());
    }
    // The pasted log lives in the history, as it does in the mock; the File
    // menu holds the toggle, so nothing lost its control.
    const bool pasted_visible = show_log && selected == 0 && !buddy.messages.empty();
    if (pasted_visible) {
      auto pasted = div(c, mk(history.ent(), 2000), ComponentConfig{}
          .with_size({percent(1), pixels(23 * scale)})
          .with_custom_background({244, 243, 235, 255}).with_corner_radius(0)
          .with_overflow(dialog == Dialog::None ? Overflow::Scroll : Overflow::Hidden, Axis::X)
          .with_debug_name("pasted_log"));
      if (pasted.ent().has<HasScrollView>()) {
        auto &scroll = pasted.ent().get<HasScrollView>();
        scroll.horizontal_enabled = dialog == Dialog::None;
        scroll.vertical_enabled = false;
      }
      div(c, mk(pasted.ent(), 0), box(4, 0, 1350, 23)
          .with_label("14:02:11 GET /index.html 200 | 14:02:12 GET /style.css 200 | 14:02:14 POST /api/send 500")
          .with_font("DGOneMock", h720(11)).with_custom_text_color(ink)
          .with_alignment(TextAlignment::Left).with_ignore_pointer_events()
          .with_debug_name("pasted_log_line"));
    }
    div(c, mk(history.ent(), 2001), ComponentConfig{}.with_size({percent(1), pixels(15 * scale)})
        .with_label(buddy.messages.empty() ? "No messages yet. Start the conversation." : "Last message received at 2:02 PM.")
        .with_font("AtkinsonMock", h720(11)).with_custom_text_color({88, 88, 88, 255})
        .with_margin(Margin{.top = pixels((pasted_visible ? 15 : 6) * scale)})
        .with_alignment(TextAlignment::Left).with_background(Theme::Usage::None).with_ignore_pointer_events());
    if (scroll_bottom && history.ent().has<HasScrollView>()) {
      auto &scroll = history.ent().get<HasScrollView>();
      scroll.scroll_offset.y = std::max(0.f, scroll.content_size.y - scroll.viewport_or_zero().y);
      scroll_bottom = false;
    }
    const float format_y = h - 215;
    const AIMButtonStyle format{.size = 16}, format_bold{.size = 16, .strong = true};
    if (action(c, p, 30, "A", 14, format_y + 3, 23, 23, "aim_font_size", false, false, true, Glyph::None, format_bold)) {
      text_size = text_size == 18 ? 13 : text_size + 1;
    }
    if (action(c, p, 31, "B", 40, format_y + 3, 23, 23, "aim_bold", bold, false, true, Glyph::None, format_bold)) bold = !bold;
    if (action(c, p, 32, "I", 66, format_y + 3, 23, 23, "aim_italic", false, false, true, Glyph::None, format)) dialog = Dialog::Fonts;
    if (action(c, p, 33, "U", 92, format_y + 3, 23, 23, "aim_underline", false, false, true, Glyph::None, format)) dialog = Dialog::Fonts;
    if (action(c, p, 34, "A", 130, format_y + 3, 23, 23, "aim_color", color != 0, false, true, Glyph::Color, format)) color = (color + 1) % 3;
    if (action(c, p, 35, "", 156, format_y + 3, 23, 23, "aim_smiley", false, false, true)) {
      message_input += " :-)"; replace_composer = true;
    }
    if (action(c, p, 36, "", 182, format_y + 3, 23, 23, "aim_link", false, false, true, Glyph::Link)) dialog = Dialog::Insert;
    image(c, p, 38, 1, 159, format_y + 6, 17, 17);
    div(c, mk(p, 80), box(122, format_y + 5, 1, 20)
        .with_custom_background({153, 153, 153, 255}).with_ignore_pointer_events());
    div(c, mk(p, 37), box(14, h - 184, w - 30, 14)
        .with_styled_label({TextSpan{"Send to: ", ink, afterhours::colors::FontWeight::Regular},
                            TextSpan{buddy.name, ink, afterhours::colors::FontWeight::Bold}})
        .with_font("AtkinsonMock", h720(11)).with_alignment(TextAlignment::Left)
        .with_ignore_pointer_events());
    const std::string replacement = replace_composer ? message_input : std::string{};
    auto composer = afterhours::text_input::text_area(c, mk(p), message_input,
        box(12, h - 166, w - 24, 79).with_custom_background(white)
        .with_custom_text_color(color == 0 ? afterhours::Color{0, 0, 187, 255} : message_colors[color])
        .with_on_draw_fg([s = scale](RectangleType r) { bevel(r, true, s); })
        .with_font(bold ? "AtkinsonMockBold" : "AtkinsonMock", h720(static_cast<float>(text_size)))
        .with_line_height(pixels(20 * scale)).with_max_lines(3).with_submit_on_enter()
        .with_disabled(buddy.blocked || dialog != Dialog::None).with_debug_name("message_input"));
    if (replace_composer) { message_input = replacement; sync_composer(composer.ent()); replace_composer = false; }
    composer.ent().addComponentIfMissing<afterhours::text_input::HasTextInputListener>();
    composer.ent().get<afterhours::text_input::HasTextInputListener>().on_submit =
        [this](afterhours::Entity &e) { send_message(e); };
    buddies[selected].draft = message_input;
    if (message_input.empty() && dialog == Dialog::None)
      label(c, p, 41, buddy.blocked ? "Unblock this buddy to send messages." : "Type a message...",
            19, h - 159, w - 44, 20, 15, {98, 98, 98, 255}, "aim_placeholder", false, 10);
    const AIMButtonStyle chat_action{.dx = 11};
    if (selected != 3 && action(c, p, 50, "Warn", w - 240, h - 81, 70, 39, "warn_btn", false, false, false, Glyph::Warn, chat_action)) dialog = Dialog::Warn;
    if (selected != 3 && action(c, p, 51, buddy.blocked ? "Unblock" : "Block", w - 162, h - 81, 70, 39, "block_btn", false, false, false, Glyph::Block, chat_action)) dialog = Dialog::Block;
    div(c, mk(p), box(w - 86, h - 83, 74, 43).with_ignore_pointer_events()
        .with_on_draw_fg([s = scale, color = ink](RectangleType r) { afterhours::draw_rectangle_lines_ex(r, s, color); }));
    if (action(c, p, 52, "Send", w - 84, h - 81, 70, 39, "aim_send", false,
               buddy.blocked || dialog != Dialog::None, false, Glyph::Mail, chat_action)) send_message(composer.ent());
    div(c, mk(p), box(9, h - 35, w - 18, 20).with_ignore_pointer_events()
        .with_on_draw_fg([s = scale](RectangleType r) {
          bevel(r, true, s, 1, {255, 255, 255, 255});
          draw_glyph(r, Glyph::Resize, s, {128, 128, 128, 255});
        }));
    label(c, p, 53, "Direct Connection Established", 13, h - 33, w - 42, 16, 11, ink, "aim_connection");
  }

  void build_dialog(UIContext<InputAction> &c, afterhours::Entity &root) {
    auto &buddy = buddies[selected];
    const bool menu = dialog == Dialog::File || dialog == Dialog::Edit || dialog == Dialog::Insert || dialog == Dialog::People || dialog == Dialog::Start;
    std::string heading, body;
    switch (dialog) {
    case Dialog::Warn: heading = "Warn " + buddy.name + "?"; body = "Raise this buddy's warning level by 20%."; break;
    case Dialog::Block: heading = (buddy.blocked ? "Unblock " : "Block ") + buddy.name + "?"; body = buddy.blocked ? "Allow composing messages to this buddy again. Your conversation history is preserved." : "Block this buddy in your Buddy List. Sending is disabled until you unblock them. Conversation history is preserved."; break;
    case Dialog::Info: heading = buddy.name + " - Buddy Info"; body = fmt::format("Status: {}\nWarning level: {}%\n{} messages in this conversation.", buddy.blocked ? "Blocked" : "Available", buddy.warning, buddy.messages.size()); break;
    case Dialog::Help: heading = "AOL Instant Messenger - Help"; body = "Enter sends; Shift+Enter inserts a new line. Select buddies to keep separate conversations. Warn and Block change what you see from that buddy."; break;
    case Dialog::Fonts: heading = "Message formatting"; body = "Use A to change composing size, B for bold, and the underlined A to cycle blue, red, and green sender colors. Italic and underline are unavailable with the bundled fonts."; break;
    case Dialog::Clear: heading = "Clear conversation?"; body = "Remove the displayed messages from this conversation. Your unsent draft will be kept."; break;
    case Dialog::File: heading = "File"; break;
    case Dialog::Edit: heading = "Edit"; break;
    case Dialog::Insert: heading = "Insert"; break;
    case Dialog::People: heading = "People"; break;
    case Dialog::Start: heading = "Start"; break;
    default: break;
    }
    bool open = dialog != Dialog::None;
    auto panel = afterhours::modal(c, mk(root), open, afterhours::ModalConfig{}
        .with_backdrop_color({0, 0, 0, 65}).with_render_layer(11)
        .with_show_close_button(false)
        .with_panel(box(405, dialog == Dialog::File ? 206 : 232, 470,
                        dialog == Dialog::File ? 295 : menu ? 242 : 256)
            .with_custom_background(face)
            .with_on_draw_bg([s = scale](RectangleType r) { window_shadow(r, s); })
            .with_on_draw_fg([s = scale](RectangleType r) { bevel(r, false, s, 2, {247, 247, 247, 255}); })
            .with_debug_name("aim_dialog")));
    if (!open) { dialog = Dialog::None; return; }
    auto &p = panel.ent();
    div(c, mk(p), box(5, 5, 460, 25).with_ignore_pointer_events()
        .with_on_draw_bg([](RectangleType r) {
          afterhours::draw_rectangle_gradient_h(r, raylib::Color{0, 0, 128, 255},
                                                raylib::Color{16, 132, 207, 255});
        }));
    label(c, p, 1, heading, 10, 7, 429, 21, 13, white, "aim_dialog_title", true);
    if (menu) {
      std::vector<std::string> options;
      if (dialog == Dialog::File) options = {"Clear conversation...", show_log ? "Hide chat log" : "Show chat log", "Close conversation", "Cancel"};
      if (dialog == Dialog::Edit) options = {"Message formatting...", "Clear unsent draft", "Cancel"};
      if (dialog == Dialog::Insert) options = {"Insert smiley :-)", "Insert https://example.com", "Cancel"};
      if (dialog == Dialog::People) options = {"Buddy information...", buddy.blocked ? "Unblock buddy..." : "Block buddy...", "Cancel"};
      if (dialog == Dialog::Start) options = {"Open Buddy List", "Open Instant Message", "Cancel"};
      const int count = static_cast<int>(options.size());
      for (int i = 0; i < count; ++i)
        if (action(c, p, 10 + i, options[i], 25, 52 + i * 53, 420, 39,
                   dialog == Dialog::File && i == 1 ? "aim_demo_log" : "aim_menu_action_" + std::to_string(i),
                   false, false, false, Glyph::None, {.size = 13})) {
          const Dialog old = dialog; dialog = Dialog::None;
          if (i == count - 1) continue;
          if (old == Dialog::File) { if (i == 0) dialog = Dialog::Clear; else if (i == 1) show_log = !show_log; else chat_open = false; }
          if (old == Dialog::Edit) { if (i == 0) dialog = Dialog::Fonts; else { message_input.clear(); replace_composer = true; } }
          if (old == Dialog::Insert) { message_input += i == 0 ? " :-)" : " https://example.com"; replace_composer = true; }
          if (old == Dialog::People) dialog = i == 0 ? Dialog::Info : Dialog::Block;
          if (old == Dialog::Start) { if (i == 0) buddy_open = true; else chat_open = true; }
        }
      return;
    }
    div(c, mk(p), box(25, 52, 420, 126).with_label(body).with_font("AtkinsonMock", h720(13))
        .with_line_height(pixels(18 * scale))
        .with_text_overflow(TextOverflow::Wrap).with_custom_text_color(ink).with_ignore_pointer_events());
    const bool confirmation = dialog == Dialog::Warn || dialog == Dialog::Block || dialog == Dialog::Clear;
    std::string primary = "OK";
    if (dialog == Dialog::Warn) primary = "Send Warning";
    if (dialog == Dialog::Block) primary = buddy.blocked ? "Unblock User" : "Block User";
    if (dialog == Dialog::Clear) primary = "Clear messages";
    if (action(c, p, 3, primary, confirmation ? 156 : 307, 201, 138, 34, "aim_dialog_confirm")) {
      if (dialog == Dialog::Warn) buddy.warning = std::min(100, buddy.warning + 20);
      if (dialog == Dialog::Block) buddy.blocked = !buddy.blocked;
      if (dialog == Dialog::Clear) buddy.messages.clear();
      dialog = Dialog::None;
    }
    if (confirmation && action(c, p, 4, "Cancel", 307, 201, 138, 34, "aim_dialog_cancel")) dialog = Dialog::None;
  }
};

REGISTER_EXAMPLE_SCREEN(aim_chat, "App Mockups", "AIM-style chat demo with multi-line text input", AIMChatDemo)
