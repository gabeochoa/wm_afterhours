#pragma once

#include "../../external.h"
#include "../../input_mapping.h"
#include "../ExampleScreenRegistry.h"
#include <afterhours/ah.h>
#include <algorithm>
#include <string>
#include <utility>
#include <vector>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

struct MinesweeperLab : ScreenSystem<UIContext<InputAction>> {
  static constexpr int kSize = 16;
  static constexpr int kMines = 40;

  enum struct Phase { Playing, Lost, Won };

  bool mine[kSize][kSize]{};
  int neighbours[kSize][kSize]{};
  bool revealed[kSize][kSize]{};
  bool flagged[kSize][kSize]{};
  bool laid_out = false;
  bool started = false;
  bool window_open = true;
  bool minimized = false;
  bool maximized = false;
  bool start_menu_open = false;
  bool cell_pressed = false;
  Phase phase = Phase::Playing;
  int flags_left = kMines;
  float elapsed_seconds = 0.f;
  std::string status_message =
      "Left click to reveal. Right click to mark a mine.";

  const afterhours::Color desktop_teal{0, 128, 128, 255};
  const afterhours::Color win_gray{192, 192, 192, 255};
  const afterhours::Color win_light{255, 255, 255, 255};
  const afterhours::Color win_mid{128, 128, 128, 255};
  const afterhours::Color win_dark{51, 51, 51, 255};
  const afterhours::Color title_blue{0, 0, 128, 255};
  const afterhours::Color black{0, 0, 0, 255};

  ComponentConfig box(float scale, float x, float y, float width,
                      float height) const {
    return ComponentConfig{}
        .with_size(ComponentSize{pixels(width * scale), pixels(height * scale)})
        .with_absolute_position(pixels(x * scale), pixels(y * scale))
        .with_background(Theme::Usage::None).with_corner_radius(0).with_skip_grid_snap(true);
  }

  // The mock mixes three shadow colours: black on the window and Start,
  // #333 on the title buttons, and #808080 everywhere inside the game.
  static void draw_bevel(RectangleType r, afterhours::Color fill, bool raised,
                         float thickness,
                         afterhours::Color dark = {128, 128, 128, 255}) {
    const auto top_left = raised ? afterhours::Color{255, 255, 255, 255} : dark;
    const auto bottom_right = raised ? dark : afterhours::Color{255, 255, 255, 255};
    afterhours::draw_rectangle(r, fill);
    afterhours::draw_rectangle({r.x, r.y, r.width, thickness}, top_left);
    afterhours::draw_rectangle({r.x, r.y, thickness, r.height}, top_left);
    afterhours::draw_rectangle(
        {r.x, r.y + r.height - thickness, r.width, thickness}, bottom_right);
    afterhours::draw_rectangle(
        {r.x + r.width - thickness, r.y, thickness, r.height}, bottom_right);
  }

  static void draw_bomb(RectangleType r, afterhours::Color color) {
    const float s = std::min(r.width, r.height) / 24.f;
    const float cx = r.x + r.width * 0.5f;
    const float cy = r.y + r.height * 0.55f;
    for (int i = 0; i < 4; ++i) {
      const float dx = i % 2 == 0 ? 1.f : 0.f;
      const float dy = i % 2 == 0 ? 0.f : 1.f;
      afterhours::draw_line_ex({cx - dx * 10.f * s, cy - dy * 10.f * s},
                               {cx + dx * 10.f * s, cy + dy * 10.f * s},
                               2.f * s, color);
    }
    afterhours::draw_line_ex({cx - 7.f * s, cy - 7.f * s},
                             {cx + 7.f * s, cy + 7.f * s}, 2.f * s, color);
    afterhours::draw_line_ex({cx + 7.f * s, cy - 7.f * s},
                             {cx - 7.f * s, cy + 7.f * s}, 2.f * s, color);
    afterhours::draw_circle(static_cast<int>(cx), static_cast<int>(cy), 7.f * s,
                            color);
    afterhours::draw_rectangle(
        {cx - 4.f * s, cy - 4.f * s, 4.f * s, 4.f * s},
        afterhours::Color{255, 255, 255, 255});
  }

