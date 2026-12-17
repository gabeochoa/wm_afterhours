# Raylib -> Afterhours gap audit

Deterministic machine-readable inventory of every `raylib::` reference under `src/`, bucketed into the seven extraction categories. Regenerate with:

```sh
python3 scripts/audit_raylib_gaps.py
```

A call site is one textual `raylib::<Name>` occurrence (type references included, e.g. `raylib::Color`). Files are repo-relative to the worktree. Categorization is the ordered rule list in the script; anything unrecognized falls back to `Window/System` and is listed at the end for review.

**Totals: 7660 call sites in 221 files, 486 distinct `raylib::` names.**

## Sites per category

| Category | Sites | Distinct names |
|---|---|---|
| 3D Geometry/Models | 497 (6.5%) | 37 |
| Shaders/RenderTargets | 2707 (35.3%) | 182 |
| 2D Primitives/Text | 2136 (27.9%) | 45 |
| Input | 355 (4.6%) | 95 |
| Audio | 72 (0.9%) | 18 |
| Window/System | 168 (2.2%) | 62 |
| Math | 1725 (22.5%) | 47 |

## What each bucket still needs from Afterhours

- **3D Geometry/Models** (497 sites): afterhours `drawing_helpers_3d` covers simple meshes; model loading, instanced draws, billboards and bounding-box helpers are still raylib-only and must be wrapped or replaced (DrawModelEx / DrawMeshInstanced / DrawBillboardPro are the biggest call-site clusters).
- **Shaders/RenderTargets** (2707 sites): shader location/value uploads, render textures and texture filtering have no afterhours abstraction; the `rl*` low-level layer (rlBegin/rlVertex3f/rlSetTexture, 300+ sites) is the deepest gap and blocks backend swap (sokol/psx) first.
- **2D Primitives/Text** (2136 sites): afterhours `draw_text`/`draw_text_ex` already cover most text draws via the shared ui_font helper; rectangle/circle/ellipse/ring primitives are still direct raylib calls (DrawRectangleRounded is the largest 2D cluster next to text).
- **Input** (355 sites): afterhours input plugin + `InputAction` mapping covers key/button polling; raw raylib key/mouse/gamepad polling remains in systems that need the wrapped `is_key_down` / mouse helpers instead.
- **Audio** (72 sites): afterhours ships no audio backend; sound/music load + streaming + positional helpers stay raylib-only (birdsong + footstep plugins already identify the cheapest extractions).
- **Window/System** (168 sites): window lifecycle, monitor/screen size, file IO, logging and miscellaneous types stay with raylib today; afterhours window_manager covers only part (resize/fullscreen) — the rest is a thin platform wrapper, low risk.
- **Math** (1725 sites): raylib Vector/Matrix/Quaternion + collision queries are pure math with no backend dependency; an afterhours math crate (or glm-style vendored math) would make them portable with a mechanical rename.

## Sites per file (top 60)

