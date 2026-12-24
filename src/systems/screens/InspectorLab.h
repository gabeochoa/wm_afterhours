#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/plugins/ui/inspector_panel.h>
#include <fmt/format.h>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

namespace inspector_lab {

struct Transform : afterhours::BaseComponent {
  float x = 0.f;
  float z = 0.f;
};
struct Customer : afterhours::BaseComponent {
  std::string name;
  int table = 0;
};
struct Patience : afterhours::BaseComponent {
  float seconds = 18.f;
  float total = 30.f;
};
struct Order : afterhours::BaseComponent {
  std::string drink = "Mojito";
  int count = 2;
  bool ready = false;
};
// Never registered: the panel counts these instead of hiding them.
struct AiState : afterhours::BaseComponent {
  int step = 0;
};
struct PathCache : afterhours::BaseComponent {
  int nodes = 0;
};

} // namespace inspector_lab

struct InspectorLab : ScreenSystem<UIContext<InputAction>> {
  bool initialized = false;
  afterhours::EntityCollection world;
  afterhours::inspector::Inspector inspector;
  afterhours::inspector::Panel panel;
  afterhours::inspector::PanelInput pending_input;
  std::vector<afterhours::EntityID> customers;
  int edits = 0;
  std::string last_action = "picked by ray";

  ~InspectorLab() override {
    if (auto *context = afterhours::EntityHelper::get_singleton_cmp<
            UIContext<InputAction>>())
      context->grab_initial_focus = true;
  }

  void initialize() {
    using namespace inspector_lab;
    initialized = true;
    struct Seed {
      const char *name;
      float x, z, seconds;
      int table, count;
      const char *drink;
      bool ready, cached;
    };
    constexpr std::array<Seed, 3> SEEDS{{
        {"Ada", -2.4f, -0.4f, 18.f, 3, 2, "Mojito", false, true},
        {"Ben", 0.f, 0.6f, 7.f, 5, 1, "Soup", true, false},
        {"Cleo", 2.4f, -0.6f, 26.f, 8, 3, "Cider", false, false},
    }};
    for (size_t i = 0; i < SEEDS.size(); ++i) {
      afterhours::Entity &entity = world.createEntity();
      customers.push_back(entity.id);
    }
    world.merge_entity_arrays();
    for (size_t i = 0; i < SEEDS.size(); ++i) {
      afterhours::Entity &entity = world.getEntityForIDEnforce(customers[i]);
      auto &transform = entity.addComponent<Transform>();
      transform.x = SEEDS[i].x;
      transform.z = SEEDS[i].z;
      auto &customer = entity.addComponent<Customer>();
      customer.name = SEEDS[i].name;
      customer.table = SEEDS[i].table;
      entity.addComponent<Patience>().seconds = SEEDS[i].seconds;
      auto &order = entity.addComponent<Order>();
      order.drink = SEEDS[i].drink;
      order.count = SEEDS[i].count;
      order.ready = SEEDS[i].ready;
      entity.addComponent<AiState>().step = static_cast<int>(i);
      if (SEEDS[i].cached)
        entity.addComponent<PathCache>().nodes = 14;
    }

    inspector.enabled = true;
    using afterhours::inspector::field;
    using afterhours::inspector::field_computed;
    using afterhours::inspector::field_readonly;
    inspector.registry
        .component<Transform>("Transform",
                              field("x", &Transform::x),
                              field("z", &Transform::z))
        .component<Customer>(
            "Customer",
            field_readonly("name", &Customer::name),
            field("table", &Customer::table))
        .component<Patience>(
            "Patience",
            field("seconds", &Patience::seconds),
            field_readonly("total", &Patience::total),
            field_computed<Patience>(
                "pct",
                [](const Patience &p) {
                  return fmt::format(
                      "{}%", static_cast<int>(100.f * p.seconds / p.total));
                }),
            field_computed<Patience>(
                "mood", [](const Patience &p) {
                  return std::string(p.seconds <= 5.f    ? "leaving"
                                     : p.seconds <= 12.f ? "urgent"
                                                         : "calm");
                }))
        .component<Order>("Order",
                          field("drink", &Order::drink),
                          field("count", &Order::count),
                          field("ready", &Order::ready));
    pick(customers.front());
    inspector.watch(customers.front(), "Patience", "seconds");
    inspector.watch(customers.front(), "Order", "ready");
  }