  static void draw_flag(RectangleType r, float scale) {
    const float cx = r.x + r.width * 0.5f;
    const float top = r.y + 5.f * scale;
    afterhours::draw_line_ex({cx, top}, {cx, r.y + 20.f * scale}, 2.f * scale,
                             afterhours::Color{0, 0, 0, 255});
    afterhours::draw_triangle({cx + scale, top - scale}, {cx - 11.f * scale, top + 5.f * scale},
                              {cx + scale, top + 11.f * scale}, afterhours::Color{0, 0, 0, 255});
    afterhours::draw_triangle({cx, top}, {cx - 9.f * scale, top + 5.f * scale},
                              {cx, top + 10.f * scale},
                              afterhours::Color{220, 0, 0, 255});
    afterhours::draw_line_ex({cx - 7.f * scale, r.y + 21.f * scale},
                             {cx + 7.f * scale, r.y + 21.f * scale},
                             2.f * scale, afterhours::Color{0, 0, 0, 255});
  }

  static void draw_smiley(RectangleType r, Phase phase, bool pressing) {
    const float s = std::min(r.width, r.height) / 44.f;
    const float cx = r.x + r.width * 0.5f;
    const float cy = r.y + r.height * 0.5f;
    const afterhours::Color ink{0, 0, 0, 255};
    afterhours::draw_circle(static_cast<int>(cx), static_cast<int>(cy),
                            16.f * s, afterhours::Color{255, 255, 0, 255});
    afterhours::draw_ring(cx, cy, 15.f * s, 16.5f * s, 40, ink);
    if (phase == Phase::Won) {
      afterhours::draw_rectangle({cx - 13 * s, cy - 8 * s, 26 * s, 7 * s}, ink);
      afterhours::draw_line_ex({cx - 7 * s, cy + 5 * s}, {cx, cy + 10 * s}, 2 * s, ink);
      afterhours::draw_line_ex({cx, cy + 10 * s}, {cx + 7 * s, cy + 5 * s}, 2 * s, ink);
      return;
    }
    if (phase == Phase::Lost) {
      for (float ex : {-6.f, 6.f}) {
        afterhours::draw_line_ex({cx + (ex - 3) * s, cy - 8 * s}, {cx + (ex + 3) * s, cy - 2 * s}, 2 * s, ink);
        afterhours::draw_line_ex({cx + (ex + 3) * s, cy - 8 * s}, {cx + (ex - 3) * s, cy - 2 * s}, 2 * s, ink);
      }
      afterhours::draw_line_ex({cx - 7 * s, cy + 10 * s}, {cx, cy + 5 * s}, 2 * s, ink);
      afterhours::draw_line_ex({cx, cy + 5 * s}, {cx + 7 * s, cy + 10 * s}, 2 * s, ink);
      return;
    }
    afterhours::draw_rectangle({cx - 7 * s, cy - 7 * s, 3 * s, 6 * s}, ink);
    afterhours::draw_rectangle({cx + 4 * s, cy - 7 * s, 3 * s, 6 * s}, ink);
    if (pressing) {
      afterhours::draw_ring(cx, cy + 7 * s, 3.5f * s, 5.5f * s, 28, ink);
      return;
    }
    afterhours::draw_ring_segment(cx, cy + 1 * s, 8 * s, 10 * s, 20, 160, 28, ink);
  }

  static void draw_monitor(RectangleType r) {
    const float s = r.width / 48.f;
    draw_bevel({r.x + 3.f * s, r.y, 36.f * s, 30.f * s},
               afterhours::Color{192, 192, 192, 255}, true, 2.f * s);
    afterhours::draw_rectangle(
        {r.x + 7.f * s, r.y + 4.f * s, 28.f * s, 20.f * s},
        afterhours::Color{0, 0, 128, 255});
    afterhours::draw_rectangle(
        {r.x + 16.f * s, r.y + 30.f * s, 13.f * s, 6.f * s},
        afterhours::Color{192, 192, 192, 255});
    afterhours::draw_rectangle(
        {r.x + 9.f * s, r.y + 37.f * s, 33.f * s, 5.f * s},
        afterhours::Color{192, 192, 192, 255});
  }

  static void draw_windows_mark(RectangleType r) {
    const float s = std::min(r.width, r.height) / 16.f;
    const float x = r.x + (r.width - 13.f * s) * 0.5f;
    const float y = r.y + (r.height - 13.f * s) * 0.5f;
    const afterhours::Color dark{0, 105, 50, 255};
    const afterhours::Color bright{0, 150, 72, 255};
    afterhours::draw_rectangle({x, y, 6.f * s, 6.f * s}, bright);
    afterhours::draw_rectangle({x + 7.f * s, y, 6.f * s, 6.f * s}, dark);
    afterhours::draw_rectangle({x, y + 7.f * s, 6.f * s, 6.f * s}, dark);
    afterhours::draw_rectangle(
        {x + 7.f * s, y + 7.f * s, 6.f * s, 6.f * s}, bright);
  }

