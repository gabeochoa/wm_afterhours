#include "screens/Camera2DLab.h"

#include <afterhours/src/drawing_helpers.h>
#include <afterhours/src/plugins/camera.h>
#include <afterhours/src/plugins/window_manager.h>

namespace {

constexpr float PANEL_W = 740.f;
constexpr float PANEL_H = 420.f;
constexpr RectangleType WORLD{0.f, 0.f, 1280.f, 720.f};
constexpr Vector2Type PLAYER{1028.f, 528.f};

struct Stop {
  afterhours::camera::View2D view;
  std::string name;
  std::string proof;
  std::optional<Vector2Type> cursor;
};

// Each stop starts from a plain View2D and calls the one operation it's
// named for. Nothing accumulates between stops, which is what makes a
// slider a set of cameras rather than a history of where it's been.
Stop make_stop(int index) {
  const Vector2Type panel{PANEL_W, PANEL_H};
  afterhours::camera::View2D view;
  if (index == 0) {
    view.fit(WORLD, panel, 18.f);
    return {view, "Fit",
            fmt::format("fit(world, panel, 18) · world x {:.0f}..{:.0f}, "
                        "y {:.0f}..{:.0f} on the panel",
                        view.world_to_screen({0.f, 360.f}).x,
                        view.world_to_screen({1280.f, 360.f}).x,
                        view.world_to_screen({640.f, 0.f}).y,
                        view.world_to_screen({640.f, 720.f}).y),
            {}};
  }
  if (index == 1) {
    view.centre_on({640.f, 360.f}, panel);
    view.zoom = 0.75f;
    const Vector2Type cursor{540.f, 300.f};
    const Vector2Type under = view.screen_to_world(cursor);
    view.zoom_to_cursor(cursor, 2.f, 0.25f, 4.f);
    const Vector2Type still = view.world_to_screen(under);
    return {view, "Zoom to cursor",
            fmt::format("world ({:.0f}, {:.0f}) was under the cursor and "
                        "is still at ({:.0f}, {:.0f})",
                        under.x, under.y, still.x, still.y),
            cursor};
  }
  if (index == 2) {
    view.centre_on({1260.f, 700.f}, panel);
    view.zoom = 1.2f;
    view.clamp_to(WORLD, panel);
    const RectangleType seen = view.visible_rect(panel);
    return {view, "Clamped",
            fmt::format("asked for (1260, 700) · view ends at x {:.0f}, "
                        "y {:.0f}, the world's own edges",
                        seen.x + seen.width, seen.y + seen.height),
            {}};
  }
  view.centre_on({250.f, 200.f}, panel);
  view.zoom = 1.f;
  // A second of following at a fixed step. The rate is the feel; the
  // frame count isn't, which is the point of the exponential.
  for (int i = 0; i < 60; ++i)
    view.follow(PLAYER, 1.f / 60.f, 1.8f);
  const float gap = std::hypot(PLAYER.x - view.target.x,
                               PLAYER.y - view.target.y);
  return {view, "Follow",
          fmt::format("60 steps of follow(player, 1/60, 1.8) · {:.0f} "
                      "world px still to close",
                      gap),
          {}};
}

void draw_world() {
  using namespace afterhours;
  draw_rectangle(WORLD, {238, 196, 132, 255});
  draw_rectangle({0.f, 430.f, 1280.f, 290.f}, {196, 140, 92, 255});
  draw_circle_v({180.f, 150.f}, 72.f, {250, 226, 160, 255});
  draw_circle_v({180.f, 150.f}, 54.f, {255, 240, 190, 255});
  for (int x = 0; x <= 1280; x += 80)
    draw_rectangle({static_cast<float>(x), 0.f, 3.f, 720.f},
                   {214, 172, 114, 255});
  for (int y = 0; y <= 720; y += 80)
    draw_rectangle({0.f, static_cast<float>(y), 1280.f, 3.f},
                   {214, 172, 114, 255});
  // A dry channel running across the flat, so panning has something to
  // measure itself against besides the grid.
  for (int i = 0; i < 24; ++i) {
    const float x = static_cast<float>(i) * 56.f;
    const float y = 360.f + 90.f * std::sin(static_cast<float>(i) * 0.55f);
    draw_circle_v({x, y}, 17.f, {186, 138, 92, 255});
  }
  for (int i = 0; i < 12; ++i) {
    const float x = 70.f + static_cast<float>(i) * 105.f;
    const float y = 330.f + static_cast<float>(i % 3) * 96.f;
    draw_rectangle({x - 4.f, y, 8.f, 74.f}, {74, 104, 62, 255});
    draw_circle_v({x, y - 26.f}, 31.f, {96, 142, 76, 255});
    draw_circle_v({x - 21.f, y - 4.f}, 20.f, {120, 166, 88, 255});
    draw_circle_v({x + 20.f, y - 8.f}, 18.f, {82, 126, 68, 255});
  }
  // The cistern the zoom stop puts under the cursor.
  draw_rectangle({812.f, 424.f, 110.f, 96.f}, {112, 128, 144, 255});
  draw_rectangle({800.f, 404.f, 134.f, 24.f}, {70, 80, 96, 255});
  draw_rectangle({812.f, 462.f, 110.f, 12.f}, {70, 80, 96, 255});
  draw_rectangle_outline({6.f, 6.f, 1268.f, 708.f}, {38, 42, 54, 255}, 8.f);
  draw_circle_v(PLAYER, 24.f, {38, 92, 168, 255});
  draw_circle_v({PLAYER.x, PLAYER.y - 8.f}, 9.f, {160, 200, 240, 255});
  draw_text("SALT FLAT", 36.f, 28.f, 40.f, {52, 44, 38, 255});
  draw_text("cistern", 806.f, 532.f, 28.f, {52, 44, 38, 255});
}

} // namespace

