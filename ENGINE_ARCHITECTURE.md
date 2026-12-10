# RetroModern — Engine Architecture

> Status: **Phase 5 — editor foundation in progress** (Phase 4 complete; Phase 5 slices 1–8: ImGui integration, theme, dockspace, panel registry, viewport rendered into a texture, editor camera, hierarchy, picking and selection, Create menu, command history with undo/redo, metadata inspector, gizmos, console and diagnostics panels, workspaces with per-user layouts, play-in-editor on a scene copy, render preset switch, welcome screen and rm.project v1 projects; Phase 5.1 editor completion done: gizmo fix, multi-selection, inspector multi-editing, drawers and environment, separate Scene and Game views; next: Phase 6). Sections marked *(planned)* describe approved design that is not implemented yet.
> This document describes the code as it is or as it has been approved. Update it in the same change as any structural change.

## 1. Goals

Authentic PS1-era rendering, modern rendering capability and a beginner-friendly editor, at a scope a solo developer can maintain. Every subsystem must work end-to-end before the next one is started.

## 2. Development environment (verified 2026-12-09)

| Tool | Version found |
|---|---|
| Visual Studio Build Tools 2022 | 17.14 (MSVC toolset 14.44.35207, v143) |
| Windows SDK | 10.0.26100.0 |
| CMake | 4.3.3 |
| Ninja | 1.13.2 |
| Git | 2.54.0 |
| vcpkg | Bundled with VS (2025-11-19), manifest mode only |
| clang-format | Bundled with VS (LLVM) |
| Python | 3.13 (tooling scripts only) |
| GPUs | NVIDIA GeForce RTX 5080, AMD Radeon integrated (hybrid system) |

Builds must be run from an environment where MSVC and `VCPKG_ROOT` are available (the "x64 Native Tools Command Prompt for VS 2022", or a shell that has run `vcvars64.bat`).

### Build configuration

- `CMakePresets.json`: `windows-debug` (Debug), `windows-dev` (RelWithDebInfo, asserts on), `windows-release` (Release). Output in `Build/<preset>/`.
- The root `CMakeLists.txt` derives `CMAKE_TOOLCHAIN_FILE` from `VCPKG_ROOT`; dependencies install into `Build/<preset>/vcpkg_installed/` and are cached in the user's vcpkg binary cache.
- vcpkg triplet `x64-windows-static-md`: static third-party libraries, dynamic MSVC runtime. No DLLs to deploy beside the executables.
- `CMake/RetroModernTargets.cmake` provides `rm_set_target_defaults()`; `CMake/RetroModernDependencies.cmake` holds every `find_package`.

## 3. Layers

```text
┌──────────────────────────────────────────────────────────────┐
│ Editor application (Editor/)       RetroModernEditor.exe     │
├──────────────────────────────────────────────────────────────┤
│ Gameplay (Runtime/)                rm_gameplay               │
│ Standalone player                  RetroModernRuntime.exe    │
├──────────────────────────────────────────────────────────────┤
│ Engine runtime (Engine/Scene, ECS, Assets, Serialization,    │
│   Physics, Audio, Scripting, UI, Animation)   rm_engine      │
├──────────────────────────────────────────────────────────────┤
│ Renderer (Engine/Renderer)         rm_renderer               │
│ Platform + Input (Engine/Platform, Engine/Input) rm_platform │
├──────────────────────────────────────────────────────────────┤
│ Core (Engine/Core)                 rm_core                   │
└──────────────────────────────────────────────────────────────┘
```

Dependencies point downward only. The runtime executable never links editor code.

## 4. CMake targets

| Target | Status | Type | Contents | Public deps | Private deps |
|---|---|---|---|---|---|
| `rm_core` | **exists** | static | Logging (console + file sink), assertions, `Result`/`Error`, GUID, frame clock, fixed-step accumulator, text file reading. Later: config, events, jobs | — | — |
| `rm_platform` | **exists** | static | SDL3 window, OpenGL 4.5 context, event pump, input (`Engine/Input`: state, action map, SDL translation), discrete-GPU exports | `rm_core`, GLM | SDL3 |
| `rm_renderer` | **exists** | static | Renderer API (`FrameView`, `RenderSettings` and upscale layout, camera, primitives, materials, textures, floor grid, sky and CPU sky lighting, lights, shadow settings and shadow map fitting, debug views, renderer stats), OpenGL backend (RAII objects, shader preprocessor with includes, error-shader fallback, shader hot reload, meshes, textures, materials, uniform buffers, sRGB / float-depth scene target, sky and grid passes, lights and the standard lit shader, sun and spot shadow maps, debug views, frame stats and GPU timers, internal-resolution target and upscale blit, texture samplers). Later: retro vertex and post effects | `rm_core`, GLM | glad |
| `rm_engine` | **exists** (partial) | static | Now: `Application` lifecycle, the temporary `ShowcaseScene`, scenes (`Scene`, `GameObject`, core and render components, `SceneEnvironment`, `SceneRenderer`) and the `ResourceRegistry` with built-in resources, the component registry and metadata, scene and prefab serialization (`SceneSerializer`) and the interim `PrefabLibrary`. Later: assets/resources, physics, audio, scripting, runtime UI, animation | `rm_core`, `rm_platform`, `rm_renderer`, EnTT | nlohmann/json; later: stb_image, fastgltf, tinyobjloader, Jolt, miniaudio, Lua + sol2 |
| `rm_gameplay` | Phase 8+ | static | Player controllers, interaction, smartphone, computer, game UI | `rm_engine` | — |
| `RetroModernRuntime` | **exists** | exe | `Runtime/Application`. Now: showcase scene. Later: loads a packaged project | `rm_engine` (`rm_gameplay` from Phase 8) | — |
| `RetroModernEditor` | **exists** (partial) | exe | All of `Editor/`. Now: ImGui main menu and dock area (`Editor/UI`), panel registry, Scene and Game views, hierarchy, inspector, console and diagnostics panels (`Editor/Panels`), workspaces (`Editor/UI`), log capture (`Editor/Diagnostics`), editor camera, picking and gizmos (`Editor/Viewport`), selection and Create menu objects (`Editor/Scene`), undoable commands (`Editor/Commands`), play mode (`Editor/Application/PlayMode`), projects and the welcome screen (`Editor/Project`, `Editor/UI/WelcomeScreen`) | `rm_engine` (`rm_gameplay` from Phase 8) | ImGui (docking, with its vcpkg-built SDL3 and OpenGL3 backends), ImGuizmo |
| `rm_tests` | **exists** | exe | `Tests/` (unit, dependency smoke tests; integration later) | — | Catch2, every engine lib |