  void reset() {
    for (int r = 0; r < kSize; ++r)
      for (int c = 0; c < kSize; ++c) {
        mine[r][c] = false;
        neighbours[r][c] = 0;
        revealed[r][c] = false;
        flagged[r][c] = false;
      }

    unsigned state = 0x5EEDu;
    int placed = 0;
    while (placed < kMines) {
      state = state * 1664525u + 1013904223u;
      const int r = static_cast<int>((state >> 16) % kSize);
      state = state * 1664525u + 1013904223u;
      const int c = static_cast<int>((state >> 16) % kSize);
      if (mine[r][c])
        continue;
      mine[r][c] = true;
      ++placed;
    }

    for (int r = 0; r < kSize; ++r)
      for (int c = 0; c < kSize; ++c)
        for (int dr = -1; dr <= 1; ++dr)
          for (int dc = -1; dc <= 1; ++dc) {
            const int nr = r + dr;
            const int nc = c + dc;
            if (nr >= 0 && nc >= 0 && nr < kSize && nc < kSize && mine[nr][nc])
              ++neighbours[r][c];
          }

    phase = Phase::Playing;
    flags_left = kMines;
    elapsed_seconds = 0.f;
    laid_out = true;
    started = false;

    for (int r = 0; r < kSize; ++r) {
      bool done = false;
      for (int c = 0; c < kSize; ++c) {
        if (!mine[r][c] && neighbours[r][c] == 0) {
          reveal(r, c);
          done = true;
          break;
        }
      }
      if (done)
        break;
    }

    int flagged_count = 0;
    for (int r = 0; r < kSize && flagged_count < 2; ++r)
      for (int c = 0; c < kSize && flagged_count < 2; ++c)
        if (mine[r][c] && !revealed[r][c]) {
          flagged[r][c] = true;
          --flags_left;
          ++flagged_count;
        }
    status_message = "Left click to reveal. Right click to mark a mine.";
  }

  void reveal(int row, int col) {
    if (revealed[row][col] || flagged[row][col])
      return;
    if (mine[row][col]) {
      revealed[row][col] = true;
      phase = Phase::Lost;
      status_message = "Game over. Click the smile to try again.";
      return;
    }

    std::vector<std::pair<int, int>> stack{{row, col}};
    while (!stack.empty()) {
      const auto [r, c] = stack.back();
      stack.pop_back();
      if (r < 0 || c < 0 || r >= kSize || c >= kSize)
        continue;
      if (revealed[r][c] || flagged[r][c] || mine[r][c])
        continue;
      revealed[r][c] = true;
      if (neighbours[r][c] != 0)
        continue;
      for (int dr = -1; dr <= 1; ++dr)
        for (int dc = -1; dc <= 1; ++dc)
          if (dr != 0 || dc != 0)
            stack.push_back({r + dr, c + dc});
    }
    check_win();
    if (phase == Phase::Playing)
      status_message = fmt::format("{} squares open.", revealed_count());
  }

  void check_win() {
    for (int r = 0; r < kSize; ++r)
      for (int c = 0; c < kSize; ++c)
        if (!mine[r][c] && !revealed[r][c])
          return;
    phase = Phase::Won;
    status_message = "You win! Every safe square is clear.";
  }

  int revealed_count() const {
    int count = 0;
    for (int r = 0; r < kSize; ++r)
      for (int c = 0; c < kSize; ++c)
        count += revealed[r][c] ? 1 : 0;
    return count;
  }