| File | Total | 3D | Shader/RT | 2D/Text | Input | Audio | Window | Math |
|---|---|---|---|---|---|---|---|---|
| `src/menu_systems.cpp` | 659 | 0 | 169 | 442 | 1 | 0 | 2 | 45 |
| `src/map/map_canvas_render.cpp` | 413 | 0 | 11 | 314 | 0 | 0 | 0 | 88 |
| `src/tool_registry.h` | 305 | 47 | 76 | 75 | 0 | 0 | 0 | 107 |
| `src/map/map_review_systems.cpp` | 227 | 5 | 38 | 123 | 6 | 6 | 0 | 49 |
| `src/journal_render.cpp` | 223 | 0 | 109 | 98 | 0 | 0 | 1 | 15 |
| `src/editor_systems.cpp` | 205 | 26 | 5 | 99 | 21 | 0 | 2 | 52 |
| `src/systems/RenderCollidablesSystem.h` | 203 | 13 | 148 | 22 | 0 | 0 | 1 | 19 |
| `src/impostor_cards.cpp` | 190 | 10 | 149 | 0 | 0 | 0 | 8 | 23 |
| `src/render_pipeline.cpp` | 183 | 0 | 164 | 7 | 0 | 0 | 7 | 5 |
| `src/input_action.h` | 177 | 0 | 0 | 0 | 171 | 0 | 0 | 6 |
| `src/entity_makers_maps.cpp` | 174 | 29 | 23 | 18 | 0 | 0 | 0 | 104 |
| `src/shadow_pass.cpp` | 169 | 20 | 98 | 1 | 0 | 0 | 7 | 43 |
| `src/gallery_systems.cpp` | 150 | 0 | 34 | 93 | 4 | 0 | 0 | 19 |
| `src/entity_makers_gym.cpp` | 137 | 19 | 77 | 11 | 0 | 0 | 0 | 30 |
| `src/entity_makers.cpp` | 132 | 15 | 114 | 1 | 0 | 0 | 0 | 2 |
| `src/debug_systems.cpp` | 126 | 31 | 0 | 78 | 4 | 0 | 0 | 13 |
| `src/map/map_loader.cpp` | 124 | 13 | 37 | 13 | 0 | 0 | 0 | 61 |
| `src/instanced_draw.cpp` | 115 | 4 | 88 | 1 | 0 | 0 | 0 | 22 |
| `src/letter_systems.cpp` | 111 | 0 | 3 | 77 | 4 | 0 | 0 | 27 |
| `src/map/map_systems_internal.h` | 108 | 0 | 27 | 36 | 5 | 0 | 0 | 40 |
| `src/map/map_session_systems.cpp` | 82 | 4 | 58 | 11 | 0 | 0 | 1 | 8 |
| `src/map/map_input_systems.cpp` | 81 | 0 | 2 | 2 | 53 | 0 | 0 | 24 |
| `src/water_surface.cpp` | 80 | 1 | 76 | 1 | 0 | 0 | 0 | 2 |
| `src/systems/WindParticlesSystem.h` | 79 | 0 | 25 | 9 | 0 | 0 | 0 | 45 |
| `src/map/map_grading.cpp` | 73 | 0 | 16 | 13 | 0 | 0 | 2 | 42 |
| `src/systems/RenderSurveyScopeSystem.h` | 73 | 3 | 57 | 11 | 0 | 0 | 0 | 2 |
| `src/bird_systems.cpp` | 70 | 9 | 20 | 12 | 0 | 0 | 0 | 29 |
| `src/components/map_canvas.h` | 64 | 0 | 33 | 0 | 0 | 0 | 2 | 29 |
| `src/sound_triggers.cpp` | 62 | 2 | 30 | 1 | 0 | 29 | 0 | 0 |
| `src/survey_transit.h` | 62 | 26 | 4 | 20 | 0 | 0 | 0 | 12 |
| `src/components/collidable.h` | 61 | 14 | 1 | 8 | 0 | 0 | 0 | 38 |
| `src/e2e/e2e_map_review_commands.cpp` | 58 | 0 | 33 | 17 | 0 | 0 | 2 | 6 |
| `src/model_library.h` | 55 | 30 | 20 | 0 | 0 | 0 | 1 | 4 |
| `src/tree_field.cpp` | 55 | 5 | 23 | 1 | 0 | 0 | 0 | 26 |
| `src/map_frame_style.h` | 52 | 0 | 0 | 41 | 0 | 0 | 0 | 11 |
| `src/flag_style.h` | 48 | 3 | 22 | 14 | 0 | 0 | 0 | 9 |
| `src/game_loop.cpp` | 48 | 0 | 13 | 3 | 15 | 0 | 16 | 1 |
| `src/systems/RenderVolcanoPlumeSystem.h` | 46 | 0 | 36 | 4 | 0 | 0 | 0 | 6 |
| `src/systems/RenderFirefliesSystem.h` | 45 | 3 | 22 | 0 | 0 | 0 | 0 | 20 |
| `src/systems/RenderWaterSplashSystem.h` | 45 | 1 | 36 | 1 | 0 | 0 | 0 | 7 |
| `src/wax_seal.h` | 45 | 0 | 0 | 28 | 0 | 0 | 0 | 17 |
| `src/map_studio.cpp` | 41 | 0 | 12 | 21 | 0 | 0 | 1 | 7 |
| `src/components/scene_lighting.h` | 38 | 0 | 38 | 0 | 0 | 0 | 0 | 0 |
| `src/map/map_input_drawing.cpp` | 36 | 0 | 5 | 12 | 2 | 0 | 0 | 17 |
| `src/map/map_lasso.cpp` | 36 | 0 | 3 | 4 | 11 | 0 | 0 | 18 |
| `src/systems/RenderTorchFlameSystem.h` | 36 | 1 | 23 | 2 | 0 | 0 | 0 | 10 |
| `src/systems/SurveyBeamSystem.h` | 36 | 1 | 0 | 0 | 0 | 0 | 0 | 35 |
| `src/systems/RenderChimneySmokeSystem.h` | 35 | 0 | 26 | 3 | 0 | 0 | 0 | 6 |
| `src/map/map_save.cpp` | 34 | 0 | 14 | 1 | 0 | 0 | 12 | 7 |
| `src/systems/RenderFountainSpraySystem.h` | 34 | 0 | 25 | 2 | 0 | 0 | 0 | 7 |
| `src/systems/UpdateSkySystem.h` | 34 | 0 | 34 | 0 | 0 | 0 | 0 | 0 |
| `src/map/botanical_stamps.h` | 33 | 0 | 0 | 16 | 0 | 0 | 0 | 17 |
| `src/systems/FootprintDecalsSystem.h` | 33 | 0 | 26 | 1 | 0 | 0 | 0 | 6 |
| `src/water_strips.cpp` | 33 | 6 | 21 | 1 | 0 | 0 | 0 | 5 |
| `src/intro/logo_intro_scene.h` | 32 | 0 | 6 | 26 | 0 | 0 | 0 | 0 |
| `src/journal_systems.cpp` | 32 | 0 | 0 | 9 | 9 | 5 | 1 | 8 |
| `src/wildlife_guide.cpp` | 32 | 1 | 0 | 14 | 0 | 0 | 0 | 17 |
| `src/e2e/e2e_commands.h` | 31 | 0 | 25 | 0 | 0 | 0 | 6 | 0 |
| `src/e2e/e2e_render_commands.cpp` | 30 | 2 | 16 | 6 | 0 | 0 | 3 | 3 |
| `src/menu_systems.h` | 30 | 0 | 6 | 21 | 0 | 0 | 0 | 3 |