void Camera2DLab::for_each_with(afterhours::Entity &entity,
                                UIContext<InputAction> &context, float) {
  auto frame = begin_screen(
      context, entity, theme_presets::neon_dark(),
      ScreenOptions{.bg_name = "camera_2d_bg",
                    .centered_stage = true,
                    .stage_width = 1144,
                    .lab_defaults = true});
  const float s = frame.s;
  lab::header(frame, "2D camera and resolution",
              "camera::View2D does the looking on the left; "
              "window_manager::State decides where the picture lands.",
              {.title_name = "camera_2d_title"});

  const int index = std::clamp(
      static_cast<int>(std::lround(stop_t * 3.f)), 0, 3);
  stop_t = static_cast<float>(index) / 3.f;
  const Stop stop = make_stop(index);

  div(context, mk(frame.root.ent(), 10),
      frame.layout(0, 140, PANEL_W, PANEL_H)
          .with_custom_background(frame.theme.surface)
          .with_ignore_pointer_events()
          .with_debug_name("camera_2d_viewport")
          .with_on_draw_fg([stop](RectangleType r) {
            using namespace afterhours;
            // The view was solved for a 740x420 panel. Moving its offset
            // to where the panel actually is, and scaling the zoom with
            // it, is the only translation between the two.
            const float scale = r.width / PANEL_W;
            camera::View2D view = stop.view;
            view.zoom *= scale;
            view.offset = {r.x + stop.view.offset.x * scale,
                           r.y + stop.view.offset.y * scale};
            ScopedScissor clip(static_cast<int>(r.x),
                               static_cast<int>(r.y),
                               static_cast<int>(r.width),
                               static_cast<int>(r.height));
            draw_rectangle(r, {24, 28, 38, 255});
            camera::begin(view);
            draw_world();
            camera::end();
            if (stop.cursor) {
              const Vector2Type c{r.x + stop.cursor->x * scale,
                                  r.y + stop.cursor->y * scale};
              const afterhours::Color red{224, 58, 48, 255};
              draw_circle_lines_v(c, 16.f * scale, red);
              draw_line_ex({c.x - 26.f * scale, c.y},
                           {c.x + 26.f * scale, c.y}, 3.f * scale, red);
              draw_line_ex({c.x, c.y - 26.f * scale},
                           {c.x, c.y + 26.f * scale}, 3.f * scale, red);
            }
          }));

  // --- the app's own resolution state ---------------------------------
  afterhours::window_manager::State state{{1280, 720}};
  state.set_window(640, 520);
  const RectangleType dest = state.dest();
  lab::section(frame, {764, 140, 380, 540}, "Resolution state",
               {.name = "camera_2d_state"});
  frame.text("A 1280x720 scene in a 640x520 window", 784, 182, 340, 24, 17,
             {.name = "camera_2d_state_caption", .muted = true});
  div(context, mk(frame.root.ent(), 11),
      frame.layout(784, 214, 340, 276)
          .with_custom_background(frame.theme.surface)
          .with_ignore_pointer_events()
          .with_debug_name("camera_2d_window")
          .with_on_draw_fg([state, dest](RectangleType r) {
            using namespace afterhours;
            // Every rect below is the state's. The window is drawn at
            // r.width/640 so it fits the panel, and that display scale
            // is the only number this screen invents.
            const float k = r.width / 640.f;
            const auto place = [&](RectangleType w) {
              return RectangleType{r.x + w.x * k, r.y + w.y * k,
                                   w.width * k, w.height * k};
            };
            const auto content = [&](RectangleType c) {
              return place(state.content_rect_to_window(c));
            };
            draw_rectangle(r, {18, 20, 28, 255}); // the bars
            draw_rectangle(place(dest), {238, 196, 132, 255});
            draw_rectangle(content({0.f, 500.f, 1280.f, 220.f}),
                           {196, 140, 92, 255});
            draw_rectangle(content({0.f, 0.f, 1280.f, 72.f}),
                           {52, 44, 38, 255});
            for (int i = 0; i < 6; ++i) {
              const float x = 120.f + static_cast<float>(i) * 210.f;
              draw_rectangle(content({x - 6.f, 576.f, 12.f, 92.f}),
                             {74, 104, 62, 255});
              const Vector2Type top = state.content_to_window({x, 544.f});
              draw_circle_v({r.x + top.x * k, r.y + top.y * k},
                            38.f * state.window_scale() * k,
                            {96, 142, 76, 255});
            }
            // Round in the scene, round in the window, or the letterbox
            // is lying.
            const Vector2Type centre =
                state.content_to_window({640.f, 340.f});
            const Vector2Type at{r.x + centre.x * k, r.y + centre.y * k};
            const float radius = 140.f * state.window_scale() * k;
            draw_circle_v(at, radius, {228, 48, 40, 255});
            draw_circle_v(at, radius * 0.74f, {246, 226, 190, 255});
            draw_circle_v(at, radius * 0.48f, {228, 48, 40, 255});
            draw_rectangle_outline(place(dest), {38, 42, 54, 255}, 2.f);
            draw_rectangle_outline(r, {140, 160, 180, 255}, 1.f);
          }));
  const auto bar = state.try_window_to_content({320.f, 40.f});
  const Vector2Type disc = state.content_to_window({640.f, 340.f});
  const std::array<std::string, 5> lines{
      fmt::format("dest() · ({:.0f}, {:.0f}) {:.0f}x{:.0f}", dest.x,
                  dest.y, dest.width, dest.height),
      fmt::format("scale() {:.2f} · window_scale() {:.2f}", state.scale(),
                  state.window_scale()),
      fmt::format("letterboxed() · {} · {:.0f}px bars top and bottom",
                  state.letterboxed() ? "yes" : "no", dest.y),
      fmt::format("disc centre (640, 340) -> window ({:.0f}, {:.0f})",
                  disc.x, disc.y),
      bar ? "a click on a bar reached the content"
          : "try_window_to_content(320, 40) · no content there"};
  for (size_t i = 0; i < lines.size(); ++i)
    frame.text(lines[i], 784, 506 + static_cast<float>(i) * 26.f, 348, 24,
               16,
               {.name = fmt::format("camera_2d_state_{}", i),
                .muted = i > 1});

  // --- camera controls and readouts ------------------------------------
  lab::section(frame, {0, 576, 740, 104}, "",
               {.name = "camera_2d_controls"});
  frame.text(fmt::format("Camera · {}", stop.name), 24, 594, 300, 26, 18,
             {.name = "camera_2d_stop"});
  slider(context, mk(frame.root.ent(), 201), stop_t,
         frame.layout(24, 630, 300, 28)
             .with_corner_radius(8 * s)
             .with_debug_name("camera_2d_stop_slider"));
  const RectangleType seen = stop.view.visible_rect({PANEL_W, PANEL_H});
  frame.text(fmt::format("zoom {:.3f} · target ({:.0f}, {:.0f})",
                         stop.view.zoom, stop.view.target.x,
                         stop.view.target.y),
             360, 590, 356, 24, 17, {.name = "camera_2d_view"});
  frame.text(fmt::format("visible_rect · ({:.0f}, {:.0f}) {:.0f}x{:.0f}",
                         seen.x, seen.y, seen.width, seen.height),
             360, 614, 356, 24, 17,
             {.name = "camera_2d_visible", .muted = true});
  frame.text(stop.proof, 360, 638, 356, 40, 16,
             {.name = "camera_2d_proof", .muted = true});
}
