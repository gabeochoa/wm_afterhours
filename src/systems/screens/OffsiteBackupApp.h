#pragma once

#include "../../external.h"
#include "../../input_mapping.h"
#include "../ExampleScreenRegistry.h"
#include "DialogPresentation.h"
#include <afterhours/ah.h>
#include <afterhours/src/plugins/modal.h>
#include <algorithm>
#include <array>
#include <bitset>
#include <cmath>
#include <string>
#include <vector>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

struct OffsiteBackupApp : ScreenSystem<UIContext<InputAction>> {
  struct Folder {
    const char *name;
    float size_gb;
    float target;
  };

  static constexpr std::array<Folder, 5> folders{{
      {"Documents", 12.4f, 1.00f}, {"Photos", 184.2f, 0.71f},
      {"Projects", 46.8f, 1.00f},  {"Music", 31.0f, 0.34f},
      {"Archive", 512.6f, 0.08f},
  }};

  // The mock's hero doesn't add up from the folders (63% and 493 GB against
  // a computed 31%), and the mock is the reference here, so the displayed
  // progress is seeded separately. `shown` eases from zero on a rescan, the
  // way the folder bars do, and pause holds it where it is.
  float shown = 1.f;
  static constexpr float SHOWN_FRACTION = 0.63f;
  static constexpr float SHOWN_GB = 493.f;
  std::array<float, 5> folder_now{0.f, 0.f, 0.f, 0.f, 0.f};
  bool seeded = false;
  bool paused = false;
  float bandwidth = 0.62f;
  size_t schedule_idx = 1;
  size_t retention_idx = 2;
  bool pause_on_battery = true;
  bool backup_externals = false;
  std::string action_status;

  std::vector<std::string> schedules = {"Hourly", "Every 4 hours", "Daily", "Weekly"};
  std::vector<std::string> retentions = {"7 days", "30 days", "1 year", "Forever"};

  static void ease(float &now, float target, float dt) {
    now += (target - now) * std::min(1.f, dt * 3.f);
    if (std::fabs(target - now) < 0.001f)
      now = target;
  }

  int complete_count() const {
    int n = 0;
    for (float value : folder_now) {
      if (value >= .995f)
        ++n;
    }
    return n;
  }

  float overall() const { return SHOWN_FRACTION * shown; }
  float total_uploaded_gb() const { return SHOWN_GB * shown; }
  static float total_gb() {
    float total = 0;
    for (const auto &folder : folders) total += folder.size_gb;
    return total;
  }
  enum class Detail { None, Restore, Account, Help };
  Detail detail = Detail::None;
  bool detail_open = false;


  ComponentConfig box(float scale, float x, float y, float w, float h) const {
    return ComponentConfig{}
        .with_size({pixels(w * scale), pixels(h * scale)})
        .with_absolute_position(x * scale, y * scale)
        .with_background(Theme::Usage::None)
        .with_corner_radius(0.f);
  }

  static void draw_background(RectangleType r) {
    afterhours::draw_rectangle_gradient_v(r, afterhours::Color{145, 178, 185, 255},
                                          afterhours::Color{170, 178, 166, 255});
    afterhours::draw_rectangle_gradient_h({r.x, r.y, r.width, r.height},
                                          afterhours::Color{130, 167, 176, 80},
                                          afterhours::Color{226, 223, 214, 115});
  }

  static void draw_menubar(RectangleType r) {
    const float s = r.height / 28.f;
    afterhours::draw_rectangle(r, afterhours::Color{239, 242, 239, 230});
    afterhours::draw_circle(static_cast<int>(r.x + 24 * s), static_cast<int>(r.y + 14 * s), 4 * s,
                            afterhours::Color{43, 58, 58, 255});
  }

  static void draw_titlebar(RectangleType r) {
    const float s = r.height / 35.f;
    afterhours::draw_rectangle_gradient_v(r, afterhours::Color{241, 241, 241, 255},
                                          afterhours::Color{224, 224, 224, 255});
    afterhours::draw_rectangle({r.x, r.y + r.height - s, r.width, s},
                               afterhours::Color{197, 197, 197, 255});
    const std::array<afterhours::Color, 3> traffic{{
        {242, 101, 94, 255}, {237, 191, 71, 255}, {98, 196, 83, 255}}};
    const std::array<afterhours::Color, 3> rims{{
        {213, 86, 77, 255}, {212, 165, 48, 255}, {83, 169, 69, 255}}};
    for (int i = 0; i < 3; ++i) {
      afterhours::draw_circle(static_cast<int>(r.x + (18.5f + i * 18) * s),
                              static_cast<int>(r.y + 17.5f * s), 6 * s, rims[i]);
      afterhours::draw_circle(static_cast<int>(r.x + (18.5f + i * 18) * s),
                              static_cast<int>(r.y + 17.5f * s), 5 * s, traffic[i]);
    }
  }