Full per-file data is reproducible from the script; the top-60 cut keeps the doc readable while the totals above remain exact.

## Distinct names per category

### 3D Geometry/Models (497 sites, 37 names)

| Name | Sites |
|---|---|
| `raylib::Mesh` | 87 |
| `raylib::Model` | 85 |
| `raylib::DrawCylinderEx` | 50 |
| `raylib::DrawSphere` | 40 |
| `raylib::Camera3D` | 36 |
| `raylib::DrawLine3D` | 35 |
| `raylib::LoadModelFromMesh` | 24 |
| `raylib::UploadMesh` | 18 |
| `raylib::DrawMesh` | 16 |
| `raylib::GenMeshCube` | 11 |
| `raylib::GetMeshBoundingBox` | 10 |
| `raylib::DrawSphereWires` | 9 |
| `raylib::UnloadModel` | 9 |
| `raylib::GenMeshPlane` | 7 |
| `raylib::DrawCircle3D` | 6 |
| `raylib::GenMeshSphere` | 5 |
| `raylib::GetWorldToScreenEx` | 5 |
| `raylib::LoadModel` | 5 |
| `raylib::BeginMode3D` | 4 |
| `raylib::DrawBillboard` | 4 |
| `raylib::DrawBoundingBox` | 4 |
| `raylib::EndMode3D` | 4 |
| `raylib::DrawTriangle3D` | 3 |
| `raylib::GetModelBoundingBox` | 3 |
| `raylib::UnloadMesh` | 3 |
| `raylib::CAMERA_ORTHOGRAPHIC` | 2 |
| `raylib::DrawBillboardPro` | 2 |
| `raylib::CAMERA_PERSPECTIVE` | 1 |
| `raylib::DrawCube` | 1 |
| `raylib::DrawCubeV` | 1 |
| `raylib::DrawCubeWires` | 1 |
| `raylib::DrawCylinderWires` | 1 |
| `raylib::DrawMeshInstanced` | 1 |
| `raylib::DrawModel` | 1 |
| `raylib::DrawModelEx` | 1 |
| `raylib::GenMeshCylinder` | 1 |
| `raylib::GetScreenToWorldRayEx` | 1 |

### Shaders/RenderTargets (2707 sites, 182 names)

