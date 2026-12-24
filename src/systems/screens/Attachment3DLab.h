#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/drawing_helpers_3d.h>
#include <afterhours/src/plugins/attachment.h>
#include <algorithm>
#include <array>
#include <cmath>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// A figure holding a drink by a named socket, and a rope that is just
// nesting: each segment hangs off the one before it. Turning the figure
// moves everything attached to it because the relation is the only place
// the pose lives, and dropping the drink writes its world pose and swing
// back before the relation goes.
struct Attachment3DLab : ScreenSystem<UIContext<InputAction>> {
  struct Drink : afterhours::BaseComponent {};
  struct Crate : afterhours::BaseComponent {};

  afterhours::EntityCollection ec;
  afterhours::Entity *player = nullptr;
  afterhours::Entity *drink = nullptr;
  afterhours::Entity *hat = nullptr;
  afterhours::Entity *crate = nullptr;
  std::array<afterhours::Entity *, 3> rope{{nullptr, nullptr, nullptr}};
  bool occupied_refused = false;
  bool unknown_refused = false;
  bool cycle_refused = false;
  float yaw_t = 2.f / 3.f;

  static afterhours::Quat yaw_quat(float deg) {
    return afterhours::quaternion_from_axis_angle({0.f, 1.f, 0.f},
                                                  deg * DEG2RAD);
  }
  static afterhours::Pose3D pose(afterhours::Vec3 at, float yaw = 0.f) {
    return {at, yaw_quat(yaw), {1.f, 1.f, 1.f}};
  }
  static afterhours::Camera3D camera() {
    afterhours::Camera3D cam{};
    cam.position = {2.f, 3.4f, 8.5f};
    cam.target = {0.2f, 1.0f, 0.f};
    cam.up = {0.f, 1.f, 0.f};
    cam.fovy = 40.f;
    cam.projection = afterhours::camera::PERSPECTIVE;
    return cam;
  }

  void ensure_scene() {
    if (player)
      return;
    player = &ec.createEntity();
    drink = &ec.createEntity();
    hat = &ec.createEntity();
    crate = &ec.createEntity();
    for (auto *&segment : rope)
      segment = &ec.createEntity();
    afterhours::Entity &second = ec.createEntity();
    ec.merge_entity_arrays();

    player->addComponent<afterhours::HasPose3D>(pose({-1.7f, 0.f, 0.2f}, 35.f));
    player->addComponent<afterhours::HasVelocity3D>();
    player->get<afterhours::HasVelocity3D>().linear = {1.f, 0.f, 0.f};
    player->get<afterhours::HasVelocity3D>().angular = {0.f, 2.f, 0.f};
    auto &sockets = player->addComponent<afterhours::HasSockets>();
    sockets.sockets["hand"] = pose({0.9f, 1.15f, 0.15f});
    sockets.sockets["head"] = pose({0.f, 1.92f, 0.f});
    drink->addComponent<Drink>();
    crate->addComponent<Crate>();
    crate->addComponent<afterhours::HasPose3D>(pose({3.0f, 0.45f, 0.4f}, -25.f));

    (void)afterhours::attachment::attach_to_socket(ec, *drink, *player, "hand");
    (void)afterhours::attachment::attach_to_socket(ec, *hat, *player, "head");
    // Probes run once, while the hand is certainly full. Running the
    // occupied probe every frame would attach the second drink the moment
    // somebody drops the first one.
    occupied_refused =
        !afterhours::attachment::attach_to_socket(ec, second, *player, "hand");
    unknown_refused =
        !afterhours::attachment::attach_to_socket(ec, second, *player, "elbow");
    (void)afterhours::attachment::attach_3d(ec, *rope[0], *crate,
                                             pose({-0.85f, 0.3f, 0.f}));
    (void)afterhours::attachment::attach_3d(ec, *rope[1], *rope[0],
                                             pose({-0.75f, 0.02f, 0.12f}));
    (void)afterhours::attachment::attach_3d(ec, *rope[2], *rope[1],
                                             pose({-0.75f, -0.3f, 0.f}));
    cycle_refused = !afterhours::attachment::attach_3d(ec, *crate, *rope[2]);
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    ensure_scene();
    namespace attachment = afterhours::attachment;
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{.bg_name = "at_bg", .lab_defaults = true});
    const float s = frame.s;
    lab::header(frame, "Attachment 3D",
                "Sockets hold the drink and the hat, nesting holds the "
                "rope, and one relation answers every pose.",
                {.title_name = "at_title", .x = 48, .w = 1184});
    lab::section(frame, {48, 546, 430, 150}, "Turn and drop",
                 {.name = "at_control_panel"});
    lab::section(frame, {494, 546, 360, 150}, "The relation",
                 {.name = "at_relation_panel"});
    lab::section(frame, {870, 546, 362, 150}, "Refusals",
                 {.name = "at_refusal_panel"});

