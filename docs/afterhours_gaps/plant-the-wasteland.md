# Afterhours gaps — from building Replant

Notes for the afterhours maintainers, collected while building
[Replant](https://github.com/gabeochoa/plant-the-wasteland) (a
512×512–1024×1024 incremental farming game) against
**afterhours `ef3e1353`** (2026-12-04).

**App shape:** Sokol/Metal on macOS + Emscripten 7.0.3 WebGL2 on web.
The app uses `graphics::run` callbacks (`init`/`frame`/`cleanup`)
with plain C++ game state — **no ECS `SystemManager`** in the app.
Simulation code is backend-free (`AFTER_HOURS_USE_NONE` for tests).
That shape is where most gaps below come from: several plugins are
excellent inside an ECS app but have no entry point outside one.

Severity key: **Blocker** = compile/link failure · **Workaround** =
we shipped our own code where a plugin exists · **Want** = missing
capability we would have used.

## Summary

| # | Gap | Severity |
|---|---|---|
| G1 | `crash_handler.h` calls legacy 0-arg `emscripten_get_callstack()` — web build fails on Emscripten 7 | Blocker |
| G2 | `graphics::take_screenshot` links against undefined `metal_take_screenshot` | Blocker |
| G3 | Toast/modal/settings/UI/input/camera plugins require ECS (`PluginContext`/`SystemManager`); `camera` is also a raylib-only stub on Sokol | Workaround |
| G4 | `SoundLibrary` volume/fades and sound pools are raylib-only on Sokol | Workaround |
| G5 | `compression.h` compressor emits stored blocks only (no actual compression) | Workaround |
| G6 | Streaming-texture rect updates merge via readback + full re-upload + mip rebuild; no no-mipmap NEAREST dynamic-texture path | Workaround |
| G7 | No scalar noise API (Perlin exists only as image generation) | Want |
| G8 | No binary atomic write with `.bak` rotation in `files.h` | Want |
| G9 | `e2e_testing` custom assertions require `SystemManager` handler registration | Workaround |
| G10 | Vendored `sokol_audio` uses deprecated `ScriptProcessorNode` on web | Want |

**What worked great** (please keep): `audio_helpers`
`load_sound_from_samples` + `synth::beep` on sokol_audio,
`particles::Emitter` as a standalone header, `clipboard` on Sokol,
`os::reduced_motion_enabled()`, `crash::install`, the same-frame
texture-update queue, `compression.h`'s inflater (stored/fixed/dynamic
+ zlib wrapper), DPI-aware `draw_text`, and the `examples/web`
single-TU pattern (our `sokol_impl.mm/.cpp` copy it).

---

## G1. `crash_handler.h` breaks Emscripten 7 builds — Blocker

`src/crash_handler.h:76` and `:94` call:

```cpp
if (const char *stack = emscripten_get_callstack())
```

Current Emscripten only provides
`int emscripten_get_callstack(int flags, char *out, int maxbytes)`,
so any TU that includes `ah.h` fails on web:

```
crash_handler.h:76:27: error: no matching function for call to
'emscripten_get_callstack' — candidate requires 3 arguments, 0 given
```

**Workaround shipped:** `src/emscripten_compat.h` in our repo declares
the legacy 0-arg overload (wrapping the 3-arg API) before including
afterhours headers.

**Ask:** update the two call sites to the 3-arg API (stack buffer +
`EM_LOG_C_STACK`). One-line fix; happy to send the diff shape.

## G2. `take_screenshot` is declared but never defined — Blocker

`src/backends/sokol/backend.h:1641` declares
`extern "C" void metal_take_screenshot(const char *);` with the
comment *"Implemented in sokol_impl.mm via CoreGraphics window
capture"*, and `MetalPlatformAPI::take_screenshot` calls it — but no
definition exists anywhere in the tree (including
`examples/web/sokol_impl.cc`). Calling `graphics::take_screenshot`
fails at link:

```
Undefined symbols: "_metal_take_screenshot", referenced from app_frame()
```

**Impact:** no supported way to capture the window for visual QA or
test-plan screenshots on Sokol/Metal. We verified rendering via a
CPU-side field-texture dump (`--dump-field`) instead.