| Name | Sites |
|---|---|
| `raylib::GetShaderLocation` | 224 |
| `raylib::SetShaderValue` | 209 |
| `raylib::Texture2D` | 165 |
| `raylib::Image` | 142 |
| `raylib::UnloadImage` | 97 |
| `raylib::RenderTexture2D` | 84 |
| `raylib::SHADER_UNIFORM_FLOAT` | 81 |
| `raylib::Shader` | 76 |
| `raylib::rlVertex3f` | 64 |
| `raylib::SetTextureFilter` | 59 |
| `raylib::Material` | 57 |
| `raylib::SHADER_UNIFORM_INT` | 55 |
| `raylib::MATERIAL_MAP_DIFFUSE` | 50 |
| `raylib::rlDrawRenderBatchActive` | 48 |
| `raylib::TEXTURE_FILTER_BILINEAR` | 44 |
| `raylib::rlColor4ub` | 43 |
| `raylib::BeginTextureMode` | 42 |
| `raylib::SHADER_UNIFORM_VEC3` | 42 |
| `raylib::DrawTexturePro` | 41 |
| `raylib::rlTexCoord2f` | 41 |
| `raylib::ClearBackground` | 33 |
| `raylib::rlSetTexture` | 31 |
| `raylib::EndTextureMode` | 27 |
| `raylib::rlSetBlendMode` | 27 |
| `raylib::SHADER_UNIFORM_VEC4` | 26 |
| `raylib::GetImageColor` | 24 |
| `raylib::LoadImageFromTexture` | 24 |
| `raylib::LoadTextureFromImage` | 24 |
| `raylib::LoadRenderTexture` | 23 |
| `raylib::TEXTURE_WRAP_CLAMP` | 21 |
| `raylib::rlBegin` | 21 |
| `raylib::rlEnd` | 21 |
| `raylib::SHADER_UNIFORM_VEC2` | 20 |
| `raylib::SetTextureWrap` | 19 |
| `raylib::UnloadRenderTexture` | 19 |
| `raylib::rlMatrixMode` | 18 |
| `raylib::UnloadTexture` | 17 |
| `raylib::MATERIAL_MAP_METALNESS` | 16 |
| `raylib::rlDisableDepthMask` | 16 |
| `raylib::rlEnableDepthMask` | 16 |
| `raylib::rlLoadIdentity` | 16 |
| `raylib::LoadShader` | 14 |
| `raylib::GenImageColor` | 13 |
| `raylib::LoadImage` | 13 |
| `raylib::LoadMaterialDefault` | 13 |
| `raylib::RL_BLEND_ALPHA` | 12 |
| `raylib::rlDisableBackfaceCulling` | 12 |
| `raylib::rlEnableBackfaceCulling` | 12 |
| `raylib::EndScissorMode` | 11 |
| `raylib::LoadTexture` | 11 |
| `raylib::RL_BLEND_ADDITIVE` | 11 |
| `raylib::GenTextureMipmaps` | 10 |
| `raylib::ImageFormat` | 10 |
| `raylib::SetShaderValueV` | 10 |
| `raylib::LoadImageColors` | 9 |
| `raylib::TEXTURE_WRAP_REPEAT` | 9 |
| `raylib::UnloadImageColors` | 9 |
| `raylib::UnloadShader` | 9 |
| `raylib::rlOrtho` | 9 |
| `raylib::rlSetUniformMatrix` | 9 |
| `raylib::BeginBlendMode` | 8 |
| `raylib::EndBlendMode` | 8 |
| `raylib::MATERIAL_MAP_NORMAL` | 8 |
| `raylib::SHADER_LOC_MATRIX_MODEL` | 8 |
| `raylib::ImageDrawPixel` | 7 |
| `raylib::ImageFlipVertical` | 7 |
| `raylib::ImageResize` | 7 |
| `raylib::TEXTURE_FILTER_POINT` | 7 |
| `raylib::rlGetMatrixModelview` | 7 |
| `raylib::BeginShaderMode` | 6 |
| `raylib::EndShaderMode` | 6 |
| `raylib::GetShaderLocationAttrib` | 6 |
| `raylib::SHADER_LOC_MATRIX_MVP` | 6 |
| `raylib::TEXTURE_FILTER_TRILINEAR` | 6 |
| `raylib::rlActiveTextureSlot` | 6 |
| `raylib::rlDisableVertexBuffer` | 6 |
| `raylib::rlGetMatrixProjection` | 6 |
| `raylib::rlTranslatef` | 6 |
| `raylib::BLEND_ALPHA` | 5 |
| `raylib::MATERIAL_MAP_OCCLUSION` | 5 |
| `raylib::MATERIAL_MAP_ROUGHNESS` | 5 |
| `raylib::SHADER_LOC_MATRIX_NORMAL` | 5 |
| `raylib::rlEnableFramebuffer` | 5 |
| `raylib::rlEnableVertexAttribute` | 5 |
| `raylib::rlSetUniform` | 5 |
| `raylib::rlSetVertexAttribute` | 5 |
| `raylib::rlVertex2f` | 5 |
| `raylib::GenImagePerlinNoise` | 4 |
| `raylib::ImageDrawCircle` | 4 |
| `raylib::LoadImageFromMemory` | 4 |
| `raylib::MATERIAL_MAP_BRDF` | 4 |
| `raylib::SHADER_LOC_MAP_DIFFUSE` | 4 |
| `raylib::SHADER_LOC_MAP_METALNESS` | 4 |
| `raylib::SHADER_LOC_MATRIX_PROJECTION` | 4 |
| `raylib::SHADER_LOC_MATRIX_VIEW` | 4 |
| `raylib::SetShaderValueMatrix` | 4 |
| `raylib::SetShaderValueTexture` | 4 |
| `raylib::rlDisableVertexArray` | 4 |
| `raylib::rlEnableVertexArray` | 4 |
| `raylib::rlEnableVertexBuffer` | 4 |
| `raylib::rlFramebufferAttach` | 4 |
| `raylib::rlFramebufferComplete` | 4 |
| `raylib::rlGetTextureIdDefault` | 4 |
| `raylib::rlPopMatrix` | 4 |
| `raylib::rlPushMatrix` | 4 |
| `raylib::rlSetVertexAttributeDivisor` | 4 |
| `raylib::rlUnloadVertexBuffer` | 4 |
| `raylib::BLEND_CUSTOM` | 3 |
| `raylib::MATERIAL_MAP_EMISSION` | 3 |
| `raylib::SHADER_LOC_COLOR_DIFFUSE` | 3 |
| `raylib::SHADER_LOC_MAP_NORMAL` | 3 |
| `raylib::UpdateTexture` | 3 |
| `raylib::UpdateTextureRec` | 3 |
| `raylib::rlDisableShader` | 3 |
| `raylib::rlDisableTexture` | 3 |
| `raylib::rlDrawVertexArrayElementsInstanced` | 3 |
| `raylib::rlEnableShader` | 3 |
| `raylib::rlEnableTexture` | 3 |
| `raylib::rlGetMatrixTransform` | 3 |
| `raylib::rlLoadFramebuffer` | 3 |
| `raylib::rlLoadVertexBuffer` | 3 |
| `raylib::rlRenderBatch` | 3 |
| `raylib::rlRotatef` | 3 |
| `raylib::rlSetBlendFactors` | 3 |
| `raylib::rlSetClipPlanes` | 3 |
| `raylib::BLEND_ALPHA_PREMULTIPLY` | 2 |
| `raylib::BLEND_CUSTOM_SEPARATE` | 2 |
| `raylib::ImageCopy` | 2 |
| `raylib::LoadImageFromScreen` | 2 |
| `raylib::MATERIAL_MAP_HEIGHT` | 2 |
| `raylib::MATERIAL_MAP_SPECULAR` | 2 |
| `raylib::MaterialMap` | 2 |
| `raylib::SHADER_LOC_COLOR_SPECULAR` | 2 |
| `raylib::SHADER_LOC_MAP_OCCLUSION` | 2 |
| `raylib::rlCheckRenderBatchLimit` | 2 |
| `raylib::rlDisableDepthTest` | 2 |
| `raylib::rlDisableFramebuffer` | 2 |
| `raylib::rlDisableVertexBufferElement` | 2 |
| `raylib::rlDrawVertexArrayInstanced` | 2 |
| `raylib::rlEnableDepthTest` | 2 |
| `raylib::rlGetActiveFramebuffer` | 2 |
| `raylib::rlLoadTexture` | 2 |
| `raylib::rlLoadTextureDepth` | 2 |
| `raylib::rlSetBlendFactorsSeparate` | 2 |
| `raylib::rlSetRenderBatchActive` | 2 |
| `raylib::rlUnloadVertexArray` | 2 |
| `raylib::BeginDrawing` | 1 |
| `raylib::BeginScissorMode` | 1 |
| `raylib::EndDrawing` | 1 |
| `raylib::GenImageGradientRadial` | 1 |
| `raylib::ImageCrop` | 1 |
| `raylib::ImageFromImage` | 1 |
| `raylib::LoadShaderFromMemory` | 1 |
| `raylib::MATERIAL_MAP_CUBEMAP` | 1 |
| `raylib::MATERIAL_MAP_IRRADIANCE` | 1 |
| `raylib::MATERIAL_MAP_PREFILTER` | 1 |
| `raylib::SHADER_LOC_MAP_BRDF` | 1 |
| `raylib::SHADER_LOC_MAP_EMISSION` | 1 |
| `raylib::SHADER_LOC_MAP_HEIGHT` | 1 |
| `raylib::SHADER_LOC_MAP_ROUGHNESS` | 1 |
| `raylib::SHADER_LOC_VERTEX_POSITION` | 1 |
| `raylib::TEXTURE_FILTER_ANISOTROPIC_16X` | 1 |
| `raylib::TEXTURE_FILTER_ANISOTROPIC_4X` | 1 |
| `raylib::TEXTURE_FILTER_ANISOTROPIC_8X` | 1 |
| `raylib::TextureFilter` | 1 |
| `raylib::UnloadMaterial` | 1 |
| `raylib::rlClearColor` | 1 |
| `raylib::rlDisableTextureCubemap` | 1 |
| `raylib::rlEnableTextureCubemap` | 1 |
| `raylib::rlEnableVertexBufferElement` | 1 |
| `raylib::rlGetCullDistanceFar` | 1 |
| `raylib::rlGetCullDistanceNear` | 1 |
| `raylib::rlGetFramebufferHeight` | 1 |
| `raylib::rlGetFramebufferWidth` | 1 |
| `raylib::rlGetShaderIdDefault` | 1 |
| `raylib::rlGetShaderLocsDefault` | 1 |
| `raylib::rlLoadRenderBatch` | 1 |
| `raylib::rlLoadVertexArray` | 1 |
| `raylib::rlScalef` | 1 |
| `raylib::rlUnloadRenderBatch` | 1 |
| `raylib::rlUnloadTexture` | 1 |
| `raylib::rlUpdateVertexBuffer` | 1 |

