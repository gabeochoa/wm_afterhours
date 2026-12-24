#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/plugins/view_capture.h>
#include <cmath>
#include <filesystem>
#include <format>
#include <optional>
#include <vector>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// A map exported at the size the export wants, not the size of the window.
// The capture runs in the update phase, which in this host really is
// between frames: the previous frame's target is closed and
// BeginWorldRender hasn't bound the next one, so no hook was needed.
struct MapExportLab : ScreenSystem<UIContext<InputAction>> {
  int export_w = 2400;
  std::optional<afterhours::Image> image;
  afterhours::OwnedTexture texture;
  afterhours::OwnedTexture thumb_texture;
  int thumb_w = 0;
  int thumb_h = 0;
  std::optional<afterhours::capture_async::SaveJob> job;
  std::string saved;
  bool dirty = true;

  void draw_map(int w, const Theme &theme, FontManager &fonts) {
    const float k = static_cast<float>(w) / 800.f;
    const auto at = [k](float x, float y) { return Vector2Type{x * k, y * k}; };
    const afterhours::Color sea = afterhours::colors::lerp(
        theme_presets::ocean_navy().primary, theme.surface, .42f);
    const afterhours::Color deep = afterhours::colors::darken(sea, .72f);
    const afterhours::Color land = theme.background;
    const afterhours::Color field =
        afterhours::colors::lerp(land, theme.secondary, .42f);
    const afterhours::Color forest =
        afterhours::colors::darken(theme.secondary, .58f);
    const afterhours::Color ink = theme.font;
    const afterhours::Color brown = theme.primary;

    afterhours::draw_rectangle({0.f, 0.f, 800.f * k, 500.f * k}, sea);
    for (int i = 1; i < 8; ++i)
      afterhours::draw_line_ex(
          at(static_cast<float>(i) * 100.f, 0.f),
          at(static_cast<float>(i) * 100.f, 500.f), 1.f * k,
          afterhours::colors::set_opacity(theme.surface, 70));
    for (int i = 1; i < 5; ++i)
      afterhours::draw_line_ex(
          at(0.f, static_cast<float>(i) * 100.f),
          at(800.f, static_cast<float>(i) * 100.f), 1.f * k,
          afterhours::colors::set_opacity(theme.surface, 70));

    // One island, with a shallow shelf drawn a little wider underneath.
    const auto coast = [&](float grow) {
      std::vector<Vector2Type> points{at(400.f, 252.f)};
      for (int i = 0; i <= 48; ++i) {
        const float a = static_cast<float>(i) / 48.f * 2.f * 3.14159265f - .35f;
        const float r =
            (1.f + .055f * std::sin(3.f * a + .7f) +
             .04f * std::sin(5.f * a + 2.f) + .025f * std::sin(8.f * a)) *
            grow;
        points.push_back(at(400.f + std::cos(a) * 335.f * r,
                            252.f + std::sin(a) * 205.f * r));
      }
      return points;
    };
    const auto shelf = coast(1.055f);
    afterhours::draw_triangle_fan(shelf.data(), static_cast<int>(shelf.size()),
                                  afterhours::colors::lighten(sea, .3f));
    const auto shore = coast(1.f);
    afterhours::draw_triangle_fan(shore.data(), static_cast<int>(shore.size()),
                                  land);
    for (size_t i = 2; i < shore.size(); ++i)
      afterhours::draw_line_ex(shore[i - 1], shore[i], 2.4f * k,
                               afterhours::colors::darken(brown, .8f));

    const float fields[][4] = {{235.f, 300.f, 120.f, 66.f},
                               {500.f, 330.f, 140.f, 72.f},
                               {330.f, 130.f, 110.f, 58.f}};
    for (const auto &f : fields)
      afterhours::draw_ellipse(static_cast<int>(f[0] * k),
                               static_cast<int>(f[1] * k), f[2] * k, f[3] * k,
                               afterhours::colors::set_opacity(field, 150));

    // Contour rings around the high ground, then the peaks themselves.
    for (int i = 5; i >= 1; --i)
      afterhours::draw_ellipse_lines(
          static_cast<int>(548.f * k), static_cast<int>(150.f * k),
          static_cast<float>(i) * 27.f * k, static_cast<float>(i) * 16.f * k,
          afterhours::colors::set_opacity(brown, 120));
    const float peaks[][3] = {{500.f, 168.f, 34.f},
                              {548.f, 150.f, 48.f},
                              {598.f, 170.f, 36.f},
                              {570.f, 120.f, 28.f},
                              {520.f, 118.f, 24.f}};
    for (const auto &p : peaks) {
      afterhours::draw_triangle(at(p[0] - p[2], p[1] + p[2] * .72f),
                                at(p[0] + p[2], p[1] + p[2] * .72f),
                                at(p[0], p[1] - p[2]),
                                afterhours::colors::darken(brown, .9f));
      afterhours::draw_triangle(at(p[0] - p[2] * .3f, p[1] - p[2] * .42f),
                                at(p[0] + p[2] * .3f, p[1] - p[2] * .42f),
                                at(p[0], p[1] - p[2]), theme.surface);
    }

    const float woods[][2] = {{170.f, 170.f}, {225.f, 140.f}, {285.f, 205.f},
                              {650.f, 285.f}, {600.f, 330.f}, {190.f, 360.f},
                              {390.f, 385.f}};
    for (size_t c = 0; c < std::size(woods); ++c)
      for (int i = 0; i < 26; ++i) {
        const float x =
            woods[c][0] + std::fmod(static_cast<float>(i) * 37.7f, 92.f) - 46.f;
        const float y =
            woods[c][1] + std::fmod(static_cast<float>(i) * 53.3f, 58.f) - 29.f;
        afterhours::draw_circle_v(
            at(x, y), (7.f + i % 5) * k,
            i % 3 ? forest : afterhours::colors::lighten(forest, .18f));
      }

    const std::vector<Vector2Type> river{
        at(548.f, 150.f), at(500.f, 205.f), at(455.f, 235.f), at(415.f, 285.f),
        at(380.f, 350.f), at(355.f, 425.f), at(345.f, 480.f)};
    afterhours::draw_spline_linear(river.data(), static_cast<int>(river.size()),
                                   5.f * k, deep);

    struct Town {
      const char *name;
      float x, y;
      bool main;
    };
    const Town towns[] = {{"Emberfall", 402.f, 262.f, true},
                          {"Low Ferry", 255.f, 318.f, false},
                          {"Karst", 552.f, 278.f, false},
                          {"Saltwick", 628.f, 368.f, false},
                          {"Pinehollow", 222.f, 185.f, false},
                          {"North Watch", 430.f, 112.f, false}};
    const int roads[][2] = {{0, 1}, {0, 2}, {2, 3}, {0, 4}, {0, 5}, {5, 2}};
    for (const auto &r : roads) {
      const Town &a = towns[r[0]], &b = towns[r[1]];
      const std::vector<Vector2Type> road{
          at(a.x, a.y),
          at((a.x + b.x) / 2 + (b.y - a.y) * .12f,
             (a.y + b.y) / 2 - (b.x - a.x) * .1f),
          at(b.x, b.y)};
      afterhours::draw_spline_linear(road.data(), static_cast<int>(road.size()),
                                     3.2f * k,
                                     afterhours::colors::darken(brown, .75f));
    }

    const auto label_font = fonts.get_font("AtkinsonMock");
    const auto bold_font = fonts.get_font("AtkinsonMockBold");
    for (const Town &t : towns) {
      afterhours::draw_circle_v(at(t.x, t.y), (t.main ? 11.f : 8.f) * k,
                                theme.surface);
      afterhours::draw_circle_v(at(t.x, t.y), (t.main ? 7.f : 5.f) * k,
                                theme.error);
      afterhours::draw_text_ex(t.main ? bold_font : label_font, t.name,
                               at(t.x + 14.f, t.y - (t.main ? 26.f : 20.f)),
                               (t.main ? 25.f : 19.f) * k, 1.f, ink);
    }
    afterhours::draw_text_ex(label_font, "The Shallows", at(62.f, 438.f),
                             20.f * k, 1.f,
                             afterhours::colors::darken(deep, .8f));
    afterhours::draw_text_ex(label_font, "Karst Range", at(512.f, 46.f),
                             19.f * k, 1.f,
                             afterhours::colors::darken(brown, .8f));

    // Compass, scale bar and the sheet's own border.
    afterhours::draw_circle_lines_v(at(735.f, 58.f), 30.f * k, ink);
    afterhours::draw_triangle(at(735.f, 32.f), at(727.f, 60.f), at(743.f, 60.f),
                              theme.error);
    afterhours::draw_triangle(at(735.f, 84.f), at(743.f, 60.f), at(727.f, 60.f),
                              ink);
    afterhours::draw_text_ex(bold_font, "N", at(728.f, 4.f), 20.f * k, 1.f,
                             ink);
    for (int i = 0; i < 4; ++i)
      afterhours::draw_rectangle(
          {static_cast<float>(600 + i * 38) * k, 462.f * k, 38.f * k, 8.f * k},
          i % 2 ? theme.surface : ink);
    afterhours::draw_rectangle_lines_ex(
        {600.f * k, 462.f * k, 152.f * k, 8.f * k}, 1.6f * k, ink);
    afterhours::draw_text_ex(label_font, "0        5        10 km",
                             at(598.f, 474.f), 16.f * k, 1.f, ink);
    afterhours::draw_rectangle_lines_ex(
        {8.f * k, 8.f * k, 784.f * k, 484.f * k}, 3.f * k, ink);
    afterhours::draw_rectangle_lines_ex(
        {16.f * k, 16.f * k, 768.f * k, 468.f * k}, 1.2f * k,
        afterhours::colors::set_opacity(ink, 140));
  }