  bool pick(afterhours::EntityID wanted) { // through the ray, every time
    using namespace inspector_lab;
    std::vector<std::pair<afterhours::EntityID, afterhours::Vec3>> candidates;
    afterhours::Vec3 at{};
    for (afterhours::EntityID id : customers) {
      const auto &transform =
          world.getEntityForIDEnforce(id).get<Transform>();
      candidates.push_back({id, {transform.x, 1.f, transform.z}});
      if (id == wanted)
        at = {transform.x, 1.f, transform.z};
    }
    const auto picked = afterhours::inspector::pick_nearest(
        candidates, {at.x, 1.2f, at.z + 6.f}, {0.f, 0.f, -1.f});
    if (!picked)
      return false;
    inspector.select(picked);
    panel.editing.reset();
    panel.error.clear();
    return true;
  }

  std::string selected_name() {
    if (!inspector.selected)
      return "nobody";
    return inspector
        .value_of(world, *inspector.selected, "Customer", "name")
        .value_or("nobody");
  }

  void draw_scene(RectangleType r, float s, const Theme &theme,
                  afterhours::Font font) {
    using namespace inspector_lab;
    afterhours::draw_rectangle_rounded_px(
        {r.x + 28 * s, r.y + 24 * s, r.width - 56 * s, 54 * s}, 10 * s,
        theme.secondary);
    afterhours::draw_text_ex(font, "THE SALTY FOX",
                             {r.x + 48 * s, r.y + 40 * s}, 20 * s, 1.f,
                             theme.font_muted);
    const std::array<afterhours::Color, 3> coats{theme.primary, theme.warning,
                                                  theme.success};
    for (size_t i = 0; i < customers.size(); ++i) {
      afterhours::Entity &entity = world.getEntityForIDEnforce(customers[i]);
      const auto &transform = entity.get<Transform>();
      const auto &customer = entity.get<Customer>();
      const auto &patience = entity.get<Patience>();
      const auto &order = entity.get<Order>();
      const Vector2Type at{r.x + (392.f + transform.x * 120.f) * s,
                           r.y + (216.f - transform.z * 86.f) * s};
      const bool selected = inspector.selected == customers[i];
      if (selected)
        afterhours::draw_ring(at.x, at.y, 66 * s, 70 * s, 48, theme.focus);
      afterhours::draw_circle_v(at, 58 * s, theme.raised_surface());
      afterhours::draw_circle_lines_v(at, 58 * s, theme.subtle_border());
      afterhours::draw_circle_v({at.x, at.y - 14 * s}, 27 * s,
                                afterhours::colors::ensure_contrast(
                                    coats[i], theme.raised_surface(), 2.f));
      afterhours::draw_text_centered(font, customer.name.substr(0, 1).c_str(),
                                     at.x, at.y - 27 * s, 24 * s, theme.font);
      afterhours::draw_text_centered(
          font,
          fmt::format("{}  -  {}", customer.name,
                      order.ready ? "ready" : order.drink)
              .c_str(),
          at.x, at.y + 24 * s, 17 * s,
          selected ? theme.font : theme.font_muted);
      const RectangleType bar{at.x - 52 * s, at.y + 70 * s, 104 * s, 9 * s};
      afterhours::draw_rectangle_rounded_px(bar, 4 * s, theme.secondary);
      const float fraction =
          std::clamp(patience.seconds / patience.total, 0.f, 1.f);
      afterhours::draw_rectangle_rounded_px(
          {bar.x, bar.y, bar.width * fraction, bar.height}, 4 * s,
          patience.seconds <= 12.f ? theme.warning : theme.success);
    }
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    context.show_initial_focus = false;
    context.grab_initial_focus = false; // panel Enter must not press a button
    if (!initialized)
      initialize();

    // Merge, don't overwrite: update can run without a render.
    const auto fresh = afterhours::inspector::poll_input();
    if (fresh.click)
      pending_input.click = fresh.click;
    pending_input.typed += fresh.typed;
    pending_input.backspace |= fresh.backspace;
    pending_input.enter |= fresh.enter;
    pending_input.escape |= fresh.escape;

    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{
            .bg_name = "inspector_bg",
            .centered_stage = true,
            .stage_width = 1144,
            .lab_defaults = true,
        });
    const float s = frame.s;
    const Theme theme = frame.theme;
    panel.theme = theme;
    panel.theme.background = theme.surface; // else it matches the page
    lab::header(frame, "Inspect a live entity",
                "Click Patience.seconds in the panel, change it, press "
                "Enter. The customer changes with it.",
                {.title_name = "inspector_title"});

