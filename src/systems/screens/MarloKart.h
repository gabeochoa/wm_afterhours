#pragma once

#include "../../external.h"
#include "../../input_mapping.h"
#include "../ExampleScreenRegistry.h"
#include <afterhours/ah.h>
#include <afterhours/src/plugins/files.h>
#include <afterhours/src/plugins/modal.h>
#include <afterhours/src/plugins/ui/grid.h>
#include <algorithm>
#include <array>
#include <cmath>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

struct MarloKartScreen : ScreenSystem<UIContext<InputAction>> {
  static constexpr int kRacers = 8;
  static constexpr int kLaps = 3;
  static constexpr int kCupRaces = 4;
  static constexpr float kFixedStep = 1.f / 120.f;

  enum struct Phase { Title, Driver, Cup, Race, Results, Trophy };
  enum struct Item { None, Boost, Shell, Peel, Bolt };

  struct Driver {
    const char *name;
    float speed;
    float accel;
    float grip;
    float weight;
    afterhours::Color color;
  };

  struct Kart {
    const char *name;
    float speed;
    float accel;
    float grip;
    float weight;
  };

  struct Cup {
    const char *name;
    afterhours::Color color;
    std::array<const char *, kCupRaces> tracks;
  };

  struct Racer {
    int driver = 0;
    float prog = 0.f;
    float speed = 0.f;
    float slow = 0.f;
    float boost = 0.f;
    int coins = 0;
    Item item = Item::None;
    float finish_time = -1.f;
    float next_coin = 0.1f;
    float next_box = 0.25f;
  };

  std::array<Driver, kRacers> drivers{{
      {"Marlo", 0.62f, 0.70f, 0.72f, 0.55f, {228, 62, 62, 255}},
      {"Luca", 0.70f, 0.60f, 0.62f, 0.62f, {60, 180, 96, 255}},
      {"Pip", 0.42f, 0.95f, 0.92f, 0.22f, {255, 176, 64, 255}},
      {"Bruno", 0.92f, 0.32f, 0.40f, 0.96f, {122, 96, 208, 255}},
      {"Zaria", 0.80f, 0.55f, 0.58f, 0.70f, {236, 96, 178, 255}},
      {"Koda", 0.50f, 0.82f, 0.86f, 0.34f, {64, 196, 214, 255}},
      {"Tessa", 0.74f, 0.66f, 0.78f, 0.48f, {246, 214, 72, 255}},
      {"Ozzy", 0.96f, 0.28f, 0.34f, 1.00f, {150, 132, 110, 255}},
  }};

  std::array<Kart, 4> karts{{
      {"Standard", 0.5f, 0.5f, 0.5f, 0.5f},
      {"Speedster", 0.9f, 0.3f, 0.35f, 0.6f},
      {"Rally", 0.45f, 0.7f, 0.9f, 0.4f},
      {"Bruiser", 0.75f, 0.35f, 0.4f, 0.95f},
  }};

  std::array<Cup, 4> cups{{
      {"Acorn Cup",
       {69, 182, 98, 255},
       {"Sunset Loop", "Coral Bay", "Piston Alley", "Fern Hollow"}},
      {"Bolt Cup",
       {255, 170, 59, 255},
       {"Voltway", "Dune Drift", "Clocktower Run", "Iron Falls"}},
      {"Comet Cup",
       {134, 100, 207, 255},
       {"Glacier Pass", "Neon Docks", "Quarry Spiral", "Tidal Flats"}},
      {"Delta Cup",
       {231, 102, 172, 255},
       {"Ember Ridge", "Sky Terrace", "Undertow", "Rainbow Rift"}},
  }};

  static constexpr std::array<int, kRacers> kPoints{15, 12, 10, 8, 6, 4, 2, 1};
  static constexpr std::array<const char *, 3> kEngineNames{"50cc", "100cc",
                                                            "150cc"};
  static constexpr std::array<float, 3> kEngineMult{0.74f, 0.87f, 1.0f};

  struct TrackShape {
    static constexpr float w = 1.0f;
    float h = 0.62f;
    float r = 0.18f;

    static TrackShape for_track(int cup, int track) {
      const int k = cup * kCupRaces + track;
      return TrackShape{0.46f + 0.055f * (float)(k % 6),
                        0.09f + 0.022f * (float)(k % 8)};
    }

    float sx() const { return w - 2.f * r; }
    float sy() const { return h - 2.f * r; }
    float arc() const { return 1.57079633f * r; }
    float total() const { return 2.f * sx() + 2.f * sy() + 4.f * arc(); }

    bool is_corner(float frac) const {
      float s = std::fmod(frac, 1.f) * total();
      if (s < 0.f)
        s += total();
      if (s < sx())
        return false;
      s -= sx();
      if (s < arc())
        return true;
      s -= arc();
      if (s < sy())
        return false;
      s -= sy();
      if (s < arc())
        return true;
      s -= arc();
      if (s < sx())
        return false;
      s -= sx();
      if (s < arc())
        return true;
      s -= arc();
      return s >= sy();
    }

    afterhours::Vector2Type unit_at(float frac) const {
      float s = std::fmod(frac, 1.f) * total();
      if (s < 0.f)
        s += total();
      const float a = arc();
      if (s < sx())
        return {r + s, 0.f};
      s -= sx();
      if (s < a) {
        const float t = (s / a) * 1.57079633f - 1.57079633f;
        return {w - r + r * std::cos(t), r + r * std::sin(t)};
      }
      s -= a;
      if (s < sy())
        return {w, r + s};
      s -= sy();
      if (s < a) {
        const float t = (s / a) * 1.57079633f;
        return {w - r + r * std::cos(t), h - r + r * std::sin(t)};
      }
      s -= a;
      if (s < sx())
        return {w - r - s, h};
      s -= sx();
      if (s < a) {
        const float t = 1.57079633f + (s / a) * 1.57079633f;
        return {r + r * std::cos(t), h - r + r * std::sin(t)};
      }
      s -= a;
      if (s < sy())
        return {0.f, h - r - s};
      s -= sy();
      const float t = 3.14159265f + (s / a) * 1.57079633f;
      return {r + r * std::cos(t), r + r * std::sin(t)};
    }

    afterhours::Vector2Type map(float frac, RectangleType rr) const {
      const float scale = std::min(rr.width / w, rr.height / h);
      const float ox = rr.x + (rr.width - w * scale) * 0.5f;
      const float oy = rr.y + (rr.height - h * scale) * 0.5f;
      const auto p = unit_at(frac);
      return {ox + p.x * scale, oy + p.y * scale};
    }
  };

  static Size strict_w1280(float px) { return screen_pct(px / 1280.f, 1.f); }

  Phase phase = Phase::Title;
  int engine = 2;
  int driver_idx = 0;
  int kart_idx = 0;
  int cup_idx = 0;
  int race_in_cup = 0;
  int nav_row = 0;
  bool paused = false;
  bool title_help = false;

  std::array<Racer, kRacers> racers{};
  std::array<int, kRacers> points{};
  float race_time = 0.f;
  float countdown = 0.f;
  float accum = 0.f;
  bool drifting = false;
  float drift_charge = 0.f;
  std::array<int, kRacers> last_order{};
  std::array<int, kRacers> last_points{};

  float stat(int which) const {
    const Driver &d = drivers[(size_t)driver_idx];
    const Kart &k = karts[(size_t)kart_idx];
    const float raw = which == 0   ? (d.speed * 0.6f + k.speed * 0.4f)
                      : which == 1 ? (d.accel * 0.6f + k.accel * 0.4f)
                      : which == 2 ? (d.grip * 0.6f + k.grip * 0.4f)
                                   : (d.weight * 0.6f + k.weight * 0.4f);
    return std::clamp(raw, 0.05f, 1.f);
  }

  const char *track_name() const {
    return cups[(size_t)cup_idx].tracks[(size_t)race_in_cup];
  }

  void start_cup() {
    points.fill(0);
    race_in_cup = 0;
    start_race();
  }

  void start_race() {
    for (int i = 0; i < kRacers; i++) {
      racers[(size_t)i] = Racer{};
      racers[(size_t)i].driver = i;
    }
    std::swap(racers[0].driver, racers[(size_t)driver_idx].driver);
    race_time = 0.f;
    countdown = 2.6f;
    accum = 0.f;
    drifting = false;
    drift_charge = 0.f;
    paused = false;
    phase = Phase::Race;
  }

  TrackShape track_shape() const {
    return TrackShape::for_track(cup_idx, race_in_cup);
  }

  float top_speed_for(const Racer &r) const {
    const Driver &d = drivers[(size_t)r.driver];
    float sp = d.speed, gr = d.grip;
    if (&r == &racers[0]) {
      const Kart &k = karts[(size_t)kart_idx];
      sp = sp * 0.6f + k.speed * 0.4f;
      gr = gr * 0.6f + k.grip * 0.4f;
    }
    float top = (0.215f + 0.055f * sp) * kEngineMult[(size_t)engine];
    top *= 1.f + 0.006f * (float)r.coins;
    const bool corner = track_shape().is_corner(r.prog);
    if (corner)
      top *= 0.78f + 0.16f * gr;
    return top;
  }

  float accel_rate_for(const Racer &r) const {
    const Driver &d = drivers[(size_t)r.driver];
    float ac = d.accel;
    if (&r == &racers[0])
      ac = ac * 0.6f + karts[(size_t)kart_idx].accel * 0.4f;
    return 1.6f + 3.2f * ac;
  }

  int position_of(int racer) const {
    auto order = running_order();
    for (int i = 0; i < kRacers; i++)
      if (order[(size_t)i] == racer)
        return i + 1;
    return kRacers;
  }

  std::array<int, kRacers> running_order() const {
    std::array<int, kRacers> order{};
    for (int i = 0; i < kRacers; i++)
      order[(size_t)i] = i;
    std::stable_sort(order.begin(), order.end(), [&](int a, int b) {
      const Racer &ra = racers[(size_t)a];
      const Racer &rb = racers[(size_t)b];
      const bool fa = ra.finish_time >= 0.f;
      const bool fb = rb.finish_time >= 0.f;
      if (fa != fb)
        return fa;
      if (fa && fb)
        return ra.finish_time < rb.finish_time;
      return ra.prog > rb.prog;
    });
    return order;
  }

  bool race_over() const {
    for (const Racer &r : racers)
      if (r.finish_time < 0.f)
        return false;
    return true;
  }

  Item roll_item(int place) const {
    if (place <= 1)
      return Item::Peel;
    if (place <= 3)
      return Item::Shell;
    if (place <= 5)
      return Item::Boost;
    return Item::Bolt;
  }

  static const char *item_name(Item it) {
    switch (it) {
    case Item::Boost:
      return "TURBO";
    case Item::Shell:
      return "HOMER";
    case Item::Peel:
      return "PEEL";
    case Item::Bolt:
      return "BOLT";
    default:
      return "EMPTY";
    }
  }

  static afterhours::Color item_color(Item it) {
    switch (it) {
    case Item::Boost:
      return {252, 120, 80, 255};
    case Item::Shell:
      return {96, 196, 246, 255};
    case Item::Peel:
      return {248, 212, 72, 255};
    case Item::Bolt:
      return {206, 126, 250, 255};
    default:
      return {96, 104, 128, 255};
    }
  }

  void use_item(int who) {
    Racer &r = racers[(size_t)who];
    const Item it = r.item;
    if (it == Item::None)
      return;
    r.item = Item::None;
    auto order = running_order();
    int place = 0;
    for (int i = 0; i < kRacers; i++)
      if (order[(size_t)i] == who)
        place = i;

    switch (it) {
    case Item::Boost:
      r.boost = std::max(r.boost, 1.3f);
      break;
    case Item::Shell:
      if (place > 0)
        racers[(size_t)order[(size_t)place - 1]].slow = 1.3f;
      break;
    case Item::Peel:
      if (place + 1 < kRacers)
        racers[(size_t)order[(size_t)place + 1]].slow = 1.1f;
      break;
    case Item::Bolt:
      for (int i = 0; i < kRacers; i++)
        if (i != who && racers[(size_t)i].finish_time < 0.f)
          racers[(size_t)i].slow = 0.9f;
      break;
    default:
      break;
    }
  }

