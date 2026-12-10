# Changelog

All notable changes to RetroModern are documented here. The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/).

## [Unreleased]

### Added

- Project-specific Cursor rules in `.cursor/rules/` covering architecture, C++ standards, CMake and dependencies, rendering, ECS and scenes, editor, assets, scripting, serialization, runtime systems, testing and documentation.
- `ENGINE_ARCHITECTURE.md`, `ROADMAP.md`, `README.md` and `CONTRIBUTING.md`.
- `.clang-format` and `.gitignore`.
- CMake build with presets (`windows-debug`, `windows-dev`, `windows-release`) and shared target settings (C++23, warnings as errors, exhaustive enum switches).
- vcpkg manifest with a pinned registry baseline for SDL3, glad, GLM, EnTT, Dear ImGui (docking), ImGuizmo, Jolt Physics, miniaudio, Lua 5.4, sol2, nlohmann/json, stb, fastgltf, tinyobjloader and Catch2.
- `rm_core` library: logging with categories and sinks, assertions, `rm::Result`/`rm::Error`, and 128-bit `rm::Guid`.
- Test suite (`rm_tests`) with unit tests for the core library and a smoke test for every third-party dependency.
- `Tools/check_includes.py`, which enforces module include boundaries as part of the test suite.
- Authorship header block (author, date, file path, description) at the top of every code file, defined in `.cursor/rules/file-headers.mdc`.
- Log file output: each executable writes `Logs/<name>.log` next to itself.
- Frame clock (with a clamp on long frames) and fixed-step accumulator for simulation updates.
- `rm_platform`: SDL3 window with an OpenGL 4.5 core context, event handling, gamepad hot-plug, and automatic selection of the dedicated NVIDIA/AMD GPU on laptops and hybrid systems.
- Input: keyboard, mouse and gamepad state, plus named actions and axes that can be bound to any of them.
- `rm_renderer`: OpenGL 4.5 backend with RAII GPU objects, shader loading with injected binding defines, mesh creation, reverse-Z depth and driver debug messages routed to the log.
- `rm_engine` and a shared `rm::Application` lifecycle used by both executables.
- `RetroModernRuntime` and `RetroModernEditor` executables. Both currently show a test triangle; the runtime toggles the background colour with Space (gamepad A/Cross) and quits with Escape (gamepad Back).
- Tests for timing, file logging, input state, action mapping, SDL event translation, shader preprocessing and (on a GPU) the renderer.
- 3D rendering: perspective camera with reverse-Z depth, depth testing and back-face culling.
- Built-in primitive meshes: cube, plane, sphere and cylinder, with normals and UVs.
- Shaders can use `#include "Common/File.glsl"`. A shader with an error is logged with its file and line and draws in magenta instead of stopping the program.
- The editor and runtime now show a primitive showcase (a floor, cube, sphere and cylinder seen by an orbiting camera).
- Materials (shader, base colour, optional texture, one- or two-sided) and textures created from pixel data.
- Colour-correct rendering: the scene is drawn in linear colour into an sRGB target with 32-bit floating-point depth, then shown in the window.
- Floor grid: a frame can request a smooth, endless-looking reference grid on the ground with minor and major lines that fade with distance (`FrameView::grid`). The showcase now shows a white floor with a grey grid.
- Procedural sky: a frame can request a physically based sky (`FrameView::sky`: sun direction, sun intensity, haze, exposure) with a blue gradient, sun glow, sun disc and red sunsets. Its sunlight and sky light light the scene, including light bounced off the ground.
- Lights: up to 16 directional, point and spot lights per frame (`FrameView::lights`), lit per pixel or per vertex for the PS1-era look (`FrameView::lightingMode`). New standard lit shader `Lit/Standard`. The showcase has a warm lamp and a circling spotlight; the runtime switches the lighting mode with L (gamepad X/Square).
- Shadows: a frame can request shadows from the sun and from up to 4 spot lights that have `castsShadows` set (`FrameView::shadows`: resolution, distance, soft or hard pixelated edges). Shadows stay crisp in per-vertex lighting mode. The showcase's sun and spotlight cast shadows; the runtime switches shadows with K (gamepad Y/Triangle).
- Debug views (`FrameView::debugView`): wireframe, normals, texture coordinates, depth, lighting only and shadows. The runtime cycles through them with Tab (gamepad right shoulder).
- Shader hot reload in Debug and Dev builds: the editor and runtime read shaders from `Engine/Renderer/Shaders` and rebuild any shader within half a second of one of its files being saved (`Renderer::reloadChangedShaders()`). A shader whose edit does not compile logs the error and keeps its previous version.
- Renderer statistics (`Renderer::stats()`): draw calls, triangles, shadow-map passes, CPU and per-pass GPU time, and texture and buffer memory. The runtime shows them in its window title.
- Render settings (`FrameView::settings`, `RenderSettings`): the scene can be drawn at a low internal resolution (for example 240 pixels tall) and scaled up to the window with sharp (nearest) or smooth (bilinear) pixels, optionally only by whole multiples (integer scaling), and kept at a fixed aspect ratio such as 4:3 with black bars. Textures can be sampled pixel-sharp (nearest), bilinear or trilinear. The runtime cycles the internal resolution with R (gamepad left shoulder), the upscaling with U and texture filtering with T. The showcase cube has a checker texture so the filtering is visible.
- Retro vertex effects (`RenderSettings::affineTextureMapping`, `vertexSnapPixels`, `vertexPrecision`): PS1-style affine texture warping (blendable from 0 to 1), vertices snapped to the internal pixel grid, and vertex positions rounded to a coarse step, which together give the classic jitter and wobble. The runtime switches affine mapping with A, cycles vertex snapping with V and switches vertex precision with P.
- Colour depth and dithering (`RenderSettings::colorBitsPerChannel`, `dithering`): the image can be reduced to fewer colours per channel (5 bits gives the PS1's 15-bit colour) with the PS1's 4x4 ordered dither pattern. A new frame pass, `RenderPass::Post`, runs while either is on. The runtime cycles the colour depth with C and switches dithering with D.
- Distance fog (`RenderSettings::fog`: colour, start, end, and how much of the sky it covers) on lit surfaces, the floor grid and the sky, and a depth precision effect (`RenderSettings::depthPrecision`) that lets nearby surfaces poke through each other like on low-precision hardware. Shaders opt in to the depth effect with `Common/RetroDepth.glsl` and `#ifdef RM_RETRO_DEPTH`; frames without it keep full-speed shaders. The runtime switches fog with F and cycles the depth precision with Z.
- Scenes (`Engine/Scene`): `rm::Scene` holds objects in an EnTT registry with GUID lookup; `rm::GameObject` adds, reads and removes components, renames, activates, reparents (keeping the world position) and destroys objects. Every object has an ID, name and active flag, a transform and a place in the hierarchy.
- Scenes are drawn: mesh renderer, camera and light components, a scene environment (sky and fog), `SceneRenderer` to build the frame from a scene, and a `ResourceRegistry` with built-in cube, plane, sphere, cylinder and default material under fixed GUIDs.
- Scene files (`rm.scene` v3, `.rmscene`; v1 and v2 files from before folders and prefabs also load): `saveScene`/`loadScene` write and read scenes as deterministic, readable JSON driven by the component registry. Loading reports errors with the file and JSON location and leaves the scene unchanged; unknown components are kept and saved back. Saving replaces the file atomically (`writeTextFileAtomically`).
- Runtime: **F5** saves the showcase scene to `Scenes/Showcase.rmscene` and **F9** loads it.
- Scene folders (`Scene::createFolder`): objects without a transform that group other objects; they sit at the root or in other folders.
- Several scenes can be drawn together (`SceneRenderer::buildFrame` with a list of scenes); the first scene provides the sky and fog.
- Editor interface (Dear ImGui): a themed main menu (**File → Exit**, **View → Reset Layout**) and a dock area whose layout is saved to `Settings/EditorLayout.ini`.
- Editor viewport panel showing the scene through an editor camera: right mouse button to look around with WASD/QE to fly, Alt + left mouse button to orbit, middle mouse button to pan, wheel to move closer. Panels can be closed and reopened from the View menu.
- Editor hierarchy panel and selection: click objects in the viewport or hierarchy to select them (outlined in the viewport), F or double-click to frame the selection, and a **Create** menu for empty objects, folders, primitives, lights and cameras.
- Editor undo and redo (**Edit → Undo**, Ctrl+Z; **Redo**, Ctrl+Y or Ctrl+Shift+Z) for every scene change, with drags and typing undone in one step, and **Edit → Delete** (Del) for the selected object.
- Editor inspector: the selected object's components with an editor for every property (checkboxes, drag fields, colours, rotations in degrees, text, drop-downs), generated from the component metadata. Changes that break a component's rules are refused with the reason shown. Components can be added and removed.
- Projects: new file format `rm.project` v1 (`.rmproject`: name and startup scene) and `Engine/Serialization/ProjectSerializer.h`. The editor now starts on a welcome screen with recent projects, **Open Project** (system file dialog) and **Create Project** (name and location; makes the standard folders and a first scene with the sample objects). **File → Save Scene** (Ctrl+S) saves the project's scene; the title shows `*` for unsaved changes, and leaving a project or closing the window asks to save them.
- `Platform::showOpenFileDialog`, `showOpenFolderDialog` and `documentsDirectory`; `Application::onCloseRequested`; `pathToUtf8`/`pathFromUtf8`.
- Editor play mode: **Play / Stop** (Ctrl+P) and **Pause** (Ctrl+Shift+P) in the menu bar run the game on a copy of the scene, seen through the scene's camera; Stop discards everything that happened while playing. The showcase animation now runs only while playing. The inspector shows the running game's values read-only.
- Editor render preset switch in the viewport toolbar (Authentic PS1, Enhanced Retro, Modern Low-Poly), and `renderPresets()`, the list of presets with names and descriptions.
- Editor console panel (log messages with time, category, folded repeats, filters for messages, warnings and errors, text search, copy) and diagnostics panel (frame time graph, renderer statistics per pass, memory, scene object count, graphics card).
- Editor workspaces: **View → Workspace** switches between World Building and Performance, each with its own panels and layout. Layouts are now saved per user in `%APPDATA%/RetroModern/Editor` instead of `Settings/EditorLayout.ini` beside the executable. **View → Reset Layout** restores the current workspace's default.
- Asset database: opening a project in the editor finds the images in its `Assets` folder, gives each a GUID in a `.meta` file beside it (new format `rm.meta` version 1: GUID, importer, importer version, import settings, GUIDs of parts), imports PNG and JPEG images as textures, and logs broken, missing, copied and duplicate assets as warnings. `ImporterRegistry` and `IAssetImporter` let new formats be added as importers; `ResourceRegistry` now also holds textures (`addTexture`, `findTexture`) and can forget an entry (`remove`).
- Model import: OBJ (with MTL colours and textures) and glTF/GLB (node hierarchy, meshes per primitive, base colour materials and textures, double-sided materials) files in a project's `Assets` folder are imported when the project opens, with a `scale` import setting. Each mesh, material and texture of a model gets a GUID that its `.meta` file keeps, so references to them survive reopening the project. Placing models in a scene comes with the Asset Browser.
- Sound assets: WAV and OGG Vorbis files in a project's `Assets` folder get `.meta` files and are checked when the project opens; damaged or mislabelled files are reported as warnings. Their channels, sample rate and length are kept for the Asset Browser. Sounds are not played yet (Phase 8).
- Editor Asset Browser (World Building workspace, docked as a tab beside the Console): the project's assets by folder as tiles with thumbnails (images shown directly, models rendered once each, sounds labelled with their format and length), the selected asset's path, GUID, format and problems, and the meshes, materials and textures of a model. Drag a model into the Scene View to add its objects where the pointer is (on the surface under it, or on the ground) as one undo step; the objects do not stay linked to the model. Saved panel layouts are reset once so the new panel gets its place.
- Editor inspector: a Mesh Renderer's mesh and material are now chosen from a list of the built-in and imported ones, or by dragging a mesh or material from the Asset Browser onto the field.
- `Renderer::previewTexture(texture)`: a texture's native handle for showing it in the editor's UI (an undecoded view for sRGB textures, so the UI shows their stored colours).
- Asset hot reload in the editor: within half a second of a file in the project's `Assets` folder (or a file an asset uses, such as an MTL file, a texture or a glTF buffer) being added, changed or deleted, the affected assets are imported again. Their meshes, materials and textures keep their GUIDs, so objects in the scene show the new version at once; parts a model no longer has are dropped, new ones added, and a `.meta` file's changed settings take effect the same way. A file that no longer imports keeps its previous version and is reported once. The Asset Browser lists the files each asset uses (missing ones in red) and redraws model thumbnails.
- Missing-asset stand-ins: an object whose mesh is missing is drawn as a magenta checker cube, one whose material is missing with the magenta checker, with one warning per object (they used to be skipped), and both can still be picked in the Scene View. A model material whose texture file cannot be read shows the checker too. New built-ins `builtin::kErrorMesh`, `kErrorMaterial` and `kMissingTexture`; `drawnResources()` gives what a Mesh Renderer draws with.
- `Renderer::updateMesh`, `updateTexture` and `updateMaterial`: replace a resource's contents behind its existing handle (validated like the create functions; the old contents stay on failure).
- glTF files whose image files are missing now import without those textures instead of failing.
- The editor follows Windows' display scaling: text, spacing, panels, the gizmo and the selection outline are scaled by the display's scale (for example 150% or 200% on 4K screens), with sharp text, and update when the window moves to a monitor with another scale. `Window::displayScale()` returns that scale.
- Editor Scene View camera markers: every active camera is drawn as a small pyramid with its field of view and an up triangle, also while playing (so the showcase camera can be watched circling the scene); a selected camera also shows its whole view frustum, and clicking a marker selects its camera. `sceneCamera()` returns the view through a camera object, as the scene renderer uses it.
- Editor Scene View and Game View: the Scene View is the editing view (editor camera, grid, gizmos), the Game View shows the scene through its primary camera. Both work while playing: Play brings the Game View to the front, and the Scene View keeps its editor camera on the running game with the editing tools off. The Performance workspace shows both side by side, and the Diagnostics panel reports each view's timings separately. Saved panel layouts are reset once.
- Renderer output targets: `FrameView::target` selects a set of render targets, and `Renderer::outputTexture(target)` and `Renderer::stats(target)` return that target's texture and statistics (target 0 by default, so existing callers are unchanged).
- Editor inspector with several objects selected: shows the components they all have, dims values that differ, and applies a change, Remove or Add Component to all of them as one undo step. With nothing selected it edits the scene's sky and fog (each can be switched on and off). Lights show only the properties their type uses; cameras get an **Align with Scene View** button.
- Editor multi-selection: Ctrl+click and Shift+click in the viewport and hierarchy (Shift+click selects a range in the hierarchy), Edit → Select All (Ctrl+A), Edit → Duplicate (Ctrl+D), and Delete for every selected object, each as one undo step. One gizmo moves, rotates or scales all selected objects around the active (last selected) one; F frames them all.
- `Platform::userDataDirectory()`: the current user's settings folder for an application.
- Editor gizmos: move, rotate and scale the selected object in the viewport (toolbar or W/E/R), with world or local axes (X) and snapping (toolbar or hold Ctrl; steps set by right-clicking Snap). Each drag is one undo step.
- `TransformComponent::setLocalMatrix`, the inverse of `localMatrix()`. Reparenting now keeps an object's negative scale axes where possible instead of always mirroring along X.
- Copying objects between or within scenes: `serializeObjects` and `deserializeObjects` (rm.scene text without an environment; objects keep their GUIDs and parents).
- `GameObject::siblingIndex` and `setSiblingIndex` to read and change an object's place among its siblings.
- `ResourceRegistry::addMesh` now takes the mesh data and keeps its triangles (`findMeshGeometry`) for picking. **Breaking:** callers pass the `MeshData` as a third argument.
- Rendering into a texture: `FrameView::output = FrameOutput::Texture` and `Renderer::outputTexture()`. The renderer now sets the OpenGL state it relies on at the start of every frame.
- Engine hooks for native libraries: `Platform::setEventHook`, `Window::nativeWindow`/`nativeGLContext` and `Application::onRenderOverlay`.
- Prefabs (interim, until the asset database): `PrefabLibrary`, `instantiatePrefab`, `.rmprefab` files (`rm.prefab` v1). Scene files (`rm.scene` v3) store only the properties of prefab instances that differ from the prefab, so prefab changes reach instances when a scene is loaded.
- Component metadata: `ComponentRegistry` describes every component and the sky and fog settings (names, descriptions, categories, documentation links, typed properties with limits, defaults and enum names) and can add, read, write and validate them without knowing their C++ type.
- Render presets in `Engine/Renderer/RenderPresets.h`: `authenticPs1Preset()`, `enhancedRetroPreset()` and `modernLowPolyPreset()` return complete `RenderSettings` (fog and debug view left off). The runtime applies them with 1, 2 and 3.

### Changed

- `WindowDesc` sizes are now sizes at 100% display scaling: windows open at that size times the primary display's scale (at most 90% of the screen) and centred, so the editor and runtime no longer open small on high-DPI screens.
- The renderer takes one frame description per frame (`Renderer::render(FrameView)`) instead of separate `beginFrame`/`draw` calls; `Application::onRender` now fills in that frame.
- Vertices carry a normal and texture coordinates in addition to position and colour.
- Draw items name a material instead of a shader (`DrawItem{mesh, material, transform}`).
- Colours passed to the renderer (clear colour, material and vertex colours) are linear; convert display colours with `glm::convertSRGBToLinear`.
- The runtime's Space key (gamepad A/Cross) now switches the sky off and on instead of changing the background colour.
- Engine shaders are copied beside the executables on every build, so editing only a shader takes effect after rebuilding, and deleted shaders no longer linger.
- The lighting mode, shadows and debug view moved from `FrameView` into `FrameView::settings` (`frame.settings.lightingMode`, `frame.settings.shadows`, `frame.settings.debugView`).

- The runtime now starts with the Modern Low-Poly preset, and its other render keys change that preset's values.
- The editor and runtime now show the showcase as a scene (`ShowcaseScene`); the runtime's Space and F keys switch the scene's sky and fog.
- The editor no longer animates the showcase scene while editing; animation returns with play mode.
- The editor no longer opens the showcase directly; it is the starting scene of new projects. Showcase objects now have fixed GUIDs, so saved copies still animate.

### Removed

- The Phase 1 test triangle and its `Debug/VertexColor` shader, replaced by the primitive showcase.
- The `Debug/NormalShaded` shader, replaced by `Lit/Standard`.
- `PrimitiveShowcase`, replaced by `ShowcaseScene`.

### Fixed

- Editor gizmos could not be grabbed: the viewport's input area counted as hovered, which stops ImGuizmo from starting a drag. Dragging a handle now moves, rotates or scales the object.
- Clicking Play in a Debug editor build stopped with an ImGui assertion ("PopStyleColor too many times"), because the button's colour was restored based on the play state the click had just changed.