    auto *fonts = afterhours::EntityHelper::get_singleton_cmp<FontManager>();
    const afterhours::Font font =
        fonts ? fonts->get_font("AtkinsonMock") : afterhours::Font{};
    div(context, mk(frame.root.ent(), 100),
        frame.layout(0, 140, 784, 384)
            .with_custom_background(theme.surface)
            .with_corner_radius(12 * s)
            .with_ignore_pointer_events()
            .with_debug_name("inspector_scene")
            .with_on_draw_fg([this, s, theme, font](RectangleType r) {
              draw_scene(r, s, theme, font);
            }));
    div(context, mk(frame.root.ent(), 101),
        frame.layout(808, 140, 336, 552)
            .with_ignore_pointer_events()
            .with_debug_name("inspector_panel_host")
            .with_on_draw_fg([this, font](RectangleType r) {
              panel.rect = r;
              if (panel.draw(inspector, world, font, pending_input)) {
                ++edits;
                last_action = "panel edit";
              }
              pending_input = {};
            }));

    lab::section(frame, {0, 540, 784, 152}, "",
                 {.name = "inspector_readouts"});
    if (frame.button("Pick next customer", 20, 558, 210,
                     {.name = "inspector_pick", .height = 40})) {
      const auto it = std::find(customers.begin(), customers.end(),
                                inspector.selected.value_or(-1));
      const size_t next =
          it == customers.end()
              ? 0
              : (static_cast<size_t>(it - customers.begin()) + 1) %
                    customers.size();
      if (pick(customers[next]))
        last_action = "picked by ray";
    }
    if (frame.button("Undo", 246, 558, 110,
                     {.name = "inspector_undo", .height = 40})) {
      if (inspector.undo(world))
        last_action = "undid the last edit";
    }
    if (frame.button("Redo", 372, 558, 110,
                     {.name = "inspector_redo", .height = 40})) {
      if (inspector.redo(world))
        last_action = "redid the edit";
    }

    const auto tree = inspector.tree(world);
    const auto value = [&](const char *component, const char *field) {
      return inspector.selected
                 ? inspector
                       .value_of(world, *inspector.selected, component, field)
                       .value_or("-")
                 : std::string("-");
    };
    const std::array<std::pair<std::string, std::string>, 3> rows{{
        {"Selected",
         fmt::format("{}  -  {} rows, {} undescribed", selected_name(),
                     tree.rows.size(), tree.unregistered_components)},
        {"Patience", fmt::format("{}s ({}, {})", value("Patience", "seconds"),
                                 value("Patience", "pct"),
                                 value("Patience", "mood"))},
        {"Order", fmt::format("{} x {}, ready {}", value("Order", "count"),
                              value("Order", "drink"),
                              value("Order", "ready"))},
    }};
    lab::readouts(frame, 20, 614, 390, rows,
                  {.row_h = 25, .label_w = 100, .name_prefix = "inspector_a"});
    const std::array<std::pair<std::string, std::string>, 3> state{{
        {"Editing",
         panel.editing
             ? fmt::format("{} = {}", panel.editing->second, panel.buffer)
             : std::string("nothing")},
        {"Edits landed", std::to_string(edits)},
        {"Last action", last_action},
    }};
    lab::readouts(frame, 500, 614, 262, state,
                  {.row_h = 25, .label_w = 96, .name_prefix = "inspector_b"});
  }
};

REGISTER_EXAMPLE_SCREEN(inspector_lab, "System Demos",
                        "a live entity inspector over real customers, with "
                        "undoable panel edits",
                        InspectorLab)