    slider(context, mk(frame.root.ent()), yaw_t,
           frame.layout(200, 592, 254, 28)
               .with_corner_radius(8 * s)
               .with_debug_name("at_yaw"));
    static constexpr std::array<float, 4> YAWS{{-60.f, 0.f, 35.f, 90.f}};
    const int yaw_i =
        std::clamp(static_cast<int>(std::lround(yaw_t * 3.f)), 0, 3);
    yaw_t = static_cast<float>(yaw_i) / 3.f;
    const float yaw = YAWS[static_cast<size_t>(yaw_i)];
    player->get<afterhours::HasPose3D>().pose.rotation = yaw_quat(yaw);

    const bool attached = attachment::is_attached(*drink);
    if (frame.button(attached ? "Drop the drink" : "Pick it up again", 68, 640,
                     200, {.name = "at_drop", .primary = true})) {
      if (attached)
        (void)attachment::detach_inheriting(ec, *drink);
      else
        (void)attachment::attach_to_socket(ec, *drink, *player, "hand");
    }

    const auto player_pose = *attachment::world_pose_3d(ec, *player);
    const auto drink_pose = *attachment::world_pose_3d(ec, *drink);
    const auto hat_pose = *attachment::world_pose_3d(ec, *hat);
    const auto crate_pose = *attachment::world_pose_3d(ec, *crate);
    const std::array<afterhours::Pose3D, 3> rope_poses{{
        *attachment::world_pose_3d(ec, *rope[0]),
        *attachment::world_pose_3d(ec, *rope[1]),
        *attachment::world_pose_3d(ec, *rope[2]),
    }};
    const auto socket_pose = attachment::compose(
        player_pose, player->get<afterhours::HasSockets>().sockets["hand"]);
    const bool drink_attached = attachment::is_attached(*drink);
    afterhours::Camera3D cam = camera();

    div(context, mk(frame.root.ent()),
        frame.layout(48, 138, 1184, 392)
            .with_custom_background(frame.theme.surface)
            .with_corner_radius(12 * s)
            .with_ignore_pointer_events()
            .with_debug_name("at_viewport")
            .with_on_draw_fg([cam, player_pose, drink_pose, hat_pose,
                              crate_pose, rope_poses, socket_pose](
                                 RectangleType r) mutable {
              afterhours::ScopedScissor clip(
                  static_cast<int>(r.x), static_cast<int>(r.y),
                  static_cast<int>(r.width), static_cast<int>(r.height));
              // Pose3D has no matrix of its own, so the body and crate go
              // through math3d's TRS. Axis-aligned cubes would hide the
              // turn this lab exists to show.
              const auto box = [](afterhours::Pose3D at,
                                  afterhours::Vec3 size,
                                  afterhours::Color color) {
                afterhours::draw_mesh(
                    afterhours::unit_cube_mesh(),
                    afterhours::to_mat4({at.position, at.rotation, size}),
                    color);
              };
              const auto local = [](const afterhours::Pose3D &parent,
                                    afterhours::Vec3 at) {
                return afterhours::attachment::compose(
                    parent, {at, {0.f, 0.f, 0.f, 1.f}, {1.f, 1.f, 1.f}});
              };
              afterhours::ScopedMode3D scope(cam);
              afterhours::draw_grid(14, 1.f);
              box(local(player_pose, {0.f, 0.82f, 0.f}), {0.42f, 0.92f, 0.62f},
                  {70, 130, 220, 255});
              box(local(player_pose, {0.22f, 0.95f, 0.f}), {0.06f, 0.5f, 0.4f},
                  {240, 220, 190, 255});
              afterhours::draw_sphere(local(player_pose, {0.f, 1.66f, 0.f}).position,
                                      0.26f, {240, 205, 170, 255});
              for (float side : {-0.16f, 0.16f})
                afterhours::draw_cylinder_ex(
                    local(player_pose, {0.f, 0.42f, side}).position,
                    local(player_pose, {0.08f, 0.02f, side * 1.6f}).position,
                    0.09f, 0.07f, 10, {45, 55, 85, 255});
              // The arm reaches for the socket whether or not the drink
              // is still in it.
              afterhours::draw_cylinder_ex(
                  local(player_pose, {0.1f, 1.18f, 0.28f}).position,
                  socket_pose.position, 0.07f, 0.06f, 10, {240, 205, 170, 255});
              afterhours::draw_cylinder_ex(
                  local(player_pose, {0.1f, 1.18f, -0.28f}).position,
                  local(player_pose, {-0.15f, 0.72f, -0.48f}).position, 0.07f,
                  0.06f, 10, {240, 205, 170, 255});
              afterhours::draw_sphere(socket_pose.position, 0.09f,
                                      {255, 220, 130, 255});
              // Hat and drink sit exactly where their sockets put them.
              afterhours::draw_cylinder_ex(
                  {hat_pose.position.x, hat_pose.position.y - 0.03f,
                   hat_pose.position.z},
                  {hat_pose.position.x, hat_pose.position.y + 0.03f,
                   hat_pose.position.z},
                  0.38f, 0.38f, 18, {235, 170, 70, 255});
              afterhours::draw_cylinder_ex(
                  hat_pose.position,
                  {hat_pose.position.x, hat_pose.position.y + 0.24f,
                   hat_pose.position.z},
                  0.24f, 0.2f, 18, {210, 140, 55, 255});
              afterhours::draw_cylinder_ex(
                  {drink_pose.position.x, drink_pose.position.y - 0.05f,
                   drink_pose.position.z},
                  {drink_pose.position.x, drink_pose.position.y + 0.38f,
                   drink_pose.position.z},
                  0.11f, 0.14f, 14, {235, 85, 75, 255});
              afterhours::draw_cylinder_ex(
                  local(drink_pose, {0.f, 0.3f, 0.f}).position,
                  local(drink_pose, {0.18f, 0.62f, 0.f}).position, 0.025f,
                  0.025f, 6, {250, 240, 220, 255});

              box(crate_pose, {0.98f, 0.9f, 0.98f}, {180, 130, 80, 255});
              box(local(crate_pose, {0.f, 0.48f, 0.f}), {1.04f, 0.1f, 1.04f},
                  {145, 100, 60, 255});
              box(local(crate_pose, {0.f, 0.f, 0.5f}), {0.14f, 0.92f, 0.05f},
                  {120, 82, 48, 255});
              afterhours::Vec3 previous = crate_pose.position;
              for (const auto &segment : rope_poses) {
                afterhours::draw_cylinder_ex(previous, segment.position, 0.035f,
                                             0.035f, 8, {230, 220, 190, 255});
                afterhours::draw_sphere(segment.position, 0.1f,
                                        {230, 220, 190, 255});
                previous = segment.position;
              }
            }));