  void step(float dt) {
    if (countdown > 0.f) {
      countdown -= dt;
      return;
    }
    race_time += dt;

    const float lead = racers[0].prog;
    for (int i = 0; i < kRacers; i++) {
      Racer &r = racers[(size_t)i];
      if (r.finish_time >= 0.f)
        continue;

      float top = top_speed_for(r);
      const bool corner = track_shape().is_corner(r.prog);

      if (i == 0) {
        if (drifting) {
          if (corner) {
            drift_charge += dt;
            top *= 1.04f;
          } else {
            drift_charge = std::max(0.f, drift_charge - dt * 2.f);
            top *= 0.86f;
          }
        }
      } else {
        const Driver &d = drivers[(size_t)r.driver];
        const float skill = 0.94f + 0.05f * d.grip;
        top *= skill;
        const float band = std::clamp(0.05f * (lead - r.prog), -0.05f, 0.07f);
        top *= 1.f + band;
        if (r.item != Item::None && r.prog > 0.35f)
          use_item(i);
      }

      if (r.boost > 0.f) {
        top *= 1.38f;
        r.boost -= dt;
      }
      if (r.slow > 0.f) {
        top *= 0.42f;
        r.slow -= dt;
      }

      r.speed += (top - r.speed) * accel_rate_for(r) * dt;
      r.prog += r.speed * dt;

      while (r.coins < 10 && r.prog >= r.next_coin) {
        r.coins++;
        r.next_coin += 0.1f;
      }
      while (r.prog >= r.next_box) {
        r.next_box += 0.25f;
        if (r.item == Item::None)
          r.item = roll_item(position_of(i));
      }

      if (r.prog >= (float)kLaps) {
        r.prog = (float)kLaps;
        r.finish_time = race_time;
      }
    }

    if (race_over())
      finish_race();
  }

  void finish_race() {
    last_order = running_order();
    last_points.fill(0);
    for (int i = 0; i < kRacers; i++) {
      const int who = last_order[(size_t)i];
      last_points[(size_t)who] = kPoints[(size_t)i];
      points[(size_t)who] += kPoints[(size_t)i];
    }
    phase = Phase::Results;
  }

  void release_drift() {
    if (drift_charge >= 2.4f)
      racers[0].boost = std::max(racers[0].boost, 2.0f);
    else if (drift_charge >= 1.5f)
      racers[0].boost = std::max(racers[0].boost, 1.3f);
    else if (drift_charge >= 0.7f)
      racers[0].boost = std::max(racers[0].boost, 0.8f);
    drift_charge = 0.f;
  }

  static std::string fmt_time(float t) {
    if (t < 0.f)
      return "--:--.---";
    const int m = (int)(t / 60.f);
    const float s = t - (float)m * 60.f;
    return fmt::format("{}:{:06.3f}", m, s);
  }

  static std::string ordinal(int n) {
    static constexpr std::array<const char *, 9> suf{"th", "st", "nd", "rd",
                                                     "th", "th", "th", "th",
                                                     "th"};
    return fmt::format("{}{}", n, suf[(size_t)std::clamp(n, 0, 8)]);
  }

  // The racing mock's own palette (mocks.html racingCSS), named once and
  // shared with KartSelect and RaceResults where the mock shares it.
  // Static so the draw helpers can reach it without an instance. The
  // sim above is separate from everything after it, which is paint
  // and type and stays close to the CSS flow and to those two screens.
  static constexpr afterhours::Color ink{20, 44, 85, 255};
  static constexpr afterhours::Color white{255, 255, 255, 255};
  static constexpr afterhours::Color gold{255, 210, 41, 255};
  static constexpr afterhours::Color blue{22, 91, 191, 255};
  static constexpr afterhours::Color transparent{0, 0, 0, 0};
  static constexpr afterhours::Color navy{22, 71, 117, 255};
  static constexpr afterhours::Color chip_ink{38, 60, 85, 255};
  static constexpr afterhours::Color back_blue{19, 104, 157, 255};
  static constexpr afterhours::Color next_yellow{255, 224, 59, 255};
  static constexpr afterhours::Color next_ink{30, 63, 84, 255};
  static constexpr afterhours::Color next_shadow{205, 158, 9, 255};
  static constexpr afterhours::Color footer_ink{57, 101, 123, 255};
  static constexpr afterhours::Color hover_wash{255, 255, 255, 32};
  static constexpr afterhours::Color cursor_cyan{140, 224, 255, 255};
  static constexpr afterhours::Color card_ink{23, 79, 113, 255};
  static constexpr afterhours::Color vehicle_ink{34, 72, 100, 255};
  static constexpr afterhours::Color badge_ink{54, 71, 81, 255};
  static constexpr afterhours::Color active_yellow{255, 213, 42, 255};
  static constexpr afterhours::Color driver_top{159, 216, 238, 255};
  static constexpr afterhours::Color driver_mid{134, 189, 221, 255};
  static constexpr afterhours::Color driver_bottom{108, 162, 203, 255};
  static constexpr afterhours::Color card_border{218, 246, 255, 255};
  static constexpr afterhours::Color card_shadow{22, 77, 123, 255};
  static constexpr afterhours::Color active_mid{255, 250, 218, 255};
  static constexpr afterhours::Color active_bottom{255, 244, 180, 255};
  static constexpr afterhours::Color active_shadow{189, 139, 19, 255};
  static constexpr afterhours::Color name_strip{217, 242, 250, 238};
  static constexpr afterhours::Color vehicle_fill{228, 244, 250, 255};
  static constexpr afterhours::Color vehicle_yellow{255, 221, 54, 255};
  static constexpr afterhours::Color vehicle_active_border{255, 244, 172, 255};
  static constexpr afterhours::Color vehicle_ring{239, 181, 44, 255};
  static constexpr afterhours::Color stats_fill{0, 57, 101, 166};
  static constexpr afterhours::Color stats_border{116, 195, 238, 255};
  static constexpr afterhours::Color bar_empty{0, 44, 75, 255};
  static constexpr afterhours::Color bar_empty_sep{99, 147, 180, 255};
  static constexpr afterhours::Color bar_fill{255, 214, 56, 255};
  static constexpr afterhours::Color bar_fill_sep{255, 237, 143, 255};
  static constexpr afterhours::Color name_shadow{22, 62, 97, 255};
  static constexpr afterhours::Color road_asphalt{98, 114, 124, 255};
  static constexpr afterhours::Color road_red{215, 80, 67, 255};
  static constexpr afterhours::Color road_cream{221, 214, 174, 255};
  static constexpr afterhours::Color logo_stroke{22, 76, 118, 255};
  static constexpr afterhours::Color logo_shadow{24, 61, 100, 255};
  static constexpr afterhours::Color logo_glow{116, 197, 242, 255};
  static constexpr afterhours::Color kart_yellow{255, 224, 71, 255};
  static constexpr afterhours::Color engine_fill{6, 74, 123, 217};
  static constexpr afterhours::Color start_yellow{255, 220, 56, 255};
  static constexpr afterhours::Color start_ink{32, 68, 93, 255};
  static constexpr afterhours::Color start_border{255, 245, 186, 255};
  static constexpr afterhours::Color engine_active_border{255, 241, 164, 255};
  static constexpr afterhours::Color start_shadow{182, 133, 21, 255};
  static constexpr afterhours::Color tagline_shadow{19, 80, 119, 255};
  static constexpr afterhours::Color cup_ink{23, 80, 118, 255};
  static constexpr afterhours::Color cup_top{236, 249, 255, 255};
  static constexpr afterhours::Color cup_mid{200, 231, 247, 255};
  static constexpr afterhours::Color cup_bottom{165, 214, 239, 255};
  static constexpr afterhours::Color cup_border{229, 249, 255, 255};
  static constexpr afterhours::Color cup_shadow{13, 86, 140, 255};
  static constexpr afterhours::Color cup_active_top{255, 252, 230, 255};
  static constexpr afterhours::Color cup_active_mid{255, 237, 167, 255};
  static constexpr afterhours::Color cup_active_bottom{255, 222, 105, 255};
  static constexpr afterhours::Color cup_active_border{255, 221, 57, 255};
  static constexpr afterhours::Color cup_active_shadow{173, 134, 12, 255};
  static constexpr afterhours::Color preview_muted{197, 232, 255, 255};
  static constexpr afterhours::Color course_fill{144, 185, 97, 255};
  static constexpr afterhours::Color course_shadow{7, 81, 139, 255};
  static constexpr afterhours::Color table_fill{229, 244, 250, 242};
  static constexpr afterhours::Color table_ink{33, 75, 104, 255};
  static constexpr afterhours::Color table_shadow{24, 72, 105, 128};
  static constexpr afterhours::Color labels_fill{16, 75, 117, 255};
  static constexpr afterhours::Color labels_ink{209, 244, 255, 255};
  static constexpr afterhours::Color row_rule{195, 223, 237, 255};
  static constexpr afterhours::Color result_yellow{255, 223, 55, 255};
  static constexpr afterhours::Color active_ink{46, 69, 79, 255};
  static constexpr afterhours::Color active_rule{239, 189, 24, 255};
  static constexpr afterhours::Color points_teal{34, 123, 110, 255};
  static constexpr afterhours::Color side_fill{13, 71, 120, 184};
  static constexpr afterhours::Color side_border{161, 227, 255, 136};
  static constexpr afterhours::Color position_shadow{6, 50, 76, 255};
  static constexpr afterhours::Color standing_rule{117, 171, 209, 102};
  static constexpr afterhours::Color lap_rule{209, 241, 255, 255};
  static constexpr afterhours::Color hud_yellow{255, 227, 77, 255};
  static constexpr afterhours::Color hud_shadow{37, 67, 88, 255};
  static constexpr afterhours::Color item_fill{23, 66, 101, 203};
  static constexpr afterhours::Color item_border{255, 223, 57, 255};
  static constexpr afterhours::Color item_shadow{38, 55, 71, 255};
  static constexpr afterhours::Color item_muted{184, 239, 155, 255};
  static constexpr afterhours::Color ranking_fill{13, 72, 124, 186};
  static constexpr afterhours::Color map_fill{20, 91, 117, 128};
  static constexpr afterhours::Color hud_button{17, 55, 82, 219};
  static constexpr afterhours::Color hud_button_border{163, 223, 255, 255};
  static constexpr afterhours::Color hud_pressed{255, 223, 53, 255};
  static constexpr afterhours::Color hud_pressed_ink{23, 58, 77, 255};
  static constexpr afterhours::Color place_stroke{104, 92, 54, 255};
  static constexpr afterhours::Color track_edge{238, 238, 238, 255};
  static constexpr afterhours::Color track_road{82, 108, 121, 255};
  static constexpr afterhours::Color trophy_yellow{255, 226, 76, 255};
  static constexpr afterhours::Color trophy_shadow{23, 70, 107, 255};
  static constexpr afterhours::Color podium_top{233, 248, 255, 255};
  static constexpr afterhours::Color podium_bottom{156, 207, 229, 255};
  static constexpr afterhours::Color podium_ink{33, 88, 118, 255};

  // tan(3deg), the results table's skew, and its centre: y=113 plus
  // half of 497. Same numbers RaceResults uses, since the mock reuses
  // resultMarkup here.
  static constexpr float skew_tan = 0.0524078f;
  static constexpr float table_center = 361.5f;
  static float skew_offset(float center_y) {
    return (table_center - center_y) * skew_tan;
  }

  std::array<raylib::Texture2D, 23> art{};
  bool art_loaded = false;
  float scale = 1.f;

  // raylib's roundness is a fraction of half the short side, so a CSS
  // radius has to go through the rect it's applied to.
  static float roundness(RectangleType r, float radius) {
    return std::clamp(2.f * radius / std::min(r.width, r.height), 0.f, 1.f);
  }

  static void tri(Vector2Type a, Vector2Type b, Vector2Type c,
                  afterhours::Color color) {
    if ((b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x) > 0)
      std::swap(b, c);
    afterhours::draw_triangle(a, b, c, color);
  }

  // There's no skew transform in afterhours, so the skewed buttons
  // are parallelograms drawn behind rectangular widgets, the same
  // construction KartSelect and RaceResults use.
  static void draw_skew_plate(RectangleType r, float offset,
                              afterhours::Color color) {
    Vector2Type a{r.x + offset, r.y};
    Vector2Type b{r.x + r.width, r.y};
    Vector2Type c{r.x + r.width - offset, r.y + r.height};
    Vector2Type d{r.x, r.y + r.height};
    afterhours::draw_triangle(a, d, b, color);
    afterhours::draw_triangle(b, d, c, color);
  }