  static void draw_brand_mark(RectangleType r) {
    const auto red = afterhours::Color{223, 87, 75, 255};
    const float cx = r.x + r.width * .5f, s = r.height / 46.f;
    afterhours::draw_line_ex({cx, r.y + 8 * s}, {cx, r.y + 42 * s}, 5 * s, red);
    afterhours::draw_line_ex({cx, r.y + 6 * s}, {cx - 10 * s, r.y + 19 * s}, 5 * s, red);
    afterhours::draw_line_ex({cx, r.y + 6 * s}, {cx + 10 * s, r.y + 19 * s}, 5 * s, red);
    afterhours::draw_line_ex({cx - 10 * s, r.y + 42 * s}, {cx + 10 * s, r.y + 42 * s}, 4 * s, red);
  }

  static void draw_computer(RectangleType r) {
    const float s = r.width / 56.f;
    afterhours::draw_rectangle_rounded({r.x + 8 * s, r.y, 40 * s, 28 * s}, .08f, 5,
                                       afterhours::Color{70, 83, 91, 255},
                                       std::bitset<4>().set());
    afterhours::draw_rectangle_gradient_h({r.x + 11 * s, r.y + 3 * s, 34 * s, 20 * s},
                                          afterhours::Color{61, 111, 140, 255},
                                          afterhours::Color{147, 182, 204, 255});
    afterhours::draw_rectangle_rounded({r.x, r.y + 30 * s, 56 * s, 4 * s}, .35f, 8,
                                       afterhours::Color{137, 148, 155, 255},
                                       std::bitset<4>().set());
  }

  // A folder with a tab, not the parallelogram this used to draw.
  static void draw_folder_icon(RectangleType r) {
    const auto back = afterhours::Color{88, 143, 175, 255};
    const auto front = afterhours::Color{114, 166, 195, 255};
    const float s = r.width / 22.f;
    afterhours::draw_rectangle_rounded({r.x, r.y + 2 * s, 10 * s, 5 * s}, .25f, 4, back,
                                       std::bitset<4>().set());
    afterhours::draw_rectangle_rounded({r.x, r.y + 4 * s, r.width, r.height - 4 * s}, .12f, 4,
                                       front, std::bitset<4>().set());
    afterhours::draw_rectangle({r.x, r.y + 4 * s, r.width, 2 * s}, back);
  }

  static void draw_ring(RectangleType r, float value) {
    const float cx = r.x + r.width * .5f;
    const float cy = r.y + r.height * .5f;
    const float outer = std::min(r.width, r.height) * .5f;
    const float inner = outer - r.width * (9.f / 125.f);
    afterhours::draw_ring(cx, cy, inner, outer, 72, afterhours::Color{238, 237, 237, 255});
    afterhours::draw_ring_segment(cx, cy, inner, outer, -90.f, -90.f + 360.f * value, 72,
                                  afterhours::Color{230, 103, 90, 255});
  }

  static void draw_track(RectangleType r, float value, afterhours::Color fill) {
    afterhours::draw_rectangle_rounded(r, .5f, 8, afterhours::Color{237, 240, 242, 255},
                                       std::bitset<4>().set());
    afterhours::draw_rectangle_rounded({r.x, r.y, r.width * std::clamp(value, 0.f, 1.f), r.height},
                                       .5f, 8, fill, std::bitset<4>().set());
  }