**Ask:** ship the definition (e.g. in `capture_impl.h`, which already
has Metal readback helpers), or document that consumers must define
`metal_take_screenshot` in their impl TU and provide a reference
implementation.

## G3. ECS-bound plugins have no non-ECS entry point — Workaround

These plugins are installable ECS plugins
(`install(PluginContext &)`, `SystemManager` registration, singleton
components), so a `graphics::run` callback app without a
`SystemManager` cannot use them at all:

- **Toast** (`plugins/toast.h:431`, `ToastPlugin::install`) — wanted
  toast notifications for discoveries/milestones. Hand-rolled a
  text toast in our HUD.
- **Modal** (`plugins/modal.h:1126`) — wanted research/settings/
  victory modals. Hand-rolled immediate-mode panels + hitboxes (our
  milestone spec explicitly said "no hand-coded click hitboxes" —
  the plugin was the intended route).
- **Settings** (`plugins/settings.h:275,311,488` —
  `SettingsLoadSystem`/`SettingsSaveSystem` : `System<...>`) —
  wanted volume/static-ripe persistence. Persisted settings inside
  our own save format instead. Separate ask: a serialize-to-string
  backend, since single-blob saves (web `localStorage`) can't use a
  plugin that owns its own JSON file.
- **UI / autolayout / theme** (`plugins/ui.h`, `ui/`) — declarative
  HUD is ECS-component based; hand-rolled layout rectangles shared
  between draw and click handling.
- **Input** (`plugins/input_system.h:41`, `ProvidesInputConfig`
  singleton) — action bindings need the singleton component; used
  `graphics::is_key_down/pressed` with raw sokol keycodes.
- **Camera** (`plugins/camera.h`) — on Sokol this is a warn-once stub
  ("camera is raylib-only"); we hand-rolled zoom-to-cursor + follow
  camera math. A Sokol 2D camera helper (even just math: fit,
  zoom-to-cursor, clamp, follow-lerp) would cover most 2D games.
- **Window manager** (`plugins/window_manager.h`) — resolution state
  lives in ECS singletons (`ProvidesCurrentResolution`); not usable
  standalone.

**Ask:** thin standalone facades next to the ECS plugins, e.g.
`toast::show(text)` + `toast::draw_and_update(dt)`, an immediate-mode
modal button/row helper, `settings::serialize()/deserialize(string)`,
a polled `input::action_down(Action)` over a plain binding table,
and a Sokol `camera2d` math struct. The ECS plugins can keep owning
the fancy paths; the facades unblock callback-style apps.

## G4. SoundLibrary volume/pools are raylib-only on Sokol — Workaround

In `plugins/sound_system.h`, `SoundLibrary::apply_volume` is:

```cpp
#ifdef AFTER_HOURS_USE_RAYLIB
  ::afterhours::SetSoundVolume(get(name), effective_volume(name) * fade_gain(name));
#else
  (void)name;
#endif
```

So bus volumes, per-sound volumes, and fades silently do nothing on
Sokol, even though `audio_helpers` has working `SetSoundVolume` /
`SetSoundPitch` / `SetSoundPan` for sokol voices. Similarly,
`SoundLibrary::load_pool` creates aliases only under
`AFTER_HOURS_USE_RAYLIB` (`#else (void)copies;`), although
`LoadSoundAlias` exists on Sokol. Without aliases, `PlaySound`
restarts the single voice per sound (`v->pos = 0`), so rapid
re-triggers of one sound cut each other off.

**Workaround shipped:** master volume only (`SetMasterVolume`), six
distinct pentatonic pluck sounds so retriggers rarely collide, plus
a strict rate limiter.

**Ask:** wire `apply_volume` to `SetSoundVolume` on Sokol; implement
`load_pool` aliases via `LoadSoundAlias`; consider a small voice
pool per sound in `PlaySound` (round-robin aliases) so polyphony
doesn't depend on callers pre-registering aliases.

## G5. `compression.h` compressor doesn't compress — Workaround