  // One sheared slice of the results table. Consecutive slices stay
  // flush because the paint leans by half the slice's height either
  // side of its centre.
  static void draw_sheared(RectangleType r, afterhours::Color color) {
    const float lean = skew_tan * r.height * .5f;
    Vector2Type a{r.x + lean, r.y};
    Vector2Type b{r.x + r.width + lean, r.y};
    Vector2Type c{r.x + r.width - lean, r.y + r.height};
    Vector2Type d{r.x - lean, r.y + r.height};
    afterhours::draw_triangle(a, d, b, color);
    afterhours::draw_triangle(b, d, c, color);
  }

  // The chevrons in the footer labels aren't in the font atlas.
  static void draw_chevron(RectangleType r, bool points_left,
                           afterhours::Color color) {
    const float tip = points_left ? r.x : r.x + r.width;
    const float arms = points_left ? r.x + r.width : r.x;
    const float cy = r.y + r.height * .5f;
    const float thickness = r.height * .18f;
    afterhours::draw_line_ex({arms, r.y}, {tip, cy}, thickness, color);
    afterhours::draw_line_ex({tip, cy}, {arms, r.y + r.height}, thickness,
                             color);
  }

  // KartSelect's driver card: 4px corners, the 135deg gradient inside
  // the border, a hard offset shadow, and for the active card a 2px
  // white spread over 5px of gold. The keyboard row cursor is a cyan
  // ring outside all of it, since Marlo's arrows move between grids
  // and the old white cursor fill hid the gradient and the selection.
  static void draw_cursor_ring(RectangleType r, float s) {
    const RectangleType ring{r.x - 5.f * s, r.y - 5.f * s,
                             r.width + 10.f * s, r.height + 10.f * s};
    afterhours::draw_rectangle_rounded_lines_ex(
        ring, roundness(ring, 8.f * s), 8, 2.5f * s, cursor_cyan);
  }

  static void draw_driver_card(RectangleType r, bool selected, bool cursor,
                               float s) {
    if (selected) {
      afterhours::draw_rectangle_rounded(
          {r.x, r.y + 5.f * s, r.width, r.height},
          roundness(r, 4.f * s), 8, active_shadow);
      const RectangleType spread{r.x - 2.f * s, r.y - 2.f * s,
                                 r.width + 4.f * s,
                                 r.height + 4.f * s};
      afterhours::draw_rectangle_rounded(spread, roundness(spread, 6.f * s),
                                         8, white);
    } else {
      afterhours::draw_rectangle_rounded(
          {r.x, r.y + 4.f * s, r.width, r.height},
          roundness(r, 4.f * s), 8, card_shadow);
    }
    afterhours::draw_rectangle_rounded(r, roundness(r, 4.f * s), 8,
                                       selected ? active_yellow : card_border);
    const float border = (selected ? 5.f : 3.f) * s;
    const RectangleType inner{r.x + border, r.y + border,
                              r.width - 2.f * border, r.height - 2.f * border};
    if (selected)
      afterhours::draw_rectangle_gradient_ex(inner, white, active_mid,
                                             active_mid, active_bottom);
    else
      afterhours::draw_rectangle_gradient_ex(inner, driver_top, driver_mid,
                                             driver_mid, driver_bottom);
    if (cursor)
      draw_cursor_ring(r, s);
  }

  // The yellow fill carries the selected vehicle, so it stays yellow
  // under the cursor and the pointer alike; the cursor is only the ring.
  static void draw_vehicle_card(RectangleType r, bool selected, bool cursor,
                                float s) {
    if (selected) {
      const RectangleType spread{r.x - 2.f * s, r.y - 2.f * s,
                                 r.width + 4.f * s,
                                 r.height + 4.f * s};
      afterhours::draw_rectangle_rounded(spread, roundness(spread, 5.f * s),
                                         8, vehicle_ring);
    }
    afterhours::draw_rectangle_rounded(
        r, roundness(r, 3.f * s), 8,
        selected ? vehicle_active_border : white);
    const RectangleType inner{r.x + 2.f * s, r.y + 2.f * s,
                              r.width - 4.f * s, r.height - 4.f * s};
    afterhours::draw_rectangle_rounded(inner, roundness(inner, s), 8,
                                       selected ? vehicle_yellow : vehicle_fill);
    if (cursor)
      draw_cursor_ring(r, s);
  }

  // Cup cards are square-cornered in the mock, unlike the driver cards:
  // a 3px border, the pale 135deg gradient, and a 5px hard shadow. The
  // active one swaps in the yellow gradient and a 2px white spread.
  static void draw_cup_card(RectangleType r, bool selected, float s) {
    afterhours::draw_rectangle({r.x, r.y + 5.f * s, r.width, r.height},
                               selected ? cup_active_shadow : cup_shadow);
    if (selected)
      afterhours::draw_rectangle(
          {r.x - 2.f * s, r.y - 2.f * s, r.width + 4.f * s,
           r.height + 4.f * s},
          white);
    afterhours::draw_rectangle(r, selected ? cup_active_border : cup_border);
    const float border = 3.f * s;
    const RectangleType inner{r.x + border, r.y + border,
                              r.width - 2.f * border, r.height - 2.f * border};
    if (selected)
      afterhours::draw_rectangle_gradient_ex(inner, cup_active_top,
                                             cup_active_mid, cup_active_mid,
                                             cup_active_bottom);
    else
      afterhours::draw_rectangle_gradient_ex(inner, cup_top, cup_mid,
                                             cup_mid, cup_bottom);
  }

  // The cup glyphs (club, bolt, star, delta) aren't in the font atlas,
  // and every card used to carry the same trophy photo instead. These
  // are the four marks drawn as shapes in the cup's own colour.
  static void draw_cup_icon(RectangleType r, int cup,
                            afterhours::Color color) {
    const float s = r.width / 36.f;
    const auto pt = [&](float x, float y) {
      return Vector2Type{r.x + x * s, r.y + y * s};
    };
    if (cup == 0) {
      tri(pt(18, 18), pt(12, 38), pt(24, 38), color);
      for (const auto &p :
           {Vector2Type{18, 10}, Vector2Type{9, 21}, Vector2Type{27, 21}}) {
        const auto c = pt(p.x, p.y);
        afterhours::draw_circle(static_cast<int>(c.x),
                                static_cast<int>(c.y), 8.f * s, color);
      }
    } else if (cup == 1) {
      const std::array<Vector2Type, 4> bolt{
          pt(24, 2), pt(10, 21), pt(19, 21), pt(13, 38)};
      for (size_t i = 1; i < bolt.size(); ++i)
        afterhours::draw_line_ex(bolt[i - 1], bolt[i], 7.f * s, color);
      for (const auto &p : bolt)
        afterhours::draw_circle(static_cast<int>(p.x),
                                static_cast<int>(p.y), 3.5f * s, color);
    } else if (cup == 2) {
      const auto center = pt(18, 20);
      const std::array<Vector2Type, 8> star{
          pt(18, 1),  pt(22, 16), pt(35, 20), pt(22, 24),
          pt(18, 39), pt(14, 24), pt(1, 20),  pt(14, 16)};
      for (size_t i = 0; i < star.size(); ++i)
        tri(center, star[i], star[(i + 1) % star.size()], color);
    } else {
      afterhours::draw_line_ex(pt(18, 4), pt(34, 36), 4.5f * s, color);
      afterhours::draw_line_ex(pt(34, 36), pt(2, 36), 4.5f * s, color);
      afterhours::draw_line_ex(pt(2, 36), pt(18, 4), 4.5f * s, color);
    }
  }

  // The mock's repeating gradient: 25px segments on a 28px pitch, pale
  // separators on the yellow and blue-grey ones on the empty track.
  static void draw_stat_bar(RectangleType r, float value, float s) {
    const auto separators = [&](float width, afterhours::Color color) {
      for (float x = 25.f * s; x < width; x += 28.f * s)
        afterhours::draw_rectangle(
            {r.x + x, r.y, std::min(3.f * s, width - x), r.height}, color);
    };
    afterhours::draw_rectangle(r, bar_empty);
    separators(r.width, bar_empty_sep);
    const float filled = r.width * std::clamp(value, 0.f, 1.f);
    afterhours::draw_rectangle({r.x, r.y, filled, r.height}, bar_fill);
    separators(filled, bar_fill_sep);
  }

  // RaceResults' road, since the mock uses the same .race-scene and
  // .road on the title and the results. The CSS plane itself projects
  // below the footer, so this draws the road the CSS describes -- cream
  // and red spread rings, dashed white edges, a dashed centre line --
  // with the race phase's scanline geometry. The title has no footer,
  // so it runs the same road to the bottom of the screen instead of
  // keeping a second, curving ribbon in softer colours.
  static void draw_road(RectangleType r, float bottom) {
    const float s = r.width / 1280.f;
    for (float y = 299; y < bottom; y += 2) {
      const float depth = (y - 299) / 355.f;
      const float center = 836 - depth * 200;
      const float half = 18 + depth * depth * 320;
      const float edge = 3 + depth * 17;
      const bool dash = static_cast<int>(depth * 18) % 2 == 0;
      const auto line = [&](float x, float width, afterhours::Color color) {
        afterhours::draw_rectangle(
            {r.x + x * s, r.y + (y - 299) * s, width * s, 2.1f * s}, color);
      };
      line(center - half - edge * 2, half * 2 + edge * 4, road_cream);
      line(center - half - edge, half * 2 + edge * 2, road_red);
      line(center - half, half * 2, road_asphalt);
      if (dash) {
        const float border = edge * .7f;
        line(center - half, border, white);
        line(center + half - border, border, white);
        line(center - (1 + depth * 4), 2 + depth * 8, white);
      }
    }
  }

  // The portrait art is square and its results box is 38x43, so it draws
  // centred in that box rather than stretched to it.
  static void draw_portrait(raylib::Texture2D texture, RectangleType r) {
    if (!texture.id)
      return;
    const RectangleType square{r.x, r.y + (r.height - r.width) * .5f,
                               r.width, r.width};
    afterhours::draw_texture_pro(
        texture, {0, 0, (float)texture.width, (float)texture.height},
        square, {0, 0}, 0, raylib::WHITE);
  }

  static void draw_podium(RectangleType r, float s) {
    afterhours::draw_rectangle(r, white);
    const float border = 3.f * s;
    afterhours::draw_rectangle_gradient_ex(
        {r.x + border, r.y + border, r.width - 2.f * border,
         r.height - 2.f * border},
        podium_top, podium_bottom, podium_top, podium_bottom);
  }

  static void draw_item_box(RectangleType r, float s) {
    afterhours::draw_rectangle_rounded(
        {r.x, r.y + 4.f * s, r.width, r.height},
        roundness(r, 18.f * s), 12, item_shadow);
    afterhours::draw_rectangle_rounded(r, roundness(r, 18.f * s), 12,
                                       item_border);
    const float border = 5.f * s;
    const RectangleType inner{r.x + border, r.y + border,
                              r.width - 2.f * border, r.height - 2.f * border};
    afterhours::draw_rectangle_rounded(inner, roundness(inner, 13.f * s),
                                       12, item_fill);
  }

  void apply_theme(UIContext<InputAction> &context) {
    scale = std::min(context.screen_width / 1280.f, context.screen_height / 720.f);
    if (!art_loaded) {
      std::array<std::string, 23> names{"menu", "scenery", "header", "footer", "platform"};
      for (int i = 0; i < kRacers; ++i) {
        names[5 + i] = "portrait_" + std::to_string(i);
        names[13 + i] = "kart_" + std::to_string(i);
      }
      names[21] = "trophy";
      names[22] = "celebration";
      for (size_t i = 0; i < art.size(); ++i) {
        art[i] = afterhours::load_texture(afterhours::files::get_resource_path(
            "images", "marlo_kart/" + names[i] + ".png").string().c_str());
        afterhours::set_texture_filter(art[i], raylib::TEXTURE_FILTER_BILINEAR);
      }
      art_loaded = true;
    }
    Theme theme;
    theme.font = ink;
    theme.darkfont = white;
    theme.background = blue;
    theme.surface = white;
    theme.primary = gold;
    theme.secondary = blue;
    theme.accent = gold;
    theme.corner_radius = 0;
    theme.roundness = 0;
    context.set_theme(theme);
    context.scaling_mode = ScalingMode::Proportional;
    // Archivo is the racing mock's face. Fredoka only appears where
    // the mock asks for it: the logo, the driver name, the cup
    // headings, the placing and the trophy.
    UIStylingDefaults::get().set_default_font("ArchivoMockBold", pixels(25 * scale));
  }