Targets are created in the phase that gives them real content, so no empty placeholder libraries exist. Splitting `rm_engine` further is deferred until a module needs to be built or tested independently; directory boundaries and include rules are still enforced inside it.

### Boundary enforcement

- Link visibility: third-party libraries are `PRIVATE` to their owning target.
- `Tools/check_includes.py` scans `#include` lines in `Engine/`, `Editor/`, `Runtime/` and `Tests/` and fails on forbidden directions (Engine → Editor/Runtime, Core → any module, Platform/Renderer → higher modules, EnTT in low layers, third-party or OS headers outside their owning module, relative or non-root quoted includes). CTest runs it as `IncludeBoundaries`, and runs its own test cases as `IncludeBoundariesSelfTest`.

## 5. Source conventions

- Includes are written relative to the repository root (`#include "Engine/Core/Log.h"`). Each target adds the repository root as its include directory.
- C++23, namespace `rm`. Naming and formatting rules are in `.cursor/rules/cpp-standards.mdc` and `.clang-format`.
- Errors: `rm::Result<T>` = `std::expected<T, rm::Error>`. No exceptions across engine APIs.
- Coordinates: right-handed, Y-up, -Z forward, metres.

## 6. Renderer design *(partially implemented)*

Implemented (Phases 2 and 3):