### 2D Primitives/Text (2136 sites, 45 names)

| Name | Sites |
|---|---|
| `raylib::Color` | 723 |
| `raylib::Rectangle` | 347 |
| `raylib::DrawLineEx` | 170 |
| `raylib::DrawRectangleRounded` | 135 |
| `raylib::WHITE` | 82 |
| `raylib::DrawTextEx` | 80 |
| `raylib::DrawRectangle` | 72 |
| `raylib::DrawCircleV` | 65 |
| `raylib::DrawRectangleRoundedLinesEx` | 54 |
| `raylib::DrawRectangleRec` | 53 |
| `raylib::DrawCircleLinesV` | 35 |
| `raylib::DrawRectangleLinesEx` | 35 |
| `raylib::DrawTriangle` | 35 |
| `raylib::Font` | 29 |
| `raylib::MeasureTextEx` | 29 |
| `raylib::DrawCircle` | 28 |
| `raylib::DrawText` | 17 |
| `raylib::DrawLine` | 16 |
| `raylib::EndMode2D` | 15 |
| `raylib::MeasureText` | 12 |
| `raylib::DrawRectangleGradientV` | 11 |
| `raylib::DrawCircleLines` | 9 |
| `raylib::DrawEllipse` | 9 |
| `raylib::DrawEllipseLines` | 9 |
| `raylib::DrawRectangleGradientH` | 8 |
| `raylib::DrawRectangleLines` | 8 |
| `raylib::YELLOW` | 7 |
| `raylib::DrawRing` | 6 |
| `raylib::BLACK` | 5 |
| `raylib::DrawRingLines` | 5 |
| `raylib::LoadFontEx` | 4 |
| `raylib::DARKGRAY` | 3 |
| `raylib::GetFontDefault` | 3 |
| `raylib::ORANGE` | 3 |
| `raylib::BeginMode2D` | 2 |
| `raylib::Camera2D` | 2 |
| `raylib::DrawCircleGradient` | 2 |
| `raylib::DrawRectanglePro` | 1 |
| `raylib::DrawRectangleV` | 1 |
| `raylib::DrawSplineSegmentBezierQuadratic` | 1 |
| `raylib::GREEN` | 1 |
| `raylib::LIGHTGRAY` | 1 |
| `raylib::LIME` | 1 |
| `raylib::MAGENTA` | 1 |
| `raylib::SKYBLUE` | 1 |

