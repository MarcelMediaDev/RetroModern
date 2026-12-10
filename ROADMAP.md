# RetroModern — Roadmap

Checkboxes are ticked only for functionality that is implemented, built and verified.

**Current milestone: Phase 5.1 — Editor completion** (Phases 0–5 complete, Phase 5 pending the sandbox checklist above; Phase 5.1 slice 1 done; next: Phase 5.1 slice 2, then Phase 6).

## First functional milestone: The Sandbox

The sandbox is a vertical slice through Phases 1–5 (plus a minimal Play mode from Phase 8). Only the parts of those phases it needs are built first; the rest of each phase follows after the sandbox works.

When the editor launches, the developer can:

- [ ] Open the Sandbox project
- [ ] See an empty 3D world
- [ ] See a white floor with a grey grid
- [ ] See a realistic procedural sky
- [ ] Create a low-poly 3D object
- [ ] Move, rotate and scale it
- [ ] Select objects in the viewport or hierarchy
- [ ] Inspect and edit components
- [ ] Save and reload the scene
- [ ] Press Play and enter a working runtime environment
- [ ] Switch the renderer between Authentic PS1 and Modern Low-Poly

## Phase 0 — Repository and architecture

- [x] Inspect environment and toolchain
- [x] Project-specific Cursor rules (`.cursor/rules/`)
- [x] `ENGINE_ARCHITECTURE.md`, `ROADMAP.md`, `README.md`, `CHANGELOG.md`, `CONTRIBUTING.md`
- [x] `.clang-format`, `.gitignore`
- [x] Resolve open decisions (recorded in the `ENGINE_ARCHITECTURE.md` decision log)
- [x] Initialise the git repository
- [x] `CMakePresets.json` (debug / dev / release), root `CMakeLists.txt`, `CMake/` helpers
- [x] `vcpkg.json` + pinned baseline; all 15 agreed dependencies configure, build and pass a smoke test
- [x] `rm_core` (logging, assertions, `Result`/`Error`, GUID) and `rm_tests` build with `/W4 /WX` in Debug and Release
- [x] `Tools/check_includes.py` boundary check (+ self-test) running under CTest
- [x] Unit tests for GUID, logging and `Result` passing under CTest (26/26 tests in Debug and Release)

The remaining engine targets are created in the phase that gives them real content (`rm_platform`, `rm_renderer`, `rm_engine` and both executables in Phase 1; `rm_gameplay` in Phase 8).

## Phase 1 — Core application

- [x] Logging core (levels, categories, console output, pluggable sinks), assertions, `Result`/`Error` *(done in Phase 0)*
- [x] File log sink (`<exe dir>/Logs/<app name>.log`)
- [x] Timing, frame clock, fixed-step accumulator
- [x] SDL3 window, OpenGL 4.5 core context, discrete-GPU selection (verified on the RTX 5080 of a hybrid-GPU machine)
- [x] Application lifecycle (init / loop / shutdown), shared by editor and runtime
- [x] Input: keyboard, mouse, gamepad, action mapping
- [x] Clear screen + a test triangle through the renderer API (54/54 tests in Debug, including GPU tests)

Phase 1 notes: the editor opens a window but has no UI until Phase 5. The triangle (`Engine/Application/TestTriangle`) is temporary test content and is removed when Phase 2 brings real meshes and a camera. Gamepad support is covered by unit tests of the event translation; it has not been tried with a physical controller.

## Phase 2 — Renderer foundation

Built in six slices, one per task: (1) shaders, camera, meshes, primitives; (2) materials, textures, float depth target; (3) floor grid; (4) procedural sky and sun; (5) lights; (6) shadow maps, diagnostics and stats, split into (6a) shadow maps and (6b) diagnostics and stats.

- [x] GPU resource RAII wrappers, shader loading with includes and error fallback  *(sandbox)*
- [x] Camera, meshes, primitives (cube, plane, sphere, cylinder)  *(sandbox)*
- [x] Materials, textures, depth (reverse-Z)  *(sandbox)* — materials and textures are created from code; loading them from files is Phase 6
- [x] Floor grid  *(sandbox)*
- [x] Procedural sky + sun driving lighting  *(sandbox)*
- [x] Directional/point/spot lights, vertex and per-pixel lighting
- [x] Shadow maps
- [x] Diagnostic view modes and renderer stats
- [x] Shader hot reload in Dev builds

Slice 1 notes: the editor and runtime show a temporary `PrimitiveShowcase` (floor, cube, sphere, cylinder, orbiting camera) shaded by the `Debug/NormalShaded` shader, which is debug shading, not lighting. It is removed when scenes exist (Phase 4). 68/68 tests pass in Debug and Release.