  ComponentConfig box(float x, float y, float w, float h) const {
    return ComponentConfig{}.with_size({pixels(w * scale), pixels(h * scale)})
        .with_absolute_position(x * scale, y * scale)
        .with_background(Theme::Usage::None).with_corner_radius(0).with_skip_grid_snap(true);
  }
  static void paint(raylib::Texture2D texture, RectangleType r, float rotation = 0) {
    const raylib::Vector2 origin{r.width / 2, r.height / 2};
    r.x += origin.x; r.y += origin.y;
    afterhours::draw_texture_pro(texture, {0, 0, static_cast<float>(texture.width),
        static_cast<float>(texture.height)}, r, origin, rotation, raylib::WHITE);
  }
  void image(UIContext<InputAction> &c, afterhours::Entity &p, int id, int asset,
             float x, float y, float w, float h, float rotation = 0,
             const std::string &name = "") {
    div(c, mk(p, id), box(x, y, w, h).with_ignore_pointer_events()
        .with_debug_name(name)
        .with_on_draw_bg([texture = art[asset], rotation](RectangleType r) { paint(texture, r, rotation); }));
  }
  ElementResult page(UIContext<InputAction> &c, afterhours::Entity &e,
                     const std::string &name, int background = 0) {
    div(c, mk(e), ComponentConfig{}
        .with_size({pixels(c.screen_width), pixels(c.screen_height)})
        .with_custom_background(ink).with_corner_radius(0).with_debug_name("mk_canvas"));
    auto root = div(c, mk(e), box(0, 0, 1280, 720)
        .with_absolute_position((c.screen_width - 1280 * scale) / 2, (c.screen_height - 720 * scale) / 2)
        .with_clip_children(true).with_debug_name(name));
    if (background >= 0) image(c, root.ent(), 900, background, 0, 0, 1280, 720);
    return root;
  }

  // CSS letter-spacing, given that the renderer already adds a pixel
  // of its own between glyphs, and a label's width in design pixels
  // measured the way the renderer will draw it.
  float tracking(float css_px) const { return css_px * scale - 1.f; }
  float measured(const char *font, const std::string &value, float size) const {
    return measure_text_line(value, font, size * 1.25f * scale, 1.f).x / scale;
  }

  // Sizes here are the mock's CSS values. The 1.25 multiplier is the
  // one this screen already had, and it's what makes the rendered
  // text the CSS size rather than the nominal one, so callers shouldn't
  // apply it again. Text boxes are the CSS line boxes, since a single
  // line centres in its box and a label is scissored to that box.
  ComponentConfig label_config(
      const std::string &text, float x, float y, float w, float h,
      float size, afterhours::Color color, const std::string &name = "",
      TextAlignment align = TextAlignment::Left,
      const std::string &font = "ArchivoMock", float spacing = 0.f,
      afterhours::Color shadow = transparent, float shadow_x = 0.f,
      float shadow_y = 0.f) const {
    auto config = box(x, y, w, h)
                      .with_label(text)
                      .with_font(font, pixels(size * 1.25f * scale))
                      .with_letter_spacing(spacing)
                      .with_custom_text_color(color)
                      .with_alignment(align)
                      .with_text_inset(0.f, 0.f)
                      .with_ignore_pointer_events()
                      .with_debug_name(name);
    if (shadow.a > 0)
      config.with_text_shadow(shadow, shadow_x * scale, shadow_y * scale);
    return config;
  }
  ElementResult label(UIContext<InputAction> &c, afterhours::Entity &p, int id,
                     const std::string &text, float x, float y, float w, float h,
                     float size, afterhours::Color color,
                     const std::string &name = "", TextAlignment align = TextAlignment::Left,
                     const std::string &font = "ArchivoMock", float spacing = 0.f,
                     afterhours::Color shadow = transparent, float shadow_x = 0.f,
                     float shadow_y = 0.f) {
    return div(c, mk(p, id),
               label_config(text, x, y, w, h, size, color, name, align, font,
                            spacing, shadow, shadow_x, shadow_y));
  }
  ElementResult action(UIContext<InputAction> &c, afterhours::Entity &p, int id,
                       const std::string &text, float x, float y, float w, float h,
                       const std::string &name, afterhours::Color fill,
                       afterhours::Color color, float size = 18,
                       bool disabled = false,
                       const std::string &font = "ArchivoMockBold",
                       afterhours::Color border = white, float border_w = 2,
                       const std::string &value = "") {
    auto config = box(x, y, w, h).with_label(text)
        .with_font(font, pixels(size * 1.25f * scale)).with_custom_background(fill)
        .with_custom_text_color(color).with_alignment(TextAlignment::Center)
        .with_text_inset(0.f, 0.f).with_corner_radius(0)
        .with_disabled(disabled).with_click_activation(ClickActivationMode::Release)
        .with_debug_name(name);
    if (border_w > 0)
      config.with_border(border, border_w * scale);
    if (!value.empty())
      config.with_accessible_value(value);
    return button(c, mk(p, id), config);
  }

  // The shared raceHead, exactly as KartSelect draws it: the italic
  // title on the white plate, then margin-left:auto pushes the
  // subtitle into the blue in white, and the P1 chip ends at the 42px
  // right padding. The subtitle used to be ink over the transparent
  // half of header.png, which meant ink on dark blue in every phase.
  // The chip's yellow is part of the art, so only its letters draw.
  void header(UIContext<InputAction> &c, afterhours::Entity &p,
              const std::string &title, const std::string &right) {
    image(c, p, 901, 2, 0, 0, 1280, 88);
    label(c, p, 902, title, 42, 17, 600, 50, 37, navy, "mk_title",
          TextAlignment::Left, "ArchivoMockBoldItalic", tracking(-1.f));
    label(c, p, 903, right, 768, 29, 400, 27, 20, white, "mk_header_right",
          TextAlignment::Right);
    label(c, p, 904, "P1", 1192, 21, 46, 43, 21, chip_ink, "mk_p1",
          TextAlignment::Center, "ArchivoMockBold");
  }

  // Words and chevrons for a skewed footer button, centred from a
  // measurement so a longer label spends its own padding.
  void button_label(UIContext<InputAction> &c, afterhours::Entity &p,
                    int text_id, int chevron_id, const std::string &text,
                    float x, float y, float w, float h, float size,
                    afterhours::Color color, const char *font,
                    bool points_left) {
    const float word = measured(font, text, size);
    const float start = x + (w - word - 18) / 2;
    div(c, mk(p, chevron_id),
        box(points_left ? start : start + word + 8, y + (h - 14) / 2, 10, 14)
            .with_on_draw_fg([points_left, color](RectangleType r) {
              draw_chevron(r, points_left, color);
            })
            .with_ignore_pointer_events());
    label(c, p, text_id, text, points_left ? start + 18 : start, y, word + 6,
          h, size, color, "", TextAlignment::Left, font);
  }

  // The shared raceFoot band and its one hint line. The circled
  // letters aren't in the atlas, so each prompt is a drawn ring with
  // the letter centred in the same box. The buttons themselves stay
  // at the call sites, after this, which keeps every phase's focus
  // order where it was.
  void footer(UIContext<InputAction> &c, afterhours::Entity &p) {
    image(c, p, 905, 3, 0, 654, 1280, 66);
    float hint_x = 162;
    const auto hint_text = [&](int id, const char *text,
                               const std::string &name) {
      const float word = measured("ArchivoMock", text, 16);
      label(c, p, id, text, hint_x, 678, word + 6, 22, 16, footer_ink, name);
      hint_x += word;
    };
    const auto prompt = [&](int id, const char *letter) {
      hint_x += 12;
      div(c, mk(p, id),
          box(hint_x, 679, 20, 20)
              .with_label(letter)
              .with_on_draw_bg([](RectangleType r) {
                afterhours::draw_ring(r.x + r.width * .5f,
                                      r.y + r.height * .5f, r.width * .40f,
                                      r.width * .48f, 32, footer_ink);
              })
              .with_font("ArchivoMockBold", pixels(13.f * scale))
              .with_custom_text_color(footer_ink)
              .with_alignment(TextAlignment::Center)
              .with_text_inset(0.f, 0.f)
              .with_ignore_pointer_events());
      hint_x += 26;
    };
    hint_text(910, "Arrows to choose", "mk_hint_arrows");
    prompt(911, "A");
    hint_text(912, "Confirm", "mk_hint_confirm");
    prompt(913, "b");
    hint_text(914, "Back", "mk_hint_back");
  }

  // Back is the skewed blue button in every phase now. It used to be a
  // white fill with a white border on a near-white footer, so only
  // its letters showed.
  bool back_button(UIContext<InputAction> &c, afterhours::Entity &p,
                   const std::string &name,
                   const std::string &accessible = "Back") {
    const float s = scale;
    auto back =
        button(c, mk(p, 200), box(40, 666, 96, 47)
                   .with_custom_hover_bg(hover_wash)
                   .with_click_activation(ClickActivationMode::Release)
                   .with_on_draw_bg([s](RectangleType r) {
                     draw_skew_plate(r, 7.f * s, back_blue);
                   })
                   .with_accessible_name(accessible)
                   .with_debug_name(name));
    button_label(c, p, 202, 204, "Back", 40, 666, 96, 47, 20, white,
                 "ArchivoMock", true);
    return static_cast<bool>(back);
  }

  bool next_button(UIContext<InputAction> &c, afterhours::Entity &p,
                   const std::string &text, float width,
                   const std::string &name) {
    const float s = scale;
    const float x = 1240 - width;
    auto next =
        button(c, mk(p, 201), box(x, 663, width, 53)
                   .with_custom_hover_bg(hover_wash)
                   .with_click_activation(ClickActivationMode::Release)
                   .with_on_draw_bg([s](RectangleType r) {
                     draw_skew_plate({r.x, r.y + 3.f * s, r.width, r.height},
                                     7.f * s, next_shadow);
                     draw_skew_plate(r, 7.f * s, next_yellow);
                   })
                   .with_accessible_name(text)
                   .with_debug_name(name));
    button_label(c, p, 203, 205, text, x, 663, width, 53, 23, next_ink,
                 "ArchivoMockBold", false);
    return static_cast<bool>(next);
  }

  void plate(UIContext<InputAction> &c, afterhours::Entity &p, int id,
             float x, float y, float w, float h, afterhours::Color fill,
             afterhours::Color border, float radius = 12) {
    div(c, mk(p, id), box(x, y, w, h).with_custom_background(fill)
        .with_border(border, 3 * scale).with_corner_radius(radius * scale)
        .with_ignore_pointer_events());
  }
  void advance_race() {
    if (race_in_cup + 1 >= kCupRaces) {
      phase = Phase::Trophy;
    } else {
      race_in_cup++;
      start_race();
    }
  }

  void toggle_drift() {
    if (drifting) {
      drifting = false;
      release_drift();
    } else {
      drifting = true;
    }
  }

  void handle_nav(UIContext<InputAction> &context) {
    if (phase == Phase::Race && paused) return;
    const bool left = context.pressed_or_repeat(InputAction::WidgetLeft);
    const bool right = context.pressed_or_repeat(InputAction::WidgetRight);
    const bool up = context.pressed_or_repeat(InputAction::WidgetUp);
    const bool down = context.pressed_or_repeat(InputAction::WidgetDown);
    const bool confirm = context.pressed(InputAction::WidgetPress);
    const bool back = context.pressed(InputAction::MenuBack);
    const bool alt = context.pressed(InputAction::WidgetMod);

    switch (phase) {
    case Phase::Title:
      if (title_help) {
        if (confirm || back) title_help = false;
        break;
      }
      if (back) {
        title_help = true;
        break;
      }
      if (left)
        engine = (engine + 2) % 3;
      if (right)
        engine = (engine + 1) % 3;
      if (confirm)
        phase = Phase::Driver;
      break;

    case Phase::Driver: {
      int row = nav_row;
      int col = row < 2 ? driver_idx % 4 : kart_idx;
      if (left)
        col = (col + 3) % 4;
      if (right)
        col = (col + 1) % 4;
      if (up)
        row = (row + 2) % 3;
      if (down)
        row = (row + 1) % 3;
      nav_row = row;
      if (row < 2)
        driver_idx = row * 4 + col;
      else
        kart_idx = col;
      if (confirm)
        phase = Phase::Cup;
      if (back)
        phase = Phase::Title;
      break;
    }

    case Phase::Cup: {
      int row = cup_idx / 2;
      int col = cup_idx % 2;
      if (left || right)
        col = (col + 1) % 2;
      if (up || down)
        row = (row + 1) % 2;
      cup_idx = row * 2 + col;
      if (confirm)
        start_cup();
      if (back)
        phase = Phase::Driver;
      break;
    }

    case Phase::Race:
      if (back)
        paused = !paused;
      if (confirm) {
        if (paused)
          paused = false;
        else
          toggle_drift();
      }
      if (alt && !paused)
        use_item(0);
      break;

    case Phase::Results:
      if (confirm)
        advance_race();
      if (back)
        phase = Phase::Title;
      break;

    case Phase::Trophy:
      if (confirm || back)
        phase = Phase::Title;
      break;
    }
  }

