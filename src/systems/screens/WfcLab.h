#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/drawing_helpers.h>
#include <afterhours/src/wfc.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// A seeded island, solved for real and drawn from the result. The two
// questions stay separate on screen because the library keeps them
// separate: whether every adjacency is legal, and whether anybody can
// actually reach the register. One of the seeds answers yes and then no.
struct WfcLab : ScreenSystem<UIContext<InputAction>> {
  enum class Tile { Water, Sand, Grass, Forest, Rock, Register };
  static constexpr std::array<const char *, 4> SEEDS{
      {"layout", "harbor", "pharmasea", "island"}};
  static constexpr std::array<const char *, 6> NAMES{
      {"Water", "Sand", "Grass", "Forest", "Rock", "Register"}};
  static constexpr std::array<afterhours::Color, 6> COLORS{{
      {45, 105, 175, 255},
      {225, 205, 150, 255},
      {95, 175, 95, 255},
      {45, 105, 65, 255},
      {130, 130, 140, 255},
      {235, 90, 70, 255},
  }};

  afterhours::wfc::Tileset<Tile> tileset;
  std::optional<afterhours::wfc::Result<Tile>> map;
  std::optional<afterhours::wfc::Validation<Tile>> validation;
  int solved_seed = -1;
  bool same_seed_identical = false;
  std::string contradiction;
  float seed_t = 0.f;

  WfcLab() {
    tileset.add(Tile::Water, 2.0)
        .add(Tile::Sand, 1.5)
        .add(Tile::Grass, 5.0)
        .add(Tile::Forest, 2.0)
        .add(Tile::Rock, 0.7)
        .add(Tile::Register, 0.01);
    tileset.allow(Tile::Water, Tile::Water).allow(Tile::Water, Tile::Sand);
    tileset.allow(Tile::Sand, Tile::Sand).allow(Tile::Sand, Tile::Grass);
    tileset.allow(Tile::Grass, Tile::Grass).allow(Tile::Grass, Tile::Forest);
    tileset.allow(Tile::Forest, Tile::Forest).allow(Tile::Forest, Tile::Rock);
    tileset.allow(Tile::Rock, Tile::Rock);
    tileset.allow(Tile::Register, Tile::Grass)
        .allow(Tile::Register, Tile::Register);
  }

  static afterhours::wfc::Options<Tile> options() {
    afterhours::wfc::Options<Tile> out;
    out.pins = {{{0, 8}, Tile::Grass}, {{20, 8}, Tile::Register}};
    return out;
  }

  void ensure_solved(int seed_i) {
    if (solved_seed == seed_i && map)
      return;
    solved_seed = seed_i;
    const char *seed = SEEDS[static_cast<size_t>(seed_i)];
    map = afterhours::wfc::solve(tileset, 24, 16, afterhours::RNGStream(seed),
                                 options());
    // The determinism claim gets checked here, not repeated from a caption.
    same_seed_identical =
        afterhours::wfc::solve(tileset, 24, 16, afterhours::RNGStream(seed),
                               options())
            .cells == map->cells;
    validation = afterhours::wfc::validate<Tile>(
        *map, {{Tile::Register, 1}}, std::pair{0, 8},
        [](Tile tile) { return tile == Tile::Grass || tile == Tile::Sand; },
        [](Tile tile) {
          return std::string(NAMES[static_cast<size_t>(tile)]);
        });
    if (contradiction.empty()) {
      afterhours::wfc::Options<Tile> impossible;
      impossible.max_attempts = 4;
      impossible.pins = {{{0, 0}, Tile::Water}, {{1, 0}, Tile::Rock}};
      const auto bad = afterhours::wfc::solve(
          tileset, 8, 8, afterhours::RNGStream(1u), impossible);
      contradiction = fmt::format(
          "Water pinned beside rock: {} in {} attempts",
          bad.ok ? "solved, which is a bug" : "refused", bad.attempts);
    }
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{.bg_name = "wfc_bg", .lab_defaults = true});
    const float s = frame.s;
    lab::header(frame, "Wave function collapse",
                "Weighted tiles and two pins solve a 24 by 16 island, and "
                "validation asks whether it's playable.",
                {.title_name = "wfc_title", .x = 48, .w = 1184});
    lab::section(frame, {48, 138, 688, 558}, "",
                 {.name = "wfc_map_panel"});
    lab::section(frame, {752, 138, 480, 146}, "Seed",
                 {.name = "wfc_seed_panel"});
    lab::section(frame, {752, 300, 480, 196}, "Legal, then playable",
                 {.name = "wfc_validation_panel"});
    lab::section(frame, {752, 512, 480, 184}, "Weights in the result",
                 {.name = "wfc_weight_panel"});

    slider(context, mk(frame.root.ent()), seed_t,
           frame.layout(920, 186, 288, 28)
               .with_corner_radius(8 * s)
               .with_debug_name("wfc_seed"));
    const int seed_i =
        std::clamp(static_cast<int>(std::lround(seed_t * 3.f)), 0, 3);
    seed_t = static_cast<float>(seed_i) / 3.f;
    ensure_solved(seed_i);

