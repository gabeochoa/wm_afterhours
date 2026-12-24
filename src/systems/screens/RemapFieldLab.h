#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/plugins/settings_store.h>
#include <afterhours/src/plugins/ui/remap_field.h>
#include <fmt/format.h>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// Controls a player can change, in a file a newer build can still read.
// The rows are imm::remap_field over one key_remap::Capture, posed in its
// conflict state because that's the moment the screen exists for. The
// document on the right starts as a commented v1 file under output/, so
// every readout comes from settings_store parsing something real, and
// saving proves the comment and a future build's key both survive.
struct RemapFieldLab : ScreenSystem<UIContext<InputAction>> {
  enum Action { Jump = 1, Pause, Grab, Serve, Rush };

  struct Data {
    float master = 0.8f;
    bool vsync = false;
    int players = 4;
    std::string bar = "Fox";
  };

  bool initialized = false;
  afterhours::key_remap::Mapping mapping;
  afterhours::key_remap::Capture capture;
  int accepted = 0;
  std::string last_accepted = "none yet";

  Data data;
  std::optional<afterhours::settings_store::Store<Data>> store;
  afterhours::settings_store::Result loaded;
  std::string missing = "-";
  std::string too_new = "-";
  std::string corrupt = "-";
  std::string saved = "not saved yet";
  std::string reloaded = "-";
  std::string restored_jump = "-";

  static const std::map<int, std::string> &display_names() {
    static const std::map<int, std::string> names{
        {Jump, "Jump"},   {Pause, "Pause"}, {Grab, "Grab"},
        {Serve, "Serve"}, {Rush, "Rush"}};
    return names;
  }
  static const std::map<int, std::string> &document_names() {
    static const std::map<int, std::string> names{
        {Jump, "jump"},   {Pause, "pause"}, {Grab, "grab"},
        {Serve, "serve"}, {Rush, "rush"}};
    return names;
  }

  static afterhours::key_remap::Mapping default_mapping() {
    using KeyChord = afterhours::input::KeyChord;
    return {
        {Jump,
         {KeyChord{afterhours::keys::SPACE},
          raylib::GAMEPAD_BUTTON_RIGHT_FACE_DOWN}},
        {Pause, {KeyChord{afterhours::keys::P}}},
        {Grab,
         {KeyChord{afterhours::keys::E},
          raylib::GAMEPAD_BUTTON_RIGHT_FACE_RIGHT}},
        {Serve, {KeyChord{afterhours::keys::F}}},
        {Rush, {KeyChord{afterhours::keys::SPACE, KeyChord::MOD_CTRL}}},
    };
  }

  static afterhours::settings_store::Store<Data> make_store() {
    afterhours::settings_store::Store<Data> result(
        3, afterhours::settings_fields<Data>(
               afterhours::setting_field("master", &Data::master),
               afterhours::setting_field("vsync", &Data::vsync),
               afterhours::setting_field("players", &Data::players),
               afterhours::setting_field("bar", &Data::bar)));
    result.migration(1, [](json &j) {
      j["vsync"] = true;
      return true;
    });
    result.migration(2, [](json &j) {
      if (j.contains("volume"))
        j["master"] = j.at("volume");
      return true;
    });
    return result;
  }

  static std::filesystem::path folder() {
    return std::filesystem::path("output") / "pharm-ui-remap";
  }
  static void write_file(const std::filesystem::path &path,
                         const std::string &text) {
    std::ofstream(path) << text;
  }
  static std::string read_file(const std::filesystem::path &path) {
    std::ifstream in(path);
    return {std::istreambuf_iterator<char>(in),
            std::istreambuf_iterator<char>()};
  }
  static std::string status_name(afterhours::settings_store::Status status) {
    using afterhours::settings_store::Status;
    switch (status) {
    case Status::Missing:
      return "Missing";
    case Status::Ok:
      return "Ok";
    case Status::Migrated:
      return "Migrated";
    case Status::Corrupt:
      return "Corrupt";
    case Status::TooNew:
      return "TooNew";
    }
    return "?";
  }

  void initialize() {
    initialized = true;
    mapping = default_mapping();
    capture.begin(Jump);
    capture.feed(afterhours::input::KeyChord{afterhours::keys::P}, mapping);

    std::error_code ignored;
    std::filesystem::create_directories(folder(), ignored);
    write_file(folder() / "settings.json",
               "{\n  // my bar\n  \"volume\": 0.25,\n  \"bar\": "
               "\"Salty\",\n  \"future_option\": {\"x\": 1}\n}\n");
    store = make_store();
    loaded = store->load(folder() / "settings.json", data);

    // The refusals, each against a copy whose good value would be easy
    // to lose. A type error beside master must not half-apply master.
    Data probe;
    probe.master = 0.9f;
    std::filesystem::remove(folder() / "absent.json", ignored);
    missing = fmt::format("{} (master {:.2f})",
                          status_name(make_store()
                                          .load(folder() / "absent.json",
                                                probe)
                                          .status),
                          probe.master);
    write_file(folder() / "newer.json",
               R"({"_version": 9, "master": 0.1})");
    too_new = fmt::format("{} (master {:.2f})",
                          status_name(make_store()
                                          .load(folder() / "newer.json", probe)
                                          .status),
                          probe.master);
    write_file(folder() / "broken.json",
               R"({"_version": 3, "master": 0.1, "players": "many"})");
    corrupt = fmt::format("{} (master {:.2f})",
                          status_name(make_store()
                                          .load(folder() / "broken.json",
                                                probe)
                                          .status),
                          probe.master);
  }