  void for_each_with(afterhours::Entity &entity, UIContext<InputAction> &context,
                     float dt) override {
    apply_theme(context);
    handle_nav(context);

    if (phase == Phase::Race && !paused) {
      accum += std::min(dt, 0.1f);
      while (accum >= kFixedStep) {
        accum -= kFixedStep;
        step(kFixedStep);
        if (phase != Phase::Race)
          break;
      }
    }

    switch (phase) {
    case Phase::Title:
      build_title(entity, context);
      break;
    case Phase::Driver:
      build_driver(entity, context);
      break;
    case Phase::Cup:
      build_cup(entity, context);
      break;
    case Phase::Race:
      build_race(entity, context);
      break;
    case Phase::Results:
      build_results(entity, context);
      break;
    case Phase::Trophy:
      build_trophy(entity, context);
      break;
    }
  }

  static void draw_track(const TrackShape &shape, RectangleType rr,
                         afterhours::Color edge, afterhours::Color road) {
    const int steps = 160;
    const float thick =
        std::max(4.f, std::min(rr.width, rr.height) * 0.038f);
    for (int pass = 0; pass < 2; pass++) {
      const float w = pass == 0 ? thick * 1.6f : thick;
      const afterhours::Color c = pass == 0 ? edge : road;
      afterhours::Vector2Type prev = shape.map(0.f, rr);
      for (int i = 1; i <= steps; i++) {
        const afterhours::Vector2Type p =
            shape.map((float)i / (float)steps, rr);
        afterhours::draw_line_ex(prev, p, w, c);
        prev = p;
      }
    }
    const afterhours::Vector2Type start = shape.map(0.f, rr);
    afterhours::draw_rectangle(
        {start.x - thick * 0.2f, start.y - thick, thick * 0.4f, thick * 2.f},
        {235, 240, 250, 255});
  }

  std::array<int, kRacers> standings_order() const {
    std::array<int, kRacers> order{};
    for (int i = 0; i < kRacers; i++)
      order[(size_t)i] = i;
    std::stable_sort(order.begin(), order.end(), [&](int a, int b) {
      return points[(size_t)a] > points[(size_t)b];
    });
    return order;
  }

  static void title_kart(RectangleType r, afterhours::Color body) {
    const float angle = -0.105f;
    const float cosine = std::cos(angle), sine = std::sin(angle);
    static const auto unit_circle = [] {
      std::array<raylib::Vector2, 49> points{};
      for (size_t i = 0; i < points.size(); ++i) {
        const float t = static_cast<float>(i) * 6.2831853f / 48.f;
        points[i] = {std::cos(t), std::sin(t)};
      }
      return points;
    }();
    const float unit = r.width / 430.f;
    const auto point = [&](float x, float y) {
      const float dx = (x - 215.f) * unit, dy = (y - 150.f) * r.height / 300.f;
      return raylib::Vector2{r.x + r.width / 2 + dx * cosine - dy * sine,
                            r.y + r.height / 2 + dx * sine + dy * cosine};
    };
    const auto triangle = [](raylib::Vector2 a, raylib::Vector2 b, raylib::Vector2 c, afterhours::Color color) {
      if ((b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x) > 0)
        std::swap(b, c);
      afterhours::draw_triangle(a, b, c, color);
    };
    const auto polygon = [&](std::initializer_list<raylib::Vector2> vertices, afterhours::Color color) {
      std::array<raylib::Vector2, 8> points{};
      size_t count = 0;
      for (const auto &p : vertices) points[count++] = point(p.x, p.y);
      for (size_t i = 1; i + 1 < count; ++i) triangle(points[0], points[i], points[i + 1], color);
    };
    const auto ellipse = [&](float x, float y, float rx, float ry, afterhours::Color color) {
      auto previous = point(x + rx, y);
      const auto center = point(x, y);
      for (size_t i = 1; i < unit_circle.size(); ++i) {
        const auto next = point(x + rx * unit_circle[i].x, y + ry * unit_circle[i].y);
        triangle(center, previous, next, color);
        previous = next;
      }
    };
    const auto line = [&](std::initializer_list<raylib::Vector2> vertices, float width, afterhours::Color color) {
      bool first = true;
      raylib::Vector2 previous{};
      for (const auto &p : vertices) {
        const auto next = point(p.x, p.y);
        if (!first) afterhours::draw_line_ex(previous, next, width * unit, color);
        ellipse(p.x, p.y, width / 2, width / 2, color);
        previous = next;
        first = false;
      }
    };
    const afterhours::Color ink{29, 40, 57, 255}, skin{247, 201, 159, 255};
    const auto shade = afterhours::Color{static_cast<unsigned char>(body.r * .67f),
        static_cast<unsigned char>(body.g * .67f), static_cast<unsigned char>(body.b * .67f), 255};
    ellipse(216, 278, 158, 21, {18, 49, 54, 15});
    ellipse(216, 276, 149, 17, {18, 49, 54, 20});
    ellipse(216, 274, 139, 13, {18, 49, 54, 34});
    ellipse(302, 226, 37, 48, ink);
    ellipse(302, 226, 24, 34, {139, 158, 173, 255});
    ellipse(302, 226, 17, 26, {221, 235, 239, 255});
    ellipse(302, 226, 7, 13, {101, 124, 139, 255});
    line({{298, 174}, {321, 163}, {339, 157}}, 12, {102, 122, 133, 255});
    line({{298, 171}, {321, 160}, {339, 154}}, 7, {218, 230, 229, 255});
    ellipse(340, 155, 5, 7, ink);
    ellipse(102, 238, 40, 49, ink);
    ellipse(102, 238, 26, 33, {133, 153, 169, 255});
    ellipse(102, 238, 18, 25, {225, 239, 244, 255});
    ellipse(102, 238, 7, 13, {101, 124, 139, 255});
    polygon({{78, 181}, {139, 125}, {249, 122}, {326, 196}, {291, 242}, {120, 250}}, ink);
    polygon({{85, 180}, {142, 130}, {247, 128}, {320, 196}, {286, 235}, {123, 243}}, body);
    polygon({{123, 217}, {286, 207}, {320, 196}, {286, 235}, {123, 243}}, shade);
    polygon({{144, 181}, {169, 116}, {231, 116}, {265, 184}}, ink);
    polygon({{180, 134}, {156, 112}, {177, 71}, {228, 69}, {256, 109}, {232, 134}}, ink);
    polygon({{182, 129}, {163, 111}, {182, 76}, {226, 75}, {249, 110}, {231, 129}}, body);
    ellipse(207, 61, 32, 36, {205, 149, 119, 255});
    ellipse(209, 59, 30, 34, skin);
    ellipse(207, 23, 34, 24, body);
    polygon({{173, 20}, {178, 4}, {211, 1}, {239, 15}, {243, 43}, {173, 43}}, body);
    line({{174, 43}, {243, 43}}, 7, {255, 250, 234, 255});
    ellipse(212, 23, 11, 11, {255, 250, 234, 255});
    line({{207, 29}, {207, 18}, {212, 24}, {217, 18}, {217, 29}}, 2.4f, body);
    ellipse(202, 59, 5, 7, {255, 252, 237, 255});
    ellipse(222, 59, 5, 7, {255, 252, 237, 255});
    ellipse(203, 60, 2.8f, 4.6f, ink);
    ellipse(223, 60, 2.8f, 4.6f, ink);
    line({{195, 49}, {204, 47}}, 2.2f, ink);
    line({{219, 47}, {227, 50}}, 2.2f, ink);
    ellipse(213, 70, 6, 5, {234, 163, 124, 255});
    line({{199, 78}, {205, 83}, {214, 85}, {224, 79}}, 2.2f, {108, 64, 55, 255});
    line({{178, 121}, {193, 140}, {209, 145}}, 12, skin);
    line({{242, 121}, {238, 136}, {247, 145}}, 12, skin);
    ellipse(230, 150, 28, 12, ink);
    ellipse(230, 150, 21, 7, {147, 181, 192, 255});
    line({{211, 146}, {249, 154}}, 3.5f, ink);
    line({{230, 151}, {227, 170}}, 5, ink);
    ellipse(209, 145, 8, 6, {255, 247, 226, 255});
    ellipse(248, 149, 8, 6, {255, 247, 226, 255});
    line({{91, 186}, {148, 199}, {276, 192}}, 7, {255, 246, 203, 255});
    line({{100, 239}, {130, 246}, {276, 237}}, 9, {207, 224, 229, 255});
    line({{106, 236}, {131, 241}, {275, 232}}, 3, {245, 252, 246, 255});
    ellipse(204, 219, 19, 18, {255, 252, 238, 255});
    line({{194, 229}, {194, 209}, {204, 220}, {214, 209}, {214, 229}}, 4, {228, 62, 62, 255});
  }