    const auto label = [&](const std::string &text, afterhours::Vec3 at,
                           float dx, float dy, const std::string &name) {
      const auto p = afterhours::get_world_to_screen(
          at, cam, static_cast<int>(context.screen_width),
          static_cast<int>(context.screen_height));
      frame.text(text, p.x / s - 110 + dx, p.y / s + dy, 220, 24, 16,
                 {.name = name,
                  .muted = true,
                  .alignment = TextAlignment::Center});
    };
    label(drink_attached ? "drink in the hand socket"
                         : "dropped, keeping its swing",
          drink_pose.position, 150, -12, "at_label_drink");
    label("hat in the head socket", hat_pose.position, 0, -56, "at_label_hat");
    label("crate, then three rope segments", crate_pose.position, -60, -128,
          "at_label_rope");

    frame.text(fmt::format("Yaw · {:.0f}°", yaw), 68, 594, 130, 24, 17,
               {.name = "at_yaw_value"});
    frame.text("Dropping writes pose and velocity first, so there's no "
               "frame at the origin.",
               284, 634, 180, 52, 15, {.muted = true});

    const auto held = attachment::held_by<Drink>(ec, player->id);
    const auto velocity = attachment::world_velocity(ec, *drink);
    const std::array<std::pair<std::string, std::string>, 3> relation_rows{{
        {"held_by<Drink>", held && *held == drink->id ? "the drink" : "nothing"},
        {"Drink in world",
         fmt::format("{:.2f}, {:.2f}, {:.2f}", drink_pose.position.x,
                     drink_pose.position.y, drink_pose.position.z)},
        {"world_velocity",
         fmt::format("{:.2f}, {:.2f}, {:.2f} a second", velocity.linear.x,
                     velocity.linear.y, velocity.linear.z)},
    }};
    lab::readouts(frame, 514, 590, 320, relation_rows,
                  {.name_prefix = "at_relation_row", .label_w = 132});
    const std::array<std::pair<std::string, std::string>, 3> refusal_rows{{
        {"Second drink, same hand", occupied_refused ? "refused" : "accepted"},
        {"Socket called elbow", unknown_refused ? "refused" : "accepted"},
        {"Crate onto its own rope", cycle_refused ? "refused" : "accepted"},
    }};
    lab::readouts(frame, 890, 590, 322, refusal_rows,
                  {.name_prefix = "at_refusal_row", .label_w = 205});
  }
};

REGISTER_EXAMPLE_SCREEN(attachment_3d_lab, "System Demos",
                        "3D sockets, a nested rope, and dropping with swing",
                        Attachment3DLab)