### Input (355 sites, 95 names)

| Name | Sites |
|---|---|
| `raylib::KEY_ESCAPE` | 18 |
| `raylib::MOUSE_BUTTON_LEFT` | 17 |
| `raylib::KEY_LEFT_SHIFT` | 15 |
| `raylib::KEY_LEFT` | 9 |
| `raylib::KEY_RIGHT` | 9 |
| `raylib::KEY_SPACE` | 9 |
| `raylib::KEY_DOWN` | 8 |
| `raylib::KEY_ENTER` | 8 |
| `raylib::KEY_LEFT_CONTROL` | 8 |
| `raylib::KEY_UP` | 8 |
| `raylib::GAMEPAD_BUTTON_LEFT_FACE_DOWN` | 7 |
| `raylib::GAMEPAD_BUTTON_LEFT_FACE_UP` | 7 |
| `raylib::KEY_LEFT_SUPER` | 7 |
| `raylib::KEY_RIGHT_SHIFT` | 7 |
| `raylib::KEY_W` | 7 |
| `raylib::EnableCursor` | 6 |
| `raylib::GAMEPAD_AXIS_LEFT_X` | 6 |
| `raylib::GAMEPAD_AXIS_LEFT_Y` | 6 |
| `raylib::GAMEPAD_BUTTON_RIGHT_FACE_DOWN` | 6 |
| `raylib::GAMEPAD_BUTTON_RIGHT_FACE_RIGHT` | 6 |
| `raylib::IsKeyDown` | 6 |
| `raylib::KEY_A` | 6 |
| `raylib::KEY_D` | 6 |
| `raylib::KEY_RIGHT_CONTROL` | 6 |
| `raylib::KEY_RIGHT_SUPER` | 6 |
| `raylib::KEY_S` | 6 |
| `raylib::KEY_TAB` | 6 |
| `raylib::GAMEPAD_BUTTON_LEFT_FACE_LEFT` | 5 |
| `raylib::GAMEPAD_BUTTON_LEFT_FACE_RIGHT` | 5 |
| `raylib::IsMouseButtonPressed` | 5 |
| `raylib::GAMEPAD_AXIS_RIGHT_X` | 4 |
| `raylib::GAMEPAD_AXIS_RIGHT_Y` | 4 |
| `raylib::GAMEPAD_BUTTON_LEFT_TRIGGER_1` | 4 |
| `raylib::GAMEPAD_BUTTON_RIGHT_FACE_LEFT` | 4 |
| `raylib::GAMEPAD_BUTTON_RIGHT_FACE_UP` | 4 |
| `raylib::GAMEPAD_BUTTON_RIGHT_TRIGGER_1` | 4 |
| `raylib::KEY_Z` | 4 |
| `raylib::GAMEPAD_BUTTON_MIDDLE_LEFT` | 3 |
| `raylib::GAMEPAD_BUTTON_MIDDLE_RIGHT` | 3 |
| `raylib::IsKeyPressed` | 3 |
| `raylib::KEY_BACKSPACE` | 3 |
| `raylib::KEY_C` | 3 |
| `raylib::KEY_E` | 3 |
| `raylib::KEY_F1` | 3 |
| `raylib::KEY_M` | 3 |
| `raylib::KEY_Q` | 3 |
| `raylib::KEY_Y` | 3 |
| `raylib::MOUSE_BUTTON_MIDDLE` | 3 |
| `raylib::MOUSE_BUTTON_RIGHT` | 3 |
| `raylib::GAMEPAD_BUTTON_LEFT_THUMB` | 2 |
| `raylib::GAMEPAD_BUTTON_LEFT_TRIGGER_2` | 2 |
| `raylib::GetKeyPressed` | 2 |
| `raylib::GetMouseDelta` | 2 |
| `raylib::HideCursor` | 2 |
| `raylib::IsGamepadAvailable` | 2 |
| `raylib::IsMouseButtonDown` | 2 |
| `raylib::KEY_F` | 2 |
| `raylib::KEY_GRAVE` | 2 |
| `raylib::KEY_KP_ENTER` | 2 |
| `raylib::KEY_R` | 2 |
| `raylib::KEY_SLASH` | 2 |
| `raylib::KEY_ZERO` | 2 |
| `raylib::ShowCursor` | 2 |
| `raylib::DisableCursor` | 1 |
| `raylib::GAMEPAD_AXIS_RIGHT_TRIGGER` | 1 |
| `raylib::GAMEPAD_BUTTON_RIGHT_THUMB` | 1 |
| `raylib::GAMEPAD_BUTTON_RIGHT_TRIGGER_2` | 1 |
| `raylib::GamepadButton` | 1 |
| `raylib::GetGamepadName` | 1 |
| `raylib::GetMousePosition` | 1 |
| `raylib::GetMouseWheelMove` | 1 |
| `raylib::IsCursorHidden` | 1 |
| `raylib::KEY_B` | 1 |
| `raylib::KEY_BACKSLASH` | 1 |
| `raylib::KEY_DELETE` | 1 |
| `raylib::KEY_EQUAL` | 1 |
| `raylib::KEY_F12` | 1 |
| `raylib::KEY_F6` | 1 |
| `raylib::KEY_FIVE` | 1 |
| `raylib::KEY_G` | 1 |
| `raylib::KEY_H` | 1 |
| `raylib::KEY_KB_MENU` | 1 |
| `raylib::KEY_KP_ADD` | 1 |
| `raylib::KEY_L` | 1 |
| `raylib::KEY_LEFT_ALT` | 1 |
| `raylib::KEY_LEFT_BRACKET` | 1 |
| `raylib::KEY_NINE` | 1 |
| `raylib::KEY_ONE` | 1 |
| `raylib::KEY_P` | 1 |
| `raylib::KEY_RIGHT_ALT` | 1 |
| `raylib::KEY_RIGHT_BRACKET` | 1 |
| `raylib::KEY_T` | 1 |
| `raylib::KEY_THREE` | 1 |
| `raylib::KEY_TWO` | 1 |
| `raylib::KEY_X` | 1 |