  void build_title(afterhours::Entity &entity, UIContext<InputAction> &c) {
    // scenery.png already is the mock's flat bands and peaks -- sky to
    // 41%, the (100,164,81) polygon from y=160, then the two fields --
    // so the title uses it the way the race and results do, with the
    // shared road over it, instead of a gradient sky and two mountain
    // layers of its own.
    auto root = page(c, entity, "mk_title_page", 1);
    div(c, mk(root.ent(), 0), box(0, 299, 1280, 421)
        .with_on_draw_bg([](RectangleType r) { draw_road(r, 720); })
        .with_ignore_pointer_events().with_debug_name("mk_title_road"));

    // KART is about a quarter larger than MARLO in the mock, which one
    // wrapping label couldn't do, so the words are separate labels at
    // 108 and 133. Both carry the double shadow as offset copies in
    // cyan and then navy, because a text shadow is only one shadow,
    // and the whole block keeps its -5 degrees. Rotated labels are
    // exempt from the own-box clip, which is what lets the tight CSS
    // line boxes hold type this large. The first word carries
    // "MARLO KART" as its accessible name, since the visible-text
    // registry only joins labels on the same line and these stack.
    const auto logo_word = [&](int id, const std::string &text, float y,
                               float h, float size, afterhours::Color color,
                               float spacing, const std::string &name,
                               const std::string &accessible = "") {
      const std::array<std::array<float, 2>, 2> offsets{{{9.f, 11.f}, {5.f, 7.f}}};
      const std::array<afterhours::Color, 2> shadows{logo_glow, logo_shadow};
      for (size_t i = 0; i < shadows.size(); ++i) {
        auto copy = label(c, root.ent(), id + static_cast<int>(i), text,
                          62 + offsets[i][0], y + offsets[i][1], 500, h,
                          size, shadows[i], "", TextAlignment::Left,
                          "FredokaMockBold", spacing);
        copy.ent().addComponentIfMissing<HasUIModifiers>().rotation = -5.f;
      }
      auto config = label_config(text, 62, y, 500, h, size, color, name,
                                 TextAlignment::Left, "FredokaMockBold",
                                 spacing);
      config.with_text_stroke(logo_stroke, 2.f * scale);
      if (!accessible.empty())
        config.with_accessible_name(accessible);
      auto word = div(c, mk(root.ent(), id + 2), config);
      word.ent().addComponentIfMissing<HasUIModifiers>().rotation = -5.f;
    };
    logo_word(2, "MARLO", 58, 150, 108, white, tracking(-7.f), "mk_logo",
              "MARLO KART");
    logo_word(5, "KART", 148, 185, 133, kart_yellow, tracking(0.f),
              "mk_logo_kart");
    auto subtitle =
        label(c, root.ent(), 1, "AFTERHOURS GRAND PRIX", 74, 321, 420, 22,
              15, white, "", TextAlignment::Left, "ArchivoMock",
              tracking(5.f));
    subtitle.ent().addComponentIfMissing<HasUIModifiers>().rotation = -5.f;

    // The kart hasn't moved. Its loadout caption was native-only, so
    // it lives on as the accessible name rather than as white text on
    // the grass.
    div(c, mk(root.ent(), 8), box(618, 194, 636, 444).with_ignore_pointer_events()
        .with_on_draw_fg([color = drivers[driver_idx].color](RectangleType r) { title_kart(r, color); })
        .with_accessible_name(fmt::format("{} / {}", drivers[driver_idx].name,
                                          karts[kart_idx].name))
        .with_debug_name("mk_title_kart"));

    if (title_help) {
      plate(c, root.ent(), 40, 58, 335, 510, 318, {20, 44, 85, 245}, transparent, 16);
      label(c, root.ent(), 41, "RACE CONTROLS", 77, 350, 460, 34, 25, gold, "", TextAlignment::Left, "FredokaMockBold");
      label(c, root.ent(), 42, "Your kart accelerates and steers automatically.", 77, 395, 460, 27, 17, white);
      label(c, root.ent(), 43, "Enter / toggle drift; charge through corners.", 77, 430, 460, 27, 17, white);
      label(c, root.ent(), 44, "Press Enter again to spend the stored boost.", 77, 465, 460, 27, 17, white);
      label(c, root.ent(), 45, "Shift / use item       Esc / pause or resume", 77, 500, 460, 27, 17, white);
      label(c, root.ent(), 48, "Four races; every finish adds to your cup points.", 77, 535, 460, 25, 16, white);
      if (action(c, root.ent(), 46, "BACK TO TITLE", 77, 566, 468, 62, "mk_help_close", gold, ink, 20))
        title_help = false;
      label(c, root.ent(), 47, "Enter or Esc closes these instructions.", 77, 669, 500, 30, 16, white, "",
            TextAlignment::Left, "ArchivoMock", 0.f, tagline_shadow, 1, 2);
      return;
    }

    // A bare 360px column, which is the single biggest change on this
    // screen: no navy plate, no ENGINE CLASS heading, no pace
    // captions, no key chips. The engine heights are the CSS padding
    // around their line boxes. The start button asks for 34 rather
    // than 36 because the only italic Archivo face here is the bold
    // one, and the mock's regular italic at 36 already nearly fills
    // the 360px column.
    for (int i = 0; i < 3; ++i) {
      if (action(c, root.ent(), 10 + i, kEngineNames[i], 72 + i * 123.f, 408,
                 114, 58, "mk_engine_" + std::to_string(i),
                 engine == i ? start_yellow : engine_fill,
                 engine == i ? start_ink : white, 22, false,
                 "ArchivoMockBoldItalic",
                 engine == i ? engine_active_border : white, 2,
                 engine == i ? "Selected" : ""))
        engine = i;
    }
    const float s = scale;
    auto start = button(c, mk(root.ent(), 20),
        box(72, 484, 360, 81).with_label("START YOUR ENGINES")
            .with_font("ArchivoMockBoldItalic", pixels(34 * 1.25f * scale))
            .with_custom_text_color(start_ink)
            .with_alignment(TextAlignment::Center).with_text_inset(0.f, 0.f)
            .with_custom_hover_bg(hover_wash)
            .with_click_activation(ClickActivationMode::Release)
            .with_on_draw_bg([s](RectangleType r) {
              draw_skew_plate({r.x, r.y + 5.f * s, r.width, r.height},
                              8.5f * s, start_shadow);
              draw_skew_plate(r, 8.5f * s, start_border);
              draw_skew_plate(
                  {r.x + 3.f * s, r.y + 3.f * s, r.width - 6.f * s,
                   r.height - 6.f * s},
                  8.f * s, start_yellow);
            })
            .with_debug_name("mk_start"));
    if (start)
      phase = Phase::Driver;
    label(c, root.ent(), 22, "Four tracks. Eight racers. One trophy.", 72,
          579, 360, 22, 14, white, "", TextAlignment::Center, "ArchivoMock",
          0.f, tagline_shadow, 1, 2);
    // The mock has no controls route at all. Esc opens the overlay, and
    // this small translucent button keeps the same route for the
    // pointer without bringing the panel or the top-right block back.
    if (action(c, root.ent(), 56, "Controls · Esc", 177, 612, 150, 34,
               "mk_help", engine_fill, white, 14, false, "ArchivoMock",
               white, 1))
      title_help = true;
  }

  // KartSelect's screen with Marlo's roster and a combined driver-plus-
  // kart stat line, since the mock shares driverMarkup between them.
  // The grid stayed on Marlo's y=116, the CSS body padding; the active
  // card's lift moves its widget 2px up, which is why the selected
  // card's e2e rectangle sits high rather than its paint leaning away
  // from a square hit rectangle.
  void build_driver(afterhours::Entity &entity, UIContext<InputAction> &c) {
    auto root = page(c, entity, "mk_driver_page");
    header(c, root.ent(), "SELECT DRIVER",
           fmt::format("{} · Grand Prix", kEngineNames[engine]));
    const float s = scale;
    for (int i = 0; i < kRacers; ++i) {
      const float x = 40 + (i % 4) * 148;
      const bool selected = driver_idx == i;
      const bool cursor = selected && nav_row < 2;
      const float y = 116 + (i / 4) * 164 - (selected ? 2.f : 0.f);
      auto card = button(c, mk(root.ent(), 10 + i), box(x, y, 139, 155)
          .with_corner_radius(4 * scale).with_custom_hover_bg(hover_wash)
          .with_click_activation(ClickActivationMode::Release)
          .with_on_draw_bg([selected, cursor, s](RectangleType r) {
            draw_driver_card(r, selected, cursor, s);
          })
          .with_accessible_name(drivers[i].name)
          .with_accessible_value(selected ? "Selected" : "")
          .with_debug_name("mk_driver_" + std::to_string(i)));
      // The portraits are square 400px art where KartSelect's sheet is
      // 230x250, so this stays 115x115 and sits low enough for the
      // bust to meet the name strip instead of stretching to 125.
      image(c, root.ent(), 30 + i, 5 + i, x + 12, y + 13, 115, 115);
      const float border = selected ? 5.f : 3.f;
      div(c, mk(root.ent(), 250 + i),
          box(x + border, y + 128, 139 - 2 * border, 24)
              .with_custom_background(name_strip)
              .with_ignore_pointer_events());
      label(c, root.ent(), 50 + i, drivers[i].name, x + border, y + 128,
            139 - 2 * border, 24, 16, card_ink, "", TextAlignment::Center,
            "ArchivoMockBold");
      if (selected)
        div(c, mk(root.ent(), 260 + i), box(x - 8, y - 14, 32, 32)
            .with_label("P1")
            .with_font("ArchivoMockBold", pixels(20.f * scale))
            .with_custom_background(active_yellow)
            .with_border(white, 2.f * scale)
            .with_custom_text_color(badge_ink)
            .with_alignment(TextAlignment::Center)
            .with_text_inset(0.f, 0.f).with_ignore_pointer_events()
            .with_debug_name("mk_selected_badge"));
      if (card) {
        driver_idx = i; nav_row = i / 4;
      }
    }
    label(c, root.ent(), 70, "CHOOSE YOUR VEHICLE", 40, 457, 400, 22, 16,
          white, "mk_vehicle_label", TextAlignment::Left, "ArchivoMock",
          tracking(2.f));
    for (int i = 0; i < 4; ++i) {
      const float x = 40 + i * 148;
      const bool selected = kart_idx == i;
      const bool cursor = selected && nav_row == 2;
      auto card = button(c, mk(root.ent(), 80 + i), box(x, 489, 139, 110)
          .with_corner_radius(3 * scale).with_custom_hover_bg(hover_wash)
          .with_click_activation(ClickActivationMode::Release)
          .with_on_draw_bg([selected, cursor, s](RectangleType r) {
            draw_vehicle_card(r, selected, cursor, s);
          })
          .with_accessible_name(karts[i].name)
          .with_accessible_value(selected ? "Selected" : "")
          .with_debug_name("mk_kart_" + std::to_string(i)));
      // 108x75 keeps the kart art's own 430x300 proportions inside the
      // mock's 120x75 box, which is what the browser does with the
      // viewBox; painting it to the box stretched every kart.
      image(c, root.ent(), 90 + i, 13 + i, x + 16, 496, 108, 75);
      label(c, root.ent(), 100 + i, karts[i].name, x + 3, 571, 133, 20, 15,
            vehicle_ink, "", TextAlignment::Center,
            selected ? "ArchivoMockBold" : "ArchivoMock");
      if (card) { kart_idx = i; nav_row = 2; }
    }
    image(c, root.ent(), 120, 4, 648, 366, 592, 112, 0, "mk_platform");
    image(c, root.ent(), 121, 13 + driver_idx, 729, 112, 430, 300, -8,
          "mk_preview");
    // Just the driver's name, as the mock has it. The loadout the e2e
    // used to read from this label now comes from the cards' selected
    // values, which prove more anyway. Fredoka has no italic face
    // here, so the name keeps its size and hard shadow and loses the
    // slant.
    label(c, root.ent(), 122, drivers[driver_idx].name, 648, 424, 592, 53,
          39, white, "mk_loadout", TextAlignment::Center, "FredokaMockBold",
          0.f, name_shadow, 0, 3);
    div(c, mk(root.ent(), 123), box(710, 489, 468, 147)
        .with_custom_background(stats_fill)
        .with_border_top(stats_border, pixels(2.f * scale))
        .with_border_bottom(stats_border, pixels(2.f * scale))
        .with_ignore_pointer_events().with_debug_name("mk_stats"));
    constexpr std::array<const char *, 4> stats{"Speed", "Acceleration",
                                                "Handling", "Weight"};
    for (int i = 0; i < 4; ++i) {
      const float y = 506 + i * 30.6f;
      label(c, root.ent(), 130 + i, stats[i], 734, y, 94, 22, 16, white);
      div(c, mk(root.ent(), 150 + i), box(828, y + 5, 326, 12)
          .with_on_draw_bg([value = stat(i), s](RectangleType r) {
            draw_stat_bar(r, value, s);
          })
          .with_ignore_pointer_events()
          .with_accessible(AccessibleRole::ProgressBar, stats[i])
          .with_accessible_value(std::to_string(std::lround(stat(i) * 10)) +
                                 " of 10")
          .with_debug_name("mk_stat_" + std::to_string(i)));
    }
    footer(c, root.ent());
    if (back_button(c, root.ent(), "mk_driver_back")) phase = Phase::Title;
    if (next_button(c, root.ent(), "CONTINUE", 180, "mk_driver_next"))
      phase = Phase::Cup;
  }

  void build_cup(afterhours::Entity &entity, UIContext<InputAction> &c) {
    auto root = page(c, entity, "mk_cup_page");
    header(c, root.ent(), "SELECT CUP",
           fmt::format("{} · {}", drivers[driver_idx].name,
                       karts[kart_idx].name));
    const float s = scale;
    for (int i = 0; i < 4; ++i) {
      const auto &cup = cups[i];
      const float x = 40 + (i % 2) * 309, y = 115 + (i / 2) * 249;
      const bool selected = cup_idx == i;
      auto card = button(c, mk(root.ent(), 10 + i), box(x, y, 289, 229)
          .with_custom_hover_bg(hover_wash)
          .with_click_activation(ClickActivationMode::Release)
          .with_on_draw_bg([selected, s](RectangleType r) {
            draw_cup_card(r, selected, s);
          })
          .with_accessible_name(cup.name)
          .with_accessible_value(selected ? "Selected" : "")
          .with_debug_name("mk_cup_" + std::to_string(i)));
      div(c, mk(root.ent(), 20 + i), box(x + 245, y + 10, 36, 40)
          .with_on_draw_fg([i, color = cup.color](RectangleType r) {
            draw_cup_icon(r, i, color);
          })
          .with_ignore_pointer_events());
      label(c, root.ent(), 30 + i, cup.name, x + 22, y + 19, 210, 32, 24,
            cup_ink, "", TextAlignment::Left, "FredokaMockBold");
      for (int j = 0; j < kCupRaces; ++j)
        label(c, root.ent(), 40 + i * 4 + j,
              fmt::format("{}.   {}", j + 1, cup.tracks[j]), x + 22,
              y + 60 + j * 24, 240, 24, 16, cup_ink);
      if (card) cup_idx = i;
    }
    // The preview leads with the race and the track, in the mock's own
    // flow from y=130 with its paragraph margins, rather than the cup
    // name at display size. The course plate is the green one, and the
    // track inside it is still this cup's real first shape.
    const auto &cup = cups[cup_idx];
    label(c, root.ent(), 70, "RACE 1 OF 4", 708, 145, 522, 20, 15,
          preview_muted, "", TextAlignment::Center);
    label(c, root.ent(), 71, cup.tracks[0], 708, 180, 522, 47, 35, white,
          "mk_preview_track", TextAlignment::Center, "FredokaMockBold");
    div(c, mk(root.ent(), 72), box(708, 243, 522, 260)
        .with_ignore_pointer_events()
        .with_on_draw_bg([s](RectangleType r) {
          afterhours::draw_rectangle(
              {r.x, r.y + 7.f * s, r.width, r.height}, course_shadow);
          afterhours::draw_rectangle(r, white);
          afterhours::draw_rectangle(
              {r.x + 4.f * s, r.y + 4.f * s, r.width - 8.f * s,
               r.height - 8.f * s},
              course_fill);
        })
        .with_on_draw_fg([shape = TrackShape::for_track(cup_idx, 0), s](
                             RectangleType r) {
          RectangleType path{r.x + 55.f * s, r.y + 31.f * s,
                             r.width - 110.f * s, r.height - 62.f * s};
          draw_track(shape, path, track_edge, track_road);
        })
        .with_debug_name("mk_cup_map"));
    label(c, root.ent(), 73,
          fmt::format("3 laps  ·  {}  ·  8 racers", kEngineNames[engine]),
          708, 518, 522, 20, 15, preview_muted, "mk_cup_meta",
          TextAlignment::Center);
    footer(c, root.ent());
    if (back_button(c, root.ent(), "mk_cup_back")) phase = Phase::Driver;
    if (next_button(c, root.ent(), "START GRAND PRIX", 278, "mk_cup_start"))
      start_cup();
  }