  static afterhours::Color count_color(int n) {
    switch (n) {
    case 1:
      return {0, 0, 255, 255};
    case 2:
      return {0, 128, 0, 255};
    case 3:
      return {255, 0, 0, 255};
    case 4:
      return {0, 0, 128, 255};
    case 5:
      return {128, 0, 0, 255};
    case 6:
      return {0, 128, 128, 255};
    case 7:
      return {0, 0, 0, 255};
    default:
      return {128, 128, 128, 255};
    }
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float dt) override {
    if (!laid_out)
      reset();
    if (started && phase == Phase::Playing && window_open && !minimized)
      elapsed_seconds = std::min(999.f, elapsed_seconds + dt);

    Theme theme;
    theme.font = black;
    theme.darkfont = win_light;
    theme.background = win_gray;
    theme.surface = win_gray;
    theme.primary = win_gray;
    theme.secondary = win_gray;
    theme.accent = title_blue;
    theme.roundness = 0.f;
    theme.segments = 4;
    context.set_theme(theme);
    context.scaling_mode = ScalingMode::Adaptive;
    UIStylingDefaults::get().set_default_font("AtkinsonMock", pixels(16.f));

    const float scale = std::min(context.screen_width / 1280.f, context.screen_height / 720.f);
    div(context, mk(entity), ComponentConfig{}
        .with_size({pixels(context.screen_width), pixels(context.screen_height)})
        .with_custom_background(desktop_teal).with_corner_radius(0));
    auto root =
        div(context, mk(entity),
            box(scale, 0.f, 0.f, 1280.f, 720.f)
                .with_absolute_position((context.screen_width - 1280 * scale) / 2, (context.screen_height - 720 * scale) / 2)
                .with_on_draw_bg([color = desktop_teal](RectangleType r) {
                  afterhours::draw_rectangle(r, color);
                })
                .with_debug_name("ms_root"));

    div(context, mk(root.ent()),
        box(scale, 48.f, 25.f, 48.f, 44.f)
            .with_on_draw_bg([](RectangleType r) { draw_monitor(r); })
            .with_debug_name("ms_desktop_icon"));
    div(context, mk(root.ent()),
        box(scale, 24.f, 74.f, 95.f, 16.f)
            .with_label("My Computer")
            .with_font("AtkinsonMock", pixels(13.f * scale))
            .with_custom_text_color(win_light)
            .with_alignment(TextAlignment::Center)
            .with_debug_name("ms_desktop_label"));

    const float window_x = maximized ? 0.f : 406.f;
    const float window_y = maximized ? 0.f : 23.f;
    const float window_w = maximized ? 1280.f : 468.f;
    const float window_h = maximized ? 681.f : 629.f;
    const float game_x = maximized ? (window_w - 456.f) / 2 : 6.f;
    const float board_x = game_x + 15.f;
    if (window_open && !minimized) {
      auto window =
          div(context, mk(root.ent()),
              box(scale, window_x, window_y, window_w, window_h)
                  .with_on_draw_bg([color = win_gray, scale](RectangleType r) {
                    afterhours::draw_rectangle({r.x + 2 * scale, r.y + 2 * scale, r.width, r.height},
                                               {0, 0, 0, 102});
                    draw_bevel(r, color, true, 2.f * scale, {0, 0, 0, 255});
                  })
                  .with_debug_name("ms_window"));

      div(context, mk(window.ent()),
          box(scale, 6.f, 6.f, window_w - 12.f, 28.f)
              .with_on_draw_bg([color = title_blue](RectangleType r) {
                afterhours::draw_rectangle(r, color);
              })
              .with_debug_name("ms_titlebar"));
      div(context, mk(window.ent()),
          box(scale, 8.f, 9.f, 21.f, 21.f)
              .with_on_draw_bg([scale](RectangleType r) {
                afterhours::draw_rectangle(r, afterhours::Color{192, 192, 192, 255});
                draw_bomb(r, afterhours::Color{0, 0, 0, 255});
              })
              .with_debug_name("ms_title_icon"));
      div(context, mk(window.ent()),
          box(scale, 35.f, 8.f, window_w - 120.f, 24.f)
              .with_label("Minesweeper")
              .with_font("AtkinsonMockBold", pixels(16.f * scale))
              .with_custom_text_color(win_light)
              .with_alignment(TextAlignment::Left)
              .with_debug_name("ms_title"));

      auto title_button = [&](int id, float x,
                              const std::string &name) {
        return button(
            context, mk(window.ent(), id),
            box(scale, x, 9.f, 22.f, 22.f)
                .with_custom_text_color(black)
                .with_alignment(TextAlignment::Center)
                .with_click_activation(ClickActivationMode::Release)
                .with_on_draw_bg([color = win_gray, scale](RectangleType r) {
                  draw_bevel(r, color, true, 2.f * scale, {51, 51, 51, 255});
                })
                .with_on_draw_fg([id, scale](RectangleType r) {
                  const auto glyph_ink = afterhours::Color{0, 0, 0, 255};
                  if (id == 3) {
                    afterhours::draw_rectangle({r.x + 5 * scale, r.y + 15 * scale, 12 * scale, 2 * scale}, glyph_ink);
                    return;
                  }
                  if (id == 4) {
                    afterhours::draw_rectangle_lines_ex({r.x + 5 * scale, r.y + 5 * scale, 12 * scale, 12 * scale}, scale, glyph_ink);
                    afterhours::draw_rectangle({r.x + 5 * scale, r.y + 5 * scale, 12 * scale, 3 * scale}, glyph_ink);
                    return;
                  }
                  afterhours::draw_line_ex({r.x + 6 * scale, r.y + 6 * scale}, {r.x + 16 * scale, r.y + 16 * scale}, 2 * scale, glyph_ink);
                  afterhours::draw_line_ex({r.x + 16 * scale, r.y + 6 * scale}, {r.x + 6 * scale, r.y + 16 * scale}, 2 * scale, glyph_ink);
                })
                .with_debug_name(name));
      };

      if (title_button(3, window_w - 79.f, "ms_minimize"))
        minimized = true;
      if (title_button(4, window_w - 55.f, "ms_maximize")) {
        maximized = !maximized;
        status_message = maximized ? "Window maximized." : "Window restored.";
      }
      if (title_button(5, window_w - 31.f, "ms_close")) {
        window_open = false;
        minimized = false;
      }

      const auto menu_button = [&](int id, const std::string &text, float x, float w,
                                   const std::string &name, const std::string &tip) {
        auto result = button(context, mk(window.ent(), id), box(scale, x, 36.f, w, 24.f)
            .with_label(text).with_font("AtkinsonMock", pixels(16 * scale))
            .with_custom_text_color(black).with_alignment(TextAlignment::Left)
            .with_tooltip(tip).with_click_activation(ClickActivationMode::Release)
            .with_on_draw_fg([scale](RectangleType r) {
              afterhours::draw_rectangle({r.x + 5 * scale, r.y + 19 * scale, 10 * scale, scale},
                                         {0, 0, 0, 255});
            })
            .with_debug_name(name));
        result.ent().get<HasLabel>().text_x_offset = 5 * scale;
        if (context.was_hot(result.ent().id)) {
          result.ent().addComponentIfMissing<afterhours::HasColor>(title_blue).set(title_blue);
          result.ent().get<HasLabel>().explicit_text_color = win_light;
        }
        return result;
      };
      if (menu_button(10, "Game", 10, 54, "ms_game_menu", "New game")) reset();
      if (menu_button(11, "Help", 74, 46, "ms_help", "Help"))
        status_message = "Reveal a square. Right-click to flag a mine. Clear every safe square.";

      div(context, mk(window.ent()),
          box(scale, game_x, 63.f, 456.f, 532.f)
              .with_on_draw_bg([color = win_gray, scale](RectangleType r) {
                draw_bevel(r, color, true, 3 * scale);
              })
              .with_debug_name("ms_game"));
      div(context, mk(window.ent()),
          box(scale, board_x, 78.f, 426.f, 68.f)
              .with_on_draw_bg([color = win_gray, scale](RectangleType r) {
                draw_bevel(r, color, false, 3.f * scale);
              })
              .with_debug_name("ms_score"));

      const auto counter = [&](int id, int value, float x, const std::string &name) {
        div(context, mk(window.ent(), id), box(scale, x, 88.f, 140.f, 48.f)
            .with_label(fmt::format("{:03d}", value))
            .with_font("DGOneMock", pixels(42 * scale)).with_letter_spacing(2 * scale)
            .with_custom_text_color(afterhours::Color{255, 0, 0, 255})
            .with_alignment(TextAlignment::Center).with_text_inset(0, 0)
            .with_on_draw_bg([scale](RectangleType r) {
              draw_bevel(r, {0, 0, 0, 255}, false, scale, {119, 119, 119, 255});
            })
            .with_debug_name(name));
      };
      counter(20, flags_left, board_x + 10, "ms_mines");
      {
        auto face = button(context, mk(window.ent()),
                           box(scale, board_x + 191.f, 90.f, 44.f, 44.f)
                               .with_background(Theme::Usage::None)
                               .with_tooltip("New game").with_accessible_name("New game")
                               .with_click_activation(ClickActivationMode::Release)
                               .with_debug_name("ms_reset"));
        const bool pressed = context.was_active(face.ent().id);
        face.ent().addComponentIfMissing<HasOnDraw>().bg =
            [color = win_gray, scale, pressed](RectangleType r) {
              draw_bevel(r, color, !pressed, 3 * scale);
            };
        face.ent().get<HasOnDraw>().fg =
            [phase = phase, pressing = cell_pressed](RectangleType r) {
              draw_smiley(r, phase, pressing);
            };
        if (face) reset();
      }
      counter(21, static_cast<int>(elapsed_seconds), board_x + 276, "ms_timer");

      auto board =
          div(context, mk(window.ent()),
              box(scale, board_x, 158.f, 422.f, 422.f)
                  .with_on_draw_bg([color = win_gray, scale](RectangleType r) {
                    draw_bevel(r, color, false, 3.f * scale);
                  })
                  .with_debug_name("ms_board"));

      cell_pressed = false;
      for (int row = 0; row < kSize; ++row) {
        for (int col = 0; col < kSize; ++col) {
          const bool open = revealed[row][col];
          const bool lost_mine = phase == Phase::Lost && mine[row][col];
          const bool has_flag = flagged[row][col] && !lost_mine;
          const int nearby = neighbours[row][col];
          const std::string face = open && !mine[row][col] && nearby > 0
                                       ? std::to_string(nearby)
                                       : "";

          auto cell = button(
              context, mk(board.ent(), row * kSize + col),
              box(scale, 3.f + static_cast<float>(col) * 26.f,
                  3.f + static_cast<float>(row) * 26.f, 26.f, 26.f)
                  .with_label(face)
                  .with_font("AtkinsonMockBold", pixels(23.f * scale))
                  .with_custom_text_color(count_color(nearby))
                  .with_alignment(TextAlignment::Center)
                  .with_click_activation(ClickActivationMode::Release)
                  .with_skip_tabbing(true)
                  .with_on_draw_bg([open, lost_mine, exploded = open && mine[row][col],
                                    color = win_gray, scale](RectangleType r) {
                    if (open || lost_mine) {
                      afterhours::draw_rectangle(
                          r, exploded ? afterhours::Color{255, 0, 0, 255}
                                       : afterhours::Color{192, 192, 192, 255});
                      afterhours::draw_rectangle(
                          {r.x + r.width - scale, r.y, scale, r.height},
                          afterhours::Color{136, 136, 136, 255});
                      afterhours::draw_rectangle(
                          {r.x, r.y + r.height - scale, r.width, scale},
                          afterhours::Color{136, 136, 136, 255});
                    } else {
                      draw_bevel(r, color, true, 3.f * scale);
                    }
                  })
                  .with_on_draw_fg(
                      [has_flag, lost_mine, scale](RectangleType r) {
                        if (has_flag)
                          draw_flag(r, scale);
                        if (lost_mine)
                          draw_bomb(r, afterhours::Color{0, 0, 0, 255});
                      })
                  .with_accessible_name(fmt::format(
                      "Row {}, column {}: {}", row + 1, col + 1,
                      has_flag ? "flagged"
                      : open ? fmt::format("{} nearby mines", nearby) : "hidden"))
                  .with_debug_name(fmt::format("ms_{}_{}", row, col)));
          if (phase == Phase::Playing && !open && context.was_active(cell.ent().id)) {
            cell_pressed = true;
            cell.ent().get<HasOnDraw>().bg = [color = win_gray, scale](RectangleType r) {
              draw_bevel(r, color, false, 3 * scale);
            };
          }
          if (phase != Phase::Playing)
            continue;
          if (cell && !revealed[row][col] && !flagged[row][col]) {
            started = true;
            reveal(row, col);
          }
          if (context.is_right_click(cell.ent().id) && !revealed[row][col]) {
            started = true;
            if (flagged[row][col]) {
              flagged[row][col] = false;
              ++flags_left;
              status_message = "Flag removed.";
            } else if (flags_left > 0) {
              flagged[row][col] = true;
              --flags_left;
              status_message = "Flag placed.";
            }
          }
        }
      }

      div(context, mk(window.ent()),
          box(scale, 6.f, 599.f, window_w - 12.f, 24.f)
              .with_label(status_message)
              .with_font("AtkinsonMock", pixels(13.f * scale))
              .with_custom_text_color(black)
              .with_alignment(TextAlignment::Left).with_text_offset(5 * scale, 0)
              .with_on_draw_bg([color = win_gray, scale](RectangleType r) {
                draw_bevel(r, color, false, 1.f * scale);
              })
              .with_debug_name("ms_status"));
    }

    div(context, mk(root.ent()),
        box(scale, 0.f, 681.f, 1280.f, 39.f)
            .with_on_draw_bg([color = win_gray, scale](RectangleType r) {
              afterhours::draw_rectangle(r, color);
              afterhours::draw_rectangle({r.x, r.y, r.width, 2 * scale}, {255, 255, 255, 255});
            })
            .with_debug_name("ms_taskbar"));

    auto start_button =
        button(context, mk(root.ent()),
               box(scale, 3.f, 686.f, 82.f, 30.f)
                   .with_click_activation(ClickActivationMode::Release)
                   .with_on_draw_bg([color = win_gray, scale](RectangleType r) {
                     draw_bevel(r, color, true, 2.f * scale, {0, 0, 0, 255});
                   })
                   .with_on_draw_fg([scale](RectangleType r) {
                     draw_windows_mark(
                         {r.x + 6.f * scale, r.y + 4.f * scale,
                          22.f * scale, 22.f * scale});
                   })
                   .with_debug_name("ms_start"));
    div(context, mk(root.ent()),
        box(scale, 38.f, 686.f, 43.f, 30.f)
            .with_label("Start")
            .with_font("AtkinsonMockBold", pixels(14.f * scale))
            .with_custom_text_color(black)
            .with_alignment(TextAlignment::Center)
            .with_text_inset(0.f, 0.f)
            .with_ignore_pointer_events());
    if (start_button) {
      start_menu_open = !start_menu_open;
    }

    auto task_button =
        button(context, mk(root.ent()),
               box(scale, 94.f, 686.f, 190.f, 30.f)
                   .with_click_activation(ClickActivationMode::Release)
                   .with_on_draw_bg(
                       [color = win_gray, scale,
                        active = window_open && !minimized](RectangleType r) {
                         draw_bevel(r, active ? afterhours::Color{221, 221, 221, 255} : color, !active, 2.f * scale);
                         draw_bomb({r.x + 5.f * scale, r.y + 4.f * scale,
                                    22.f * scale, 22.f * scale},
                                   afterhours::Color{0, 0, 0, 255});
                       })
                   .with_debug_name("ms_task"));
    div(context, mk(root.ent()),
        box(scale, 128.f, 686.f, 150.f, 30.f)
            .with_label("Minesweeper")
            .with_font("AtkinsonMockBold", pixels(14.f * scale))
            .with_custom_text_color(black)
            .with_alignment(TextAlignment::Left)
            .with_text_inset(0.f, 0.f)
            .with_ignore_pointer_events());
    if (task_button) {
      if (!window_open) {
        window_open = true;
        minimized = false;
        maximized = false;
        reset();
      } else {
        minimized = !minimized;
      }
      start_menu_open = false;
    }

    div(context, mk(root.ent()),
        box(scale, 1173.f, 688.f, 104.f, 26.f)
            .with_label("12:00 PM")
            .with_font("AtkinsonMock", pixels(14.f * scale))
            .with_custom_text_color(black)
            .with_alignment(TextAlignment::Center)
            .with_on_draw_bg([color = win_gray, scale](RectangleType r) {
              draw_bevel(r, color, false, 2.f * scale);
            })
            .with_debug_name("ms_clock"));

    if (start_menu_open) {
      div(context, mk(root.ent()),
          box(scale, 3.f, 605.f, 210.f, 76.f)
              .with_on_draw_bg([color = win_gray, scale](RectangleType r) {
                draw_bevel(r, color, true, 2.f * scale);
              })
              .with_debug_name("ms_start_menu"));
      if (button(context, mk(root.ent()),
                 box(scale, 11.f, 615.f, 194.f, 52.f)
                     .with_label(window_open ? "New Minesweeper"
                                             : "Open Minesweeper")
                     .with_font("AtkinsonMock", pixels(16.f * scale))
                     .with_custom_text_color(black)
                     .with_alignment(TextAlignment::Center)
                     .with_click_activation(ClickActivationMode::Release)
                     .with_debug_name("ms_start_game"))) {
        window_open = true;
        minimized = false;
        maximized = false;
        reset();
        start_menu_open = false;
      }
    }
  }
};

REGISTER_EXAMPLE_SCREEN(minesweeper_lab, "Stress Tests",
                        "Classic desktop Minesweeper with 256 live cells",
                        MinesweeperLab)