### Audio (72 sites, 18 names)

| Name | Sites |
|---|---|
| `raylib::Sound` | 32 |
| `raylib::IsAudioDeviceReady` | 13 |
| `raylib::InitAudioDevice` | 4 |
| `raylib::Music` | 3 |
| `raylib::LoadSound` | 2 |
| `raylib::PauseMusicStream` | 2 |
| `raylib::PlaySound` | 2 |
| `raylib::SetMusicPitch` | 2 |
| `raylib::SetSoundPitch` | 2 |
| `raylib::SetSoundVolume` | 2 |
| `raylib::GetMusicTimePlayed` | 1 |
| `raylib::LoadMusicStreamFromMemory` | 1 |
| `raylib::LoadSoundAlias` | 1 |
| `raylib::LoadSoundFromWave` | 1 |
| `raylib::SetMusicPan` | 1 |
| `raylib::SetSoundPan` | 1 |
| `raylib::UnloadSoundAlias` | 1 |
| `raylib::Wave` | 1 |

### Window/System (168 sites, 62 names)

| Name | Sites |
|---|---|
| `raylib::PIXELFORMAT_UNCOMPRESSED_R8G8B8A8` | 24 |
| `raylib::MemFree` | 15 |
| `raylib::ExportImage` | 8 |
| `raylib::IsWindowFullscreen` | 5 |
| `raylib::PIXELFORMAT_UNCOMPRESSED_R8G8B8` | 5 |
| `raylib::GetScreenHeight` | 4 |
| `raylib::GetScreenWidth` | 4 |
| `raylib::GetWindowScaleDPI` | 4 |
| `raylib::LOG_WARNING` | 4 |
| `raylib::PIXELFORMAT_UNCOMPRESSED_GRAYSCALE` | 4 |
| `raylib::SetLoadFileDataCallback` | 4 |
| `raylib::SetTraceLogLevel` | 4 |
| `raylib::FLAG_VSYNC_HINT` | 3 |
| `raylib::GetPixelDataSize` | 3 |
| `raylib::GetRenderHeight` | 3 |
| `raylib::GetRenderWidth` | 3 |
| `raylib::GetTime` | 3 |
| `raylib::LoadFileText` | 3 |
| `raylib::PIXELFORMAT_UNCOMPRESSED_R16G16B16A16` | 3 |
| `raylib::SetLoadFileTextCallback` | 3 |
| `raylib::SetTargetFPS` | 3 |
| `raylib::SetTraceLogCallback` | 3 |
| `raylib::UnloadFileText` | 3 |
| `raylib::ClearWindowState` | 2 |
| `raylib::ExportImageToMemory` | 2 |
| `raylib::GetCurrentMonitor` | 2 |
| `raylib::GetMonitorHeight` | 2 |
| `raylib::GetMonitorWidth` | 2 |
| `raylib::LOG_FATAL` | 2 |
| `raylib::LOG_INFO` | 2 |
| `raylib::PIXELFORMAT_UNCOMPRESSED_R32` | 2 |
| `raylib::PIXELFORMAT_UNCOMPRESSED_R32G32B32` | 2 |
| `raylib::ToggleFullscreen` | 2 |
| `raylib::WindowShouldClose` | 2 |
| `raylib::AttachAudioMixedProcessor` | 1 |
| `raylib::CompressData` | 1 |
| `raylib::DecompressData` | 1 |
| `raylib::DetachAudioMixedProcessor` | 1 |
| `raylib::DirectoryExists` | 1 |
| `raylib::FLAG_BORDERLESS_WINDOWED_MODE` | 1 |
| `raylib::FileExists` | 1 |
| `raylib::GetFrameTime` | 1 |
| `raylib::GetMonitorPosition` | 1 |
| `raylib::GetWindowPosition` | 1 |
| `raylib::IsWindowReady` | 1 |
| `raylib::IsWindowState` | 1 |
| `raylib::LOG_DEBUG` | 1 |
| `raylib::LOG_ERROR` | 1 |
| `raylib::LOG_TRACE` | 1 |
| `raylib::OpenURL` | 1 |
| `raylib::PIXELFORMAT_UNCOMPRESSED_GRAY_ALPHA` | 1 |
| `raylib::PIXELFORMAT_UNCOMPRESSED_R32G32B32A32` | 1 |
| `raylib::PIXELFORMAT_UNCOMPRESSED_R4G4B4A4` | 1 |
| `raylib::PIXELFORMAT_UNCOMPRESSED_R5G5B5A1` | 1 |
| `raylib::PIXELFORMAT_UNCOMPRESSED_R5G6B5` | 1 |
| `raylib::SetExitKey` | 1 |
| `raylib::SetWindowMinSize` | 1 |
| `raylib::SetWindowPosition` | 1 |
| `raylib::SetWindowSize` | 1 |
| `raylib::SetWindowState` | 1 |
| `raylib::ToggleBorderlessWindowed` | 1 |
| `raylib::TraceLogCallback` | 1 |