  void build_race(afterhours::Entity &entity, UIContext<InputAction> &c) {
    auto root = page(c, entity, "mk_race_page", 1);
    const Racer &me = racers[0];
    const float s = scale;
    // The live road keeps its bend and its scrolling kerbs, in the
    // mock's colours now. This phase is a simulation rather than the
    // mock's frozen frame, so the HUD below takes the cheap matches
    // and leaves the karts, the speedometer and the charge bar alone.
    div(c, mk(root.ent()), box(0, 0, 1280, 654).with_ignore_pointer_events()
        .with_on_draw_fg([progress = me.prog, curve = track_shape().is_corner(me.prog)](RectangleType r) {
          const float rs = r.width / 1280.f;
          for (float y = 299; y < 654; y += 2) {
            const float depth = (y - 299) / 355.f;
            const float bend = curve ? 42.f * std::sin(depth * 3.14159265f) : 0.f;
            const float center = 836 - depth * 200 + bend;
            const float half = 18 + depth * depth * 320;
            const float edge = 3 + depth * 17;
            const bool stripe = static_cast<int>(depth * 18 - progress * 80) % 2 == 0;
            auto line = [&](float x, float width, afterhours::Color color) {
              afterhours::draw_rectangle({r.x + x * rs, r.y + y * rs, width * rs, 2.1f * rs}, color);
            };
            line(center - half - edge * 2, half * 2 + edge * 4, road_cream);
            line(center - half - edge, half * 2 + edge * 2,
                 stripe ? white : road_red);
            line(center - half, half * 2, road_asphalt);
            if (stripe) line(center - (1 + depth * 4), 2 + depth * 8, white);
          }
        }).with_debug_name("mk_road"));
    const auto order = running_order();
    const int place = position_of(0);
    const int lap = std::min(kLaps, static_cast<int>(me.prog) + 1);
    // The scenic camera is a presentation layer; progress and map positions
    // continue to come from the same fixed-step track simulation.
    const float turn = track_shape().is_corner(me.prog) ? -9.f : -3.f;
    for (int i = 7; i >= 1; --i) {
      const float gap = racers[i].prog - me.prog;
      if (gap <= 0 || gap >= .55f) continue;
      const float distance = std::clamp(gap / .55f, 0.f, 1.f);
      const float bottom = 345 + (1 - distance) * 230;
      const float depth = (bottom - 299) / 355;
      const float w = 55 + depth * 190;
      const float bend = track_shape().is_corner(me.prog) ? 42.f * std::sin(depth * 3.14159265f) : 0.f;
      const float lane = static_cast<float>(i % 3 - 1) * .48f;
      const float x = 836 - depth * 200 + bend + lane * (18 + depth * depth * 320) - w / 2;
      image(c, root.ent(), 20 + i, 13 + racers[i].driver, x, bottom - w * .6977f, w, w * .6977f, turn);
    }
    image(c, root.ent(), 30, 13 + driver_idx, 390, 306, 490, 342, turn);
    if (me.boost > 0)
      label(c, root.ent(), 31, "MINI TURBO!", 463, 278, 360, 42, 28, gold,
            "mk_boost", TextAlignment::Center, "FredokaMockBold", 0.f,
            hud_shadow, 2, 3);

    // The item box keeps the item's name, since the sim has four items
    // and the mock has one glyph, but the box itself is the mock's.
    auto item = button(c, mk(root.ent(), 40),
        box(35, 32, 98, 98)
            .with_label(me.item == Item::None ? "?" : item_name(me.item))
            .with_font("ArchivoMockBold",
                       pixels((me.item == Item::None ? 47 : 17) * 1.25f * scale))
            .with_custom_text_color(me.item == Item::None
                                        ? item_muted
                                        : item_color(me.item))
            .with_alignment(TextAlignment::Center).with_text_inset(0.f, 0.f)
            .with_corner_radius(18 * scale)
            .with_custom_hover_bg(hover_wash)
            .with_disabled(paused || me.item == Item::None)
            .with_click_activation(ClickActivationMode::Release)
            .with_on_draw_bg([s](RectangleType r) { draw_item_box(r, s); })
            .with_accessible_name("Use item")
            .with_debug_name("mk_item"));
    if (item) use_item(0);

    // LAP over the big yellow fraction, then the clock, all italic
    // with the mock's hard shadow.
    label(c, root.ent(), 41, "LAP", 988, 32, 250, 40, 28, white, "",
          TextAlignment::Right, "ArchivoMockBoldItalic", 0.f, hud_shadow,
          2, 3);
    label(c, root.ent(), 42, fmt::format("{} / {}", lap, kLaps), 988, 70,
          250, 60, 43, hud_yellow, "mk_lap", TextAlignment::Right,
          "ArchivoMockBoldItalic", 0.f, hud_shadow, 2, 3);
    label(c, root.ent(), 43, fmt_time(race_time), 988, 128, 250, 40, 28,
          white, "mk_clock", TextAlignment::Right,
          "ArchivoMockBoldItalic", 0.f, hud_shadow, 2, 3);

    // One translucent ranking panel rather than eight plates. There's
    // no gap column, because the sim doesn't time the gaps and a
    // derived number would only look like it does.
    div(c, mk(root.ent(), 60), box(1057, 177, 180, 262)
        .with_custom_background(ranking_fill).with_ignore_pointer_events()
        .with_debug_name("mk_ranking"));
    for (int i = 0; i < kRacers; ++i) {
      const int who = order[i];
      const float y = 187 + i * 30.25f;
      label(c, root.ent(), 70 + i,
            fmt::format("{}. {}", i + 1, drivers[racers[who].driver].name),
            1073, y + 5, 110, 20, 15, who == 0 ? kart_yellow : white);
      if (who == 0)
        label(c, root.ent(), 80 + i, "YOU", 1183, y + 5, 38, 20, 15,
              kart_yellow, "", TextAlignment::Right);
    }
    div(c, mk(root.ent(), 90), box(1004, 470, 236, 150)
        .with_custom_background(map_fill).with_ignore_pointer_events()
        .with_debug_name("mk_minimap")
        .with_on_draw_fg([this, shape = track_shape(), s](RectangleType r) {
          RectangleType route{r.x + 30.f * s, r.y + 18.f * s,
                              r.width - 60.f * s, r.height - 36.f * s};
          draw_track(shape, route, track_edge, track_road);
          for (int i = kRacers - 1; i >= 0; --i) {
            auto pos = shape.map(racers[i].prog, route);
            const float radius = (i == 0 ? 6.f : 4.f) * s;
            afterhours::draw_circle(static_cast<int>(pos.x), static_cast<int>(pos.y), radius + 1.5f * s, white);
            afterhours::draw_circle(static_cast<int>(pos.x), static_cast<int>(pos.y), radius, drivers[racers[i].driver].color);
          }
        }));

    // The placing at display size with its superscript placed from a
    // measurement of the digit, and the coins under it with a drawn
    // coin rather than the circled glyph the atlas doesn't have.
    const std::string digit = std::to_string(place);
    auto place_config = label_config(digit, 40, 473, 120, 140, 102,
                                     hud_yellow, "mk_place",
                                     TextAlignment::Left, "FredokaMockBold",
                                     0.f, white, 5, 5);
    place_config.with_text_stroke(place_stroke, 2.f * scale);
    div(c, mk(root.ent(), 100), place_config);
    const std::string suffix = ordinal(place).substr(digit.size());
    label(c, root.ent(), 102, suffix,
          42 + measured("FredokaMockBold", digit, 102), 495, 70, 56, 40,
          hud_yellow, "", TextAlignment::Left, "FredokaMockBold", 0.f,
          white, 3, 3);
    div(c, mk(root.ent(), 103), box(48, 602, 24, 24)
        .with_on_draw_fg([](RectangleType r) {
          const float cx = r.x + r.width * .5f, cy = r.y + r.height * .5f;
          afterhours::draw_circle(static_cast<int>(cx), static_cast<int>(cy),
                                  r.width * .5f, gold);
          afterhours::draw_ring(cx, cy, r.width * .30f, r.width * .38f, 32,
                                next_shadow);
        })
        .with_ignore_pointer_events());
    label(c, root.ent(), 101,
          fmt::format("{:02d}   {}", me.coins, kEngineNames[engine]), 80,
          596, 180, 38, 26, white, "mk_coins", TextAlignment::Left,
          "ArchivoMock", 0.f, hud_shadow, 2, 2);

    // Dark translucent controls with cyan borders; the latched drift
    // turns yellow, which is the mock's pressed state. The
    // speedometer and the charge bar stay, because both report state
    // the player is acting on.
    const int tier = drift_charge >= 2.4f ? 3 : drift_charge >= 1.5f ? 2 : drift_charge >= .7f ? 1 : 0;
    if (action(c, root.ent(), 110,
               drifting ? fmt::format("RELEASE  {}", tier) : "DRIFT", 260,
               586, 162, 49, "mk_drift",
               drifting ? hud_pressed : hud_button,
               drifting ? hud_pressed_ink : white, 17, paused,
               "ArchivoMock", hud_button_border, 2))
      toggle_drift();
    if (action(c, root.ent(), 111, "PAUSE", 436, 586, 128, 49, "mk_pause",
               hud_button, white, 17, paused, "ArchivoMock",
               hud_button_border, 2))
      paused = true;
    label(c, root.ent(), 112,
          fmt::format("{} km/h", static_cast<int>(me.speed * 340.f)), 600,
          592, 192, 36, 22, white, "mk_speedo", TextAlignment::Left,
          "ArchivoMock", 0.f, hud_shadow, 2, 2);
    div(c, mk(root.ent(), 113), box(260, 641, 304, 7)
        .with_custom_background(hud_button)
        .with_ignore_pointer_events().with_debug_name("mk_charge")
        .with_on_draw_fg([charge = std::clamp(drift_charge / 2.4f, 0.f, 1.f)](RectangleType r) {
          r.width *= charge; afterhours::draw_rectangle(r, gold);
        }));

    // The race footer names the track and the race on the left and
    // puts the keys on the right, instead of centring a track-and-cup
    // string between two captions.
    image(c, root.ent(), 905, 3, 0, 654, 1280, 66);
    const float track_word = measured("ArchivoMockBold", track_name(), 16);
    label(c, root.ent(), 114, track_name(), 40, 678, track_word + 6, 22, 16,
          footer_ink, "mk_race_track", TextAlignment::Left,
          "ArchivoMockBold");
    label(c, root.ent(), 115,
          fmt::format("{} · Race {} of 4", cups[cup_idx].name,
                      race_in_cup + 1),
          66 + track_word, 678, 240, 22, 16, footer_ink, "mk_race_cup");
    label(c, root.ent(), 116, "Enter: drift   Shift: use item   Esc: pause",
          840, 678, 400, 22, 16, footer_ink, "", TextAlignment::Right);

    auto sheet = afterhours::modal(c, mk(root.ent(), 301), paused, afterhours::ModalConfig{}
        .with_backdrop_color({7, 31, 67, 168}).with_render_layer(3)
        .with_show_close_button(false)
        .with_panel(box(430, 195, 420, 324)
            .with_custom_background(white).with_border(gold, 5 * scale)
            .with_corner_radius(17 * scale).with_debug_name("mk_pause_sheet")));
    if (sheet) {
      label(c, sheet.ent(), 0, "PAUSED", 32, 20, 356, 63, 41, ink, "", TextAlignment::Center, "FredokaMockBold");
      if (action(c, sheet.ent(), 1, "RESUME", 38, 103, 344, 48, "mk_resume", gold, ink, 18)) paused = false;
      if (action(c, sheet.ent(), 2, "RESTART RACE", 38, 166, 344, 48, "mk_restart", blue, white, 18)) start_race();
      if (action(c, sheet.ent(), 3, "QUIT TO TITLE", 38, 229, 344, 48, "mk_quit", blue, white, 18)) {
        paused = false;
        afterhours::modal::close(sheet.ent().id);
        phase = Phase::Title;
      }
    } else if (countdown > 0) {
      const int n = static_cast<int>(std::ceil(countdown - .6f));
      div(c, mk(root.ent()), box(499, 174, 282, 165)
          .with_label(n <= 0 ? "GO!" : std::to_string(n)).with_font("FredokaMockBold", pixels(120 * scale))
          .with_alignment(TextAlignment::Center).with_custom_text_color(n <= 0 ? white : gold)
          .with_text_stroke(ink, 4 * scale).with_text_shadow(ink, 3 * scale, 5 * scale)
          .with_overlay(2).with_ignore_pointer_events().with_debug_name("mk_countdown"));
    }
  }

