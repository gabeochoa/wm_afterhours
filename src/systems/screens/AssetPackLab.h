#pragma once

#include "../../plugins/screen_kit/lab_chrome.h"
#include <afterhours/src/drawing_helpers.h>
#include <afterhours/src/plugins/asset_pack_decode.h>
#include <cmath>

using namespace afterhours::ui;
using namespace afterhours::ui::imm;

// asset_pack_decode over a pack this screen builds for real: WM's own town
// PNG and Black Ops One face, plus a WAV it synthesizes because no sound
// ships in resources. Everything decodes in update, since textures have
// no business being created inside the batched UI draw, and the pack also
// carries the bad entries the status rows report on. The button swaps in
// the same three assets under keys with no extension, which is where the
// bytes have to name the format.
struct AssetPackLab : ScreenSystem<UIContext<InputAction>> {
  struct Loaded {
    afterhours::OwnedTexture texture;
    afterhours::Font font{};
    bool font_ok = false;
    std::vector<float> samples;
    std::string texture_key, font_key, wave_key;
    afterhours::AssetDecodeStatus texture_status{}, font_status{},
        wave_status{}, sound_status{};
    size_t texture_bytes = 0, font_bytes = 0, wave_bytes = 0;
    unsigned int frames = 0, rate = 0;
    float peak = 0.f;
    float measured = 0.f;
  };

  Loaded named;
  Loaded extensionless_set;
  std::vector<std::pair<std::string, afterhours::AssetDecodeStatus>> failures;
  size_t pack_entries = 0;
  size_t pack_bytes = 0;
  bool extensionless = false;
  bool ready = false;
  std::string error;

  ~AssetPackLab() override {
    for (Loaded *set : {&named, &extensionless_set})
      if (set->font_ok)
        afterhours::unload_font(set->font);
  }

  static const char *status_name(afterhours::AssetDecodeStatus status) {
    switch (status) {
    case afterhours::AssetDecodeStatus::Ok:
      return "Ok";
    case afterhours::AssetDecodeStatus::Missing:
      return "Missing";
    case afterhours::AssetDecodeStatus::Corrupt:
      return "Corrupt";
    case afterhours::AssetDecodeStatus::Unsupported:
      return "Unsupported";
    }
    return "";
  }