    div(context, mk(frame.root.ent()),
        frame.layout(68, 158, 648, 432)
            .with_ignore_pointer_events()
            .with_debug_name("wfc_map")
            .with_on_draw_fg([this](RectangleType r) {
              if (!map || !map->ok)
                return;
              const float cell = r.width / static_cast<float>(map->width);
              for (int y = 0; y < map->height; ++y)
                for (int x = 0; x < map->width; ++x) {
                  const Tile tile = map->at(x, y);
                  const RectangleType at{r.x + static_cast<float>(x) * cell,
                                         r.y + static_cast<float>(y) * cell,
                                         cell, cell};
                  afterhours::draw_rectangle(
                      at, COLORS[static_cast<size_t>(tile)]);
                  const afterhours::Vector2Type centre{at.x + cell / 2,
                                                       at.y + cell / 2};
                  if (tile == Tile::Forest)
                    afterhours::draw_circle_v(centre, cell * 0.3f,
                                              {30, 80, 50, 255});
                  if (tile == Tile::Rock)
                    afterhours::draw_circle_v(centre, cell * 0.26f,
                                              {95, 95, 108, 255});
                  if (tile == Tile::Register)
                    afterhours::draw_circle_v(centre, cell * 0.24f,
                                              {255, 230, 160, 255});
                  // A pale dot means you can walk there from the entrance,
                  // which is validation's flood fill and nothing else.
                  if (validation &&
                      validation->reachable[static_cast<size_t>(y) *
                                                static_cast<size_t>(map->width) +
                                            static_cast<size_t>(x)])
                    afterhours::draw_circle_v(centre, std::max(1.5f, cell * 0.07f),
                                              {255, 255, 255, 205});
                }
              for (const auto &[pin, tile] : options().pins) {
                (void)tile;
                afterhours::draw_rectangle_lines_ex(
                    {r.x + static_cast<float>(pin.first) * cell,
                     r.y + static_cast<float>(pin.second) * cell, cell, cell},
                    std::max(2.f, cell * 0.1f), {255, 255, 255, 255});
              }
            }));
    frame.text("White rings are the pins: grass entrance at 0,8 and the "
               "register at 20,8. Dots are ground you can reach.",
               68, 606, 648, 48, 16, {.name = "wfc_map_caption", .muted = true});

    frame.text(fmt::format("Seed · {}", SEEDS[static_cast<size_t>(seed_i)]),
               772, 188, 150, 24, 17, {.name = "wfc_seed_value"});
    const std::array<std::pair<std::string, std::string>, 2> seed_rows{{
        {"Solved", fmt::format("{} cells in {} attempt{}", map->cells.size(),
                               map->attempts, map->attempts == 1 ? "" : "s")},
        {"Same seed again",
         same_seed_identical ? "identical, cell for cell" : "DIFFERENT"},
    }};
    lab::readouts(frame, 772, 226, 440, seed_rows,
                  {.name_prefix = "wfc_seed_row", .label_w = 150});

    int legal = 0, pairs = 0, pins_held = 0, reachable = 0;
    for (int y = 0; y < map->height; ++y)
      for (int x = 0; x < map->width; ++x)
        for (int d = 0; d < 4; ++d) {
          const int nx = x + afterhours::wfc::kDx[d];
          const int ny = y + afterhours::wfc::kDy[d];
          if (nx < 0 || ny < 0 || nx >= map->width || ny >= map->height)
            continue;
          ++pairs;
          const int a = tileset.index_of(map->at(x, y));
          const int b = tileset.index_of(map->at(nx, ny));
          legal += (tileset.allowed[d][static_cast<size_t>(a)] &
                    (1ull << b)) != 0;
        }
    for (const auto &[pin, tile] : options().pins)
      pins_held += map->at(pin.first, pin.second) == tile;
    for (bool cell : validation->reachable)
      reachable += cell;
    const std::array<std::pair<std::string, std::string>, 4> validation_rows{{
        {"Adjacencies", fmt::format("{} of {} legal", legal, pairs)},
        {"Pins held", fmt::format("{} of {}", pins_held, options().pins.size())},
        {"Reachable ground", fmt::format("{} cells from 0,8", reachable)},
        {"Playable", validation->ok
                         ? std::string("yes, the register is reachable")
                         : validation->problems.front()},
    }};
    lab::readouts(frame, 772, 344, 440, validation_rows,
                  {.name_prefix = "wfc_validation_row", .label_w = 132});
    frame.text(contradiction, 772, 452, 440, 24, 16,
               {.name = "wfc_contradiction", .muted = true});

    for (size_t i = 0; i < NAMES.size(); ++i) {
      int count = 0;
      for (Tile tile : map->cells)
        count += static_cast<size_t>(tile) == i;
      const float x = 772.f + static_cast<float>(i % 2) * 224.f;
      const float y = 562.f + static_cast<float>(i / 2) * 38.f;
      div(context, mk(frame.root.ent(), 700 + static_cast<int>(i)),
          frame.layout(x, y + 2, 22, 22)
              .with_custom_background(COLORS[i])
              .with_corner_radius(5 * s)
              .with_ignore_pointer_events());
      frame.text(fmt::format("{} · {:.2f} · {}", NAMES[i], tileset.weights[i],
                             count),
                 x + 32, y, 190, 24, 16,
                 {.name = fmt::format("wfc_weight_{}", i)});
    }
  }
};

REGISTER_EXAMPLE_SCREEN(wfc_lab, "System Demos",
                        "a seeded WFC island, checked for legality and for "
                        "reachability",
                        WfcLab)
