# Direct raylib calls to wrap — inventory 2026-12-02

**Status 2026-12-03: packages 1–12 implemented** on afterhours main
(`73d41bde` shapes, `4be54ae3` collision queries, `eb88fe95` Effect,
`1ce9b60d` texture/RT RAII + sokol update/readback, `eb80a0e6` CPU
image, `1e5f97f3` 3D/mesh/rays, `6b64bffa` sokol audio engine,
`11c59b24` window/DPI/cursor, `b574a6c5` files/font/misc/deflate,
plus `58577c56` sokol same-frame update queueing). Every function
below classified missing/partial now has a platform-agnostic
wrapper (raylib + sokol implemented, none/psx recording), except:
sokol custom GLSL shaders (precompiled-only by design, fails
closed), sokol gamepad name/axes (sokol_app has no gamepad API),
Cartographer endpoint audit (2026-12-04): all 302 raylib/rlgl/raymath
symbols cartographer calls (4,048 sites) now have afterhours
equivalents, including the low-level immediate draw layer,
VAO/VBO/instancing, framebuffer, blend factors, shader arrays, and
the full raymath surface (math `c4cf9631`, low-level draw
`15f2e2c2`, VAO/FB `f5089250`, materials `6c10cb5a`+`7491a2cd`,
attribute toggles `f74265a1`).
sokol window position/maximized (no sokol_app API), and rl*
low-level batch calls (separate rlgl-layer gap). WM migrated its
covered call sites (151 → see git history); consumer games pick
the wrappers up on submodule bump. The tables below are the
original 2026-12-02 snapshot.

Every direct raylib call (`raylib::X(` or bare `X(`) in consumer code under `~/p/`, mapped against afterhours main `0e9da886`. Method: raylib 5.5 API list (581 functions from `cartographer/vendor/raylib/raylib.h`) matched over `.cpp/.h/.hpp/.c/.cc/.mm` files, excluding `vendor/`, build output, and agent worktrees. Call sites are regex counts (comments starting `//` skipped); treat ±few % as noise. Sokol-backend apps (hanabi, floatinghotel) correctly show zero. `afterhours(examples+tests)` is the library's own examples/tests, listed separately from consumers.

**Totals: 292 distinct raylib functions called directly, 5419 call sites.** By wrapper status: missing 2097 calls / 138 functions, partial 1805 calls / 84 functions, wrapped 1517 calls / 70 functions. *Wrapped* = a public afterhours equivalent exists and consumers bypass it (adoption debt). *Partial* = wrapper exists but incomplete/inconvenient/internal. *Missing* = no public wrapper on main.

## Per-project totals

| Project | Files scanned | Direct calls | Distinct functions | Files including raylib.h directly |
|---|---:|---:|---:|---:|
| cartographer | 495 | 2950 | 204 | 7 |
| wm_afterhours | 295 | 532 | 83 | 1 |
| afterhours(examples+tests) | 481 | 337 | 86 | 4 |
| pharmasea | 463 | 306 | 118 | 20 |
| kart-afterhours | 65 | 263 | 66 | 1 |
| MyNameChef | 352 | 255 | 76 | 2 |
| mailboy | 10 | 233 | 34 | 0 |
| prime_pressure | 81 | 181 | 49 | 1 |
| break-ross | 57 | 132 | 61 | 1 |
| armchair_coach | 237 | 115 | 59 | 3 |
| webhelper | 20 | 34 | 19 | 1 |
| wordproc | 12026 | 26 | 8 | 0 |
| template | 24 | 22 | 19 | 1 |
| tetr-afterhours | 7 | 16 | 12 | 1 |
| endless-dance-chaos | 46 | 11 | 4 | 1 |
| voice_ah | 3 | 6 | 6 | 0 |
| floatinghotel | 273 | 0 | 0 | 0 |
| hanabi | 304 | 0 | 0 | 0 |
| pixels | 20 | 0 | 0 | 0 |
| pong-afterhours | 2 | 0 | 0 | 0 |
| pumpkin-beachball | 32 | 0 | 0 | 0 |
| afterhours-online | 12 | 0 | 0 | 0 |

## Wrap priority — packages

### 1. Public raw-draw 2D shapes + texture draws — 1108 calls, 14 projects

drawing_helpers.h covers rounded rects + text only; render_primitives is UI-internal. Raw-draw games (Pumpkin G/K/J asks) and debug draws in every project reimplement the same primitives. Ship `drawing::` free functions over the backend helpers with TextureType/ColorType, incl. scoped scissor (Begin/EndScissorMode).

Functions: `DrawLineEx` (323), `DrawRectangle` (123), `DrawRectangleRec` (82), `DrawRectangleLinesEx` (74), `DrawRectangleLines` (16), `DrawRectanglePro` (13), `DrawRectangleV` (3), `DrawCircleV` (105), `DrawCircle` (37), `DrawCircleLines` (22), `DrawCircleLinesV` (46), `DrawCircleGradient` (5), `DrawCircleSector` (2), `DrawTriangle` (58), `DrawTriangleLines` (1), `DrawTriangleFan` (1), `DrawTriangleStrip` (8), `DrawRing` (12), `DrawRingLines` (6), `DrawEllipse` (11), `DrawEllipseLines` (9), `DrawLine` (26), `DrawSplineLinear` (4), `DrawSplineSegmentLinear` (5), `DrawSplineSegmentBezierQuadratic` (1), `DrawPoly` (2), `DrawPolyLines` (2), `DrawTexturePro` (87), `DrawTextureRec` (8), `DrawTextureEx` (8), `DrawTexture` (8).

### 2. CPU image API + RAII Image — 536 calls, 10 projects

image.h is stb decode/encode only. Screenshot E2E, atlas/font generation, and procedural art all manipulate CPU images by hand. Ship an RAII CpuImage (create/draw/get-pixel/format/flip/resize/colors + export) replacing UnloadImage bookkeeping.

Functions: `UnloadImage` (189), `LoadImageFromTexture` (46), `LoadImageFromScreen` (5), `GenImageColor` (53), `GenImageChecked` (1), `GenImageGradientRadial` (1), `GenImagePerlinNoise` (4), `GetImageColor` (39), `ImageDrawPixel` (37), `ImageDrawRectangle` (49), `ImageDrawRectangleLines` (9), `ImageDrawCircle` (8), `ImageDrawCircleLines` (2), `ImageDrawLineEx` (1), `ImageDrawText` (1), `ImageDrawTextEx` (2), `ImageDraw` (1), `ImageFlipVertical` (19), `ImageFormat` (22), `ImageResize` (7), `ImageResizeNN` (1), `ImageCrop` (2), `ImageCopy` (3), `ImageFromImage` (1), `ImageColorContrast` (1), `LoadImageColors` (13), `UnloadImageColors` (13), `ExportImageToMemory` (5), `ImageTextEx` (1).

### 3. Shader uniforms: finish Effect — 693 calls, 9 projects

graphics::get/set exist and Effect caches locations + dedups uploads, but Effect loads fs-only from file with float/vec2/vec3/color sets. Consumers keep raw Shader + per-frame lookups. #314 adds int/vec4/matrix/texture + vs/fs fix; still needs vs+fs + from-memory load and attrib locations.

Functions: `GetShaderLocation` (348), `SetShaderValue` (303), `SetShaderValueTexture` (12), `SetShaderValueV` (14), `SetShaderValueMatrix` (4), `GetShaderLocationAttrib` (6), `LoadShaderFromMemory` (6).

### 4. Texture + render-target RAII — 584 calls, 12 projects

No public RAII Texture/RenderTarget: backend load_texture_from_rgba only, set_render_texture_filter but no SetTextureFilter. #308 (rework) is the render-target vehicle; add Texture ownership + filter/wrap/mips/update alongside it.

Functions: `LoadTexture` (70), `LoadTextureFromImage` (54), `UnloadTexture` (38), `SetTextureFilter` (103), `SetTextureWrap` (23), `GenTextureMipmaps` (13), `UpdateTexture` (5), `UpdateTextureRec` (3), `SetShapesTexture` (1), `LoadRenderTexture` (76), `BeginTextureMode` (79), `EndTextureMode` (64), `UnloadRenderTexture` (55).

### 5. 3D view, primitive draws, mesh builder, ray queries — 407 calls, 4 projects