`compress_data` emits stored (uncompressed) DEFLATE blocks — the
header documents this honestly ("valid DEFLATE, larger than raylib's
output") — so save files don't shrink at all through the API named
"compress". The inflater handles real streams fine.

**Workaround shipped:** a PackBits RLE pre-pass in our save code
before `compress_data`, purely to get size down for web
`localStorage` quotas.

**Ask:** emit fixed-Huffman (or dynamic) DEFLATE, or add
`compress_data(data, level)`; failing that, rename/document the
stored-only behavior at the call-site level (`store_data`?) so
nobody discovers it from a 5 MB save file.

## G6. Streaming texture updates rebuild everything — Workaround

`update_texture_rgba(tex, rgba, rect)` accepts a rect, but the
implementation merges it into a full readback of current pixels,
re-uploads the whole image, and rebuilds the full mip chain
(`drawing_helpers.h:2253`, `build_mip_chain` at `:2314`;
`load_texture_from_pixels` also always builds mips at `:2081`).

For a 1024×1024 (2048×2048 on our big world) pixel-art field
texture updated per frame, we want: dynamic texture, **1 mip level**,
NEAREST sampler, and dirty-region uploads that don't touch clean
pixels. None of that is expressible through `load_texture_from_pixels`
+ `update_texture_rgba` today.

**Workaround shipped:** hand-built `sg_image`
(`usage.stream_update`, `num_mipmaps = 1`) + hand-built NEAREST
sampler + `sg_update_image`, repainting only dirty 64×64 sectors
into the CPU buffer. (The same-frame update queue itself is great —
we just bypass it for this texture.)

**Ask:** options on texture creation (`mipmaps = 1`, sampler preset
NEAREST-no-mip) and a true subrect upload path (staging buffer +
copy pass, or multi-image sector atlas) for streaming tile fields.

## G7. No scalar noise API for simulation — Want

Perlin noise exists only as `gen_image_perlin_noise(...) -> Image`
(`src/image.h:838`, grayscale image generation). World generation
wants seeded scalar fields — `noise2d(x, y)`, `fbm2d(x, y, octaves)`
— without allocating an `Image` or depending on image code from
backend-free simulation code.

**Workaround shipped:** hand-rolled 2-octave value noise over a
splitmix64 hash (`src/world.cpp`).

**Ask:** `plugins/noise.h` (or `core/noise.h`) with seeded
value/Perlin/simplex 2D + fBm helpers, header-only and
backend-free.

## G8. No binary atomic write with backup rotation — Want

`plugins/files.h:303` has `write_string_atomic` (temp + fsync +
rename — good), but game saves want: binary payload, rotate existing
file to `.bak`, write `.tmp`, rename into place, and a matching
read-with-fallback. The string-typed API plus no backup rotation
meant hand-rolling it with `std::filesystem` in our save code.

**Ask:** `write_bytes_atomic(path, span<const uint8_t>, keep_backup)`
and `read_with_backup(path)` in the files plugin.

## G9. `e2e_testing` needs `SystemManager` for custom assertions — Workaround

`plugins/e2e_testing/app.h:69` can `attach(RunConfig &)` — good — but
custom game-state commands/assertions register as handlers on a
`SystemManager` (`register_custom` takes `SystemManager &`,
`command_handlers.h:818`). A callback-style app has no systems to
attach assertions to.

**Workaround shipped:** a hand-rolled `--e2e-m2` headless scenario
in `main.cpp` (place buildings → assert research/tractor behavior,
exit code as the gate).

**Ask:** a lightweight scenario API for non-ECS apps — e.g.
`e2e::run(frames, on_frame, on_assert)` with `std::function` hooks
plus the existing input injector — so plain-state games can script
input and assert on their own structs without adopting SystemManager.

## G10. Vendored `sokol_audio` uses deprecated `ScriptProcessorNode` — Want

Web runs log: *"The ScriptProcessorNode is deprecated. Use
AudioWorkletNode instead."* Audio works, but Chrome has deprecated
ScriptProcessor for years and may remove it. Tracking upstream
sokol_audio's AudioWorklet migration (or noting the risk in the web
example README) would de-risk web audio for every consumer.

---

*Replant side of every workaround above is in
[gabeochoa/plant-the-wasteland](https://github.com/gabeochoa/plant-the-wasteland)
(`src/emscripten_compat.h`, `src/render.cpp`, `src/save.cpp`,
`src/ui.cpp`, `src/audio.cpp`, `src/main.cpp --e2e-m2`). Happy to
test fixes against the game.*