Slice 2 notes: materials (shader, linear base colour, optional base-colour texture, cull mode) and RGBA8 textures with mipmaps; the scene renders into an sRGB colour + 32-bit float depth target that is copied to the window (verified by sampling a screen pixel: the background is exactly the expected sRGB value). Textures are sampled with linear filtering until Phase 3 makes filtering a setting. 69/69 tests pass in Debug and Release.

Slice 3 notes: the frame can request a reference grid on Y = 0 (`FrameView::grid`: cell size, major-line interval, linear line colours, fade distance), drawn by the renderer over the scene and hidden behind objects. The showcase now has a plain white 40 m floor with the default grid in both executables; once scenes exist (Phase 4/5) only the editor viewport should request it. 71/71 tests pass in Debug and Release; the grid was checked visually in the running runtime.

Slice 4 notes: the frame can request a procedural sky (`FrameView::sky`: sun direction, intensity, haze, exposure) drawn with a single-scattering atmosphere (Rayleigh, Mie, ozone) per pixel and tone mapped in its own shader; the scene target stays 8-bit sRGB. `evaluateSkyLighting` computes the same model on the CPU to give the sunlight and sky-light colours, which reach shaders through the frame uniform block and light the `Debug/NormalShaded` shader (with ground bounce). Day and sunset views and the runtime's sky toggle were checked visually. Not included: clouds, a time-of-day clock, stars/night sky, multiple scattering (the sky is somewhat darker and the ambient weaker than reality) and auto-exposure. 78/78 tests pass in Debug and Release.

Slice 5 notes: frames carry up to 16 lights (`FrameView::lights`: directional, point, spot; diffuse only) and a temporary `FrameView::lightingMode` (per pixel or per vertex, moving into `RenderSettings` in Phase 3). The `Lit/Standard` shader replaces `Debug/NormalShaded` and combines the sun, sky light, ground bounce and the lights. The showcase has a warm point light and a circling spot light; the runtime switches the lighting mode with L. Both modes were checked visually by day and with the sky off. Not included: shadows (slice 6), specular highlights, per-object light selection. 80/80 tests pass in Debug and Release.

Slice 6a notes: a frame can request shadows (`FrameView::shadows`: resolution, distance, soft/hard; temporary until Phase 3 `RenderSettings`). The sun (or the neutral light without a sky) uses one orthographic map fitted around the camera's view up to the shadow distance and snapped to whole texels; up to 4 spot lights with `Light::castsShadows` get perspective maps at half resolution. Shadows dim only the sun and those spot lights, are looked up per pixel in both lighting modes, and use a normal offset plus slope depth bias against self-shadowing. Sun and spot shadows were checked visually by day, at night and in per-vertex mode. Not included: point-light shadows, cascades (shadows get coarser with distance), per-object cast/receive flags (Phase 4 `MeshRenderer`), transparency. The GPU tests check that shadow frames render without errors; there is no pixel readback, so shadow placement is covered by unit tests of the shadow projections. 86/86 tests pass in Debug and Release.