  static std::vector<uint8_t> read_bytes(const std::filesystem::path &path) {
    std::ifstream in(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), {}};
  }

  // 16-bit PCM mono, a decaying 220 Hz tone. Resources ships no sound, and
  // a generated envelope is easier to check in a waveform anyway.
  static std::vector<uint8_t> wav_bytes(int frame_count, int rate) {
    std::vector<uint8_t> out;
    const auto tag = [&](const char *text) {
      out.insert(out.end(), text, text + 4);
    };
    const auto u32 = [&](uint32_t value) {
      for (int i = 0; i < 4; ++i)
        out.push_back(static_cast<uint8_t>(value >> (i * 8)));
    };
    const auto u16 = [&](uint16_t value) {
      out.push_back(static_cast<uint8_t>(value));
      out.push_back(static_cast<uint8_t>(value >> 8));
    };
    tag("RIFF");
    u32(static_cast<uint32_t>(36 + frame_count * 2));
    tag("WAVE");
    tag("fmt ");
    u32(16);
    u16(1);
    u16(1);
    u32(static_cast<uint32_t>(rate));
    u32(static_cast<uint32_t>(rate * 2));
    u16(2);
    u16(16);
    tag("data");
    u32(static_cast<uint32_t>(frame_count * 2));
    for (int i = 0; i < frame_count; ++i) {
      const float t = static_cast<float>(i) / static_cast<float>(rate);
      const float envelope =
          1.f - static_cast<float>(i) / static_cast<float>(frame_count);
      const auto sample = static_cast<int16_t>(
          std::sin(2.f * 3.14159265f * 220.f * t) * envelope * 26000.f);
      u16(static_cast<uint16_t>(sample));
    }
    return out;
  }

  static void decode_set(const afterhours::AssetPack &pack, Loaded &out,
                         const std::string &texture_key,
                         const std::string &font_key,
                         const std::string &wave_key) {
    out.texture_key = texture_key;
    out.font_key = font_key;
    out.wave_key = wave_key;
    out.texture_bytes = pack.read(texture_key).value_or(std::vector<uint8_t>{}).size();
    out.font_bytes = pack.read(font_key).value_or(std::vector<uint8_t>{}).size();
    out.wave_bytes = pack.read(wave_key).value_or(std::vector<uint8_t>{}).size();

    auto texture = afterhours::load_texture_from_pack(pack, texture_key);
    out.texture_status = texture.status;
    if (texture.ok())
      out.texture = std::move(*texture.asset);
    auto font = afterhours::load_font_from_pack(pack, font_key, 64);
    out.font_status = font.status;
    if (font.ok()) {
      out.font = *font.asset;
      out.font_ok = true;
      out.measured = afterhours::measure_text(out.font, "PACKED", 54, 1).x;
    }
    auto wave = afterhours::load_wave_from_pack(pack, wave_key);
    out.wave_status = wave.status;
    if (wave.ok()) {
      out.frames = wave.asset->frameCount;
      out.rate = wave.asset->sampleRate;
      if (wave.asset->data && wave.asset->sampleSize == 16) {
        const auto *data = static_cast<const int16_t *>(wave.asset->data);
        for (unsigned int i = 0; i < out.frames; ++i) {
          const float sample = static_cast<float>(data[i]) / 32768.f;
          out.samples.push_back(sample);
          out.peak = std::max(out.peak, std::fabs(sample));
        }
      }
      afterhours::UnloadWave(*wave.asset);
    }
    auto sound = afterhours::load_sound_from_pack(pack, wave_key);
    out.sound_status = sound.status;
    if (sound.ok())
      afterhours::UnloadSound(*sound.asset);
  }

  void ensure_ready() {
    if (ready)
      return;
    ready = true;
    const auto png = read_bytes(afterhours::files::get_resource_path(
        "images", "parcel_corps_settings/town.png"));
    const auto face = read_bytes(afterhours::files::get_resource_path(
        "fonts", "BlackOpsOne-Regular.ttf"));
    if (png.empty() || face.empty()) {
      error = "WM's town PNG or packed face wasn't found in resources.";
      return;
    }
    const auto tone = wav_bytes(8820, 44100);
    auto truncated_png = png;
    truncated_png.resize(40);
    auto truncated_font = face;
    truncated_font.resize(64);
    auto truncated_wav = tone;
    truncated_wav.resize(30);

    // A directory of our own, claimed exclusively, so a second WM process
    // looking at this screen can't pull the pack out from under us.
    std::filesystem::path dir;
    std::error_code ec;
    for (int i = 0; i < 64 && dir.empty(); ++i) {
      auto candidate = std::filesystem::temp_directory_path(ec) /
                       fmt::format("wm_asset_pack_lab_{}", i);
      if (std::filesystem::create_directory(candidate, ec))
        dir = candidate;
    }
    if (dir.empty()) {
      error = "No temp directory was available for the pack.";
      return;
    }
    const auto path = dir / "game.apak";
    const bool written = afterhours::AssetPack::write(
        path.string(), {{"art/town.png", png},
                        {"art/no-extension", png},
                        {"fonts/face.ttf", face},
                        {"fonts/no-extension", face},
                        {"sfx/thud.wav", tone},
                        {"sfx/no-extension", tone},
                        {"art/truncated.png", truncated_png},
                        {"fonts/truncated.ttf", truncated_font},
                        {"sfx/truncated.wav", truncated_wav},
                        {"empty", {}}});
    afterhours::AssetPack pack;
    if (!written || !pack.open(path.string())) {
      error = "The temp pack didn't write and reopen cleanly.";
      std::filesystem::remove_all(dir, ec);
      return;
    }
    pack_entries = pack.size();
    pack_bytes = static_cast<size_t>(std::filesystem::file_size(path, ec));
    decode_set(pack, named, "art/town.png", "fonts/face.ttf", "sfx/thud.wav");
    decode_set(pack, extensionless_set, "art/no-extension",
               "fonts/no-extension", "sfx/no-extension");
    failures = {
        {"art/missing.png",
         afterhours::load_texture_from_pack(pack, "art/missing.png").status},
        {"art/truncated.png",
         afterhours::load_texture_from_pack(pack, "art/truncated.png")
             .status},
        {"fonts/truncated.ttf",
         afterhours::load_font_from_pack(pack, "fonts/truncated.ttf").status},
        {"sfx/truncated.wav",
         afterhours::load_wave_from_pack(pack, "sfx/truncated.wav").status},
        {"empty", afterhours::load_image_from_pack(pack, "empty").status}};
    pack.close();
    // The assets outlive the pack, which is rather the point of decoding
    // them, so the temp file doesn't need to stick around.
    std::filesystem::remove_all(dir, ec);
  }

  Loaded &current() { return extensionless ? extensionless_set : named; }

  void for_each_with(afterhours::Entity &entity,
                     UIContext<InputAction> &context, float) override {
    auto frame = begin_screen(
        context, entity, theme_presets::neon_dark(),
        ScreenOptions{.bg_name = "asset_pack_bg",
                      .centered_stage = true,
                      .stage_width = 1144,
                      .lab_defaults = true});
    const float s = frame.s;
    ensure_ready();
    const auto action = lab::header(
        frame, "Asset pack",
        "A texture, a font and a sound, decoded straight out of pack "
        "bytes.",
        {.title_name = "asset_pack_title", .action_w = 250, .action_h = 42});
    if (frame.button(extensionless ? "Use named keys" : "Extensionless keys",
                     action.x, action.y, action.w,
                     {.name = "asset_pack_keys", .height = action.h}))
      extensionless = !extensionless;
    if (!error.empty()) {
      frame.text(error, 0, 180, 1144, 30, 20, {.name = "asset_pack_error"});
      return;
    }
    Loaded &set = current();

    lab::section(frame, {0, 140, 680, 430}, "Texture",
                 {.name = "asset_texture_panel"});
    frame.text(fmt::format("{} · {} · {}x{} · {} bytes", set.texture_key,
                           status_name(set.texture_status),
                           set.texture.width(), set.texture.height(),
                           set.texture_bytes),
               180, 159, 476, 24, 16,
               {.name = "asset_texture_readout", .muted = true});
    div(context, mk(frame.root.ent(), 40),
        frame.layout(20, 190, 640, 360)
            .with_ignore_pointer_events()
            .with_debug_name("asset_texture")
            .with_on_draw_fg([this](RectangleType r) {
              Loaded &live = current();
              if (live.texture.valid())
                afterhours::draw_texture_pro(
                    live.texture.handle,
                    {0, 0, static_cast<float>(live.texture.width()),
                     static_cast<float>(live.texture.height())},
                    r, {0, 0}, 0, {255, 255, 255, 255});
            }));

    lab::section(frame, {704, 140, 440, 205}, "Font",
                 {.name = "asset_font_panel"});
    div(context, mk(frame.root.ent(), 41),
        frame.layout(728, 186, 392, 104)
            .with_ignore_pointer_events()
            .with_debug_name("asset_font")
            .with_on_draw_fg([this, s, ink = frame.ink,
                              muted = frame.muted](RectangleType r) {
              Loaded &live = current();
              if (!live.font_ok)
                return;
              afterhours::draw_text_ex(live.font, "PACKED", {r.x, r.y},
                                       56 * s, 1, ink);
              afterhours::draw_text_ex(live.font, "AaBb 0123456789",
                                       {r.x, r.y + 68 * s}, 28 * s, 1, muted);
            }));
    frame.text(fmt::format("{} · {} · PACKED {:.1f} px", set.font_key,
                           status_name(set.font_status), set.measured),
               728, 304, 392, 24, 16,
               {.name = "asset_font_readout", .muted = true});

    lab::section(frame, {704, 365, 440, 205}, "Sound",
                 {.name = "asset_wave_panel"});
    div(context, mk(frame.root.ent(), 42),
        frame.layout(728, 410, 392, 100)
            .with_ignore_pointer_events()
            .with_debug_name("asset_waveform")
            .with_on_draw_fg([this, s](RectangleType r) {
              static constexpr afterhours::Color WAVE = {52, 211, 153, 255};
              static constexpr afterhours::Color AXIS = {71, 85, 105, 255};
              Loaded &live = current();
              const float mid = r.y + r.height / 2.f;
              afterhours::draw_rectangle({r.x, mid, r.width, 1.5f * s}, AXIS);
              if (live.samples.empty())
                return;
              // One min/max column per pixel of width, from the decoded
              // samples themselves: the envelope is the tone's decay.
              const int columns = std::max(1, static_cast<int>(r.width / 2.f));
              for (int i = 0; i < columns; ++i) {
                const size_t begin = live.samples.size() *
                                     static_cast<size_t>(i) /
                                     static_cast<size_t>(columns);
                const size_t end = std::max(
                    begin + 1,
                    live.samples.size() * static_cast<size_t>(i + 1) /
                        static_cast<size_t>(columns));
                float low = 0.f, high = 0.f;
                for (size_t j = begin; j < end && j < live.samples.size(); ++j) {
                  low = std::min(low, live.samples[j]);
                  high = std::max(high, live.samples[j]);
                }
                const float x = r.x + static_cast<float>(i) * 2.f;
                afterhours::draw_line_ex(
                    {x, mid - high * r.height * 0.48f},
                    {x, mid - low * r.height * 0.48f}, 1.6f * s, WAVE);
              }
            }));
    frame.text(fmt::format("{} · {} · {} frames at {} Hz", set.wave_key,
                           status_name(set.wave_status), set.frames, set.rate),
               728, 520, 392, 24, 16,
               {.name = "asset_wave_readout", .muted = true});
    frame.text(
        fmt::format("peak {:.3f} · sound {}{}", set.peak,
                    status_name(set.sound_status),
                    afterhours::IsAudioDeviceReady()
                        ? ""
                        : " (no audio device)"),
        728, 544, 392, 24, 16,
        {.name = "asset_sound_readout", .muted = true});

    lab::section(frame, {0, 586, 1144, 96}, "",
                 {.name = "asset_failures_panel"});
    frame.text(fmt::format("Bad keys, from the same {}-entry, {}-byte pack",
                           pack_entries, pack_bytes),
               24, 598, 700, 24, 16,
               {.name = "asset_failures_label", .bold = true});
    for (size_t i = 0; i < failures.size(); ++i) {
      const float x = 24.f + static_cast<float>(i % 3) * 384.f;
      const float y = 628.f + static_cast<float>(i / 3) * 27.f;
      frame.text(fmt::format("{} · {}", failures[i].first,
                             status_name(failures[i].second)),
                 x, y, 368, 24, 16,
                 {.name = fmt::format("asset_failure_{}", i),
                  .key = 300 + static_cast<int>(i)});
    }
  }
};

REGISTER_EXAMPLE_SCREEN(asset_pack_lab, "System Demos",
                        "textures, fonts and sounds decoded from a pack",
                        AssetPackLab)