drawing_helpers_3d.h is empty; models.h covers file models + instancing. Cartographer/Pharmasea procedural worlds hand-roll meshes, debug draws, and ray picks (#430/#431 build on this). Ship a 3D view scope + primitive draws + MeshBuilder over models.h.

Functions: `BeginMode3D` (19), `EndMode3D` (19), `UpdateCamera` (2), `DrawSphere` (48), `DrawSphereWires` (9), `DrawCylinder` (1), `DrawCylinderEx` (60), `DrawCylinderWires` (2), `DrawCube` (7), `DrawCubeV` (4), `DrawCubeWires` (3), `DrawCubeWiresV` (1), `DrawLine3D` (36), `DrawCircle3D` (6), `DrawTriangle3D` (3), `DrawPlane` (3), `DrawGrid` (1), `DrawBoundingBox` (6), `DrawBillboard` (10), `DrawBillboardPro` (2), `DrawBillboardRec` (1), `GenMeshCube` (12), `GenMeshSphere` (11), `GenMeshPlane` (9), `GenMeshCylinder` (1), `UploadMesh` (19), `UpdateMeshBuffer` (1), `DrawMesh` (18), `DrawMeshInstanced` (1), `LoadModelFromMesh` (32), `LoadMaterialDefault` (16), `UnloadMaterial` (1), `UnloadMesh` (3), `GetMeshBoundingBox` (12), `GetModelBoundingBox` (5), `GetRayCollisionBox` (7), `GetRayCollisionMesh` (7), `GetRayCollisionSphere` (1), `GetWorldToScreenEx` (5), `GetScreenToWorldRayEx` (1), `LoadModelAnimations` (1), `UnloadModelAnimation` (1).

### 6. Collision shape queries — 110 calls, 6 projects

collision.h is ECS broadphase; no shape-query free functions. Every game re-derives point/rect/circle tests. Small header over developer.h types; #430/#431 need the 3D half.

Functions: `CheckCollisionPointRec` (92), `CheckCollisionRecs` (7), `CheckCollisionBoxes` (8), `CheckCollisionCircleRec` (3).

### 7. Audio lifecycle + stream/music completeness — 157 calls, 11 projects

sound_system is rich (buses, play_at, samples, aliases) but device lifecycle is consumer-managed and raw AudioStream callbacks (Voice_ah synthesis) have no wrapper. Document/own the device lifecycle in install; add stream callback + music completeness.

Functions: `InitAudioDevice` (15), `CloseAudioDevice` (11), `IsAudioDeviceReady` (34), `SetAudioStreamBufferSizeDefault` (5), `LoadAudioStream` (1), `UnloadAudioStream` (1), `PlayAudioStream` (1), `PauseAudioStream` (1), `ResumeAudioStream` (1), `StopAudioStream` (1), `IsAudioStreamPlaying` (1), `IsAudioStreamValid` (1), `SetAudioStreamCallback` (1), `AttachAudioMixedProcessor` (1), `DetachAudioMixedProcessor` (1), `UnloadWave` (1), `LoadSound` (7), `UnloadSound` (18), `StopSound` (6), `PauseSound` (2), `ResumeSound` (2), `IsSoundPlaying` (7), `LoadSoundFromWave` (5), `LoadSoundAlias` (5), `UnloadSoundAlias` (4), `UpdateMusicStream` (4), `UnloadMusicStream` (5), `PauseMusicStream` (3), `StopMusicStream` (3), `IsMusicStreamPlaying` (2), `GetMusicTimePlayed` (1), `LoadMusicStreamFromMemory` (1), `SetMusicPitch` (3), `SetMusicPan` (2).

### 8. Window, monitor, DPI queries — 27 calls, 4 projects

Cartographer's Dec window-sizing/HiDPI gaps. graphics:: covers size/fullscreen/min-size; monitor/DPI/render-size queries missing.

Functions: `GetMonitorWidth` (2), `GetMonitorHeight` (2), `GetMonitorPosition` (1), `GetCurrentMonitor` (2), `GetWindowScaleDPI` (5), `GetWindowPosition` (1), `SetWindowPosition` (1), `GetRenderWidth` (5), `GetRenderHeight` (6), `IsWindowState` (2).

### 9. Scoped blend guard — 26 calls, 3 projects

blend::Mode/Separate + backend setter exist; no RAII scope, so consumers pair raylib calls and desync blend::current() tracking.

Functions: `BeginBlendMode` (13), `EndBlendMode` (13).

### 10. Files: raw data, drop, load callbacks — 43 calls, 5 projects

files plugin covers paths/read_string; raw bytes, virtual-FS load callbacks, and dropped-file flow are partial.

Functions: `FileExists` (14), `DirectoryExists` (1), `LoadFileData` (2), `UnloadFileData` (2), `LoadFileText` (4), `UnloadFileText` (4), `SetLoadFileDataCallback` (4), `SetLoadFileTextCallback` (3), `IsFileExtension` (6), `IsFileDropped` (1), `LoadDroppedFiles` (1), `UnloadDroppedFiles` (1).

### 11. Font atlas + codepoints — 59 calls, 8 projects

font_helper/catalog cover loading; atlas generation and glyph queries for custom text rendering are partial. GetFontDefault bypasses the headless-safe default (G-P10).

Functions: `LoadFontData` (2), `GenImageFontAtlas` (2), `GetGlyphIndex` (6), `GetCodepoint` (6), `LoadCodepoints` (1), `UnloadCodepoints` (1), `GetFontDefault` (31), `UnloadFont` (10).

### 12. Misc small helpers — 92 calls, 11 projects

Document std/fmt replacements for Mem*/Text*; compression for save blobs; cursor via cursor_mode (partial); gamepad axis public API + edges (Top-25 #3).

Functions: `MemAlloc` (8), `MemFree` (20), `TextFormat` (23), `TextLength` (4), `CompressData` (1), `DecompressData` (2), `OpenURL` (3), `SetTraceLogCallback` (4), `Fade` (1), `SetRandomSeed` (1), `EnableCursor` (6), `DisableCursor` (1), `HideCursor` (2), `ShowCursor` (2), `IsCursorHidden` (1), `DrawFPS` (6), `GetGamepadAxisMovement` (6), `GetGamepadName` (1).

## Missing — no public wrapper (wrap these)

| Function | Calls | Projects | Note | Example |
|---|---:|---|---|---|
| `DrawLineEx` | 323 | 7 (break-ross, cartographer, kart-afterhours, pharmasea, prime_pressure, webhelper, wm_afterhours) | public raw-draw shapes API: drawing_helpers covers rounded rects + text only | `break-ross/src/render_backend.h:32` |
| `UnloadImage` | 189 | 10 (MyNameChef, afterhours(examples+tests), armchair_coach, break-ross, cartographer, endless-dance-chaos, kart-afterhours, mailboy, pharmasea, wm_afterhours) | CPU image API: image.h is stb decode/encode only; manipulation/creation/colors missing (UnloadImage = RAII gap) | `armchair_coach/puzzle/tools/wire_drag_input.c:85` |
| `DrawRectangle` | 123 | 9 (MyNameChef, afterhours(examples+tests), break-ross, cartographer, kart-afterhours, pharmasea, prime_pressure, webhelper, wm_afterhours) | public raw-draw shapes API: drawing_helpers covers rounded rects + text only | `break-ross/src/systems/RenderGameUI.h:79` |
| `DrawCircleV` | 105 | 7 (armchair_coach, break-ross, cartographer, kart-afterhours, pharmasea, webhelper, wm_afterhours) | public raw-draw shapes API: drawing_helpers covers rounded rects + text only | `armchair_coach/puzzle/src/hot_reload.h:256` |
| `CheckCollisionPointRec` | 92 | 5 (MyNameChef, break-ross, cartographer, mailboy, pharmasea) | collision query helpers: collision.h is ECS broadphase, no shape-query free functions | `break-ross/src/systems/RenderGameUI.h:174` |
| `DrawRectangleRec` | 82 | 6 (MyNameChef, break-ross, cartographer, pharmasea, prime_pressure, wm_afterhours) | public raw-draw shapes API: drawing_helpers covers rounded rects + text only | `break-ross/src/render_backend.h:28` |
| `DrawRectangleLinesEx` | 74 | 5 (MyNameChef, cartographer, pharmasea, prime_pressure, wm_afterhours) | public raw-draw shapes API: drawing_helpers covers rounded rects + text only | `cartographer/src/gallery_systems.cpp:522` |
| `DrawCylinderEx` | 60 | 1 (cartographer) | 3D primitive draws: drawing_helpers_3d.h is empty; models.h covers file models only | `cartographer/src/time_of_day_secrets.h:167` |
| `GenImageColor` | 53 | 6 (afterhours(examples+tests), armchair_coach, break-ross, cartographer, mailboy, wm_afterhours) | CPU image API: image.h is stb decode/encode only; manipulation/creation/colors missing (UnloadImage = RAII gap) | `armchair_coach/puzzle/src/systems/intro_systems.cpp:168` |
| `ImageDrawRectangle` | 49 | 3 (afterhours(examples+tests), armchair_coach, mailboy) | CPU image API: image.h is stb decode/encode only; manipulation/creation/colors missing (UnloadImage = RAII gap) | `armchair_coach/puzzle/src/systems/systems_internal.h:450` |
| `DrawSphere` | 48 | 2 (cartographer, pharmasea) | 3D primitive draws: drawing_helpers_3d.h is empty; models.h covers file models only | `cartographer/src/time_of_day_secrets.h:148` |
| `LoadImageFromTexture` | 46 | 7 (afterhours(examples+tests), armchair_coach, cartographer, endless-dance-chaos, kart-afterhours, pharmasea, wm_afterhours) | CPU image API: image.h is stb decode/encode only; manipulation/creation/colors missing (UnloadImage = RAII gap) | `armchair_coach/puzzle/tools/afterhours_onboarding_check.cpp:123` |
| `DrawCircleLinesV` | 46 | 2 (cartographer, wm_afterhours) | public raw-draw shapes API: drawing_helpers covers rounded rects + text only | `cartographer/src/wax_seal.h:163` |
| `GetImageColor` | 39 | 6 (afterhours(examples+tests), armchair_coach, cartographer, endless-dance-chaos, mailboy, wm_afterhours) | CPU image API: image.h is stb decode/encode only; manipulation/creation/colors missing (UnloadImage = RAII gap) | `armchair_coach/puzzle/src/systems/node_feed.cpp:834` |
| `DrawCircle` | 37 | 6 (MyNameChef, cartographer, kart-afterhours, pharmasea, webhelper, wm_afterhours) | public raw-draw shapes API: drawing_helpers covers rounded rects + text only | `cartographer/src/letter_systems.cpp:318` |
| `ImageDrawPixel` | 37 | 4 (afterhours(examples+tests), cartographer, mailboy, wm_afterhours) | CPU image API: image.h is stb decode/encode only; manipulation/creation/colors missing (UnloadImage = RAII gap) | `cartographer/src/water_surface.cpp:168` |
| `DrawLine3D` | 36 | 2 (cartographer, pharmasea) | 3D primitive draws: drawing_helpers_3d.h is empty; models.h covers file models only | `cartographer/src/debug_systems.cpp:480` |
| `LoadModelFromMesh` | 32 | 2 (cartographer, pharmasea) | mesh builder / procedural mesh API (models.h covers file models + instancing) | `cartographer/docs/graphics-review-2026-10-04/evidence/rendering/invalid-sampler/hdr-dither/new-source/src/clouds.cpp:18` |
| `DrawLine` | 26 | 4 (cartographer, kart-afterhours, prime_pressure, wm_afterhours) | public raw-draw shapes API: drawing_helpers covers rounded rects + text only | `cartographer/src/debug_systems.cpp:143` |
| `TextFormat` | 23 | 1 (mailboy) | use fmt/std; document replacement | `mailboy/src/e2e_tests.h:1425` |
| `ImageFormat` | 22 | 3 (afterhours(examples+tests), armchair_coach, cartographer) | CPU image API: image.h is stb decode/encode only; manipulation/creation/colors missing (UnloadImage = RAII gap) | `armchair_coach/puzzle/tools/afterhours_onboarding_check.cpp:126` |
| `DrawCircleLines` | 22 | 6 (MyNameChef, break-ross, cartographer, mailboy, webhelper, wm_afterhours) | public raw-draw shapes API: drawing_helpers covers rounded rects + text only | `break-ross/src/systems/RenderPOIs.h:30` |
| `MemFree` | 20 | 3 (cartographer, kart-afterhours, pharmasea) | raylib allocator interop — document std:: replacements / provide bridge for raylib-owned buffers | `cartographer/src/memory_arena.cpp:174` |
| `ImageFlipVertical` | 19 | 7 (afterhours(examples+tests), armchair_coach, cartographer, endless-dance-chaos, kart-afterhours, pharmasea, wm_afterhours) | CPU image API: image.h is stb decode/encode only; manipulation/creation/colors missing (UnloadImage = RAII gap) | `armchair_coach/puzzle/tools/afterhours_onboarding_check.cpp:124` |
| `BeginMode3D` | 19 | 3 (afterhours(examples+tests), cartographer, pharmasea) | 3D camera/view API: camera plugin is 2D ECS; no 3D view/billboard/ray helpers | `cartographer/tools/bake_cards.cpp:269` |
| `EndMode3D` | 19 | 3 (afterhours(examples+tests), cartographer, pharmasea) | 3D camera/view API: camera plugin is 2D ECS; no 3D view/billboard/ray helpers | `cartographer/tools/bake_cards.cpp:271` |
| `UploadMesh` | 19 | 2 (cartographer, pharmasea) | mesh builder / procedural mesh API (models.h covers file models + instancing) | `cartographer/src/terrain_smoothing.h:174` |
| `DrawMesh` | 18 | 1 (cartographer) | public raw-draw shapes API: drawing_helpers covers rounded rects + text only | `cartographer/scripts/render_shader_probe.c:43` |
| `DrawRectangleLines` | 16 | 4 (MyNameChef, break-ross, cartographer, prime_pressure) | public raw-draw shapes API: drawing_helpers covers rounded rects + text only | `break-ross/src/systems/RenderGameUI.h:84` |
| `LoadMaterialDefault` | 16 | 2 (cartographer, pharmasea) | mesh builder / procedural mesh API (models.h covers file models + instancing) | `cartographer/src/impostor_cards.cpp:477` |
| `LoadImageColors` | 13 | 4 (MyNameChef, armchair_coach, cartographer, wm_afterhours) | CPU image API: image.h is stb decode/encode only; manipulation/creation/colors missing (UnloadImage = RAII gap) | `armchair_coach/puzzle/src/systems/intro_systems.cpp:181` |
| `UnloadImageColors` | 13 | 4 (MyNameChef, armchair_coach, cartographer, wm_afterhours) | CPU image API: image.h is stb decode/encode only; manipulation/creation/colors missing (UnloadImage = RAII gap) | `armchair_coach/puzzle/src/systems/intro_systems.cpp:190` |
| `DrawRectanglePro` | 13 | 5 (MyNameChef, cartographer, kart-afterhours, mailboy, wm_afterhours) | public raw-draw shapes API: drawing_helpers covers rounded rects + text only | `cartographer/src/map/map_canvas_render.cpp:1140` |
| `GenMeshCube` | 12 | 2 (cartographer, pharmasea) | mesh builder / procedural mesh API (models.h covers file models + instancing) | `cartographer/src/tree_field.cpp:573` |
| `GetMeshBoundingBox` | 12 | 2 (cartographer, pharmasea) | mesh builder / procedural mesh API (models.h covers file models + instancing) | `cartographer/src/water_surface.cpp:129` |
| `GenMeshSphere` | 11 | 1 (cartographer) | mesh builder / procedural mesh API (models.h covers file models + instancing) | `cartographer/docs/graphics-review-2026-10-04/evidence/rendering/invalid-sampler/hdr-dither/new-source/src/clouds.cpp:18` |
| `DrawBillboard` | 10 | 2 (cartographer, pharmasea) | 3D primitive draws: drawing_helpers_3d.h is empty; models.h covers file models only | `cartographer/src/tool_registry.h:810` |
| `GenMeshPlane` | 9 | 1 (cartographer) | mesh builder / procedural mesh API (models.h covers file models + instancing) | `cartographer/scripts/render_shader_probe.c:34` |
| `DrawSphereWires` | 9 | 1 (cartographer) | 3D primitive draws: drawing_helpers_3d.h is empty; models.h covers file models only | `cartographer/src/debug_systems.cpp:556` |
| `DrawEllipseLines` | 9 | 1 (cartographer) | public raw-draw shapes API: drawing_helpers covers rounded rects + text only | `cartographer/src/menu_systems.cpp:476` |
| `ImageDrawRectangleLines` | 9 | 1 (mailboy) | CPU image API: image.h is stb decode/encode only; manipulation/creation/colors missing (UnloadImage = RAII gap) | `mailboy/src/render.h:409` |
| `CheckCollisionBoxes` | 8 | 2 (cartographer, pharmasea) | collision query helpers: collision.h is ECS broadphase, no shape-query free functions | `cartographer/src/shadow_pass.cpp:318` |
| `ImageDrawCircle` | 8 | 2 (cartographer, mailboy) | CPU image API: image.h is stb decode/encode only; manipulation/creation/colors missing (UnloadImage = RAII gap) | `cartographer/src/survey_station_label.h:35` |
| `DrawTriangleStrip` | 8 | 2 (MyNameChef, kart-afterhours) | public raw-draw shapes API: drawing_helpers covers rounded rects + text only | `kart-afterhours/src/rl.h:63` |
| `MemAlloc` | 8 | 1 (pharmasea) | raylib allocator interop — document std:: replacements / provide bridge for raylib-owned buffers | `pharmasea/src/engine/gltf_loader.cpp:244` |
| `CheckCollisionRecs` | 7 | 3 (cartographer, kart-afterhours, pharmasea) | collision query helpers: collision.h is ECS broadphase, no shape-query free functions | `cartographer/src/letter_systems.cpp:266` |
| `DrawCube` | 7 | 2 (cartographer, pharmasea) | 3D primitive draws: drawing_helpers_3d.h is empty; models.h covers file models only | `cartographer/src/time_of_day_secrets.h:162` |
| `ImageResize` | 7 | 1 (cartographer) | CPU image API: image.h is stb decode/encode only; manipulation/creation/colors missing (UnloadImage = RAII gap) | `cartographer/src/model_library.h:351` |
| `GetRayCollisionMesh` | 7 | 1 (cartographer) | mesh builder / procedural mesh API (models.h covers file models + instancing) | `cartographer/src/swimming.cpp:201` |
| `GetRayCollisionBox` | 7 | 1 (cartographer) | 3D camera/view API: camera plugin is 2D ECS; no 3D view/billboard/ray helpers | `cartographer/src/editor_systems.cpp:1587` |
| `DrawCircle3D` | 6 | 1 (cartographer) | 3D primitive draws: drawing_helpers_3d.h is empty; models.h covers file models only | `cartographer/src/time_of_day_secrets.h:153` |
| `DrawBoundingBox` | 6 | 2 (cartographer, pharmasea) | 3D primitive draws: drawing_helpers_3d.h is empty; models.h covers file models only | `cartographer/src/editor_systems.cpp:2462` |
| `LoadImageFromMemory` | 6 | 3 (afterhours(examples+tests), cartographer, pharmasea) | no public wrapper found on main 0e9da886 | `cartographer/src/impostor_cards.cpp:345` |
| `GetRenderHeight` | 6 | 2 (cartographer, wm_afterhours) | window/monitor/DPI queries (cartographer window-sizing gaps) | `cartographer/src/window_resize.h:130` |
| `LoadImageFromScreen` | 5 | 4 (MyNameChef, armchair_coach, cartographer, kart-afterhours) | CPU image API: image.h is stb decode/encode only; manipulation/creation/colors missing (UnloadImage = RAII gap) | `armchair_coach/puzzle/tools/wire_drag_input.c:83` |
| `GetPixelDataSize` | 5 | 2 (armchair_coach, cartographer) | no public wrapper found on main 0e9da886 | `armchair_coach/puzzle/src/systems/level_loading.cpp:85` |
| `SetAudioStreamBufferSizeDefault` | 5 | 5 (MyNameChef, break-ross, kart-afterhours, prime_pressure, wm_afterhours) | raw AudioStream/Wave API: sound_system is sample-based; streaming callbacks missing | `break-ross/src/preload.cpp:46` |
| `GetModelBoundingBox` | 5 | 1 (cartographer) | mesh builder / procedural mesh API (models.h covers file models + instancing) | `cartographer/tools/bake_cards.cpp:234` |
| `GetWorldToScreenEx` | 5 | 1 (cartographer) | 3D camera/view API: camera plugin is 2D ECS; no 3D view/billboard/ray helpers | `cartographer/src/fireflies.h:118` |
| `GetWindowScaleDPI` | 5 | 2 (afterhours(examples+tests), cartographer) | window/monitor/DPI queries (cartographer window-sizing gaps) | `cartographer/src/menu_systems.cpp:1458` |
| `GetRenderWidth` | 5 | 2 (cartographer, wm_afterhours) | window/monitor/DPI queries (cartographer window-sizing gaps) | `cartographer/src/window_resize.h:129` |
| `DrawCircleGradient` | 5 | 2 (cartographer, wm_afterhours) | public raw-draw shapes API: drawing_helpers covers rounded rects + text only | `cartographer/src/intro/logo_intro_scene.h:86` |
| `ExportImageToMemory` | 5 | 3 (cartographer, kart-afterhours, pharmasea) | CPU image API: image.h is stb decode/encode only; manipulation/creation/colors missing (UnloadImage = RAII gap) | `cartographer/src/map/map_save.cpp:461` |
| `DrawSplineSegmentLinear` | 5 | 2 (MyNameChef, kart-afterhours) | public raw-draw shapes API: drawing_helpers covers rounded rects + text only | `kart-afterhours/src/rl.h:47` |
| `LoadMusicStream` | 5 | 2 (MyNameChef, afterhours(examples+tests)) | no public wrapper found on main 0e9da886 | `MyNameChef/src/music_library.h:46` |
| `GenImagePerlinNoise` | 4 | 1 (cartographer) | CPU image API: image.h is stb decode/encode only; manipulation/creation/colors missing (UnloadImage = RAII gap) | `cartographer/src/systems/RenderVolcanoPlumeSystem.h:17` |
| `DrawCubeV` | 4 | 3 (cartographer, mailboy, pharmasea) | 3D primitive draws: drawing_helpers_3d.h is empty; models.h covers file models only | `cartographer/src/systems/RenderCollidablesSystem.h:1233` |
| `DrawSplineLinear` | 4 | 2 (MyNameChef, kart-afterhours) | public raw-draw shapes API: drawing_helpers covers rounded rects + text only | `kart-afterhours/src/rl.h:67` |
| `PlayMusicStream` | 4 | 2 (MyNameChef, afterhours(examples+tests)) | no public wrapper found on main 0e9da886 | `MyNameChef/src/sound_systems.cpp:104` |
| `TextLength` | 4 | 1 (pharmasea) | use fmt/std; document replacement | `pharmasea/src/text_util.h:129` |
| `DrawRectangleV` | 3 | 2 (break-ross, tetr-afterhours) | public raw-draw shapes API: drawing_helpers covers rounded rects + text only | `break-ross/src/render_backend.h:24` |
| `DrawCubeWires` | 3 | 2 (cartographer, mailboy) | 3D primitive draws: drawing_helpers_3d.h is empty; models.h covers file models only | `cartographer/src/debug_systems.cpp:498` |
| `DrawTriangle3D` | 3 | 1 (cartographer) | 3D primitive draws: drawing_helpers_3d.h is empty; models.h covers file models only | `cartographer/src/walkback_overlay.h:523` |
| `UnloadMesh` | 3 | 1 (cartographer) | mesh builder / procedural mesh API (models.h covers file models + instancing) | `cartographer/src/impostor_cards.cpp:769` |
| `OpenURL` | 3 | 2 (cartographer, mailboy) | open-URL helper (native dialogs family) | `cartographer/src/ui_tokens.h:30` |
| `ImageCopy` | 3 | 2 (cartographer, wm_afterhours) | CPU image API: image.h is stb decode/encode only; manipulation/creation/colors missing (UnloadImage = RAII gap) | `cartographer/src/map/map_session_systems.cpp:1377` |
| `CheckCollisionCircleRec` | 3 | 1 (cartographer) | collision query helpers: collision.h is ECS broadphase, no shape-query free functions | `cartographer/src/map/map_review_systems.cpp:550` |
| `DrawTextPro` | 3 | 1 (mailboy) | public raw-draw shapes API: drawing_helpers covers rounded rects + text only | `mailboy/src/render.h:1532` |
| `DrawPlane` | 3 | 1 (pharmasea) | 3D primitive draws: drawing_helpers_3d.h is empty; models.h covers file models only | `pharmasea/src/layers/mapviewerlayer.h:174` |
| `IsWindowState` | 2 | 2 (armchair_coach, cartographer) | window/monitor/DPI queries (cartographer window-sizing gaps) | `armchair_coach/puzzle/src/game_loop.cpp:176` |
| `ImageDrawTextEx` | 2 | 2 (armchair_coach, cartographer) | CPU image API: image.h is stb decode/encode only; manipulation/creation/colors missing (UnloadImage = RAII gap) | `armchair_coach/puzzle/src/systems/intro_systems.cpp:175` |
| `DrawCylinderWires` | 2 | 2 (cartographer, pharmasea) | 3D primitive draws: drawing_helpers_3d.h is empty; models.h covers file models only | `cartographer/src/debug_systems.cpp:463` |
| `DrawBillboardPro` | 2 | 1 (cartographer) | 3D primitive draws: drawing_helpers_3d.h is empty; models.h covers file models only | `cartographer/src/tool_registry.h:823` |
| `GetCurrentMonitor` | 2 | 1 (cartographer) | window/monitor/DPI queries (cartographer window-sizing gaps) | `cartographer/src/window_resize.h:78` |
| `GetMonitorWidth` | 2 | 1 (cartographer) | window/monitor/DPI queries (cartographer window-sizing gaps) | `cartographer/src/window_resize.h:79` |
| `GetMonitorHeight` | 2 | 1 (cartographer) | window/monitor/DPI queries (cartographer window-sizing gaps) | `cartographer/src/window_resize.h:80` |
| `ImageDrawCircleLines` | 2 | 1 (cartographer) | CPU image API: image.h is stb decode/encode only; manipulation/creation/colors missing (UnloadImage = RAII gap) | `cartographer/src/survey_station_label.h:36` |
| `DecompressData` | 2 | 2 (cartographer, pharmasea) | compression helpers for save/codec blobs | `cartographer/src/map/map_save.cpp:311` |
| `ImageCrop` | 2 | 2 (cartographer, wm_afterhours) | CPU image API: image.h is stb decode/encode only; manipulation/creation/colors missing (UnloadImage = RAII gap) | `cartographer/src/map/map_session_systems.cpp:1375` |
| `GetRandomValue` | 2 | 1 (kart-afterhours) | no public wrapper found on main 0e9da886 | `kart-afterhours/src/map_system.h:68` |
| `DrawCircleSector` | 2 | 2 (kart-afterhours, pharmasea) | public raw-draw shapes API: drawing_helpers covers rounded rects + text only | `kart-afterhours/src/systems/systems.h:1079` |
| `DrawPoly` | 2 | 1 (mailboy) | public raw-draw shapes API: drawing_helpers covers rounded rects + text only | `mailboy/src/render.h:1607` |
| `UpdateCamera` | 2 | 1 (pharmasea) | 3D camera/view API: camera plugin is 2D ECS; no 3D view/billboard/ray helpers | `pharmasea/model_test.cpp:47` |
| `DrawPolyLines` | 2 | 1 (wm_afterhours) | public raw-draw shapes API: drawing_helpers covers rounded rects + text only | `wm_afterhours/src/systems/screens/PotionCrafting.h:254` |
| `ImageResizeNN` | 1 | 1 (armchair_coach) | CPU image API: image.h is stb decode/encode only; manipulation/creation/colors missing (UnloadImage = RAII gap) | `armchair_coach/puzzle/tools/afterhours_onboarding_check.cpp:125` |
| `UpdateMeshBuffer` | 1 | 1 (cartographer) | mesh builder / procedural mesh API (models.h covers file models + instancing) | `cartographer/tools/bake_cards.cpp:441` |
| `SetShapesTexture` | 1 | 1 (cartographer) | small helper; wrap on demand | `cartographer/scripts/render_probe_context.h:39` |
| `UnloadMaterial` | 1 | 1 (cartographer) | mesh builder / procedural mesh API (models.h covers file models + instancing) | `cartographer/src/model_library.h:405` |
| `AttachAudioMixedProcessor` | 1 | 1 (cartographer) | raw AudioStream/Wave API: sound_system is sample-based; streaming callbacks missing | `cartographer/src/frame_recorder.h:212` |
| `DetachAudioMixedProcessor` | 1 | 1 (cartographer) | raw AudioStream/Wave API: sound_system is sample-based; streaming callbacks missing | `cartographer/src/frame_recorder.h:302` |
| `GetScreenToWorldRayEx` | 1 | 1 (cartographer) | 3D camera/view API: camera plugin is 2D ECS; no 3D view/billboard/ray helpers | `cartographer/src/editor_systems.cpp:1581` |
| `GenImageGradientRadial` | 1 | 1 (cartographer) | CPU image API: image.h is stb decode/encode only; manipulation/creation/colors missing (UnloadImage = RAII gap) | `cartographer/src/tool_registry.h:797` |
| `ImageDrawLineEx` | 1 | 1 (cartographer) | CPU image API: image.h is stb decode/encode only; manipulation/creation/colors missing (UnloadImage = RAII gap) | `cartographer/src/tool_registry.h:1142` |
| `GenMeshCylinder` | 1 | 1 (cartographer) | mesh builder / procedural mesh API (models.h covers file models + instancing) | `cartographer/src/tool_registry.h:1220` |
| `ImageFromImage` | 1 | 1 (cartographer) | CPU image API: image.h is stb decode/encode only; manipulation/creation/colors missing (UnloadImage = RAII gap) | `cartographer/src/menu_systems.cpp:196` |
| `DrawMeshInstanced` | 1 | 1 (cartographer) | public raw-draw shapes API: drawing_helpers covers rounded rects + text only | `cartographer/src/instanced_draw.cpp:220` |
| `GetMonitorPosition` | 1 | 1 (cartographer) | window/monitor/DPI queries (cartographer window-sizing gaps) | `cartographer/src/window_resize.h:113` |
| `SetWindowPosition` | 1 | 1 (cartographer) | window/monitor/DPI queries (cartographer window-sizing gaps) | `cartographer/src/window_resize.h:121` |
| `DrawSplineSegmentBezierQuadratic` | 1 | 1 (cartographer) | public raw-draw shapes API: drawing_helpers covers rounded rects + text only | `cartographer/src/journal_render.cpp:397` |
| `ImageDrawText` | 1 | 1 (cartographer) | CPU image API: image.h is stb decode/encode only; manipulation/creation/colors missing (UnloadImage = RAII gap) | `cartographer/src/survey_station_label.h:47` |
| `CompressData` | 1 | 1 (cartographer) | compression helpers for save/codec blobs | `cartographer/src/map/map_save.cpp:162` |
| `DrawTriangleFan` | 1 | 1 (cartographer) | public raw-draw shapes API: drawing_helpers covers rounded rects + text only | `cartographer/src/map/footsteps.cpp:76` |
| `GetRayCollisionSphere` | 1 | 1 (cartographer) | 3D camera/view API: camera plugin is 2D ECS; no 3D view/billboard/ray helpers | `cartographer/src/systems/RenderLensFlareSystem.h:42` |
| `GetWindowPosition` | 1 | 1 (cartographer) | window/monitor/DPI queries (cartographer window-sizing gaps) | `cartographer/src/e2e/e2e_render_commands.cpp:638` |
| `DrawTriangleLines` | 1 | 1 (kart-afterhours) | public raw-draw shapes API: drawing_helpers covers rounded rects + text only | `kart-afterhours/src/systems/systems.h:2250` |
| `UnloadWave` | 1 | 1 (mailboy) | raw AudioStream/Wave API: sound_system is sample-based; streaming callbacks missing | `mailboy/src/audio.h:40` |
| `ImageTextEx` | 1 | 1 (mailboy) | CPU image API: image.h is stb decode/encode only; manipulation/creation/colors missing (UnloadImage = RAII gap) | `mailboy/src/render.h:188` |
| `DrawGrid` | 1 | 1 (pharmasea) | 3D primitive draws: drawing_helpers_3d.h is empty; models.h covers file models only | `pharmasea/model_test.cpp:88` |
| `DrawCubeWiresV` | 1 | 1 (pharmasea) | 3D primitive draws: drawing_helpers_3d.h is empty; models.h covers file models only | `pharmasea/src/text_util.h:76` |
| `LoadModelAnimations` | 1 | 1 (pharmasea) | mesh builder / procedural mesh API (models.h covers file models + instancing) | `pharmasea/src/libraries/anim_library.h:77` |
| `UnloadModelAnimation` | 1 | 1 (pharmasea) | mesh builder / procedural mesh API (models.h covers file models + instancing) | `pharmasea/src/libraries/anim_library.h:82` |
| `DrawBillboardRec` | 1 | 1 (pharmasea) | 3D primitive draws: drawing_helpers_3d.h is empty; models.h covers file models only | `pharmasea/src/system/rendering/rendering_system.cpp:60` |
| `DrawCylinder` | 1 | 1 (pharmasea) | 3D primitive draws: drawing_helpers_3d.h is empty; models.h covers file models only | `pharmasea/src/system/rendering/rendering_system.cpp:1492` |
| `Fade` | 1 | 1 (prime_pressure) | small helper; wrap on demand | `prime_pressure/src/systems/RenderDebugOverlaySystem.h:19` |
| `ImageDraw` | 1 | 1 (wm_afterhours) | CPU image API: image.h is stb decode/encode only; manipulation/creation/colors missing (UnloadImage = RAII gap) | `wm_afterhours/src/systems/screens/WidgetGapGallery.h:47` |
| `ImageColorContrast` | 1 | 1 (wm_afterhours) | CPU image API: image.h is stb decode/encode only; manipulation/creation/colors missing (UnloadImage = RAII gap) | `wm_afterhours/src/systems/screens/GuessWhoLab.h:169` |
| `SetRandomSeed` | 1 | 1 (wordproc) | small helper; wrap on demand | `wordproc/emsdk/node/24.19.0_64bit/include/node/v8-platform.h:811` |
| `GenImageChecked` | 1 | 1 (afterhours(examples+tests)) | CPU image API: image.h is stb decode/encode only; manipulation/creation/colors missing (UnloadImage = RAII gap) | `afterhours(examples+tests)/examples/imm_visual_check.cpp:222` |
| `TakeScreenshot` | 1 | 1 (afterhours(examples+tests)) | no public wrapper found on main 0e9da886 | `afterhours(examples+tests)/examples/calendar_stress_test.cpp:439` |
| `LoadAudioStream` | 1 | 1 (afterhours(examples+tests)) | raw AudioStream/Wave API: sound_system is sample-based; streaming callbacks missing | `afterhours(examples+tests)/tests/audio_stream_test.cpp:61` |
| `IsAudioStreamValid` | 1 | 1 (afterhours(examples+tests)) | raw AudioStream/Wave API: sound_system is sample-based; streaming callbacks missing | `afterhours(examples+tests)/tests/audio_stream_test.cpp:70` |
| `UnloadAudioStream` | 1 | 1 (afterhours(examples+tests)) | raw AudioStream/Wave API: sound_system is sample-based; streaming callbacks missing | `afterhours(examples+tests)/tests/audio_stream_test.cpp:71` |
| `SetAudioStreamCallback` | 1 | 1 (afterhours(examples+tests)) | raw AudioStream/Wave API: sound_system is sample-based; streaming callbacks missing | `afterhours(examples+tests)/tests/audio_stream_test.cpp:76` |
| `PlayAudioStream` | 1 | 1 (afterhours(examples+tests)) | raw AudioStream/Wave API: sound_system is sample-based; streaming callbacks missing | `afterhours(examples+tests)/tests/audio_stream_test.cpp:79` |
| `PauseAudioStream` | 1 | 1 (afterhours(examples+tests)) | raw AudioStream/Wave API: sound_system is sample-based; streaming callbacks missing | `afterhours(examples+tests)/tests/audio_stream_test.cpp:80` |
| `ResumeAudioStream` | 1 | 1 (afterhours(examples+tests)) | raw AudioStream/Wave API: sound_system is sample-based; streaming callbacks missing | `afterhours(examples+tests)/tests/audio_stream_test.cpp:81` |
| `StopAudioStream` | 1 | 1 (afterhours(examples+tests)) | raw AudioStream/Wave API: sound_system is sample-based; streaming callbacks missing | `afterhours(examples+tests)/tests/audio_stream_test.cpp:82` |
| `IsAudioStreamPlaying` | 1 | 1 (afterhours(examples+tests)) | raw AudioStream/Wave API: sound_system is sample-based; streaming callbacks missing | `afterhours(examples+tests)/tests/audio_stream_test.cpp:83` |

## Partial — wrapper exists but incomplete (finish these)

| Function | Calls | Projects | Note | Example |
|---|---:|---|---|---|
| `GetShaderLocation` | 348 | 7 (MyNameChef, armchair_coach, break-ross, cartographer, kart-afterhours, pharmasea, template) | graphics::get_shader_location exists; Effect caches locations — bypassed because Effect is fs-only file load with float/vec2/vec3/color sets only. Needs: vs+fs load, texture/vec4/matrix/int sets (#314), attrib locations | `armchair_coach/src/game_loop.cpp:107` |
| `SetShaderValue` | 303 | 7 (MyNameChef, armchair_coach, break-ross, cartographer, kart-afterhours, pharmasea, template) | graphics::set_shader_value exists; Effect dedups uploads — same Effect completeness gap as GetShaderLocation | `armchair_coach/src/game_loop.cpp:109` |
| `SetTextureFilter` | 103 | 8 (armchair_coach, break-ross, cartographer, kart-afterhours, mailboy, pharmasea, template, wm_afterhours) | only set_render_texture_filter exists; plain Texture filter missing | `armchair_coach/src/game_loop.cpp:101` |
| `DrawTexturePro` | 87 | 7 (MyNameChef, break-ross, cartographer, kart-afterhours, pharmasea, prime_pressure, wm_afterhours) | texture_manager sprite draw only; no public raw texture-pro draw | `break-ross/src/render_backend.h:47` |
| `BeginTextureMode` | 79 | 8 (MyNameChef, afterhours(examples+tests), break-ross, cartographer, kart-afterhours, pharmasea, prime_pressure, wm_afterhours) | effects/screen_transition internal; #308 | `break-ross/src/render_backend.h:10` |
| `LoadRenderTexture` | 76 | 8 (MyNameChef, afterhours(examples+tests), break-ross, cartographer, kart-afterhours, pharmasea, prime_pressure, wm_afterhours) | no public RAII render target; #308 (rework) is the vehicle | `break-ross/src/game.cpp:53` |
| `LoadTexture` | 70 | 8 (MyNameChef, break-ross, cartographer, kart-afterhours, pharmasea, prime_pressure, wm_afterhours, wordproc) | backend load_texture_from_rgba only; no RAII file-texture load in public API | `break-ross/src/render_backend.h:53` |
| `EndTextureMode` | 64 | 8 (MyNameChef, afterhours(examples+tests), break-ross, cartographer, kart-afterhours, pharmasea, prime_pressure, wm_afterhours) | effects/screen_transition internal; #308 | `break-ross/src/render_backend.h:14` |
| `DrawTriangle` | 58 | 5 (cartographer, kart-afterhours, mailboy, prime_pressure, wm_afterhours) | border_rendering-internal only; no public raw-draw triangle | `cartographer/src/letter_systems.cpp:380` |
| `UnloadRenderTexture` | 55 | 7 (MyNameChef, afterhours(examples+tests), cartographer, kart-afterhours, pharmasea, prime_pressure, wm_afterhours) | manual; #308 RAII | `cartographer/tools/bake_cards.cpp:464` |
| `LoadTextureFromImage` | 54 | 8 (afterhours(examples+tests), armchair_coach, break-ross, cartographer, kart-afterhours, mailboy, pharmasea, wm_afterhours) | backend upload only; no Image->Texture RAII bridge | `armchair_coach/puzzle/src/gif_export.cpp:139` |
| `UnloadTexture` | 38 | 5 (afterhours(examples+tests), break-ross, cartographer, pharmasea, wm_afterhours) | manual unload; no RAII Texture type | `break-ross/src/render_backend.h:57` |
| `IsAudioDeviceReady` | 34 | 8 (MyNameChef, afterhours(examples+tests), break-ross, cartographer, kart-afterhours, mailboy, prime_pressure, wm_afterhours) | no public audio-ready query | `break-ross/src/preload.cpp:48` |
| `GetFontDefault` | 31 | 4 (MyNameChef, afterhours(examples+tests), cartographer, prime_pressure) | font_helper default font exists; raw GetFontDefault bypasses headless-safe load (G-P10) | `cartographer/src/map_studio.cpp:133` |
| `SetTextureWrap` | 23 | 2 (cartographer, mailboy) | effects-internal only; no public texture wrap setter | `cartographer/docs/graphics-review-2026-10-04/evidence/rendering/sun-fixed/new-source/src/render_pipeline.cpp:80` |
| `UnloadSound` | 18 | 4 (MyNameChef, afterhours(examples+tests), mailboy, voice_ah) | sound library owns sounds; raw unload partial | `mailboy/src/audio.h:1144` |
| `EndScissorMode` | 16 | 4 (MyNameChef, break-ross, cartographer, pharmasea) | rendering-internal; no public scoped scissor | `break-ross/src/render_backend.h:65` |
| `InitAudioDevice` | 15 | 10 (MyNameChef, afterhours(examples+tests), break-ross, cartographer, kart-afterhours, mailboy, pharmasea, prime_pressure, voice_ah, wm_afterhours) | sound_system install owns device in principle; lifecycle contract unclear — consumers still init manually | `break-ross/src/preload.cpp:47` |
| `FileExists` | 14 | 3 (afterhours(examples+tests), cartographer, wordproc) | files plugin (is_regular_file etc.) — adoption + raw-data helpers | `cartographer/docs/graphics-review-2026-10-04/evidence/rendering/sun-fixed/new-source/src/render_pipeline.cpp:76` |
| `SetShaderValueV` | 14 | 2 (cartographer, pharmasea) | missing on main; #314 routes vec4 through dedup | `cartographer/src/water_sim.h:258` |
| `GenTextureMipmaps` | 13 | 3 (armchair_coach, cartographer, pharmasea) | missing texture mipmap helper | `armchair_coach/puzzle/src/font_loading.h:14` |
| `BeginBlendMode` | 13 | 3 (armchair_coach, cartographer, wm_afterhours) | blend::Mode + backend setter exist; no scoped public blend guard | `armchair_coach/puzzle/src/systems/feed_capture.cpp:70` |
| `EndBlendMode` | 13 | 3 (armchair_coach, cartographer, wm_afterhours) | blend::Mode exists; no scoped public blend guard | `armchair_coach/puzzle/src/systems/feed_capture.cpp:72` |
| `DrawRing` | 12 | 4 (armchair_coach, cartographer, mailboy, wm_afterhours) | rendering-internal only; no public raw-draw ring | `armchair_coach/puzzle/src/hot_reload.h:253` |
| `SetShaderValueTexture` | 12 | 3 (break-ross, cartographer, kart-afterhours) | missing on main; #314 adds texture uniforms | `break-ross/src/render_backend.h:89` |
| `CloseAudioDevice` | 11 | 9 (MyNameChef, afterhours(examples+tests), break-ross, kart-afterhours, mailboy, pharmasea, prime_pressure, voice_ah, wm_afterhours) | sound_system lifecycle; contract unclear | `break-ross/src/preload.cpp:84` |
| `DrawEllipse` | 11 | 2 (cartographer, webhelper) | rendering-internal only | `cartographer/src/menu_systems.cpp:473` |
| `UnloadFont` | 10 | 4 (armchair_coach, cartographer, pharmasea, wm_afterhours) | font_helper owns fonts; raw Font unload partial | `armchair_coach/puzzle/tools/afterhours_onboarding_check.cpp:132` |
| `DrawTextureRec` | 8 | 7 (armchair_coach, break-ross, kart-afterhours, pharmasea, template, webhelper, wordproc) | texture_manager sprite draw only | `armchair_coach/src/game_loop.cpp:159` |
| `DrawTexture` | 8 | 4 (MyNameChef, break-ross, cartographer, wordproc) | texture_manager sprite draw only | `break-ross/src/render_backend.h:37` |
| `DrawTextureEx` | 8 | 2 (MyNameChef, pharmasea) | texture_manager sprite draw only | `MyNameChef/src/render_backend.h:85` |
| `IsSoundPlaying` | 7 | 3 (MyNameChef, afterhours(examples+tests), armchair_coach) | sound_system is_playing by name; raw handle query partial | `armchair_coach/puzzle/src/sfx.cpp:174` |
| `LoadFontEx` | 7 | 2 (cartographer, pharmasea) | font_helper load_font (headless-safe path G-P10) | `cartographer/src/letter_systems.cpp:31` |
| `LoadSound` | 7 | 3 (MyNameChef, afterhours(examples+tests), cartographer) | sound library loads by name/path; raw Sound load partial | `cartographer/src/journal_settings.cpp:84` |
| `GetGlyphIndex` | 6 | 2 (armchair_coach, pharmasea) | font glyph query partial | `armchair_coach/puzzle/tools/afterhours_onboarding_check.cpp:101` |
| `BeginScissorMode` | 6 | 4 (MyNameChef, break-ross, cartographer, pharmasea) | rendering-internal; no public scoped scissor | `break-ross/src/render_backend.h:61` |
| `DrawFPS` | 6 | 5 (MyNameChef, break-ross, kart-afterhours, pharmasea, tetr-afterhours) | frame_rate_stats exists; no draw_fps helper | `break-ross/src/systems/RenderFPS.h:14` |
| `LoadShaderFromMemory` | 6 | 3 (afterhours(examples+tests), cartographer, mailboy) | missing; Effect loads from file only | `cartographer/tools/bake_cards.cpp:421` |
| `EnableCursor` | 6 | 1 (cartographer) | cursor_mode covers visibility modes partially | `cartographer/src/input_action.h:629` |
| `GetShaderLocationAttrib` | 6 | 1 (cartographer) | missing; needed by custom vertex shaders | `cartographer/src/impostor_cards.cpp:448` |
| `DrawRingLines` | 6 | 2 (cartographer, mailboy) | missing public raw-draw ring lines | `cartographer/src/menu_systems.cpp:503` |
| `StopSound` | 6 | 3 (afterhours(examples+tests), kart-afterhours, voice_ah) | sound_system stop exists by name/pool; raw Sound handle ops partial | `kart-afterhours/src/intro.cpp:74` |
| `IsFileExtension` | 6 | 1 (pharmasea) | files helpers partial | `pharmasea/model_test.cpp:56` |
| `GetGamepadAxisMovement` | 6 | 2 (afterhours(examples+tests), pharmasea) | input_system get_gamepad_axis_mvt is internal; public axis + activation edges missing (Top-25 #3) | `pharmasea/src/camera.cpp:105` |
| `GetCodepoint` | 6 | 1 (pharmasea) | text_input utils partial | `pharmasea/src/text_util.h:140` |
| `UpdateTexture` | 5 | 2 (break-ross, cartographer) | backend texture update helpers exist (texture_rgba_io); public update API incomplete | `break-ross/src/render_backend.h:108` |
| `LoadSoundFromWave` | 5 | 4 (afterhours(examples+tests), cartographer, mailboy, voice_ah) | load_sound_from_samples exists; Wave interop partial | `cartographer/src/birdsong.h:238` |
| `LoadSoundAlias` | 5 | 2 (afterhours(examples+tests), cartographer) | sound aliases exist in sound_system; raw alias partial | `cartographer/src/sound_triggers.cpp:816` |
| `UnloadMusicStream` | 5 | 2 (MyNameChef, afterhours(examples+tests)) | music wrappers partial | `MyNameChef/src/music_library.h:57` |
| `LoadFont` | 4 | 2 (break-ross, prime_pressure) | font_helper load_font (headless-safe path G-P10) | `break-ross/src/game.cpp:57` |
| `SetLoadFileDataCallback` | 4 | 1 (cartographer) | missing load-callback seam (pak/virtual FS) | `cartographer/src/asset_pack.cpp:432` |
| `SetTraceLogCallback` | 4 | 2 (cartographer, wm_afterhours) | logging route (#480) partial | `cartographer/src/frame_recorder.h:203` |
| `SetShaderValueMatrix` | 4 | 1 (cartographer) | missing on main; #314 adds matrix uniforms | `cartographer/src/render_pipeline.cpp:361` |
| `LoadFileText` | 4 | 2 (afterhours(examples+tests), cartographer) | files::read_string partial | `cartographer/src/shadow_pass.cpp:647` |
| `UnloadFileText` | 4 | 2 (afterhours(examples+tests), cartographer) | files partial | `cartographer/src/shadow_pass.cpp:652` |
| `UnloadSoundAlias` | 4 | 2 (afterhours(examples+tests), cartographer) | sound aliases partial | `cartographer/src/sound_triggers.cpp:785` |
| `UpdateMusicStream` | 4 | 2 (MyNameChef, afterhours(examples+tests)) | music wrappers (#475) cover play/pause/seek; update pump ownership unclear | `MyNameChef/src/sound_systems.cpp:110` |
| `SetLoadFileTextCallback` | 3 | 1 (cartographer) | missing load-callback seam | `cartographer/src/asset_pack.cpp:433` |
| `SetMusicPitch` | 3 | 1 (cartographer) | music pitch missing (#475 covers pause/pitch/pan/seek per merged PR — verify adoption) | `cartographer/src/sound_triggers.cpp:184` |
| `PauseMusicStream` | 3 | 1 (cartographer) | music wrappers partial | `cartographer/src/sound_triggers.cpp:242` |
| `UpdateTextureRec` | 3 | 1 (cartographer) | partial texture update API | `cartographer/src/map/map_lasso.cpp:152` |
| `StopMusicStream` | 3 | 1 (afterhours(examples+tests)) | music wrappers partial | `afterhours(examples+tests)/tests/caption_test.cpp:45` |
| `HideCursor` | 2 | 1 (cartographer) | cursor_mode partial | `cartographer/src/letter_systems.cpp:213` |
| `ShowCursor` | 2 | 1 (cartographer) | cursor_mode partial | `cartographer/src/letter_systems.cpp:216` |
| `SetMusicPan` | 2 | 1 (cartographer) | music pan — verify #475 adoption | `cartographer/src/sound_triggers.cpp:238` |
| `LoadFileData` | 2 | 2 (kart-afterhours, pharmasea) | files read helpers partial; raw data + callbacks missing | `kart-afterhours/src/preload.cpp:150` |
| `LoadFontData` | 2 | 2 (kart-afterhours, pharmasea) | font_helper load paths exist; raw atlas data partial | `kart-afterhours/src/preload.cpp:157` |
| `GenImageFontAtlas` | 2 | 2 (kart-afterhours, pharmasea) | font atlas generation partial (font_catalog/coverage) | `kart-afterhours/src/preload.cpp:158` |
| `UnloadFileData` | 2 | 2 (kart-afterhours, pharmasea) | files partial | `kart-afterhours/src/preload.cpp:163` |
| `IsMusicStreamPlaying` | 2 | 2 (MyNameChef, pharmasea) | music wrappers partial | `MyNameChef/src/sound_systems.cpp:109` |
| `PauseSound` | 2 | 1 (afterhours(examples+tests)) | sound_system pause partial | `afterhours(examples+tests)/tests/audio_plugin_test.cpp:63` |
| `ResumeSound` | 2 | 1 (afterhours(examples+tests)) | sound_system resume partial | `afterhours(examples+tests)/tests/audio_plugin_test.cpp:64` |
| `IsCursorHidden` | 1 | 1 (cartographer) | cursor_mode partial | `cartographer/src/input_action.h:623` |
| `DisableCursor` | 1 | 1 (cartographer) | cursor_mode covers visibility modes partially | `cartographer/src/input_action.h:626` |
| `LoadMusicStreamFromMemory` | 1 | 1 (cartographer) | music from-memory missing | `cartographer/src/sound_triggers.cpp:65` |
| `GetMusicTimePlayed` | 1 | 1 (cartographer) | music wrappers partial | `cartographer/src/sound_triggers.cpp:307` |
| `GetGamepadName` | 1 | 1 (cartographer) | partial gamepad info API | `cartographer/src/game_loop.cpp:474` |
| `DirectoryExists` | 1 | 1 (cartographer) | files plugin — adoption | `cartographer/src/e2e/e2e_commands.h:248` |
| `IsFileDropped` | 1 | 1 (pharmasea) | file_drop.h exists; verify dropped-files flow adoption | `pharmasea/model_test.cpp:51` |
| `LoadDroppedFiles` | 1 | 1 (pharmasea) | file_drop.h partial | `pharmasea/model_test.cpp:52` |
| `UnloadDroppedFiles` | 1 | 1 (pharmasea) | file_drop.h partial | `pharmasea/model_test.cpp:75` |
| `LoadCodepoints` | 1 | 1 (pharmasea) | text/codepoint utils partial | `pharmasea/src/preload.cpp:117` |
| `UnloadCodepoints` | 1 | 1 (pharmasea) | text/codepoint utils partial | `pharmasea/src/preload.cpp:123` |
| `CodepointToUTF8` | 1 | 1 (afterhours(examples+tests)) | text_input utils codepoint_to_utf8 exists | `afterhours(examples+tests)/tests/raylib_fallback_test.cpp:39` |

## Wrapped — adoption debt (migrate consumers, no new wrap needed)

| Function | Calls | Projects | Note | Example |
|---|---:|---|---|---|
| `DrawRectangleRounded` | 169 | 7 (MyNameChef, armchair_coach, cartographer, prime_pressure, tetr-afterhours, webhelper, wm_afterhours) | drawing_helpers::draw_rectangle_rounded | `armchair_coach/puzzle/src/hot_reload.h:208` |
| `DrawTextEx` | 151 | 7 (MyNameChef, break-ross, cartographer, kart-afterhours, pharmasea, prime_pressure, wm_afterhours) | drawing_helpers::draw_text_ex | `break-ross/src/systems/RenderGameUI.h:42` |
| `ClearBackground` | 116 | 12 (MyNameChef, afterhours(examples+tests), armchair_coach, break-ross, cartographer, kart-afterhours, pharmasea, prime_pressure, template, tetr-afterhours, webhelper, wm_afterhours) | graphics::clear_background / frame clear in run loop | `armchair_coach/src/systems.cpp:15` |
| `DrawRectangleRoundedLinesEx` | 61 | 3 (armchair_coach, cartographer, wm_afterhours) | drawing_helpers::draw_rectangle_rounded_lines_ex | `armchair_coach/puzzle/src/hot_reload.h:209` |
| `GetTime` | 60 | 6 (MyNameChef, cartographer, kart-afterhours, prime_pressure, webhelper, wordproc) | graphics::get_time / elapsed helpers | `cartographer/docs/graphics-review-2026-10-04/evidence/map/21-brush-final/source-untracked/src/animation_clock.h:14` |
| `MeasureTextEx` | 59 | 7 (MyNameChef, afterhours(examples+tests), armchair_coach, cartographer, pharmasea, prime_pressure, wm_afterhours) | measure_text (estimate fallback; #476 bypass noted in gaps) | `armchair_coach/puzzle/src/systems/intro_systems.cpp:85` |
| `DrawText` | 55 | 12 (MyNameChef, armchair_coach, break-ross, cartographer, kart-afterhours, pharmasea, prime_pressure, template, tetr-afterhours, webhelper, wm_afterhours, wordproc) | drawing_helpers draw_text_ex / UI text | `armchair_coach/puzzle/src/hot_reload.h:210` |
| `LoadShader` | 43 | 8 (MyNameChef, armchair_coach, break-ross, cartographer, kart-afterhours, pharmasea, template, wordproc) | graphics::load_shader / Effect::load | `armchair_coach/src/game_loop.cpp:106` |
| `IsKeyPressed` | 42 | 10 (MyNameChef, afterhours(examples+tests), armchair_coach, break-ross, cartographer, pharmasea, prime_pressure, template, webhelper, wm_afterhours) | input_system::is_key_pressed | `armchair_coach/src/game_loop.cpp:150` |
| `GetScreenWidth` | 38 | 8 (MyNameChef, armchair_coach, break-ross, cartographer, kart-afterhours, pharmasea, prime_pressure, wm_afterhours) | graphics::get_screen_width | `armchair_coach/puzzle/tools/wire_drag_input.c:42` |
| `UnloadShader` | 34 | 6 (afterhours(examples+tests), armchair_coach, break-ross, cartographer, pharmasea, template) | graphics::unload_shader / Effect RAII | `armchair_coach/src/game_loop.cpp:194` |
| `GetScreenHeight` | 33 | 8 (MyNameChef, armchair_coach, break-ross, cartographer, kart-afterhours, pharmasea, prime_pressure, wm_afterhours) | graphics::get_screen_height | `armchair_coach/puzzle/tools/wire_drag_input.c:42` |
| `BeginShaderMode` | 30 | 7 (MyNameChef, armchair_coach, break-ross, cartographer, kart-afterhours, pharmasea, template) | graphics::begin_shader_mode / Effect | `armchair_coach/src/game_loop.cpp:158` |
| `EndShaderMode` | 29 | 7 (MyNameChef, armchair_coach, break-ross, cartographer, kart-afterhours, pharmasea, template) | graphics::end_shader_mode / Effect | `armchair_coach/src/game_loop.cpp:163` |
| `EndDrawing` | 25 | 12 (MyNameChef, afterhours(examples+tests), armchair_coach, break-ross, cartographer, kart-afterhours, pharmasea, prime_pressure, template, tetr-afterhours, webhelper, wm_afterhours) | owned by graphics::run / game::run frame bracket | `armchair_coach/puzzle/tools/wire_drag_input.c:78` |
| `MeasureText` | 25 | 8 (MyNameChef, armchair_coach, cartographer, kart-afterhours, pharmasea, template, webhelper, wm_afterhours) | measure_text (estimate fallback) | `armchair_coach/puzzle/src/hot_reload.h:201` |
| `LoadImage` | 25 | 5 (afterhours(examples+tests), armchair_coach, cartographer, pharmasea, wm_afterhours) | image::load_image (stb decode) — raylib Image interop still raw | `armchair_coach/puzzle/src/systems/level_loading.cpp:84` |
| `IsKeyDown` | 25 | 6 (afterhours(examples+tests), break-ross, cartographer, pharmasea, prime_pressure, wm_afterhours) | input_system::is_key_down | `break-ross/src/input_wrapper.h:20` |
| `BeginDrawing` | 24 | 12 (MyNameChef, afterhours(examples+tests), armchair_coach, break-ross, cartographer, kart-afterhours, pharmasea, prime_pressure, template, tetr-afterhours, webhelper, wm_afterhours) | owned by graphics::run / game::run frame bracket | `armchair_coach/src/game_loop.cpp:155` |
| `WindowShouldClose` | 23 | 11 (MyNameChef, armchair_coach, break-ross, cartographer, kart-afterhours, pharmasea, prime_pressure, template, tetr-afterhours, webhelper, wm_afterhours) | graphics::window_should_close / run loop | `armchair_coach/src/game_loop.cpp:133` |
| `SetTraceLogLevel` | 23 | 6 (MyNameChef, afterhours(examples+tests), break-ross, cartographer, prime_pressure, wm_afterhours) | graphics::set_trace_log_level (#480 routing) | `break-ross/src/preload.cpp:43` |
| `InitWindow` | 22 | 8 (MyNameChef, afterhours(examples+tests), break-ross, cartographer, pharmasea, prime_pressure, tetr-afterhours, wm_afterhours) | graphics::init_window / run owns window | `break-ross/src/preload.cpp:38` |
| `CloseWindow` | 22 | 8 (MyNameChef, afterhours(examples+tests), break-ross, cartographer, pharmasea, prime_pressure, tetr-afterhours, wm_afterhours) | graphics::close_window / run owns window | `break-ross/src/preload.cpp:87` |
| `UnloadModel` | 22 | 3 (afterhours(examples+tests), cartographer, pharmasea) | models::unload_model | `cartographer/tools/bake_cards.cpp:460` |
| `GetFrameTime` | 21 | 9 (MyNameChef, afterhours(examples+tests), break-ross, cartographer, kart-afterhours, pharmasea, prime_pressure, tetr-afterhours, wm_afterhours) | graphics::get_frame_time / dt in systems | `break-ross/src/game.cpp:127` |
| `SetMasterVolume` | 20 | 7 (MyNameChef, afterhours(examples+tests), break-ross, kart-afterhours, mailboy, prime_pressure, wm_afterhours) | sound_system master volume | `break-ross/src/preload.cpp:51` |
| `ExportImage` | 19 | 6 (MyNameChef, afterhours(examples+tests), armchair_coach, cartographer, kart-afterhours, wm_afterhours) | image::export_image | `armchair_coach/puzzle/tools/wire_drag_input.c:84` |
| `DrawRectangleGradientV` | 19 | 3 (cartographer, prime_pressure, wm_afterhours) | draw_rectangle_gradient_v (backend helpers) | `cartographer/src/menu_loading.cpp:92` |
| `EndMode2D` | 18 | 3 (MyNameChef, cartographer, kart-afterhours) | graphics::end_mode_2d / camera plugin | `cartographer/src/menu_systems.cpp:433` |
| `IsWindowFullscreen` | 17 | 8 (MyNameChef, armchair_coach, break-ross, cartographer, kart-afterhours, pharmasea, prime_pressure, wm_afterhours) | graphics::is_window_fullscreen | `armchair_coach/puzzle/src/game_loop.cpp:174` |
| `PlaySound` | 16 | 7 (MyNameChef, afterhours(examples+tests), armchair_coach, cartographer, mailboy, pharmasea, voice_ah) | sound_system play_sound / play by name | `armchair_coach/puzzle/src/sfx.cpp:175` |
| `ToggleFullscreen` | 15 | 8 (MyNameChef, armchair_coach, break-ross, cartographer, kart-afterhours, pharmasea, prime_pressure, wm_afterhours) | graphics::toggle_fullscreen | `armchair_coach/puzzle/src/game_loop.cpp:178` |
| `SetExitKey` | 15 | 10 (MyNameChef, armchair_coach, break-ross, cartographer, kart-afterhours, pharmasea, prime_pressure, template, webhelper, wm_afterhours) | graphics::set_exit_key | `armchair_coach/src/game_loop.cpp:118` |
| `SetTargetFPS` | 14 | 9 (MyNameChef, afterhours(examples+tests), armchair_coach, break-ross, cartographer, pharmasea, prime_pressure, tetr-afterhours, wm_afterhours) | graphics::set_target_fps / RunConfig | `armchair_coach/puzzle/tools/wire_drag_input.c:62` |
| `SetSoundVolume` | 12 | 6 (MyNameChef, afterhours(examples+tests), armchair_coach, cartographer, kart-afterhours, mailboy) | sound_system per-sound volume | `armchair_coach/puzzle/src/sfx.cpp:173` |
| `IsWindowReady` | 12 | 6 (MyNameChef, afterhours(examples+tests), break-ross, cartographer, prime_pressure, wm_afterhours) | graphics::is_window_ready | `break-ross/src/preload.cpp:86` |
| `SetConfigFlags` | 12 | 5 (MyNameChef, afterhours(examples+tests), cartographer, prime_pressure, wm_afterhours) | graphics::set_config_flags / RunConfig | `cartographer/tools/bake_cards.cpp:415` |
| `LoadModel` | 11 | 3 (afterhours(examples+tests), cartographer, pharmasea) | models::load_model / ModelLibrary | `cartographer/tools/bake_cards.cpp:431` |
| `SetWindowState` | 10 | 9 (MyNameChef, armchair_coach, break-ross, cartographer, pharmasea, prime_pressure, template, webhelper, wm_afterhours) | graphics::set_window_state | `armchair_coach/src/game_loop.cpp:113` |
| `GetCharPressed` | 9 | 3 (break-ross, prime_pressure, wm_afterhours) | graphics::get_char_pressed / text_input | `break-ross/src/input_wrapper.h:22` |
| `DrawModelEx` | 9 | 2 (cartographer, pharmasea) | models::draw_model with transform (model_transform) | `cartographer/docs/graphics-review-2026-10-04/evidence/rendering/invalid-sampler/hdr-dither/new-source/src/clouds.cpp:40` |
| `DrawRectangleGradientH` | 9 | 2 (cartographer, wm_afterhours) | draw_rectangle_gradient_h (backend helpers) | `cartographer/src/menu_systems.cpp:872` |
| `DrawRectangleRoundedLines` | 9 | 3 (pharmasea, prime_pressure, webhelper) | drawing_helpers rounded lines | `pharmasea/src/engine/ui/ui_internal.h:116` |
| `GetKeyPressed` | 6 | 3 (armchair_coach, cartographer, kart-afterhours) | graphics::get_key_pressed / input queue | `armchair_coach/puzzle/src/systems/intro_systems.cpp:22` |
| `ClearWindowState` | 6 | 4 (armchair_coach, cartographer, pharmasea, template) | graphics::clear_window_state | `armchair_coach/src/game_loop.cpp:115` |
| `SetSoundPitch` | 6 | 3 (afterhours(examples+tests), cartographer, mailboy) | backend SetSoundPitch via sound_system play params | `cartographer/src/sound_triggers.cpp:1251` |
| `IsMouseButtonDown` | 6 | 3 (afterhours(examples+tests), pharmasea, wm_afterhours) | input_system::is_mouse_button_down | `pharmasea/src/camera.cpp:95` |
| `IsMouseButtonPressed` | 5 | 5 (armchair_coach, break-ross, cartographer, kart-afterhours, wm_afterhours) | input_system::is_mouse_button_pressed (#479 fixes edge) | `armchair_coach/puzzle/src/systems/intro_systems.cpp:272` |
| `SetWindowSize` | 5 | 5 (MyNameChef, break-ross, cartographer, prime_pressure, wm_afterhours) | graphics::set_window_size | `break-ross/src/preload.cpp:39` |
| `DrawModel` | 5 | 2 (cartographer, pharmasea) | models::draw_model | `cartographer/tools/bake_cards.cpp:270` |
| `GetMouseDelta` | 5 | 3 (afterhours(examples+tests), cartographer, pharmasea) | input get_mouse_delta | `cartographer/src/input_action.h:559` |
| `BeginMode2D` | 5 | 3 (MyNameChef, cartographer, kart-afterhours) | graphics::begin_mode_2d / camera plugin | `cartographer/src/menu_internal.h:185` |
| `SetMusicVolume` | 5 | 2 (MyNameChef, afterhours(examples+tests)) | sound_system music volume (#475) | `MyNameChef/src/music_library.h:52` |
| `GetMousePosition` | 4 | 4 (break-ross, cartographer, pharmasea, wm_afterhours) | graphics::get_mouse_position / input | `break-ross/src/systems/RenderGameUI.h:100` |
| `IsGamepadAvailable` | 4 | 2 (afterhours(examples+tests), cartographer) | input_system gamepad available | `cartographer/src/input_action.h:639` |
| `SetSoundPan` | 4 | 2 (afterhours(examples+tests), cartographer) | backend SetSoundPan via sound_system play params | `cartographer/src/sound_triggers.cpp:1439` |
| `GetWorldToScreen2D` | 3 | 1 (armchair_coach) | graphics::get_world_to_screen_2d | `armchair_coach/puzzle/tools/wire_drag_input.c:41` |
| `ToggleBorderlessWindowed` | 3 | 2 (armchair_coach, cartographer) | graphics::toggle_borderless_windowed | `armchair_coach/puzzle/src/game_loop.cpp:179` |
| `SetWindowMinSize` | 3 | 3 (armchair_coach, cartographer, template) | graphics::set_window_min_size | `armchair_coach/src/game_loop.cpp:95` |
| `GetMouseWheelMove` | 3 | 3 (cartographer, pharmasea, wm_afterhours) | graphics::get_mouse_wheel_move | `cartographer/src/journal_settings.cpp:869` |
| `IsGamepadButtonDown` | 3 | 2 (afterhours(examples+tests), pharmasea) | input_system gamepad buttons | `pharmasea/src/engine/input_helper.cpp:73` |
| `IsGamepadButtonPressed` | 3 | 2 (afterhours(examples+tests), pharmasea) | input_system gamepad buttons | `pharmasea/src/engine/input_helper.cpp:77` |
| `SetGamepadMappings` | 2 | 2 (afterhours(examples+tests), pharmasea) | input_system mappings | `pharmasea/src/engine/graphics.h:143` |
| `IsKeyPressedRepeat` | 2 | 1 (afterhours(examples+tests)) | input_system::is_key_pressed_repeat | `afterhours(examples+tests)/tests/input_enum_actions_test.cpp:14` |
| `GetScreenToWorld2D` | 1 | 1 (armchair_coach) | graphics::get_screen_to_world_2d | `armchair_coach/puzzle/tools/wire_drag_input.c:15` |
| `SetClipboardText` | 1 | 1 (pharmasea) | clipboard plugin | `pharmasea/src/engine/graphics.h:108` |
| `GetClipboardText` | 1 | 1 (pharmasea) | clipboard plugin | `pharmasea/src/engine/graphics.h:112` |
| `IsMouseButtonReleased` | 1 | 1 (wm_afterhours) | input_system::is_mouse_button_released | `wm_afterhours/src/external.h:48` |
| `IsMouseButtonUp` | 1 | 1 (wm_afterhours) | input_system::is_mouse_button_up | `wm_afterhours/src/external.h:50` |
| `GetMasterVolume` | 1 | 1 (afterhours(examples+tests)) | sound_system master volume | `afterhours(examples+tests)/tests/sound_playback_test.cpp:35` |

## Raylib types used directly (`raylib::Type`)

`Color` (1458), `Vector2` (834), `Rectangle` (643), `Texture2D` (302), `Matrix` (240), `Image` (220), `Shader` (144), `RenderTexture2D` (139), `Font` (121), `Model` (107), `Mesh` (94), `BoundingBox` (76), `Material` (63), `Camera3D` (52), `Sound` (46), `Vector3` (43), `Ray` (32), `Vector4` (23), `RayCollision` (23), `Texture` (17), `Camera2D` (14), `Music` (10), `GlyphInfo` (5), `Quaternion` (3), `Wave` (2), `ModelAnimation` (2). Afterhours re-exports most as `*Type` aliases (Vector2Type, ColorType, TextureType, ...); type usage is an interop decision, not counted above.