- Public API is backend-neutral. OpenGL 4.5 (DSA) lives in `Engine/Renderer/Backend/OpenGL/`.
- Each frame the application fills a plain-data `FrameView` (size, clear colour, `Camera`, a span of `DrawItem{mesh, material, transform}`, optional `GridSettings` and `SkySettings`, a span of `Light`s, and `RenderSettings settings`) and calls `Renderer::render()`. The renderer keeps nothing from it, sorts draws by shader, material, then mesh, and has no knowledge of ECS.
- `RenderSettings` (per frame, so different views can look different) holds every independent look control: internal height and optional fixed aspect ratio, upscale filter, integer scaling, texture filter, affine texture mapping, vertex snapping and precision, colour depth, dithering, depth precision, optional `FogSettings`, lighting mode, optional `ShadowSettings` and the debug view. New look controls are added as fields here. Rendering code branches on these fields only.
- Materials are data (`MaterialDesc`: shader, linear base colour, optional base-colour texture, cull mode) with an immutable per-material uniform buffer. Textures are RGBA8 with a full mip chain, sRGB or linear; a built-in 1x1 white texture stands in when a material has none. Three samplers (nearest without mipmaps, bilinear without mipmaps, trilinear; repeat) are created once and the one for `RenderSettings::textureFilter` is bound for the frame.
- Colour: linear workflow. The scene is drawn into an offscreen target (`GL_SRGB8_ALPHA8` colour + `GL_DEPTH_COMPONENT32F` depth) with `GL_FRAMEBUFFER_SRGB` enabled.
- Internal resolution and upscaling: `computeUpscaleLayout` (`Engine/Renderer/UpscaleLayout.h`, unit tested) turns the settings and window size into the internal size (the window's area of the image shape when `internalHeight` is 0, otherwise `internalHeight` × aspect) and the output rectangle (the largest rectangle of the image's shape in the window, or the largest whole multiple with integer scaling when it fits). The scene target is resized to the internal size (clamped to the GPU's texture limit); the camera, shadow fitting, sky and grid use its aspect ratio. The present pass clears the window to black and blits the target into the output rectangle with `GL_NEAREST` or `GL_LINEAR`, with `GL_FRAMEBUFFER_SRGB` off so the encoded values are copied (bilinear therefore blends in display space). Invalid settings (internal height above `kMaxInternalHeight`, aspect ≤ 0) assert and fall back to the window resolution.
- Retro vertex effects: `Common/RetroVertex.glsl` is included by `Lit/Standard` and `Debug/View`. `retroClipPosition()` rounds the view-space position to `vertexPrecision` metres, projects it and, for vertices in front of the camera, rounds the screen position to a grid of `vertexSnapPixels` internal pixels (the internal size comes from the frame block). Both stages also pass a `noperspective` copy of the UV, and `retroUv()` blends the perspective-correct and affine UVs by `affineTextureMapping`, so switching needs no shader variants. The values reach the shaders in the frame block (`uRetroVertex`, `uInternalSize`); out-of-range values assert and count as off. Shadow maps, the sky and the grid are not affected.
- Retro colour pass (`RenderPass::Post`): when `colorBitsPerChannel` or `dithering` is set, after the grid a screen-covering triangle runs `Post/RetroColor`, which `texelFetch`es the scene colour, encodes it to sRGB, quantises it to `2^bits - 1` steps (255 when only dithering) with a 0.5 or 4×4 Bayer threshold and writes a display-encoded `GL_RGBA8` post target (created on first use, sized like the scene target, counted in stats). Present then blits the post target instead of the scene target. The reference maths is `Engine/Renderer/RetroColor.h` (unit tested), mirrored in `Common/RetroColor.glsl`. Bits above `kMaxColorBitsPerChannel` assert and count as 0; a missing shader logs once and the image is shown unreduced.
- Fog: `Common/Fog.glsl` blends final (tone-mapped) colours linearly to the fog colour by distance from the camera between `start` and `end`, in `Lit/Standard` and the grid; the sky blends to it by `skyAmount`. Debug data views have none. Invalid fog asserts and is ignored.
- Depth precision: `Common/RetroDepth.glsl` recovers the view distance from `gl_FragCoord.z` and the projection matrix, rounds it to `depthPrecision` metres and writes the matching reverse-Z depth to `gl_FragDepth` (with an optional pull towards the camera, used by the grid). Writing `gl_FragDepth` disables early depth testing, so `buildProgram` compiles a second program with `RM_RETRO_DEPTH` defined (inserted after `#version` in the preprocessed fragment source) for every shader whose fragment stage mentions it; `ShaderSlot::retroDepthProgram` holds it, hot reload rebuilds both, and `Impl::sceneProgram()` picks it for material draws, the debug view and the grid only on frames with depth precision.
- Uniform data: a per-frame block (camera matrices, sun and sky light, retro vertex, depth and colour settings, fog, internal size), a per-draw block (model and normal matrices) and a per-material block. All per-draw blocks of a frame are uploaded in one buffer update and bound with `glBindBufferRange`; the buffer grows when needed and is never shrunk.
- Shaders: `#include "Path.glsl"` is resolved by the engine (paths relative to the shader folder, each file once) with `#line` mapping, and binding numbers are injected as defines. A shader that fails to preprocess, compile or link keeps its handle and draws with a built-in magenta error shader.
- Shader hot reload: each shader remembers every file its last build read (both stages and all includes, also ones that could not be read) with their write times. `Renderer::reloadChangedShaders()` rebuilds the shaders whose files changed into the same slot, so handles and materials stay valid; a failed rebuild logs the error and keeps the previous program. Lazily loaded built-in shaders that were missing remember their stage files and are retried on the next frame once those change. The application calls it every 0.5 s in builds with asserts (Debug, Dev), which also read shaders from the source tree (`RM_SHADER_SOURCE_DIR`, set on `rm_engine` for non-Release configurations) when it exists; Release reads the copy beside the executable and does not poll.
- Floor grid: when `FrameView::grid` is set, after the draws the renderer draws one camera-centred quad on Y = 0 (generated from `gl_VertexID`) with the `Environment/Grid` shader. Lines are computed per pixel (anti-aliased, minor and major, faded where too dense and towards the fade distance), alpha-blended, depth-tested without depth writes and pulled forward with a polygon offset so a floor at Y = 0 does not fight it. Its settings go through a per-frame grid uniform block. The shader is loaded on first use; missing files disable the grid with one logged error.
- Sky: frame order is opaque draws → sky → grid. When `FrameView::sky` is set, a screen-covering triangle at the far depth (`GL_GEQUAL`, no depth writes) runs `Environment/Sky`: a single-scattering atmosphere (Rayleigh, Mie, ozone; 16 view × 8 light samples per pixel, `Common/Atmosphere.glsl`), a sun disc and sunlit ground below the horizon, multiplied by the exposure and tone mapped (Khronos PBR Neutral, `Common/Tonemap.glsl`) in the shader, so the scene target stays 8-bit sRGB. `evaluateSkyLighting` (`Engine/Renderer/Sky.h`) runs the same model on the CPU (mirrored constants) to give the sunlight colour and the sky light on an upward surface; the backend caches it while the settings are unchanged and passes the exposed values in the frame uniform block (`uSunDirection`, `uSunColor`, `uAmbientColor`). Without a sky, a neutral white light is used.
- Lights: `FrameView::lights` (directional, point, spot) is uploaded once per frame into a fixed lights uniform block (`Common/Lights.glsl`, up to `kMaxLights` = 16, extra lights ignored with one warning, invalid lights asserted and skipped) together with `RenderSettings::lightingMode`. Light colours are pre-multiplied by intensity and the sky exposure. `Common/Lighting.glsl` computes diffuse (Lambert) irradiance from the sun, sky light with ground bounce and every light (inverse-square falloff windowed to the range, smooth spot cones). `Lit/Standard` evaluates it in the vertex shader (per-vertex mode) or the fragment shader (per-pixel mode), selected by a uniform so switching needs no shader variants, then tone maps. Every light affects every object (no per-object selection yet).
- Shadows: frame order is shadow maps → opaque draws → sky → grid. When `RenderSettings::shadows` is set, the draws are validated, sorted and their object uniforms uploaded once (`prepareDraws`), then `GLShadowMaps` (`Backend/OpenGL/GLShadowMaps`) draws them depth-only with `Shadow/Depth` (material cull modes, slope depth bias) into reverse-Z `GL_DEPTH_COMPONENT32F` maps: one sun map (orthographic, fitted by `fitSunShadow` in `Engine/Renderer/ShadowFitting.h` around a rotation-independent bounding sphere of the view up to the shadow distance, snapped to whole texels) and a 4-layer array for spot lights with `castsShadows` (`fitSpotShadow`, half resolution, first `kMaxShadowedSpotLights` in light order, extra ones warned once). `Common/Shadows.glsl` (uniform block + comparison samplers) looks them up with a normal offset, 3×3 bilinear PCF when soft or the single snapped texel when hard, fading sun shadows over the last 10 % of the distance. `Common/Lighting.glsl` returns `SurfaceLight` (unshadowed light, the sun and each shadowed spot separately) so `Lit/Standard` can compute it per vertex and still apply shadows per pixel. The shadow block and 1×1 placeholder maps are always bound, so lit shaders need no variants. A missing `Shadow/Depth` disables shadows with one logged error.
- Debug views: `RenderSettings::debugView` goes to shaders through a debug uniform block (`Common/DebugView.glsl`). The data views (normals, UVs, depth, lighting-only, shadows) draw every item with `Debug/View` instead of its material's shader (keeping the cull mode), clear to a dark grey and skip the sky and grid; lighting-only and shadows use the shared `Lighting.glsl`/`Shadows.glsl`, so they show exactly what lit shaders receive. Wireframe draws the normal frame, then every item again as lines (`glPolygonMode`, `GL_GEQUAL`, line polygon offset, no depth writes) inside the opaque pass. A missing `Debug/View` logs one error and frames render normally.
- Output targets: `FrameView::target` (default 0) selects one set of scene, post-process and output textures, frame timer and statistics, created on first use; the editor renders its Scene View into target 0 and its Game View into target 1.
- Stats: `Renderer::stats(target)` returns the last frame's `RendererStats` for that target. Draw calls and triangles are counted at each draw call in every pass; CPU time is `steady_clock` around `render()`. `GLFrameTimer` writes a timestamp query at the frame start and after each `RenderPass` (also empty ones) into a ring of 4 frames and reads a slot only when its last query is available, so GPU times lag a few frames and never stall. Memory is the sum the renderer allocated (meshes, materials, uniform buffers including object-buffer growth, textures with all mips, the scene target, shadow maps), not a driver query.
- Reverse-Z projection (`Camera::projectionMatrix`) with `glClipControl(GL_LOWER_LEFT, GL_ZERO_TO_ONE)`, depth cleared to 0 and `GL_GREATER`. Back faces (clockwise) are culled.
- Presets: `authenticPs1Preset()`, `enhancedRetroPreset()` and `modernLowPolyPreset()` (`Engine/Renderer/RenderPresets.h`, unit tested) return complete `RenderSettings` values with fog and the debug view unset. Rendering code branches on settings only, never on preset names.

Planned:

- Frame: shadows → scene pass at internal resolution → retro post (dither, quantise) → upscale/present (all implemented) → UI at output resolution.
- Per-material overrides of the retro vertex effects, if a real use case needs them (today every surface uses the frame's settings). Post-processing stays separate from the vertex effects.
- Sky extensions: clouds, time of day, night sky, multiple scattering.
- Mapping window positions to internal pixels (for viewport picking, Phase 5) uses `computeUpscaleLayout`'s output rectangle.
- The editor diagnostics panel (Phase 5) shows `RendererStats`; the runtime's window-title display is temporary.
- Shadow extensions: cascades, point-light shadows, per-object cast/receive flags (with the Phase 4 `MeshRenderer`).

## 7. Scene design *(partially implemented)*

Implemented (Phase 4 slice 1):

- `Engine/Scene` (part of `rm_engine`; EnTT is a public dependency of `rm_engine`). `Scene` owns one `entt::registry`, a GUID → entity map and the ordered list of root GUIDs; it is neither copyable nor movable because `GameObject`s point at it. `GameObject` (`Scene*` + `entt::entity`) is a copyable, non-owning handle with the component API (`addComponent`, `getComponent`, `tryGetComponent`, `hasComponent`, `removeComponent`), name and active flag, `parent()`/`children()`, `setParent()`, `worldMatrix()` and `destroy()`. `IdComponent`, `MetadataComponent` and `HierarchyComponent` are scene-managed (a concept stops them being added or removed by hand).
- Every object is created with `IdComponent`, `MetadataComponent{name, active}`, `TransformComponent{position, rotation, scale}` (local), `HierarchyComponent{parent GUID, ordered children}` and the runtime-only `WorldTransformComponent`. Hierarchy links are GUIDs, resolved through the scene's map.
- `setParent` appends the object as the last child (or root), refuses other scenes and cycles, and by default recomputes the local transform from the world matrix (translation, rotation and scale only; shear is dropped). `destroy` removes the subtree depth-first.
- `Scene::updateWorldTransforms()` walks the hierarchy from the roots and writes every object's world matrix; it does no dirty tracking (approved). `GameObject::worldMatrix()` computes one object's matrix on demand.

Implemented (Phase 4 slice 2):

- Render components (`Engine/Scene/RenderComponents.h`): `MeshRendererComponent{mesh GUID, material GUID}`, `CameraComponent{fov, near, far, primary}`, `LightComponent` (the `rm::Light` fields without position and direction, which come from the world matrix; −Z is forward).
- `ResourceRegistry` (`Engine/Assets`, part of `rm_engine`) maps GUIDs to `MeshHandle`/`MaterialHandle`; registration fails on nil or duplicate GUIDs and invalid handles. `registerBuiltinResources` creates the built-in primitives and the default material under fixed GUIDs (`rm::builtin::k*`). Until Phase 6 the application registers its own resources under fixed GUIDs; Phase 6 fills the same registry from asset files.
- `SceneEnvironment{optional SkySettings, optional FogSettings}` belongs to the scene.
- `SceneRenderer::buildFrame(scene, resources, frame)` calls `updateWorldTransforms()`, walks the hierarchy depth-first in order skipping inactive subtrees, and fills `frame.draws`, `frame.lights`, `frame.camera` (first active primary camera; returns false when there is none), `frame.sky` and `frame.settings.fog`. The lists are owned by the `SceneRenderer`. Missing resources skip the object with one warning per object. The renderer still knows nothing about scenes.
- `ShowcaseScene` (`Engine/Application`) is the temporary sample content of both executables, replacing `PrimitiveShowcase`.

Implemented (Phase 4 slice 3):

- `TypeInfo` (`Engine/Scene/TypeInfo.h`): name (file key), display name, description, category, doc link, `PropertyInfo` list and an optional cross-property `validate`. Properties carry a `PropertyType` (Bool, Int, Float, Vec3, Color, Quat, String, Guid, Enum), limits, enum options, a serialized flag, the default value of a default-constructed struct and type-erased `get`/`set` over `PropertyValue` (a `std::variant`). `check()` validates limits, finiteness, enum values and the rule.
- `ComponentRegistry` (`Engine/Scene/ComponentRegistry.h`) owns `ComponentInfo`s (a `TypeInfo` plus `has`/`add`/`remove`/`get` on a `GameObject`; scene-managed components cannot be added or removed) and settings `TypeInfo`s, looked up by name or C++ type, in registration order. `TypeBuilder<T>` fills them from member pointers. `registerSceneTypes` (`SceneTypes.cpp`) registers Metadata, Transform, MeshRenderer, Camera, Light, Sky and Fog. The registry is an explicitly owned object, not a singleton.

Planned:

- EnTT registry per `Scene`. `rm::GameObject` is a non-owning handle wrapper with a beginner-friendly API.
- Components are plain structs registered in a `ComponentRegistry` with metadata (display name, description, properties, defaults, validation, doc link). The Inspector and the serializer both consume this metadata.
- Persistent identity: `IdComponent` (128-bit GUID). Hierarchy by GUID; folders have no transform.
- Play-in-editor clones the edit scene by serialize → deserialize and runs it with the same systems as the standalone runtime.

## 8. Data formats *(partially implemented)*

Versioned JSON with a `{ "format", "version", "data" }` header: `.rmproject`, `.rmscene`, `.rmprefab`, `.rmmat`, `.rmgraph`, and `.meta` asset sidecars containing the asset GUID and import settings. Processed assets are cached in `<Project>/Cache/` (regenerable, gitignored).

Implemented: `rm.project` v1 (`Engine/Serialization/ProjectSerializer.h`: `name` and the project-relative `startupScene`) and `rm.scene` v3 and `rm.prefab` v1 (`Engine/Serialization/SceneSerializer.h`; scene v1 lacked folders and v2 prefab instances, both load through migrations that change nothing). The serializer is generic over the component registry: it writes the environment (scenes only) and every object in hierarchy order (`id`, `parent`, `"folder": true` for folders, `"prefab": {id, source}` for prefab instance objects, `components` keyed by registered name, one field per saved property; for prefab instances only the properties that differ from the prefab's object). nlohmann/json is a private dependency of `rm_engine`, included only in `Engine/Serialization/*.cpp` and the private `Engine/Serialization/JsonDocument.h` (shared header and migration handling). Loading parses into a staging scene and only replaces the target on success; migrations are a per-format list of JSON-to-JSON functions applied before reading. Saving uses `writeTextFileAtomically` from `rm_core`. The other formats are planned.

Project layout:

```text
MyGame/
├── MyGame.rmproject
├── Scenes/
├── Assets/{Models,Textures,Materials,Audio,Animations}/
├── Scripts/{Lua,Visual}/
├── UI/
├── Prefabs/
├── ProjectSettings/
└── Cache/            (generated)
```

## 9. Dependencies

Managed by vcpkg manifest mode: `vcpkg.json` lists the libraries; `vcpkg-configuration.json` pins the registry to microsoft/vcpkg commit `8f2b5898656a4b1d6fa0f05b82c89b5580230c11`. Versions below are what that baseline resolves to. Each library has a smoke test in `Tests/Dependencies/`.

| Library | Version | Purpose | Owner module | CMake target | Licence |
|---|---|---|---|---|---|
| SDL3 | 3.4.22 | Window, input, GL context | Platform/Input | `SDL3::SDL3` | zlib |
| glad (GL 4.5 core, loader) | 0.1.36 | OpenGL loader | Renderer backend | `glad::glad` | MIT |
| GLM | 1.0.3 | Math | all (public) | `glm::glm` | MIT |
| EnTT | 4.0.0 | ECS | Scene/ECS (public) | `EnTT::EnTT` | MIT |
| Dear ImGui (docking, SDL3 + OpenGL3 backends) | 1.93.1 | Editor UI | Editor | `imgui::imgui` | MIT |
| ImGuizmo | 1.10 | Gizmos | Editor | `imguizmo::imguizmo` | MIT |
| Jolt Physics | 5.7.0 | Physics | Physics | `Jolt::Jolt` | MIT |
| miniaudio | 0.11.26 | Audio, WAV/OGG decode | Audio | `rm_dep_miniaudio` | MIT-0 / public domain |
| Lua | 5.4.8 (override) | Scripting VM | Scripting | `rm_dep_lua` | MIT |
| sol2 | 3.5.0 | Lua binding | Scripting | `sol2::sol2` | MIT |
| nlohmann/json | 3.12.0 | JSON | Serialization | `nlohmann_json::nlohmann_json` | MIT |
| stb (stb_image) | 2026-08-02 | PNG/JPEG decode | Assets | `rm_dep_stb` | MIT / public domain |
| fastgltf | 1.0.2 | glTF/GLB import | Assets | `fastgltf::fastgltf` | MIT |
| tinyobjloader | 2.0.0rc13 | OBJ import | Assets | `tinyobjloader::tinyobjloader` | MIT |
| Catch2 | 3.16.1 | Tests | Tests | `Catch2::Catch2WithMain` | BSL-1.0 |

FBX import is not supported. It will be re-evaluated if a real need appears (see decision log).

## 10. Technical risks

1. **Hybrid GPU.** The machine has an AMD integrated GPU and an RTX 5080. Without opt-in, the OpenGL context may be created on the integrated GPU. Executables will export `NvOptimusEnablement` and `AmdPowerXpressRequestHighPerformance`, and the renderer logs `GL_RENDERER` at startup.
2. **vcpkg first configure.** The bundled vcpkg has no local registry; the first configure needs network access and builds every dependency from source (Jolt, SDL3 and others take several minutes). The binary cache makes later configures fast.
3. **ImGui docking + ImGuizmo versions.** ImGuizmo tracks ImGui closely; mismatched versions in a vcpkg baseline cause compile errors. Covered by a dependency smoke test; re-run it whenever the baseline changes.
4. **Jolt configuration defines.** Jolt's compile definitions (e.g. `JPH_DOUBLE_PRECISION`, `JPH_DEBUG_RENDERER`, `JPH_OBJECT_STREAM`) must match between the library and engine code or memory layouts differ at runtime. Consume them only through Jolt's exported CMake target. The dependency smoke test calls `JPH::RegisterTypes()`, which verifies the configuration matches.
5. **C++23 on MSVC.** CMake maps C++23 to `/std:c++latest`. `std::expected` and `std::format` are available; avoid `import std;` and other still-maturing features. sol2 compatibility with the latest MSVC standard mode must be verified early.
6. **Affine mapping artefacts.** True affine interpolation distorts large or near-camera triangles, and clipped triangles warp differently from PS1 hardware. Authentic results rely on low-poly, well-subdivided meshes. Optional automatic subdivision is a possible later feature.
7. **Reverse-Z with gizmos and retro depth effects.** ImGuizmo expects a conventional projection matrix; the editor passes it a standard projection. Retro depth effects are shader-emulated.
8. **Scope.** The specification spans a full commercial engine. The roadmap enforces a sandbox-first vertical slice.

## 11. Open decisions

None at present. New ones are listed in `ROADMAP.md` under the current phase until resolved, then recorded below.

## 12. Decision log

| Date | Decision | Reason | Alternatives considered |
|---|---|---|---|
| 2026-12-09 | Project-specific rules live in `.cursor/rules/*.mdc`, one file per concern; only `project-overview` and `cursor-workflow` are always applied | Keep context focused; scoped rules apply automatically to matching files | One large rule file |
| 2026-12-09 | vcpkg manifest mode with a pinned git-registry baseline, using the VS-bundled vcpkg; triplet `x64-windows-static-md` | Reproducible versions, no extra tool install, binary caching, no DLL deployment | CMake FetchContent / CPM |
| 2026-12-09 | Dedicated importers: fastgltf (glTF/GLB) + tinyobjloader (OBJ); no FBX initially | Much smaller and faster than Assimp; glTF is the primary interchange format | Assimp (adds FBX, heavier build and slower import) |
| 2026-12-09 | Lua 5.4 with sol2 bindings; Lua pinned to 5.4.8 by vcpkg override because the baseline ships 5.5.1, which sol2 does not support | Modern Lua with a well-tested binding library | LuaJIT + sol2 (Lua 5.1 language), raw Lua C API |
| 2026-12-09 | Catch2 v3 as the single test framework | Mature, good CTest integration, sections/tags | doctest |
| 2026-12-09 | Supporting libraries glad, nlohmann/json and stb_image approved | Smallest established options for GL loading, JSON and image decoding | glbinding, RapidJSON/simdjson, WIC |
| 2026-12-09 | Engine targets are created in the phase that gives them real content | Avoid empty placeholder libraries; keep every target meaningful and tested | Create all module targets up front |
| 2026-12-09 | Exhaustive enum switches enforced by the compiler (`/we4062`, no `default:`) | New enumerators fail the build until every switch handles them | Code review only |
| 2026-12-09 | `rm_renderer` does not link `rm_platform`; the application passes it a GL proc-address loader function | Renderer stays testable and independent of SDL; only the loader function crosses the boundary | Renderer depends on `rm_platform` and queries the window directly |
| 2026-12-09 | Shader binding points are injected as `#define RM_*` lines from `ShaderBindings.h` instead of a mirrored GLSL include | Single source of truth; C++ and GLSL cannot drift apart | Hand-maintained `Shaders/Common/Bindings.glsl` |
| 2026-12-09 | Renderer API is one `render(const FrameView&)` call per frame (replacing Phase 1's `beginFrame`/`draw`) | Matches the planned FrameView design; lets the renderer sort and batch the whole frame | Immediate-mode draw calls |
| 2026-12-09 | Per-draw data goes through uniform blocks bound by range, not plain uniforms at fixed locations | Setting a uniform location a program lacks is a GL error, so plain uniforms would make the error shader and future shaders declare every uniform | Explicit uniform locations; per-draw buffer updates |
| 2026-12-09 | Shader compile/link/include errors fall back to the error shader; a missing `.vert`/`.frag` file is still a `NotFound` error | Authoring mistakes stay visible without crashing; a missing file is a deployment problem the caller must see | Fail on every error; fall back on every error |
| 2026-12-09 | *(approved by user)* Renderer API adds `createTexture(TextureData)` and `createMaterial(MaterialDesc)`; `DrawItem` names a material instead of a shader | Materials are data (shader + parameters + texture + cull mode); Phase 6 only adds loading them from files | Keep the shader in `DrawItem` beside the material |
| 2026-12-09 | *(approved by user)* Linear colour workflow: colours given to the renderer are linear, colour textures are sRGB and decoded on sampling, the scene target is sRGB-encoded | Correct lighting and blending; retro looks come from the Phase 3 effects, not from wrong maths | Work directly in display (gamma) space |
| 2026-12-09 | *(approved by user)* The floor grid is a renderer-drawn overlay requested per frame through `std::optional<GridSettings> FrameView::grid`, drawn in the scene pass (it needs the scene depth) | Editor viewports can show it and the runtime can omit it without scene objects faking it; settings stay plain data | A grid shader used as the floor's material with hard-coded parameters |
| 2026-12-09 | *(approved by user)* Procedural sky via `std::optional<SkySettings> FrameView::sky` (sun direction, intensity, haze, exposure) plus CPU `evaluateSkyLighting` in `Engine/Renderer/Sky.h`; single-scattering atmosphere; the sky (and lit shaders) apply exposure and tone mapping themselves, keeping the 8-bit sRGB scene target; the sun and sky light feed the debug shader through the frame block | Realistic sky and sunsets at negligible cost; no change to the slice 2 target; lighting inputs ready for slice 5 | Preetham analytic sky; 16-bit float scene target with a tone-mapping pass; sky without lighting until slice 5 |
| 2026-12-09 | *(approved by user)* Lights via `std::span<const Light> FrameView::lights` (directional, point, spot; up to 16 per frame in one uniform block) and a temporary `FrameView::lightingMode` (per pixel / per vertex) until Phase 3 `RenderSettings`; diffuse-only Lambert model; `Lit/Standard` replaces and removes `Debug/NormalShaded` | Retro-authentic, no material changes, runtime-switchable lighting mode without shader variants; a fixed small light budget fits the target scale | Blinn-Phong with per-material specular; storage-buffer or clustered lights; keeping the debug shader |
| 2026-12-09 | *(approved by user)* Slice 6 split into 6a (shadow maps) and 6b (diagnostic views and renderer stats). Shadows via `std::optional<ShadowSettings> FrameView::shadows` (resolution, distance, soft) until Phase 3 `RenderSettings`, plus `Light::castsShadows`: one texel-snapped sun map fitted to the view and up to 4 spot-light maps; shadows looked up per pixel in both lighting modes | One milestone per task; a single stable sun map fits the target scale; spot shadows add the most visible value for local lights; crisp shadows over blocky per-vertex light | All of slice 6 at once; cascaded sun shadows; sun-only shadows; per-vertex shadow lookups |
| 2026-12-09 | *(approved by user)* Debug views via `DebugView FrameView::debugView` (None, Wireframe, Normals, Uvs, Depth, LightingOnly, Shadows; temporary until Phase 3 `RenderSettings::debugView`), data views drawn with one built-in `Debug/View` shader; `RenderPass` enum, `RendererStats` and `Renderer::stats()` with non-stalling timestamp queries and renderer-tracked memory; the runtime shows stats in its window title until the Phase 5 diagnostics panel | Views work for every material and future user shader without variants; stats are cheap and always on; visible without UI | Per-shader debug variants; `GL_TIME_ELAPSED` queries (cannot nest, stall when read immediately); logging stats on a key press |
| 2026-12-10 | *(approved by user)* Shader hot reload via public `Renderer::reloadChangedShaders()` (write-time check of every stage and include file, rebuilt behind the same handle); a failed rebuild keeps the last working version; Debug/Dev builds read shaders from the source tree and the application checks every 0.5 s | Saving a shader is enough to see it; a typo does not turn the scene magenta; no file-watcher dependency or thread | Magenta error shader on a failed rebuild; reading the deployed copy (needs a build per edit); manual reload key; OS change notifications |
| 2026-12-10 | *(approved by user)* Phase 3 in five slices (settings + resolution + upscale + texture filter; affine + vertex snapping/wobble; dither + quantise; depth effects + fog; presets). `RenderSettings` is per frame (`FrameView::settings`) and absorbs `lightingMode`, `shadows` and `debugView`; internal resolution given as a height with the width from the aspect ratio, optional fixed aspect with black bars, `UpscaleFilter` (nearest, bilinear), `integerScaling`, `TextureFilter` (nearest, bilinear, trilinear); upscaling by framebuffer blit | Editor viewport and game view can differ; a height suits any window shape; the blit needs no extra shader | Renderer-wide `setSettings()`; explicit internal width and height; an upscale shader pass (comes with the post pass if needed) |
| 2026-12-10 | *(approved by user)* Retro vertex effects as `RenderSettings` fields: `affineTextureMapping` (float 0–1 blend), `vertexSnapPixels` (grid in internal pixels, 0 = off), `vertexPrecision` (view-space step in metres, 0 = off); wobble is their combined result with no own field; implemented in the shared `Common/RetroVertex.glsl` via the frame block | A blend allows subtle "enhanced retro" looks; pixel units stay meaningful at any internal resolution; one include keeps every surface shader consistent | Boolean affine switch; a separate wobble amount; snapping in normalised device units; per-material settings |
| 2026-12-10 | *(approved by user)* Remaining Phase 3 API: `colorBitsPerChannel` (0–8) + `dithering` (4×4 Bayer) in a post pass with new `RenderPass::Post`, quantised in display space, CPU reference in `RetroColor.h`; `std::optional<FogSettings> RenderSettings::fog` (linear colour, start, end, `skyAmount` 0–1) applied per pixel to lit surfaces and the grid; `depthPrecision` (metres) rounding fragment depth via `gl_FragDepth`; presets as `authenticPs1Preset()`, `enhancedRetroPreset()`, `modernLowPolyPreset()` in `RenderPresets.h`, leaving fog and the debug view unset | PS1-accurate colour; post pass only costs while used; fog blends seamlessly into the sky by choice; depth effect without degrading the real depth buffer; presets are plain values | Dither strength float; fog always or never covering the sky; per-triangle (ordering-table) depth; preset enum or names in rendering code |
| 2026-12-10 | Depth precision is implemented with a second program per shader whose fragment stage mentions `RM_RETRO_DEPTH` (compiled from the same preprocessed source with the define added), used only on frames with `depthPrecision` | Writing `gl_FragDepth` disables early depth testing; the approved promise was that this costs only while the effect is on | Always writing `gl_FragDepth` (slower for every frame); a general shader-variant system (no second use case yet) |
| 2026-12-10 | *(approved by user)* Phase 4 in six slices (scene core; rendering from scenes; component registry; scene files; folders and multiple scenes; prefabs). `Scene` owns an EnTT registry, `GameObject` is a copyable handle; `Id`, `Metadata` (name, active), `Transform` (local) and `Hierarchy` (parent GUID, ordered children) components; world matrices recomputed for every object once per frame into a runtime-only `WorldTransformComponent`; `MeshRenderer` refers to meshes and materials by GUID through a `ResourceRegistry` (fixed GUIDs for built-in primitives, application-registered materials until Phase 6); `SceneEnvironment` (optional sky and fog) per scene; `.rmscene` v1 written from component metadata; folders have no transform and never sit under a transformed parent; several scenes can be loaded and rendered together without cross-scene references; prefabs are resolved through caller-supplied loaded prefabs by GUID until the Phase 6 asset database | Components are edited through references, so dirty tracking would be unreliable and a full pass is cheap at this scale; GUID references survive Phase 6 unchanged; one metadata source for the inspector and the serializer | Dirty flags with setter-only editing; renderer handles stored in components; deferring prefabs to Phase 6 |
| 2026-12-10 | Folders (approved slice 5 scope) are objects tagged with a scene-managed `FolderComponent`, without `TransformComponent` or other components; scene files move to `rm.scene` v2 with an optional `"folder": true` object flag (the v1-to-v2 migration changes nothing). Several scenes render together through `SceneRenderer::buildFrame(std::span<Scene* const>, ...)`: draws and lights of all, the first primary camera in scene order, the environment of the first scene | Folders stay ordinary objects for GUIDs, hierarchy and activation; the version bump makes older builds reject files with folders instead of loading them as transformed objects; one main scene owns the look | A separate folder node type outside the registry; a registered "Folder" component in v1 (older builds would give folders a transform); merging environments of several scenes |
| 2026-12-10 | Interim prefabs (approved slice 6 scope): `PrefabLibrary` in `Engine/Scene` owns loaded prefab content (a `Scene` with one root object) by caller-chosen GUID; `instantiatePrefab` copies objects through `ComponentRegistry::copyComponents` and tags them with a scene-managed `PrefabInstanceComponent{prefab, source}`; `.rmprefab` is `rm.prefab` v1 (objects only, no nested prefabs); `rm.scene` v3 stores every instance object with its own GUID plus only the differing properties, and the scene serializer functions take an optional `const PrefabLibrary*` | Stable GUIDs for every instance object keep references valid; per-object differences keep property changes in prefabs flowing to instances; prefab content as a `Scene` reuses all scene code and the reader | Storing only the instance root with a source-to-instance GUID map (structural propagation, but unstable GUIDs for new prefab objects); prefabs in `ResourceRegistry` (would make `Engine/Assets` depend on scenes) |
| 2026-12-10 | *(approved by user)* Phase 5 in eight slices (ImGui + theme + dockspace; panel registry + viewport + editor camera; hierarchy + selection + Create menu; command history + metadata inspector; gizmos; console + diagnostics + workspaces; play-in-editor on a serialized copy + preset switch; welcome screen + `rm.project` v1). Native hooks: `Platform::setEventHook(std::function<void(const void*)>)` called with every SDL event before input handling, `Window::nativeWindow()`/`nativeGLContext()` as `void*`, `Application::onRenderOverlay()` between render and swap; the ImGui backends are the vcpkg-built ones, used only from `Editor/`. Viewport output: `FrameView` chooses Window (default) or Texture, the present pass scales into an offscreen texture of the frame size, `Renderer::outputTexture()` returns its native handle as `uint64_t`, and the renderer re-establishes the GL state it relies on each frame. Picking: ray against triangles, with `ResourceRegistry` keeping CPU copies of registered meshes. Undo: property commands store GUID, component, property and before/after values; create/delete store the subtree as rm.scene text through new `serializeObjects`/`deserializeObjects`; drags merge into one command | One reviewable slice per task; SDL and GL stay out of engine headers and editor code; the viewport shows exactly what the runtime would show; exact picking is cheap for low-poly meshes; commands never hold pointers or entities | Editor-owned SDL event loop; rendering the scene a second time for the viewport; bounding-box or GPU ID-buffer picking; whole-scene snapshots per command |
| 2026-12-10 | *(approved by user)* Phase 5.1 in four slices (gizmo fixes; multi-selection with batch operations and multi-object gizmos; inspector multi-object editing, custom drawers and environment editing; separate Scene and Game views). Scene and Game views: `FrameView` gains an output target id, the renderer keeps one output texture per target (`outputTexture(id)`, id 0 by default) and records statistics per target; the editor renders the Game View's frame itself only while that view is visible. Asset selection in the inspector is deferred to the Phase 6 asset browser | Additive change that leaves the runtime untouched; a hidden view costs nothing | One view switching cameras while playing (Phase 5); a second renderer instance; an interim mesh/material drop-down |