Slice 6b notes: `FrameView::debugView` (temporary until Phase 3 `RenderSettings`) selects wireframe (edges over the normal image), normals, texture coordinates, depth, lighting-only or shadow views; the data views draw every object with the built-in `Debug/View` shader on a dark background without sky and grid. `Renderer::stats()` returns `RendererStats`: draw calls, triangles, shadow-map passes, CPU time in `render()`, GPU time per pass from timestamp queries read back without stalling (a few frames late), and texture and buffer memory the renderer allocated. The runtime cycles views with Tab and shows the stats in the window title (until the editor's diagnostics panel, Phase 5). All six views were checked visually. Not included: a shadow-map texture viewer, overdraw view, driver-reported memory. 89/89 tests pass in Debug and Release.

Hot reload notes (added after the slice plan): `Renderer::reloadChangedShaders()` rebuilds every shader whose stage or include files changed, behind the same handle; a broken edit logs the error and keeps the previous version, and missing built-in shaders are retried once their files change. Debug and Dev builds read shaders from `Engine/Renderer/Shaders` in the source tree (falling back to the copy beside the executable when the source tree is not there) and check for changes every 0.5 s, so saving a shader is enough; Release reads the deployed copy and never reloads. Checked live in the running Debug runtime: an edit to `Lit/Standard.frag` appeared within a second, a broken edit kept the previous version, and restoring the file reloaded it again. The Dev preset itself was not built in this task (it uses the same code path as Debug). Not included: reloading textures or meshes (Phase 6 asset hot reload). 92/92 tests pass in Debug and Release.

## Phase 3 — Retro renderer

Built in five slices, one per task: (1) `RenderSettings`, internal resolution, upscaling and texture filtering; (2) affine texture mapping, vertex snapping, precision and wobble; (3) dithering and colour quantisation; (4) depth precision effects and distance fog; (5) presets.

- [x] Internal resolution target + nearest/bilinear/integer upscale, letterboxing  *(sandbox)*
- [x] Affine UV interpolation (`noperspective`)  *(sandbox)*
- [x] Vertex snapping, precision and wobble  *(sandbox)*
- [x] Dithering and colour quantisation  *(sandbox)*
- [x] Depth precision effects, distance fog
- [x] `RenderSettings` presets: Authentic PS1, Enhanced Retro, Modern Low-Poly  *(sandbox: PS1 + Modern)*

Slice 1 notes: `FrameView::settings` (`RenderSettings`) now holds the lighting mode, shadows and debug view (moved out of `FrameView`) plus the internal height (0 = window resolution; the width follows the aspect ratio), an optional fixed aspect ratio with black bars, the upscale filter (nearest or bilinear), integer scaling and the texture filter (nearest, bilinear, trilinear). Everything in the scene pass, including shadows' view fitting, the sky and the grid, is drawn at the internal resolution; the present pass scales it into the window with a framebuffer blit. Layout maths (`computeUpscaleLayout`) is unit tested. The runtime cycles the settings with R, U and T; every combination was checked visually by setting the defaults in code (sending key presses to the window did not reach it, so the keys themselves were not pressed live). Not included: retro effects (later slices), presets (slice 5), UI at output resolution (no UI yet, Phase 5), mapping window positions to internal pixels for picking (Phase 5). Bilinear upscaling blends in display (sRGB) space. 99/99 tests pass in Debug and Release.

Slice 2 notes: `RenderSettings` gained `affineTextureMapping` (0–1 blend between perspective-correct and `noperspective` UVs), `vertexSnapPixels` (snap grid in internal pixels) and `vertexPrecision` (view-space rounding step in metres); wobble is the combined result, with no separate setting. All three live in `Common/RetroVertex.glsl`, used by `Lit/Standard` and the debug views; the sky, grid and shadow maps are unaffected. The runtime toggles them with A, V and P. A GPU test draws every combination (including geometry behind the camera) in the lit and debug views without errors; affine warping and snapping at 240p were checked visually by setting the defaults in code (the keys were not pressed live, as before). Not included: per-material overrides (all surfaces share the frame's settings), snapping in the shadow maps, and automatic subdivision to limit affine distortion. 100/100 tests pass in Debug and Release.

Slice 3 notes: `RenderSettings::colorBitsPerChannel` (1–8, 0 = full colour) and `dithering` (ordered 4×4 Bayer) run in a new retro colour pass (`RenderPass::Post`, shader `Post/RetroColor`) between the grid and present: it reads the scene image per pixel, encodes it to sRGB, quantises with or without the dither threshold and writes a display-encoded RGBA8 target that the present pass then scales. The pass and its target exist only while one of the settings is on. The maths lives in `Engine/Renderer/RetroColor.h` (unit tested) and is mirrored in `Common/RetroColor.glsl`. A GPU test reads back the window and checks exact quantised values and the dither ratio; another renders every combination, including debug views, without errors. The runtime cycles the colour depth with C and toggles dithering with D; 5-bit dithered and 3-bit banded output at 240p was checked visually (keys not pressed live). Not included: per-pixel noise or temporal dithering, a separate dither strength, quantising before the sky and grid are drawn. 106/106 tests pass in Debug and Release.

Slice 4 notes: `RenderSettings::fog` (`FogSettings`: linear colour, start, end, `skyAmount`) is linear distance fog applied per pixel after tone mapping in `Lit/Standard` and the grid, and to the sky by `skyAmount` (`Common/Fog.glsl`). `RenderSettings::depthPrecision` rounds each surface pixel's view distance in `Common/RetroDepth.glsl` and writes it as `gl_FragDepth`; shaders whose fragment stage mentions `RM_RETRO_DEPTH` are compiled a second time with that define, and only frames with depth precision draw with that version, so the normal shaders keep early depth testing. `Lit/Standard`, `Debug/View` (including wireframe lines) and the grid (pulled 0.01 % towards the camera to stay above a floor at the same rounded depth) opt in. GPU tests read back the window: fully fogged surfaces and a fully covered sky are exactly the fog colour, an uncovered sky is not, and with a 1 m step a farther plane drawn first keeps the pixel against a nearer one (and loses again without). The runtime toggles fog with F and cycles the depth precision with Z; both were checked visually (keys not pressed live). Not included: exponential fog, per-vertex fog, height fog, depth effects in shadow maps. 109/109 tests pass in Debug and Release.

Slice 5 notes: `Engine/Renderer/RenderPresets.h` provides `authenticPs1Preset()` (240p 4:3, nearest upscale and textures, full affine mapping, 1-pixel snapping, 1 cm precision, 5-bit dithered colour, 5 cm depth precision, per-vertex lighting, no shadows), `enhancedRetroPreset()` (480p, nearest upscale, bilinear textures, 0.25 affine, 6-bit dithered colour, per-pixel lighting, hard 1024-texel shadows) and `modernLowPolyPreset()` (window resolution, trilinear, no retro effects, soft 2048-texel shadows). They return plain values and leave fog and the debug view unset; rendering code never sees preset names. The runtime keeps one `RenderSettings`, starts with Modern Low-Poly, applies the presets with 1, 2 and 3 (keeping fog and the debug view), and its other keys edit the current values. Unit tests check every preset's values; a GPU test renders each preset with fog in every debug view without errors or warnings. All three were checked visually by changing the starting preset in code (keys not pressed live). Not included: switching presets from the editor (needs the Phase 5 UI, so the sandbox milestone "Switch the renderer between Authentic PS1 and Modern Low-Poly" stays open), saving custom presets (Phase 4 serialization). 114/114 tests pass in Debug and Release.

## Phase 4 — Scene and ECS

Built in six slices, one per task: (1) scene core; (2) rendering from scenes; (3) component registry and metadata; (4) scene serialization; (5) folders and multiple scenes; (6) prefabs.

- [x] EnTT scene, `GameObject` wrapper, GUIDs  *(sandbox)*
- [x] Transform, Hierarchy, Metadata, MeshRenderer, Camera, Light components  *(sandbox)*
- [x] Component registry + metadata  *(sandbox)*
- [x] Scene serialization (versioned JSON) + round-trip tests  *(sandbox)*
- [x] Folders, prefabs, multiple scenes

Slice 1 notes: `Engine/Scene` adds `Scene` (an EnTT registry with a GUID map and ordered root objects) and `GameObject` (a copyable handle: components, name, active flag, parent and children, world matrix, destroy). Every object has `IdComponent`, `MetadataComponent`, `TransformComponent`, `HierarchyComponent` (parent GUID and ordered children) and the runtime-only `WorldTransformComponent`, which `Scene::updateWorldTransforms()` recomputes for every object. Reparenting keeps the world transform by default and refuses cycles and other scenes; destroying an object destroys its children. Unit tests cover creation, GUID lookup and duplicates, components, destruction, child order, cycles, world matrices and world-preserving reparenting. Nothing is drawn from scenes yet (slice 2). 123/123 tests pass in Debug and Release.

Slice 2 notes: `MeshRendererComponent` (mesh and material GUIDs), `CameraComponent` and `LightComponent` (placed and aimed by the object's transform, −Z forward), a `ResourceRegistry` that maps GUIDs to renderer handles, built-in cube, plane, sphere, cylinder and default material under fixed GUIDs (`Engine/Assets/BuiltinResources.h`), and `SceneEnvironment` (optional sky, optional fog) on every scene. `SceneRenderer::buildFrame` fills the frame from the active part of the hierarchy: draws, lights, the first primary camera, sky and fog; unregistered resources skip the object with one warning. `PrimitiveShowcase` is replaced by `ShowcaseScene`, the same picture built as a scene and animated through `GameObject`s; the runtime's sky and fog keys now change the scene's environment. Unit tests cover the registry and every rule of `buildFrame`; a GPU test renders the showcase scene without warnings; the runtime was checked visually against the previous showcase. Not included: per-object shadow flags, an editor camera (Phase 5). 130/130 tests pass in Debug and Release.

Slice 3 notes: `ComponentRegistry` holds `ComponentInfo` (a `TypeInfo` plus has/add/remove/get on a `GameObject`) for components and plain `TypeInfo` for settings structs. `TypeInfo` has the name, display name, description, category, documentation link, a property list (name, display name, tooltip, type, limits, enum options, serialized flag, default value, type-erased get/set through `PropertyValue`) and an optional cross-property rule; `check()` validates limits, finite numbers, enum values and the rule. Registration uses `TypeBuilder` with member pointers. `registerSceneTypes` registers Metadata, Transform, MeshRenderer, Camera, Light and the Sky and Fog settings. Unit tests cover lookups, type-erased access, scene-managed components, enums, defaults and validation. Nothing uses it in the executables yet (the serializer in slice 4, the inspector in Phase 5). 135/135 tests pass in Debug and Release.

Slice 4 notes: `Engine/Serialization/SceneSerializer.h` reads and writes `rm.scene` v1 (`.rmscene`): the environment (sky and fog or `null`) and every object in hierarchy order with its GUID, parent GUID and the saved properties of its registered components, all driven by the component registry. Output is deterministic with shortest round-trip floats. Loading checks the whole file in a staging scene before replacing the target, so errors (with file name and JSON pointer) leave the scene unchanged; unknown components are kept in `UnknownComponentsComponent` and written back, unknown fields are ignored, both with warnings; missing properties keep their defaults. Saving goes through the new `writeTextFileAtomically` (temporary file, then rename). The migration list is empty (v1 is the first version); the v1 fixture is `Tests/Data/Serialization/rm.scene/v1.json`. The runtime saves the showcase with F5 and loads it with F9 (`Scenes/Showcase.rmscene` beside the executable); the save-and-load path was checked in the running runtime by calling it from code at startup (the reloaded scene draws and animates as before), the keys themselves were not pressed live. Not included: folders (slice 5), prefab overrides (slice 6), saving from the editor (Phase 5). 141/141 tests pass in Debug and Release.

Slice 5 notes: folders are objects made with `Scene::createFolder()` and tagged with the scene-managed `FolderComponent`; they have no transform and no other components, sit only at the root or in other folders (`setParent` refuses otherwise) and hide their contents when inactive. Scene files are now `rm.scene` v2, which adds `"folder": true` on folder entries; v1 files load through a migration that changes nothing, and loading rejects folders with components, a non-boolean flag or a non-folder parent. `SceneRenderer::buildFrame` also takes several scenes: draws and lights of all, the first primary camera in scene order, the sky and fog of the first scene; missing-resource warnings are tracked per scene. Unit tests cover folder rules, drawing through folders, several scenes, the v2 fixture, folder round trips and the new load errors. The executables do not use folders or several scenes yet (the showcase is one flat scene; the editor's hierarchy panel comes in Phase 5). The "Folders, prefabs, multiple scenes" item stays open until prefabs (slice 6). 146/146 tests pass in Debug and Release.

Slice 6 notes (interim prefabs, as approved): `PrefabLibrary` (`Engine/Scene/PrefabLibrary.h`) holds loaded prefabs by GUID, filled by the application until the Phase 6 asset database; a prefab's content is a scene with exactly one root object and no prefab instances. `instantiatePrefab` copies its objects with new GUIDs (components copied through the registry with the new `ComponentRegistry::copyComponents`) and tags each with the scene-managed `PrefabInstanceComponent{prefab, source}`. `.rmprefab` files are `rm.prefab` v1 (objects only). Scene files are now `rm.scene` v3: instance objects carry `"prefab": {id, source}` and only the properties that differ from the prefab's object; loading rebuilds them from the library and re-applies the differences, so property changes to a prefab reach instances on load. Load errors cover missing prefabs and prefab objects, components added to instances and an explicit folder flag on instances; saving without the prefab writes every property with a warning. Unit tests cover the library rules, instantiation, prefab files and the v1 fixture, saving only differences, propagation, the v3 scene fixture and the load errors. Not supported (documented in `Scene.md`): adding or removing components or objects on instances, structural prefab changes reaching instances, nested prefabs. The executables do not use prefabs yet. 156/156 tests pass in Debug and Release.

Phase 4 is complete. The sandbox items that depend on it ("Save and reload the scene" from the editor) need the Phase 5 editor.

## Phase 5 — Editor foundation

Built in eight slices, one per task: (1) ImGui integration, theme, dockspace, default layout; (2) panel registry, viewport panel showing the renderer's output texture, fly/orbit camera; (3) hierarchy panel, selection (viewport and hierarchy), Create menu; (4) command history with undo/redo and the metadata inspector; (5) gizmos; (6) console and diagnostics panels, workspaces with saved layouts; (7) play-in-editor on a serialized copy and the render preset switch; (8) welcome screen and projects (`rm.project` v1).

- [x] ImGui integration, custom theme, docking, default layout  *(sandbox)*
- [x] Panel registry, workspaces with saved layouts
- [x] Scene viewport, fly/orbit camera, selection (viewport + hierarchy)  *(sandbox)*
- [x] Gizmos (move/rotate/scale, world/local, snapping)  *(sandbox)*
- [x] Hierarchy panel  *(sandbox: basic)*
- [x] Inspector generated from metadata  *(sandbox: basic)*
- [x] Command system with undo/redo  *(sandbox)*
- [x] Console and diagnostics panels
- [x] Play-in-editor via isolated scene copy  *(sandbox)*
- [x] Welcome screen / project open

Slice 1 notes: `Editor/UI` adds `ImGuiLayer` (ImGui context, vcpkg-built SDL3 and OpenGL3 backends), `EditorTheme` tokens with `applyTheme` (dark, teal accent, Segoe UI 17 px with fallback to the built-in font), and `Dockspace` (dock area over the window with a see-through centre, default layout of Hierarchy, Inspector, Console and Viewport built when no layout is saved, **View → Reset Layout**). The layout is saved to `Settings/EditorLayout.ini` beside the executable. Engine hooks: `Platform::setEventHook`, `Window::nativeWindow`/`nativeGLContext` and `Application::onRenderOverlay`. Checked in the running editor: the themed main menu draws over the scene, the layout file is written, no warnings. Not verified: docking itself (there are no panels to dock until slice 2), menu clicks (input cannot be sent to the window from the tools). The ImGui item stays open until the viewport panel shows the layout working. Not included: high-DPI scaling, per-user layout files. 156/156 tests pass in Debug and Release (no editor unit tests yet; the editor has no test target).

Slice 2 notes: `FrameView::output` (`FrameOutput::Window` or `Texture`) sends the present pass into an offscreen RGBA8 texture of the frame size instead of the window, `Renderer::outputTexture()` returns its OpenGL name, and `render()` resets scissor, stencil, blending, colour/depth masks, polygon mode, winding, clip control and sRGB writes at the start of each frame (texture uploads also reset the unpack state). `Editor/Panels` adds `IEditorPanel` (id, display name, fills-window flag, `onImGui`, open state) and `PanelRegistry` (draws open panels, View-menu toggles); `ViewportPanel` draws the output texture and an input button over it, and reports its size for the next frame (0 while hidden, so nothing renders). `Editor/Viewport/EditorCamera` flies, orbits, pans and dollies around a pivot; its tests compile the editor source into `rm_tests` directly. A GPU test renders into the texture with stale scissor, blend and colour-mask state and checks the texture is fully drawn and the window untouched. Checked in the running editor: the viewport fills the dock area and shows the showcase through the editor camera; with docking now visible, the ImGui item is ticked. Not verified live: the camera controls (input cannot be sent to the window); they are covered by unit tests only. Not included: focusing on a selection (slice 3), pointer locking while flying, saving panel open state. 162/162 tests pass in Debug and Release.

Slice 3 notes: `ResourceRegistry::addMesh` now takes the `MeshData` and keeps `MeshGeometry` (positions, indices, bounds) for picking (approved). `Editor/Viewport/Picking` maps viewport points into the image (respecting black bars of a fixed aspect ratio), builds camera rays, tests rays against triangles (both sides) inside each object's bounding box, and picks the nearest active drawn object; it also projects world points into the viewport and gives object bounds for framing. `EditorContext` (scene, resources, `Selection`, editor camera, render settings) is shared by the panels. `HierarchyPanel` shows the tree in scene order (inactive objects muted, folders in the accent colour, open state keyed by GUID); click selects, double-click or F frames the selection (`EditorCamera::focus`), clicking empty space clears it. The viewport selects on left click, clears on a miss and outlines the selection's mesh box. The **Create** menu (`Editor/Scene/ObjectFactory`) adds an empty object, folder, cube, sphere, cylinder, plane, point/spot/directional light or camera at the camera's pivot and selects it. Unit tests cover the image mapping, rays, triangle tests, nearest-hit picking through hierarchies and inactive or unregistered objects, projection, bounds, the factory and focusing. Checked in the running editor with a temporary startup pick (removed again): the sphere was picked, highlighted in the hierarchy and outlined in the viewport. Not verified live: mouse clicks, the Create menu and double-click framing (input cannot be sent to the window). Creating objects is not undoable yet (slice 4). Not included: multi-selection, picking lights, cameras and empty objects in the viewport (they have nothing to hit; select them in the hierarchy), revealing a viewport selection inside collapsed hierarchy nodes, drag and drop in the hierarchy. 173/173 tests pass in Debug and Release.

Slice 4 notes: `Editor/Commands` adds `ICommand` (name, execute/redo, undo, merge) and `CommandHistory` (500 steps; while an edit is open the previous command may absorb the next, `endEdit()` closes it), plus `SetPropertiesCommand` (GUID, component, before/after `PropertyValue`s), `CreateObjectsCommand` and `DeleteObjectCommand` (subtrees as rm.scene text, deletion restores the sibling position) and `ComponentCommand` (add, or remove with the property values kept). The engine gains `serializeObjects`/`deserializeObjects` (object subtrees without an environment, keeping GUIDs and parents, validated against the target scene before anything is added) and `GameObject::siblingIndex`/`setSiblingIndex`. `InspectorPanel` draws every registered component of the selection from its metadata (checkbox, drag fields with limits, sRGB colour editor, rotation as cached Euler degrees, text, enum drop-down, read-only GUIDs), validates each change with `TypeInfo::check()` on the component before running a command and shows refused changes in red; components can be added and removed (not Object or Transform, not on folders or prefab instances). **Edit** menu with Undo/Redo (named steps; Ctrl+Z, Ctrl+Y, Ctrl+Shift+Z) and Delete (Del); the Create menu now goes through commands. The editor no longer animates the showcase while editing (until play mode, slice 7). Unit tests cover object-list round trips under parents and as roots, refused collisions and missing parents, sibling order, undo/redo, merging, creation, deletion with order and component removal with values. Checked in the running editor with a temporary startup selection (removed again): the inspector shows the cube's Object, Transform and Mesh Renderer sections with their values. Not verified live: editing values, the menus and the shortcuts (input cannot be sent to the window). Not included: choosing meshes and materials (asset browser, Phase 6), colours above 1.0, editing the scene environment, a scene dirty flag (comes with scene saving in slice 8), multi-object editing, custom inspector drawers. 180/180 tests pass in Debug and Release.

Slice 5 notes: the viewport draws an ImGuizmo gizmo on the selected object (not folders) inside the image rectangle (`viewportImageRect`, new, also used by picking) with a conventional OpenGL projection matching the editor camera. A toolbar over the viewport and W/E/R/X choose move, rotate or scale and world or local axes; Snap (or holding Ctrl) snaps to steps set in its right-click popup (`GizmoSettings` in `EditorContext`). `applyGizmo()` turns the manipulated world matrix into a local transform under the parent and takes over only the operated part; every changed frame runs a `SetPropertiesCommand` and the drag merges into one undo step between `endEdit()` calls at its start and end. The matrix decomposition used by reparenting moved to `TransformComponent::setLocalMatrix` and now keeps existing negative scale axes where possible. The gizmo ignores the mouse while the camera is steered or Alt is held, and clicks on it do not change the selection. Unit tests cover the transform conversion under a rotated, scaled parent for each operation (including a mirrored axis), snap steps and the image rectangle. Checked in the running editor with a temporary startup selection (removed again): the move gizmo and the local rotate gizmo are drawn on the cube with the toolbar showing the active choices. Not verified live: dragging, the keys and the toolbar clicks (input cannot be sent to the window). Not included: multi-object gizmos, pivot choice, saving the gizmo settings, gizmos for folders. 184/184 tests pass in Debug and Release.

Slice 6 notes: `Editor/Diagnostics/LogBuffer` registers a log sink (thread-safe, last 5000 messages, repeats folded with a count, local time) and is created before anything else in the editor, so startup messages appear. `ConsolePanel` lists them coloured by severity with message/warning/error filters and counts, text search over text and category, auto-scroll, clear and copy. `DiagnosticsPanel` shows a 240-frame frame-time graph, `RendererStats` (CPU, GPU, per-pass GPU time, draw calls, triangles, shadow maps, memory), the scene's object count and `RendererInfo`. Workspaces (`Editor/UI/Workspaces`) are a table of id, name, panel ids and a default-layout function: World Building and Performance. `WorkspaceManager` saves each workspace's ImGui layout to `Layouts/<id>.ini` and the chosen one to `Workspace.txt` in the new `Platform::userDataDirectory("Editor")` (`%APPDATA%/RetroModern/Editor`), replacing ImGui's own saving beside the executable; switching saves the current layout, clears ImGui's settings and loads the other's between frames, building the default when none is saved. `PanelRegistry::showOnly` opens a workspace's panels. Checked in the running editor: with no saved settings the World Building layout appears with the console showing the startup messages; a temporary switch to Performance after 60 frames showed its default layout with live diagnostics, and the next start (in Performance, as saved) switched back to World Building with its saved layout; the files were written. Not verified live: the menu clicks, filtering and copying in the console (input cannot be sent to the window), and that a modified saved layout is restored (the restored layout matched the default, so both look the same). Not included: saving which panels are open, user-defined workspaces, the Terrain, Gameplay, Materials and Cinematics workspaces (their panels do not exist yet), console commands. 186/186 tests pass in Debug and Release.

Slice 7 notes: `Editor/Application/PlayMode` copies the edited scene by `serializeScene` + `deserializeScene` into its own `Scene` (same GUIDs) and runs a copy of the showcase logic on it from `EditorApplication::onUpdate`, so each session starts from the beginning; Pause freezes it and Stop destroys the copy. `EditorContext::play` and `activeScene()` let the hierarchy, inspector and diagnostics show the copy; the inspector is read-only, and the viewport's gizmo, outline, picking and camera controls are off while playing, as are undo, redo, delete and Create, so the history never refers to the copy. The viewport shows the copy through its primary camera as the runtime does (the editor camera when it has none). Play/Stop and Pause sit in the middle of the menu bar (Ctrl+P, Ctrl+Shift+P). The engine gains `renderPresets()` (name, description, function); the runtime's 1/2/3 keys now use it, and the viewport toolbar has a preset drop-down that keeps the debug view. Checked in the running editor with temporary startup code: Play showed the animated copy through the orbiting game camera with Stop highlighted and the gizmo toolbar disabled; with the cube selected, the inspector showed its changing rotation read-only; after Stop the cube's rotation was 0 again, the spot light back in place and the gizmo shown; the Authentic PS1 settings rendered at 4:3 while playing. Not verified live: clicking the buttons and the drop-down, the shortcuts and Pause (input cannot be sent to the window), the runtime's 1/2/3 keys after the change (unit tested via the preset list). Not included: editing while playing, picking or a free camera while playing, keeping changes made while playing, a separate game window, physics and scripts (Phase 8), saving the preset choice. 190/190 tests pass in Debug and Release.

Slice 8 notes: `rm.project` v1 (`Engine/Serialization/ProjectSerializer.h`: name and project-relative startup scene, both validated, unknown fields warned about, fixture `Tests/Data/Serialization/rm.project/v1.json`); the document header and migration code moved from the scene serializer into the private `Engine/Serialization/JsonDocument`. `Editor/Project` adds `EditorProject`, `createProject()` (standard folders, `Scenes/Main.rmscene`, `<Name>.rmproject`; refuses non-empty folders) and `RecentProjects` (per-user, 10 entries). `Editor/UI/WelcomeScreen` is shown while no project is open. The platform gains native open-file and open-folder dialogs (SDL3, results delivered on the main thread from `pollEvents`) and the documents folder; `Application::onCloseRequested` lets the editor ask about unsaved changes, tracked by `CommandHistory::isModified()`/`markSaved()`. File menu: New, Open (Ctrl+O), Close, Save Scene (Ctrl+S), Exit. Showcase objects have fixed GUIDs so a saved project scene still animates in Play. Checked in the running editor with temporary startup code: the welcome screen (empty, then with the recent project); creating "Sandbox" made every folder, the scene and the project file; moving the cube and saving cleared the modified state; the next start listed the project, reopening it showed the moved cube, and Play animated it. Not verified live: clicking, typing, the system dialogs, the Save/Don't Save/Cancel prompt and the window title (input cannot be sent to the window, and the capture shows only the client area). Not included: several scenes per project, Save As, project settings, a command-line project argument. 202/202 tests pass in Debug and Release.

## Phase 5.1 — Editor completion

The parts of the original editor design that Phase 5 left out. Built in four slices: (1) gizmo fixes; (2) multi-selection with batch operations and multi-object gizmos; (3) inspector multi-object editing, custom drawers and scene environment editing; (4) separate Scene and Game views (approved: `FrameView` output targets with one output texture and statistics per target). Asset selection in the inspector waits for the asset browser in Phase 6.

- [x] Gizmos can be grabbed and dragged
- [ ] Multi-selection, batch delete and duplicate, multi-object gizmos
- [ ] Inspector: multi-object editing, custom drawers, scene environment (sky, fog)
- [ ] Separate Scene and Game views, usable together and while playing

Slice 1 notes: ImGuizmo only starts a drag when no ImGui item was hovered in the current or previous frame, and the viewport's full-size input button always was, so handles highlighted but could not be grabbed. The viewport now leaves the input button out while the mouse rests on a handle (navigation and Alt still work through a window hover check) and submits it again once a drag starts, so a floating viewport window does not move with the drag; making the window unmovable instead would have blocked undocking it. Checked in the running editor with real mouse input: dragging the sphere's X arrow moved it to x = 1.527 with the title showing unsaved changes, Ctrl+Z put it back in one step and cleared the mark, clicking the cube selected it, and dragging the rotate gizmo's Y ring turned it by 13.7°; no warnings in the log. Not verified live: the scale gizmo, snapping while dragging, a floating viewport window. 202/202 tests pass in Debug and Release.

## Phase 6 — Asset pipeline

- [ ] Importer registry, `.meta` sidecars, asset database
- [ ] OBJ, glTF/GLB, PNG, JPEG, WAV, OGG importers
- [ ] Asset Browser with thumbnails, drag and drop
- [ ] Reimport, dependency tracking, missing asset detection, hot reload

## Phase 7 — Terrain

- [ ] Heightmap terrain with chunking
- [ ] Sculpt tools (raise/lower, smooth, flatten, ramp, noise, erode, terrace)
- [ ] Layered material painting
- [ ] Foliage painting with instancing and culling

## Phase 8 — Runtime and gameplay

- [ ] Jolt physics: bodies, colliders, triggers, raycasts, character controller
- [ ] miniaudio: sources, listener, 3D audio, buses
- [ ] First- and third-person player controllers
- [ ] Interaction system
- [ ] Lua scripting with lifecycle and gameplay API
- [ ] Visual scripting compiled to Lua
- [ ] Runtime UI

## Phase 9 — Advanced systems

- [ ] Smartphone system
- [ ] Interactive computers
- [ ] Skeletal animation
- [ ] Cinematic sequencer

## Phase 10 — Packaging and learning

- [ ] Standalone packaging for `RetroModernRuntime`
- [ ] Guided tutorials with progress tracking
- [ ] Genre learning paths
- [ ] Autosave and recovery
- [ ] Stability and performance pass