  // RaceResults' screen with the sim's own order, because the mock
  // literally reuses resultMarkup(true) over the road here. The rows
  // aren't buttons in Marlo, so each one is a div at the offset its
  // centre takes under the skew and the focus order still has only
  // Back and the next button in it.
  void build_results(afterhours::Entity &entity, UIContext<InputAction> &c) {
    auto root = page(c, entity, "mk_results_page", 1);
    div(c, mk(root.ent(), 6), box(0, 299, 1280, 355)
        .with_on_draw_bg([](RectangleType r) { draw_road(r, 654); })
        .with_ignore_pointer_events().with_debug_name("mk_results_road"));
    header(c, root.ent(), "RACE RESULTS",
           fmt::format("{} · {}", track_name(), cups[cup_idx].name));
    const float s = scale;

    div(c, mk(root.ent(), 0), box(42, 113, 746, 497)
        .with_on_draw_bg([s](RectangleType r) {
          draw_sheared({r.x - skew_tan * 6.f * s, r.y + 6.f * s, r.width,
                        r.height},
                       table_shadow);
          draw_sheared(r, table_fill);
        })
        .with_ignore_pointer_events().with_debug_name("mk_results_panel"));
    const float labels_x = 42 + skew_offset(132.5f);
    div(c, mk(root.ent(), 1), box(labels_x, 113, 746, 39)
        .with_on_draw_bg([](RectangleType r) { draw_sheared(r, labels_fill); })
        .with_ignore_pointer_events().with_debug_name("mk_table_header"));
    label(c, root.ent(), 2, "POS.", labels_x + 22, 113, 56, 39, 12,
          labels_ink, "", TextAlignment::Left, "ArchivoMock", tracking(1.f));
    label(c, root.ent(), 3, "RACER", labels_x + 127, 113, 399, 39, 12,
          labels_ink, "", TextAlignment::Left, "ArchivoMock", tracking(1.f));
    label(c, root.ent(), 4, "TIME", labels_x + 526, 113, 132, 39, 12,
          labels_ink, "", TextAlignment::Right, "ArchivoMock", tracking(1.f));
    label(c, root.ent(), 5, "PTS", labels_x + 658, 113, 66, 39, 12,
          labels_ink, "", TextAlignment::Right, "ArchivoMock", tracking(1.f));

    int my_place = 1;
    for (int i = 0; i < kRacers; ++i) {
      const int who = last_order[i];
      if (who == 0)
        my_place = i + 1;
      const float y = 152 + i * 55;
      const float x = 42 + skew_offset(y + 27.5f);
      const bool mine = who == 0;
      const auto row_ink = mine ? active_ink : table_ink;
      div(c, mk(root.ent(), 10 + i), box(x, y, 746, 55)
          .with_on_draw_bg([mine, s](RectangleType r) {
            if (mine)
              draw_sheared(r, result_yellow);
            draw_sheared({r.x - skew_tan * (r.height * .5f - s),
                          r.y + r.height - 2.f * s, r.width, 2.f * s},
                         mine ? active_rule : row_rule);
          })
          .with_ignore_pointer_events()
          .with_debug_name("mk_result_row_" + std::to_string(i)));
      // The weights differ in the mock: an italic position, a bold
      // name, and the time and points in the regular face.
      label(c, root.ent(), 30 + i, std::to_string(i + 1), x + 22, y, 56, 55,
            25, row_ink, "", TextAlignment::Left, "ArchivoMockBoldItalic");
      div(c, mk(root.ent(), 20 + i), box(x + 78, y + 6, 38, 43)
          .with_on_draw_fg(
              [texture = art[5 + racers[who].driver]](RectangleType r) {
                draw_portrait(texture, r);
              })
          .with_ignore_pointer_events());
      label(c, root.ent(), 40 + i,
            fmt::format("{}{}", drivers[racers[who].driver].name,
                        mine ? " (you)" : ""),
            x + 127, y, 399, 55, 22, row_ink, "", TextAlignment::Left,
            "ArchivoMockBold");
      label(c, root.ent(), 50 + i, fmt_time(racers[who].finish_time),
            x + 526, y, 132, 55, 21, row_ink, "", TextAlignment::Right);
      label(c, root.ent(), 60 + i, fmt::format("+{}", last_points[who]),
            x + 658, y, 66, 55, 22, points_teal, "", TextAlignment::Right);
    }

    // Four things in a translucent panel, at the mock's own flow: the
    // placing, the standings heading, the top four with the rule under
    // each row, and the lap card. The sim doesn't track a best lap, so
    // the card shows the player's real finish time and points instead
    // of inventing a personal best.
    div(c, mk(root.ent(), 80), box(816, 113, 422, 497)
        .with_custom_background(side_fill)
        .with_border(side_border, 1.f * scale)
        .with_ignore_pointer_events().with_debug_name("mk_standings_panel"));
    label(c, root.ent(), 81, ordinal(my_place), 841, 129, 372, 91.8f, 68,
          result_yellow, "mk_position", TextAlignment::Center,
          "FredokaMockBold", 0.f, position_shadow, 3, 4);
    label(c, root.ent(), 82, "CUP STANDINGS", 841, 226.8f, 372, 32.4f, 24,
          result_yellow, "mk_standings_heading", TextAlignment::Center,
          "ArchivoMockBoldItalic", tracking(1.f));
    const auto order = standings_order();
    for (int i = 0; i < 4; ++i) {
      const int who = order[i];
      const float y = 277.2f + i * 44.65f;
      const auto standing_ink = who == 0 ? result_yellow : white;
      label(c, root.ent(), 90 + i,
            fmt::format("{}.   {}", i + 1, drivers[racers[who].driver].name),
            844, y + 9, 260, 25.7f, 19, standing_ink,
            "mk_standing_" + std::to_string(i));
      label(c, root.ent(), 100 + i, fmt::format("{} pts", points[who]),
            1122, y + 9, 88, 25.7f, 19, standing_ink, "",
            TextAlignment::Right, "ArchivoMockBold");
      div(c, mk(root.ent(), 110 + i), box(841, y + 43.65f, 372, 1)
          .with_custom_background(standing_rule)
          .with_ignore_pointer_events());
    }
    div(c, mk(root.ent(), 120), box(841, 479.8f, 372, 3)
        .with_custom_background(lap_rule).with_ignore_pointer_events()
        .with_debug_name("mk_finish_card"));
    label(c, root.ent(), 121, "FINISH TIME", 841, 496.8f, 372, 16.2f, 12,
          white, "", TextAlignment::Center, "ArchivoMock", tracking(2.f));
    label(c, root.ent(), 122, fmt_time(racers[0].finish_time), 841, 520,
          372, 46, 38, white, "mk_finish_time", TextAlignment::Center,
          "FredokaMockBold");
    label(c, root.ent(), 123, fmt::format("+{} points", last_points[0]), 841,
          570, 372, 20.3f, 15, result_yellow, "", TextAlignment::Center);

    footer(c, root.ent());
    if (back_button(c, root.ent(), "mk_results_quit", "Back to title"))
      phase = Phase::Title;
    const bool last = race_in_cup + 1 >= kCupRaces;
    if (next_button(c, root.ent(), last ? "VIEW TROPHY" : "NEXT RACE",
                    last ? 218 : 192, "mk_results_next"))
      advance_race();
  }

  // The trophy, the placing and the podium. The celebration art is a
  // good stand-in for the mock's thirty confetti pieces, so it stays.
  // The podium blocks are the mock's 188px, 85/110/65, but their
  // bottoms sit on the footer: in the mock's own flow they'd end
  // around y=543 with the winner's 82px portrait lying across the
  // heading and the summary, which reads as a mock overflow rather
  // than a composition. There's no 4th-to-8th list down the side,
  // since the summary already says where the player finished.
  void build_trophy(afterhours::Entity &entity, UIContext<InputAction> &c) {
    auto root = page(c, entity, "mk_trophy_page", 22);
    const auto order = standings_order();
    int my_place = 1;
    for (int i = 0; i < kRacers; ++i) if (order[i] == 0) my_place = i + 1;
    header(c, root.ent(), "TROPHY CEREMONY",
           fmt::format("{} · {}", cups[cup_idx].name,
                       kEngineNames[engine]));
    const float s = scale;
    div(c, mk(root.ent(), 3), box(500, 67, 280, 280)
        .with_on_draw_bg([](RectangleType r) {
          afterhours::draw_circle_gradient(
              static_cast<int>(r.x + r.width * .5f),
              static_cast<int>(r.y + r.height * .5f), r.width * .5f,
              {255, 241, 113, 119}, {255, 241, 113, 0});
        })
        .with_ignore_pointer_events());
    image(c, root.ent(), 0, 21, 532.5f, 100, 215, 215, 0, "mk_trophy");
    label(c, root.ent(), 1,
          my_place == 1 ? "CONGRATULATIONS!" : "CUP COMPLETE!", 190, 313,
          900, 70, 49, trophy_yellow, "", TextAlignment::Center,
          "FredokaMockBold", 0.f, trophy_shadow, 3, 4);
    label(c, root.ent(), 2,
          fmt::format("{} PLACE  ·  {} POINTS", ordinal(my_place),
                      points[0]),
          340, 386, 600, 30, 20, white, "mk_trophy_summary",
          TextAlignment::Center, "ArchivoMock", tracking(2.f));

    constexpr std::array<int, 3> podium{1, 0, 2};
    constexpr std::array<float, 3> heights{85, 110, 65};
    for (int i = 0; i < 3; ++i) {
      const int rank = podium[i], who = order[rank];
      const float x = 352 + i * 194, h = heights[i], y = 654 - h;
      div(c, mk(root.ent(), 10 + i), box(x, y, 188, h)
          .with_on_draw_bg([s](RectangleType r) { draw_podium(r, s); })
          .with_ignore_pointer_events()
          .with_debug_name("mk_podium_" + std::to_string(i)));
      image(c, root.ent(), 20 + i, 5 + racers[who].driver, x + 53, y - 82,
            82, 82);
      // The mock's padding and line boxes don't actually fit the 65px
      // block, so the name and the rank centre in each block at a
      // size that does.
      const float top = y + (h - 62) / 2;
      label(c, root.ent(), 30 + i,
            fmt::format("{}{}", drivers[racers[who].driver].name,
                        who == 0 ? " (you)" : ""),
            x, top, 188, 28, 22, podium_ink, "", TextAlignment::Center);
      label(c, root.ent(), 40 + i, std::to_string(rank + 1), x, top + 26,
            188, 38, 30, podium_ink, "", TextAlignment::Center,
            "FredokaMockBold");
    }
    footer(c, root.ent());
    if (back_button(c, root.ent(), "mk_trophy_back", "Back to title"))
      phase = Phase::Title;
    if (next_button(c, root.ent(), "BACK TO TITLE", 233, "mk_trophy_done"))
      phase = Phase::Title;
  }
};

REGISTER_EXAMPLE_SCREEN(marlo_kart, "Game Mockups",
                       "Playable kart Grand Prix: title, select, race, podium",
                       MarloKartScreen)
