# Afterhours Gaps

Observed in `tetr-afterhours` against `afterhours` at `ef3e1353`.

## 1. Cast-free `gamepad_buttons` / `gamepad_axes` bindings in `input::ValidInputs`
- **Where:** `src/plugins/key_codes.h`, `src/plugins/input_system.h`
- **Problem:** `gamepad_buttons::*` and `gamepad_axes::*` are `constexpr int`, while `input::GamepadButton` and `input::GamepadAxis` are raylib enums under `AFTER_HOURS_USE_RAYLIB` and a distinct struct / `int` on Sokol and `none`. Building a backend-agnostic input map requires `static_cast<input::GamepadButton>(gamepad_buttons::RIGHT_FACE_DOWN)` and `static_cast<input::GamepadAxis>(gamepad_axes::LEFT_X)` on every entry (`src/main.cpp:get_mapping`).
- **Ask:** Expose typed constants or helper constructors (`input::button(...)` / `input::axis(...)`) so `gamepad_buttons::*` and `gamepad_axes::*` drop directly into `input::ValidInputs` without casts on any backend.

## 2. UI-free `motion::Timeline` presets
- **Where:** `src/plugins/animation/timeline.h` (vs. UI `presets.h`)
- **Problem:** `presets::shake()` lives behind a UI header, so non-UI games have to duplicate its keyframes by hand (`src/systems.h:ShakeCamera`).
- **Ask:** Move UI-independent `motion::Timeline` presets (`shake`, `pulse`, `flash`, etc.) into `plugins/animation/timeline.h` or a standalone UI-free `plugins/animation/presets.h`.

## 3. Backend-agnostic `plugins/camera.h`
- **Where:** `src/plugins/camera.h`
- **Problem:** `camera::HasCamera`, `BeginCameraMode`, and `EndCameraMode` are still `#ifdef AFTER_HOURS_USE_RAYLIB` and log `@notimplemented` on Sokol/`none`, even though `graphics::Camera2D` and backend-agnostic `begin_mode_2d` / `end_mode_2d` already exist. This is the last raylib-only dependency in `tetr-afterhours`.
- **Ask:** Implement `plugins/camera.h` over `graphics::Camera2D` and `begin_mode_2d` / `end_mode_2d` so `CameraPlugin` works across all backends.

## 4. Header warning hygiene under strict `-Werror`
- **Where:** `src/plugins/animation/track.h`, `src/backends/raylib/drawing_helpers.h`, `src/graphics/platform/headless_gl_macos.h`
- **Problem:** Downstream TUs with `-Wall -Wextra -Wshadow -Wconversion -Werror` must wrap `#include "afterhours/..."` in `#pragma clang diagnostic ignored "-Wshadow"` and `"-Wfloat-conversion"` (`src/main.cpp`), and pass `-DGL_SILENCE_DEPRECATION= -DGL_DO_NOT_WARN_IF_MULTI_GL_VERSION_HEADERS_INCLUDED` in `makefile` because `headless_gl_macos.h` defines `GL_SILENCE_DEPRECATION` after GLFW has already included `gl.h`.
- **Ask:** Fix the `-Wshadow` / `-Wfloat-conversion` sites and guard `GL_SILENCE_DEPRECATION` with `#ifndef` so projects don't need pragma/flag workarounds.

## 5. Window + main-loop runner (`GameRunner` / `App`)
- **Where:** `src/plugins/window_manager.h`, `src/graphics.h` (possibly `origin/gap/r184-game-runner`)
- **Problem:** `src/main.cpp` repeats `screenWidth`, `screenHeight`, and `target_fps` in both `graphics::init_window`/`set_target_fps` and `WindowManagerPlugin`, and hand-writes the `while (!graphics::window_should_close()) { begin_drawing(); systems.run(get_frame_time()); end_drawing(); }` loop plus a `RenderFPS` system.
- **Ask:** Provide a small runner/plugin that owns window creation, `WindowManagerPlugin` setup, clear-background, optional FPS overlay, and the frame loop from one config struct.

## 6. Backend preamble header (eliminate per-project `rl.h`)
- **Where:** `src/rl.h` in downstream projects
- **Problem:** Every raylib-backed project carries a custom `rl.h` shim just to wrap `raylib.h` in `namespace raylib`, include `GLFW/glfw3.h`, set `MAGIC_ENUM_RANGE_MAX 400`, and silence third-party warnings before including `afterhours`.
- **Ask:** Ship an opt-in backend preamble header in `afterhours` so games don't copy-paste `rl.h`.