  void save_and_reload() {
    if (!store)
      return;
    store->document()["bindings"] = afterhours::settings_store::bindings_to_json(
        mapping, document_names());
    if (!store->save(folder() / "settings.json", data)) {
      saved = "save failed";
      return;
    }
    const std::string text = read_file(folder() / "settings.json");
    saved = fmt::format("comment {}, future key {}",
                        text.find("// my bar") != std::string::npos ? "kept"
                                                                    : "lost",
                        text.find("future_option") != std::string::npos
                            ? "kept"
                            : "lost");
    Data again;
    auto fresh = make_store();
    const auto result = fresh.load(folder() / "settings.json", again);
    reloaded = fmt::format("{} v{}, master {:.2f}, {}",
                           status_name(result.status), result.found_version,
                           again.master, again.bar);
    auto restored = default_mapping();
    if (fresh.document().contains("bindings") &&
        afterhours::settings_store::bindings_from_json(
            fresh.document().at("bindings"), restored, document_names()))
      restored_jump = afterhours::key_remap::binding_labels(restored, Jump);
  }

  std::string capture_text() const {
    using afterhours::key_remap::State;
    switch (capture.state()) {
    case State::Idle:
      return "Idle";
    case State::Listening:
      return fmt::format("Listening for {}",
                         display_names().at(capture.action()));
    case State::Conflict:
      return fmt::format("Conflict: {} wants {}",
                         display_names().at(capture.action()),
                         capture.pending()
                             ? afterhours::input_prompts::format_binding(
                                   *capture.pending())
                             : std::string("-"));
    case State::Accepted:
      return "Accepted";
    case State::Cancelled:
      return "Cancelled";
    }
    return "?";
  }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    context.show_initial_focus = false;
    context.grab_initial_focus = true;
    if (!initialized)
      initialize();
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{
            .bg_name = "remap_field_bg",
            .centered_stage = true,
            .stage_width = 1144,
            .lab_defaults = true,
        });
    lab::header(frame, "Remap a key, keep the file",
                "Jump wants P and Pause owns it. Take it, then give Pause "
                "a key of its own.",
                {.title_name = "remap_field_title"});

    auto panel = frame.panel(0, 140, 680, 552, "remap_panel");
    frame.text(panel.ent(), "Controls", 24, 16, 632, 32, 25,
               {.name = "remap_panel_title"});
    // Each row gets a named wrapper. remap_field names every button it
    // makes "remap_field_button", so the wrapper is what lets a script
    // say which row it means.
    const std::array<int, 5> actions{Jump, Pause, Grab, Serve, Rush};
    for (size_t i = 0; i < actions.size(); ++i) {
      const int action = actions[i];
      auto row = div(
          context, mk(panel.ent(), 20 + static_cast<int>(i)),
          frame.layout(24, 68 + static_cast<float>(i) * 62, 632, 48)
              .with_debug_name(fmt::format("remap_row_{}",
                                           document_names().at(action))));
      if (remap_field(context, mk(row.ent(), 0), display_names().at(action),
                      action, mapping, capture,
                      [](int a) { return display_names().at(a); })) {
        ++accepted;
        last_accepted = fmt::format(
            "{} is {}", display_names().at(action),
            afterhours::key_remap::binding_labels(mapping, action));
      }
    }
    const std::array<std::pair<std::string, std::string>, 4> capture_rows{{
        {"Capture", capture_text()},
        {"Conflicts",
         capture.conflicts().empty()
             ? std::string("none")
             : display_names().at(capture.conflicts().front())},
        {"Accepted", std::to_string(accepted)},
        {"Last accepted", last_accepted},
    }};
    lab::readouts(frame, 24, 538, 632, capture_rows,
                  {.row_h = 26, .label_w = 140, .name_prefix = "remap_capture"});
    frame.text("A keyboard capture replaces keyboard bindings only, so "
               "taking P doesn't cost Jump its pad button. Escape cancels "
               "a listening row.",
               24, 650, 632, 36, 16,
               {.name = "remap_note", .muted = true});

    lab::section(frame, {704, 140, 440, 552}, "settings_store",
                 {.name = "settings_store_panel"});
    frame.text("A commented v1 file in output/pharm-ui-remap/, read by a "
               "v3 store.",
               724, 190, 400, 44, 16,
               {.name = "settings_store_note", .muted = true});
    const std::array<std::pair<std::string, std::string>, 8> rows{{
        {"Load", fmt::format("{} from v{} to v{}", status_name(loaded.status),
                             loaded.found_version,
                             store ? store->version() : 0)},
        {"Master", fmt::format("{:.2f} (was volume)", data.master)},
        {"VSync", data.vsync ? "true (migration 1)" : "false"},
        {"Players", fmt::format("{} (default stood)", data.players)},
        {"Bar", data.bar},
        {"Missing", missing},
        {"Newer", too_new},
        {"Broken", corrupt},
    }};
    lab::readouts(frame, 724, 242, 400, rows,
                  {.row_h = 26, .label_w = 128, .name_prefix = "store_row"});
    if (frame.button("Save bindings and reload", 724, 466, 280,
                     {.name = "store_save", .primary = true, .height = 42}))
      save_and_reload();
    const std::array<std::pair<std::string, std::string>, 3> saved_rows{{
        {"Saved", saved},
        {"Reloaded", reloaded},
        {"Jump restored", restored_jump},
    }};
    lab::readouts(frame, 724, 528, 400, saved_rows,
                  {.row_h = 27, .label_w = 128, .name_prefix = "store_saved"});
    frame.text("Bindings persist by action name through the existing "
               "codec, in the same document as the settings.",
               724, 616, 400, 44, 16,
               {.name = "store_note", .muted = true});
  }
};

REGISTER_EXAMPLE_SCREEN(remap_field_lab, "System Demos",
                        "key remapping with a named conflict, over a "
                        "versioned settings document",
                        RemapFieldLab)