  static void draw_storage(RectangleType r) {
    afterhours::draw_rectangle_rounded(r, .5f, 8, afterhours::Color{227, 231, 235, 255},
                                       std::bitset<4>().set());
    afterhours::draw_rectangle_rounded({r.x, r.y, r.width * (787.f / 2000.f), r.height}, .5f, 8,
                                       afterhours::Color{144, 158, 172, 255},
                                       std::bitset<4>().set());
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float dt) override {
    const float screen_w = context.screen_width > 0.f
                               ? context.screen_width
                               : static_cast<float>(Settings::get().get_screen_width());
    const float screen_h = context.screen_height > 0.f
                               ? context.screen_height
                               : static_cast<float>(Settings::get().get_screen_height());
    const float scale = std::min(screen_w / 1280.f, screen_h / 720.f);

    if (!seeded) {
      seeded = true;
      for (size_t i = 0; i < folders.size(); ++i)
        folder_now[i] = folders[i].target;
      shown = 1.f;
    }

    for (size_t i = 0; i < folders.size(); ++i) {
      if (!paused) ease(folder_now[i], folders[i].target, dt);
    }
    if (!paused) ease(shown, 1.f, dt);

    Theme theme;
    theme.font = {53, 58, 64, 255};
    theme.darkfont = {53, 58, 64, 255};
    theme.font_muted = {93, 104, 116, 255};
    theme.background = {249, 249, 249, 255};
    theme.surface = {255, 255, 255, 255};
    theme.primary = {223, 87, 75, 255};
    theme.secondary = {104, 114, 124, 255};
    theme.accent = {223, 87, 75, 255};
    theme.roundness = 0;
    theme.corner_radius = 0;
    context.theme = theme;
    context.scaling_mode = ScalingMode::Proportional;
    UIStylingDefaults::get().set_grid_snapping(false);
    UIStylingDefaults::get().set_default_font("AtkinsonMock", pixels(18.f * scale));

    div(context, mk(entity, 1), ComponentConfig{}
        .with_size({pixels(screen_w), pixels(screen_h)}).with_corner_radius(0)
        .with_on_draw_bg([](RectangleType r) { draw_background(r); }).with_debug_name("bk_canvas"));
    auto root = div(context, mk(entity), box(scale, 0, 0, 1280, 720)
        .with_absolute_position((screen_w - 1280 * scale) / 2, (screen_h - 720 * scale) / 2)
        .with_debug_name("bk_root"));
    const auto text = [&](int id, std::string label, float x, float y, float w, float h,
                          float size, afterhours::Color color,
                          TextAlignment align = TextAlignment::Left,
                          const std::string &debug = "", const char *font = "AtkinsonMock",
                          float spacing = 0) {
      div(context, mk(root.ent(), id), box(scale, x, y, w, h)
          .with_label(label).with_font(font, pixels(size * scale))
          .with_custom_text_color(color).with_alignment(align)
          .with_letter_spacing(spacing * scale).with_text_inset(0, 0)
          .with_ignore_pointer_events().with_debug_name(debug));
    };
    const auto panel = [&](int id, float x, float y, float w, float h,
                           afterhours::Color fill, const char *debug = "", float radius = 0) {
      div(context, mk(root.ent(), id), box(scale, x, y, w, h)
          .with_custom_background(fill).with_corner_radius(radius * scale)
          .with_debug_name(debug));
    };
    const afterhours::Color red{179, 62, 52, 255};
    const afterhours::Color ink{45, 53, 61, 255};
    const afterhours::Color mid{82, 95, 107, 255};
    const afterhours::Color muted{92, 104, 117, 255};

    div(context, mk(root.ent()),
        box(scale, 0, 0, 1280, 28)
            .with_on_draw_bg([](RectangleType r) { draw_menubar(r); })
            .with_debug_name("bk_menubar"));
    text(2, "Offsite Backup", 38, 6, 120, 16, 12, afterhours::Color{49, 61, 61, 255},
         TextAlignment::Left, "bk_menu_app", "AtkinsonMockBold");
    text(3, "File    Edit    Window    Help", 177, 6, 268, 16, 12,
         afterhours::Color{49, 61, 61, 255});
    text(4, "Sat 2:03 PM", 1100, 6, 132, 16, 12, afterhours::Color{49, 61, 61, 255},
         TextAlignment::Right, "bk_menu_time");
    div(context, mk(root.ent(), 5), box(scale, 1242, 7, 14, 14)
        .with_ignore_pointer_events()
        .with_on_draw_fg([](RectangleType r) {
          const float s = r.width / 14.f;
          afterhours::draw_ring(r.x + 6 * s, r.y + 6 * s, 4 * s, 5.5f * s, 32,
                                afterhours::Color{49, 61, 61, 255});
          afterhours::draw_line_ex({r.x + 10 * s, r.y + 10 * s}, {r.x + 13.5f * s, r.y + 13.5f * s},
                                   1.8f * s, afterhours::Color{49, 61, 61, 255});
        }));

    div(context, mk(root.ent()),
        box(scale, 90, 65, 1100, 622)
            .with_custom_background(afterhours::Color{249, 249, 249, 255})
            .with_corner_radius(8 * scale).with_border({0, 0, 0, 51}, 1.f)
            .with_soft_shadow(0, 22 * scale, 60 * scale, afterhours::Color{18, 44, 51, 85})
            .with_debug_name("bk_window"));
    div(context, mk(root.ent()),
        box(scale, 90, 65, 1100, 35)
            .with_on_draw_bg([](RectangleType r) { draw_titlebar(r); })
            .with_debug_name("bk_titlebar"));
    text(12, "Offsite Backup", 536, 76, 208, 15, 12, afterhours::Color{85, 85, 85, 255},
         TextAlignment::Center, "bk_window_title");

    panel(20, 90, 100, 1100, 76, afterhours::Color{255, 255, 255, 255}, "bk_nav");
    panel(21, 90, 175, 1100, 1, {226, 226, 226, 255});
    div(context, mk(root.ent()), box(scale, 123, 115, 28, 46)
                                      .with_on_draw_bg([](RectangleType r) { draw_brand_mark(r); }));
    text(23, "offsite", 163, 112, 200, 36, 31, {223, 87, 75, 255}, TextAlignment::Left,
         "bk_brand", "AtkinsonMockBold", -1);
    text(24, "COMPUTER BACKUP", 164, 150, 240, 14, 11, muted, TextAlignment::Left,
         "bk_brand_sub", "AtkinsonMock", 1.5f);

    if (button(context, mk(root.ent()),
               box(scale, 898, 100, 78, 76)
                   .with_label("Overview")
                   .with_font("AtkinsonMock", pixels(13.f * scale))
                   .with_custom_text_color(red)
                   .with_custom_background(afterhours::Color{0, 0, 0, 0})
                   .with_alignment(TextAlignment::Center)
                   .with_debug_name("bk_tab_overview"))) {
      action_status = "Overview";
    }
    panel(31, 898, 173, 78, 3, {215, 91, 80, 255});
    if (button(context, mk(root.ent()),
               box(scale, 998, 100, 70, 76)
                   .with_label("Settings")
                   .with_font("AtkinsonMock", pixels(13.f * scale))
                   .with_custom_text_color(muted)
                   .with_custom_background(afterhours::Color{0, 0, 0, 0})
                   .with_alignment(TextAlignment::Center)
                   .with_debug_name("bk_tab_settings"))) {
      action_status = "Settings selected";
    }
    if (button(context, mk(root.ent()),
               box(scale, 1078, 100, 92, 76)
                   .with_label("Restore files")
                   .with_font("AtkinsonMock", pixels(13.f * scale))
                   .with_custom_text_color(muted)
                   .with_custom_background(afterhours::Color{0, 0, 0, 0})
                   .with_alignment(TextAlignment::Center)
                   .with_debug_name("bk_restore"))) {
      action_status = "Restore details opened";
      detail = Detail::Restore;
      detail_open = true;
    }

    panel(40, 90, 176, 697, 471, afterhours::Color{255, 255, 255, 255}, "bk_main");
    panel(41, 786, 176, 1, 471, afterhours::Color{229, 229, 229, 255});
    panel(42, 787, 176, 403, 471, afterhours::Color{248, 249, 250, 255}, "bk_aside");

    div(context, mk(root.ent()), box(scale, 114, 202, 56, 36)
        .with_on_draw_fg([](RectangleType r) { draw_computer(r); }));
    text(51, "MacBook Pro", 175, 198, 330, 24, 20, ink, TextAlignment::Left, "bk_device", "AtkinsonMockBold", -.3f);
    text(52, "Personal Backup · 2 TB plan", 175, 227, 380, 14, 11, muted, TextAlignment::Left, "bk_plan_line");
    panel(53, 671, 205, 84, 25, {239, 246, 242, 255}, "bk_health_badge", 20);
    text(54, "Healthy", 697, 210, 54, 14, 11, {44, 113, 75, 255}, TextAlignment::Left, "bk_health");
    div(context, mk(root.ent()), box(scale, 683, 214, 7, 7)
        .with_on_draw_fg([](RectangleType r) { afterhours::draw_circle(static_cast<int>(r.x + r.width / 2), static_cast<int>(r.y + r.height / 2), r.width / 2, {82, 149, 118, 255}); }));
    div(context, mk(root.ent()), box(scale, 129, 247, 125, 125)
        .with_on_draw_fg([value = overall()](RectangleType r) { draw_ring(r, value); }).with_debug_name("bk_ring"));
    text(61, fmt::format("{:.0f}", overall() * 100), 140, 286, 60, 42, 37, {66, 74, 83, 255}, TextAlignment::Right, "bk_ring_pct");
    text(62, "%", 202, 300, 24, 20, 17, {66, 74, 83, 255});
    text(63, "COMPLETE", 140, 330, 103, 14, 11, muted, TextAlignment::Center, "bk_ring_caption", "AtkinsonMock", 1.5f);
    text(64, paused ? "Backup paused" : "Backing up your files", 281, 256, 466, 24, 20, ink, TextAlignment::Left, "bk_progress_title");
    div(context, mk(root.ent(), 65), box(scale, 281, 289, 466, 16)
        .with_styled_label({TextSpan{fmt::format("{:.0f} GB", total_uploaded_gb()), {69, 77, 86, 255}, afterhours::colors::FontWeight::Bold},
                            TextSpan{fmt::format(" of {:.0f} GB uploaded", total_gb()), muted, afterhours::colors::FontWeight::Regular}})
        .with_font("AtkinsonMock", pixels(13 * scale)).with_alignment(TextAlignment::Left)
        .with_text_inset(0, 0).with_ignore_pointer_events().with_debug_name("bk_bytes"));
    text(66, fmt::format("{} of 5 folders complete", complete_count()), 281, 312, 300, 14, 11, muted, TextAlignment::Left, "bk_folders_done");
    auto pause_button = button(context, mk(root.ent()), box(scale, 281, 336, 122, 30)
        .with_label(paused ? "Resume backup" : "Pause backup")
        .with_font("AtkinsonMock", pixels(11 * scale)).with_custom_text_color(afterhours::Color{103, 108, 115, 255})
        .with_custom_background(afterhours::Color{250, 250, 250, 255})
        .with_gradient({255, 255, 255, 255}, {244, 244, 244, 255}, false)
        .with_border({205, 208, 210, 255}, 1.f).with_corner_radius(4 * scale)
        .with_soft_shadow(0, scale, scale, {0, 0, 0, 17})
        .with_alignment(TextAlignment::Left)
        .with_on_draw_fg([paused = paused, scale](RectangleType r) {
          const afterhours::Color fg{103, 108, 115, 255};
          if (paused) {
            afterhours::draw_triangle({r.x + 12 * scale, r.y + 9 * scale}, {r.x + 12 * scale, r.y + 21 * scale}, {r.x + 21 * scale, r.y + 15 * scale}, fg);
            return;
          }
          afterhours::draw_rectangle({r.x + 12 * scale, r.y + 9 * scale, 3 * scale, 12 * scale}, fg);
          afterhours::draw_rectangle({r.x + 18 * scale, r.y + 9 * scale, 3 * scale, 12 * scale}, fg);
        }).with_debug_name("bk_pause"));
    pause_button.ent().get<HasLabel>().text_x_offset = 27 * scale;
    if (pause_button) {
      paused = !paused;
      action_status = paused ? "Backup paused" : "Backup resumed";
    }
    panel(70, 122, 382, 633, 1, {238, 238, 238, 255});
    panel(71, 122, 420, 633, 1, {238, 238, 238, 255});
    const float speed = paused ? 0 : bandwidth * 40;
    div(context, mk(root.ent(), 74), box(scale, 127, 393, 12, 14)
        .with_ignore_pointer_events()
        .with_on_draw_fg([muted](RectangleType r) {
          const float s = r.width / 12.f, cx = r.x + r.width / 2;
          afterhours::draw_line_ex({cx, r.y + 2 * s}, {cx, r.y + 13 * s}, 1.8f * s, muted);
          afterhours::draw_line_ex({cx, r.y + s}, {cx - 4 * s, r.y + 6 * s}, 1.8f * s, muted);
          afterhours::draw_line_ex({cx, r.y + s}, {cx + 4 * s, r.y + 6 * s}, 1.8f * s, muted);
        }));
    text(72, fmt::format("{:.1f} MB/s upload speed", speed), 145, 394, 300, 14, 11, {104, 114, 123, 255}, TextAlignment::Left, "bk_speed");
    const float hours = speed > 0 ? (total_gb() - total_uploaded_gb()) * 1000 / speed / 3600 : 0;
    text(73, speed <= 0 ? "Waiting to resume"
              : hours < 1 ? fmt::format("About {:.0f} minutes remaining", hours * 60)
                          : fmt::format("About {:.0f} hours remaining", hours),
         432, 394, 318, 14, 11, {104, 114, 123, 255}, TextAlignment::Right, "bk_eta");
    text(80, "FOLDERS", 122, 436, 124, 14, 11, muted, TextAlignment::Left, "bk_folders_hdr", "AtkinsonMockBold", 1);
    auto rescan = button(context, mk(root.ent()), box(scale, 675, 428, 80, 30)
        .with_label("Rescan").with_font("AtkinsonMock", pixels(11 * scale))
        .with_custom_text_color(red).with_custom_background({0, 0, 0, 0})
        .with_alignment(TextAlignment::Left).with_text_inset(0, 0)
        .with_on_draw_fg([scale, red](RectangleType r) {
          const float x = r.x + 10 * scale, y = r.y + 15 * scale;
          afterhours::draw_ring_segment(x, y, 5 * scale, 6.5f * scale, 40, 320, 24, red);
          afterhours::draw_triangle({x + 5 * scale, y - 7 * scale}, {x, y - 6 * scale}, {x + 5 * scale, y - 1 * scale}, red);
        }).with_debug_name("bk_rescan"));
    rescan.ent().get<HasLabel>().text_x_offset = 22 * scale;
    if (rescan) {
      folder_now.fill(0);
      shown = 0;
      paused = false;
      action_status = "Rescan started";
    }
    for (size_t i = 0; i < folders.size(); ++i) {
      const float y = 455 + static_cast<float>(i) * 29;
      const bool done = folder_now[i] >= .995f;
      div(context, mk(root.ent(), 100 + static_cast<int>(i)), box(scale, 122, y + 6, 22, 17)
          .with_on_draw_fg([](RectangleType r) { draw_folder_icon(r); }));
      text(110 + static_cast<int>(i), folders[i].name, 155, y + 7, 94, 15, 12, ink, TextAlignment::Left, "bk_name_" + std::to_string(i));
      div(context, mk(root.ent(), 120 + static_cast<int>(i)), box(scale, 260, y + 12, 359, 5)
          .with_on_draw_fg([value = folder_now[i], done](RectangleType r) {
            draw_track(r, value, done ? afterhours::Color{103, 169, 135, 255}
                                       : afterhours::Color{222, 102, 91, 255});
          })
          .with_debug_name("bk_bar_" + std::to_string(i)));
      if (done) div(context, mk(root.ent(), 170 + static_cast<int>(i)), box(scale, 636, y + 9, 11, 10)
          .with_ignore_pointer_events()
          .with_on_draw_fg([](RectangleType r) { afterhours::draw_line_ex({r.x, r.y + r.height / 2}, {r.x + r.width / 3, r.y + r.height}, 1.8f, {45, 115, 77, 255}); afterhours::draw_line_ex({r.x + r.width / 3, r.y + r.height}, {r.x + r.width, r.y}, 1.8f, {45, 115, 77, 255}); }));
      text(130 + static_cast<int>(i), done ? "Done" : fmt::format("{:.0f}%", folder_now[i] * 100),
           630, y + 7, 50, 14, 11, done ? afterhours::Color{45, 115, 77, 255} : muted,
           TextAlignment::Right, "bk_pct_" + std::to_string(i));
      text(140 + static_cast<int>(i), fmt::format("{:.1f} GB", folders[i].size_gb), 691, y + 7, 64, 14, 11, muted, TextAlignment::Right, "bk_size_" + std::to_string(i));
    }
    text(160, "Last completed backup    2 hours ago", 146, 612, 606, 14, 11, muted, TextAlignment::Left, "bk_last_label");
    div(context, mk(root.ent(), 161), box(scale, 124, 613, 13, 11)
        .with_on_draw_fg([](RectangleType r) { afterhours::draw_line_ex({r.x, r.y + r.height / 2}, {r.x + r.width / 3, r.y + r.height}, 1.8f, {107, 156, 131, 255}); afterhours::draw_line_ex({r.x + r.width / 3, r.y + r.height}, {r.x + r.width, r.y}, 1.8f, {107, 156, 131, 255}); }));

    text(200, "Backup settings", 815, 198, 347, 21, 17, ink, TextAlignment::Left, "bk_settings_title");
    const auto selector = [&](int id, const std::vector<std::string> &options, size_t &index,
                              float y, const std::string &name, const std::string &status_prefix) {
      const size_t previous = index;
      auto result = dropdown(context, mk(root.ent(), id), options, index,
          box(scale, 1025, y, 137, 27)
              .with_font("AtkinsonMock", pixels(11 * scale))
              .with_custom_text_color({81, 91, 102, 255}).with_custom_background({255, 255, 255, 255})
              .with_border({206, 211, 216, 255}, 1.f).with_corner_radius(4 * scale).with_alignment(TextAlignment::Left)
              .with_text_inset(10 * scale, 0).with_dropdown_indicators("", "")
              .with_render_layer(10).with_debug_name(name));
      if (index != previous) action_status = status_prefix + options[index];
      const bool expanded = result.ent().get<HasDropdownState>().on;
      for (const auto child_id : result.cmp().children) {
        auto child = UICollectionHolder::getEntityForID(child_id);
        if (!child || !child.asE().has<HasLabel>()) continue;
        auto &trigger = child.asE();
        trigger.addComponentIfMissing<UIComponentDebug>(name + "_trigger").set(name + "_trigger");
        trigger.get<HasLabel>().text_x_offset = 7 * scale;
        trigger.addComponentIfMissing<HasOnDraw>().fg = [scale, mid, expanded](RectangleType r) {
          const float x = r.x + r.width - 21 * scale;
          const float cy = r.y + r.height / 2;
          const float direction = expanded ? -1.f : 1.f;
          afterhours::draw_line_ex({x, cy - 3 * scale * direction}, {x + 5 * scale, cy + 2 * scale * direction}, 2 * scale, mid);
          afterhours::draw_line_ex({x + 5 * scale, cy + 2 * scale * direction}, {x + 10 * scale, cy - 3 * scale * direction}, 2 * scale, mid);
        };
      }
    };
    text(201, "Run backup", 815, 244, 200, 15, 12, {104, 114, 126, 255}, TextAlignment::Left, "bk_run_label");
    selector(202, schedules, schedule_idx, 238, "bk_schedule", "Run backup: ");
    text(203, "Keep file versions", 815, 290, 200, 15, 12, {104, 114, 126, 255}, TextAlignment::Left, "bk_keep_label");
    selector(204, retentions, retention_idx, 284, "bk_retention", "Keep file versions: ");
    text(205, "Bandwidth limit", 815, 331, 232, 15, 12, {98, 109, 122, 255}, TextAlignment::Left, "bk_bandwidth_label");
    text(206, fmt::format("{:.0f}%", bandwidth * 100), 1072, 331, 90, 15, 12, red, TextAlignment::Right, "bk_bandwidth_pct");
    auto bandwidth_slider = slider(context, mk(root.ent()), bandwidth,
        box(scale, 826, 350, 326, 32).with_custom_background({0, 0, 0, 0})
            .with_on_draw_fg([value = bandwidth, scale](RectangleType r) {
              const float width = std::max(0.f, r.width - 6.f);
              const float cy = r.y + r.height / 2;
              const float cx = r.x + width * value;
              afterhours::draw_rectangle_rounded({r.x, cy - 2.5f * scale, width, 5 * scale}, .5f, 6, {211, 216, 221, 255}, std::bitset<4>().set());
              afterhours::draw_rectangle_rounded({r.x, cy - 2.5f * scale, width * value, 5 * scale}, .5f, 6, {220, 109, 97, 255}, std::bitset<4>().set());
              afterhours::draw_circle(static_cast<int>(cx), static_cast<int>(cy + scale), 9 * scale, {0, 0, 0, 45});
              afterhours::draw_circle(static_cast<int>(cx), static_cast<int>(cy), 9 * scale, {196, 202, 208, 255});
              afterhours::draw_circle(static_cast<int>(cx), static_cast<int>(cy), 8 * scale, {255, 255, 255, 255});
            }).with_debug_name("bk_bandwidth"));
    for (const auto id : bandwidth_slider.cmp().children) {
      auto &child = UICollectionHolder::getEntityForIDEnforce(id);
      if (child.has<HasSliderState>()) child.get<UIComponentDebug>().set("bk_bandwidth_input");
    }
    text(208, "Slower", 815, 384, 130, 14, 11, muted);
    text(209, "Faster", 1032, 384, 130, 14, 11, muted, TextAlignment::Right);
    text(210, fmt::format("Up to {:.1f} MB/s", bandwidth * 40), 815, 406, 347, 14, 11, muted, TextAlignment::Left, "bk_readout");
    const auto check = [&](int id, const std::string &label, float y, bool &value,
                           const std::string &name, const std::string &box_name) {
      auto result = button(context, mk(root.ent(), id), box(scale, 815, y, 347, 28)
          .with_label(label).with_font("AtkinsonMock", pixels(11 * scale))
          .with_custom_text_color({104, 114, 126, 255}).with_alignment(TextAlignment::Left)
          .with_text_inset(0, 0).with_debug_name(name));
      result.ent().get<HasLabel>().text_x_offset = 19 * scale;
      if (result) {
        value = !value;
        action_status = label + (value ? ": On" : ": Off");
      }
      div(context, mk(root.ent(), id + 1), box(scale, 815, y + 8, 12, 12)
          .with_ignore_pointer_events().with_debug_name(box_name)
          .with_on_draw_fg([value, scale](RectangleType r) {
            afterhours::draw_rectangle(r, value ? afterhours::Color{217, 107, 96, 255} : afterhours::Color{255, 255, 255, 255});
            afterhours::draw_rectangle_lines_ex(r, 1.5f * scale, {124, 137, 149, 255});
            if (!value) return;
            afterhours::draw_line_ex({r.x + 2.5f * scale, r.y + 6 * scale}, {r.x + 5 * scale, r.y + 9 * scale}, 1.8f * scale, {255, 255, 255, 255});
            afterhours::draw_line_ex({r.x + 5 * scale, r.y + 9 * scale}, {r.x + 10 * scale, r.y + 3 * scale}, 1.8f * scale, {255, 255, 255, 255});
          }));
    };
    check(211, "Pause on battery power", 432, pause_on_battery, "bk_battery_label", "bk_battery_box");
    check(214, "Include external drives", 463, backup_externals, "bk_external_label", "bk_external_box");
    panel(220, 815, 507, 347, 1, {221, 225, 229, 255});
    text(221, "ACCOUNT STORAGE", 815, 522, 347, 14, 11, muted, TextAlignment::Left, "bk_account_hdr", "AtkinsonMock", 1.2f);
    text(222, "787 GB of 2 TB", 815, 548, 347, 14, 11, muted, TextAlignment::Left, "bk_plan");
    div(context, mk(root.ent()), box(scale, 815, 574, 347, 5)
        .with_on_draw_fg([](RectangleType r) { draw_storage(r); }).with_debug_name("bk_storage"));
    if (button(context, mk(root.ent()), box(scale, 815, 586, 160, 28)
        .with_label("Manage account").with_font("AtkinsonMock", pixels(11 * scale))
        .with_custom_text_color(red).with_alignment(TextAlignment::Left).with_text_inset(0, 0)
        .with_on_draw_fg([scale, red](RectangleType r) {
          const float x = r.x + 92 * scale, y = r.y + r.height / 2;
          afterhours::draw_line_ex({x, y + 4 * scale}, {x + 7 * scale, y - 3 * scale}, 1.5f * scale, red);
          afterhours::draw_line_ex({x + 2 * scale, y - 3 * scale}, {x + 7 * scale, y - 3 * scale}, 1.5f * scale, red);
          afterhours::draw_line_ex({x + 7 * scale, y - 3 * scale}, {x + 7 * scale, y + 2 * scale}, 1.5f * scale, red);
        })
        .with_debug_name("bk_manage"))) {
      detail = Detail::Account;
      detail_open = true;
      action_status = "Plan details opened";
    }
    panel(240, 90, 647, 1100, 40, {250, 250, 250, 255}, "bk_footer");
    panel(241, 90, 647, 1100, 1, {228, 228, 228, 255});
    div(context, mk(root.ent()), box(scale, 115, 659, 14, 16)
        .with_ignore_pointer_events()
        .with_on_draw_fg([scale](RectangleType r) {
          afterhours::draw_rectangle_rounded({r.x + scale, r.y + 6 * scale, 12 * scale, 10 * scale}, .15f, 4, {122, 134, 144, 255}, std::bitset<4>().set());
          afterhours::draw_ring_segment(r.x + r.width / 2, r.y + 6 * scale, 3 * scale, 5 * scale, 180, 360, 20, {122, 134, 144, 255});
          afterhours::draw_circle(static_cast<int>(r.x + r.width / 2), static_cast<int>(r.y + 11 * scale), 1.8f * scale, {250, 250, 250, 255});
        }));
    text(243, "Your files are encrypted and stored safely offsite.", 138, 660, 540, 14, 11, muted, TextAlignment::Left, "bk_footer_text");
    if (button(context, mk(root.ent()), box(scale, 1138, 650, 34, 34)
        .with_label("?").with_font("AtkinsonMock", pixels(12 * scale))
        .with_custom_text_color(muted).with_custom_background({0, 0, 0, 0})
        .with_on_draw_bg([scale](RectangleType r) {
          const float cx = r.x + r.width / 2, cy = r.y + r.height / 2;
          afterhours::draw_circle(static_cast<int>(cx), static_cast<int>(cy), 10 * scale, {221, 221, 221, 255});
          afterhours::draw_circle(static_cast<int>(cx), static_cast<int>(cy), 9 * scale, {255, 255, 255, 255});
        })
        .with_corner_radius(17 * scale).with_alignment(TextAlignment::Center)
        .with_tooltip("Backup help").with_accessible_name("Backup help")
        .with_debug_name("bk_help"))) {
      detail = Detail::Help;
      detail_open = true;
      action_status = "Backup help opened";
    }
    text(245, action_status, 694, 660, 432, 14, 11, muted, TextAlignment::Right, "bk_action_status");
    std::string detail_title, detail_text;
    if (detail == Detail::Restore) {
      detail_title = "Restore files";
      detail_text = "Documents and Projects are ready. Connect a backup service to restore a file.";
    } else if (detail == Detail::Account) {
      detail_title = "Personal Backup plan";
      detail_text = "All backup versions use 787 GB of a 2,000 GB account. The folder table shows this computer's current upload only. Account management is unavailable right now.";
    } else {
      detail_title = "Backup help";
      detail_text = "Pause halts the backup. Rescan reviews folder discovery. The bandwidth slider sets the transfer cap.";
    }
    if (auto dialog = afterhours::modal(context, mk(entity), detail_open,
          afterhours::ModalConfig{}.with_size(pixels(620 * scale), pixels(310 * scale)).with_title(detail_title))) {
      dialog_presentation::style_title(dialog.ent());
      dialog.ent().get<UIComponentDebug>().set("bk_detail_panel");
      div(context, mk(dialog.ent()), ComponentConfig{}
          .with_size({percent(1), pixels(150 * scale)}).with_label(detail_text)
          .with_font("AtkinsonMock", pixels(21 * scale)).with_custom_text_color(ink)
          .with_text_overflow(TextOverflow::Wrap).with_render_layer(1001));
      if (button(context, mk(dialog.ent()), ComponentConfig{}
          .with_size({pixels(140 * scale), pixels(40 * scale)}).with_label("Close")
          .with_font("AtkinsonMock", pixels(20 * scale)).with_custom_text_color(ink)
          .with_custom_background({229, 236, 241, 255}).with_render_layer(1001)
          .with_debug_name("bk_detail_close"))) detail_open = false;
    }
  }
};

REGISTER_EXAMPLE_SCREEN(offsite_backup, "App Mockups",
                        "Backup client: desktop backup window with live controls",
                        OffsiteBackupApp)