  void capture(const Theme &theme, FontManager &fonts) {
    if (!dirty)
      return;
    dirty = false;
    saved.clear();
    image = afterhours::capture_view(
        export_w, export_w * 5 / 8, [&] { draw_map(export_w, theme, fonts); },
        theme.surface);
    if (!image)
      return;
    texture = afterhours::texture_from_image(*image);
    if (const auto thumb = afterhours::thumbnail(*image, 376, 186)) {
      thumb_w = thumb->width;
      thumb_h = thumb->height;
      thumb_texture = afterhours::texture_from_image(*thumb);
    }
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(context, entity, theme_presets::cozy_kraft(),
                              ScreenOptions{.bg_name = "export_bg",
                                            .centered_stage = true,
                                            .stage_width = 1144,
                                            .lab_defaults = true});
    lab::header(frame, "Map export",
                "The sheet renders at export size, and the album gets a "
                "box-filtered thumbnail.",
                {.title_name = "export_title"});
    auto *fonts = afterhours::EntityHelper::get_singleton_cmp<FontManager>();
    if (!fonts)
      return;
    capture(frame.theme, *fonts);
    if (job && job->done())
      saved = job->wait() ? "Saved valley.png" : "Couldn't save valley.png";

    div(context, mk(frame.root.ent()),
        frame.layout(0, 136, 736, 460)
            .with_custom_background(frame.theme.surface)
            .with_ignore_pointer_events()
            .with_debug_name("export_preview")
            .with_on_draw_fg([this](RectangleType r) {
              if (texture.valid())
                afterhours::draw_texture_pro(
                    texture.handle,
                    {0.f, 0.f, static_cast<float>(image->width),
                     static_cast<float>(image->height)},
                    r, {0.f, 0.f}, 0.f, afterhours::colors::WHITE);
            }));
    frame.text("Actual pixels", 768, 136, 300, 26, 18, {.muted = true});
    div(context, mk(frame.root.ent()),
        frame.layout(768, 166, 376, 204)
            .with_custom_background(frame.theme.surface)
            .with_ignore_pointer_events()
            .with_debug_name("export_crop")
            .with_on_draw_fg([this](RectangleType r) {
              if (!texture.valid() || !image)
                return;
              const float k = static_cast<float>(image->width) / 800.f;
              afterhours::draw_texture_pro(
                  texture.handle,
                  {445.f * k - r.width / 2, 262.f * k - r.height / 2, r.width,
                   r.height},
                  r, {0.f, 0.f}, 0.f, afterhours::colors::WHITE);
            }));
    frame.text("Album thumbnail", 768, 384, 300, 26, 18, {.muted = true});
    div(context, mk(frame.root.ent()),
        frame
            .layout(768, 414, static_cast<float>(std::max(thumb_w, 1)),
                    static_cast<float>(std::max(thumb_h, 1)))
            .with_custom_background(frame.theme.surface)
            .with_ignore_pointer_events()
            .with_debug_name("export_thumbnail")
            .with_on_draw_fg([this](RectangleType r) {
              if (thumb_texture.valid())
                afterhours::draw_texture_pro(
                    thumb_texture.handle,
                    {0.f, 0.f, static_cast<float>(thumb_w),
                     static_cast<float>(thumb_h)},
                    r, {0.f, 0.f}, 0.f, afterhours::colors::WHITE);
            }));

    const int sizes[] = {1200, 2400, 3600};
    const char *names[] = {"export_1200", "export_2400", "export_3600"};
    for (int i = 0; i < 3; ++i)
      if (frame.button(std::format("{} px", sizes[i]),
                       static_cast<float>(i) * 150.f, 620, 136,
                       {.name = names[i], .height = 44})) {
        export_w = sizes[i];
        dirty = true;
        capture(frame.theme, *fonts);
      }
    if (frame.button("Export PNG", 464, 620, 180,
                     {.name = "export_png", .primary = true, .height = 44}) &&
        image) {
      saved.clear();
      job = afterhours::save_image_async(
          *image, std::filesystem::temp_directory_path() / "wm_map_export" /
                      "valley.png");
    }
    frame.text(image ? std::format("Export {} x {} · thumbnail {} x {}{}",
                                   image->width, image->height, thumb_w,
                                   thumb_h, saved.empty() ? "" : " · " + saved)
                     : "The capture didn't come back.",
               660, 624, 484, 34, 17, {.name = "export_status", .muted = true});
    frame.text("The window stays at 720p the whole time.", 0, 676, 800, 26, 17,
               {.muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(map_export_lab, "System Demos",
                        "capture a view at export size", MapExportLab)