### Math (1725 sites, 47 names)

| Name | Sites |
|---|---|
| `raylib::Vector2` | 576 |
| `raylib::Matrix` | 203 |
| `raylib::MatrixMultiply` | 159 |
| `raylib::MatrixTranslate` | 80 |
| `raylib::BoundingBox` | 74 |
| `raylib::Vector3Scale` | 51 |
| `raylib::MatrixScale` | 50 |
| `raylib::CheckCollisionPointRec` | 47 |
| `raylib::MatrixRotateY` | 39 |
| `raylib::Vector3Subtract` | 39 |
| `raylib::Vector3Add` | 38 |
| `raylib::Ray` | 32 |
| `raylib::Vector3Normalize` | 32 |
| `raylib::Vector3Lerp` | 31 |
| `raylib::Vector3Transform` | 26 |
| `raylib::RayCollision` | 23 |
| `raylib::Vector3CrossProduct` | 22 |
| `raylib::MatrixIdentity` | 20 |
| `raylib::Vector3Distance` | 19 |
| `raylib::MatrixRotateX` | 18 |
| `raylib::Vector3Length` | 17 |
| `raylib::Vector3DotProduct` | 13 |
| `raylib::Vector3` | 12 |
| `raylib::MatrixRotateZ` | 10 |
| `raylib::Vector3DistanceSqr` | 9 |
| `raylib::Vector4` | 9 |
| `raylib::float16` | 8 |
| `raylib::GetRayCollisionBox` | 7 |
| `raylib::GetRayCollisionMesh` | 7 |
| `raylib::MatrixToFloatV` | 7 |
| `raylib::MatrixInvert` | 6 |
| `raylib::CheckCollisionRecs` | 5 |
| `raylib::Vector3Max` | 5 |
| `raylib::Vector3Min` | 5 |
| `raylib::RL_ATTACHMENT_TEXTURE2D` | 4 |
| `raylib::CheckCollisionCircleRec` | 3 |
| `raylib::Vector3LengthSqr` | 3 |
| `raylib::MatrixRotate` | 2 |
| `raylib::RL_ATTACHMENT_COLOR_CHANNEL0` | 2 |
| `raylib::RL_ATTACHMENT_DEPTH` | 2 |
| `raylib::Vector2Distance` | 2 |
| `raylib::Vector2Lerp` | 2 |
| `raylib::Vector3Clamp` | 2 |
| `raylib::CheckCollisionBoxes` | 1 |
| `raylib::GetRayCollisionSphere` | 1 |
| `raylib::Quaternion` | 1 |
| `raylib::QuaternionToMatrix` | 1 |

## Fallback names (no rule matched -> Window/System)

These names had no incoming rule and landed in `Window/System` by fallback. Review and add explicit rules if a different bucket fits:

- `raylib::AttachAudioMixedProcessor` (1)
- `raylib::DetachAudioMixedProcessor` (1)
- `raylib::GetFrameTime` (1)
- `raylib::TraceLogCallback` (1)

## Notes

- Counts include `src/ui_tokens.h` itself: the single `raylib::DrawText` fallback inside `ui_font::draw_text` is the one sanctioned raw-text site after the PaperMono / NationalPark migration (pedometer drum numerals in `src/tool_registry.h` are intentionally left on the default face for 5x-overstrike minification).
- `src/map/map_canvas_render.cpp` still draws survey labels (`A`/`B`) through `ui_font::draw_text`, so its 3 sites need no further work.
- Types (`Color`, `Vector2`, `Rectangle`, `Texture2D`, `Model`, `Mesh`, `Font`, ...) are counted as sites because they name the raylib dependency; the roadmap treats replacing a type with a backend alias as part of that bucket's gap.
