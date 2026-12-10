# Editor

This page explains how the editor (`RetroModernEditor`) is built, for contributors. Phase 5 builds it in slices (see `ROADMAP.md`); this page describes what exists so far: the Dear ImGui interface, theme and dock area, the panel registry, the scene viewport with its camera and gizmos, the hierarchy and selection, undo and redo, the inspector, the console and diagnostics panels, workspaces, the render preset switch, play mode, and the welcome screen with projects.

## Overview

The editor is an `rm::Application` like the runtime (see [ApplicationAndInput.md](ApplicationAndInput.md)). It renders the scene with the same renderer into a texture, and shows that texture and its tools with [Dear ImGui](https://github.com/ocornut/imgui) (docking branch). All editor code lives in `Editor/`; the runtime never links it.

| Part | File | Job |
|---|---|---|
| `ImGuiLayer` | `Editor/UI/ImGuiLayer.h` | Owns the ImGui context and its SDL3 and OpenGL3 backends; starts and finishes each UI frame. |
| `EditorTheme` | `Editor/UI/Theme.h` | Design tokens: colours, spacing, rounding, font. `applyTheme()` maps them onto ImGui's style. |
| `Dockspace` | `Editor/UI/Dockspace.h` | The dock area that fills the window below the main menu; builds a workspace's default layout. |
| `Workspace`, `WorkspaceManager` | `Editor/UI/Workspaces.h` | Sets of panels with their own layouts; saving, loading and switching layouts. |
| `ConsolePanel`, `LogBuffer` | `Editor/Panels/ConsolePanel.h`, `Editor/Diagnostics/LogBuffer.h` | The log messages with filters. |
| `DiagnosticsPanel` | `Editor/Panels/DiagnosticsPanel.h` | Frame time, renderer statistics, scene counts, graphics card. |
| `IEditorPanel`, `PanelRegistry` | `Editor/Panels/` | One dockable window per panel; the registry draws the open ones and lists them in the View menu. |
| `ViewportPanel` | `Editor/Panels/ViewportPanel.h` | Shows the rendered scene and steers the editor camera. |
| `EditorCamera` | `Editor/Viewport/EditorCamera.h` | Fly, orbit, pan, dolly and focus maths; no UI code, unit tested. |
| Gizmo | `Editor/Viewport/Gizmo.h` | Gizmo settings (operation, world/local, snapping) and turning a gizmo result into a transform; drawn with ImGuizmo by the viewport. |
| Picking | `Editor/Viewport/Picking.h` | Rays through the viewport image, ray–triangle tests, nearest object under the mouse, projection of world points. |
| `HierarchyPanel` | `Editor/Panels/HierarchyPanel.h` | The scene's objects as a tree; selects and frames objects. |
| `Selection` | `Editor/Scene/Selection.h` | The selected objects' GUIDs in selection order (the last is the active one) and `selectedRoots()`. |
| Object factory | `Editor/Scene/ObjectFactory.h` | The objects of the **Create** menu. |
| `ICommand`, `CommandHistory` | `Editor/Commands/` | Undoable edits and the undo/redo history. |
| Scene commands | `Editor/Commands/SceneCommands.h` | Changing properties, creating and deleting objects, adding and removing components. |
| `InspectorPanel` | `Editor/Panels/InspectorPanel.h` | The selected objects' shared components and properties, generated from the component metadata, or the scene's sky and fog when nothing is selected. |
| `PlayMode` | `Editor/Application/PlayMode.h` | Play-in-editor on a copy of the scene that is discarded on Stop. |
| `EditorContext` | `Editor/Application/EditorContext.h` | State the panels share: scene, resources, component registry, undo history, play mode, selection, camera, render settings. |
| `EditorApplication` | `Editor/Application/EditorApplication.h` | Wires these together and draws the main menu. |

## How a frame is drawn

1. `Platform::pollEvents` passes every SDL event to the hook the editor installed in `onInit()`, which forwards it to `ImGuiLayer::processEvent`. The same events still reach the engine's input.
2. `onUpdate` advances the game while playing. `onRender` fills the frame from the shown scene (the play copy while playing), replaces its camera with the editor camera unless the game is playing through its own camera, and sets `frame.output = FrameOutput::Texture` with the viewport's size, so the renderer draws into its output texture and leaves the window alone (see [Renderer.md](Renderer.md#rendering-into-a-texture)). While the viewport is closed or hidden in a tab, the size is 0×0 and nothing is rendered.
3. `onRenderOverlay` carries out a requested workspace switch (`WorkspaceManager::beforeFrame()`), then runs `ImGuiLayer::beginFrame()`, `ImGuizmo::BeginFrame()`, the keyboard shortcuts, the main menu, `Dockspace::draw()`, `PanelRegistry::draw()` and `ImGuiLayer::endFrame()`, which draws the interface into the window, and finally saves the layout if it changed (`WorkspaceManager::afterFrame()`). The viewport panel shows the texture rendered in step 2.

The viewport's size is measured while the interface is drawn, after rendering, so the scene is rendered at the size the viewport had in the previous frame; while the panel is being resized the picture is stretched for one frame.

The ImGui backends are compiled by vcpkg (`imgui` features `sdl3-binding` and `opengl3-binding`); the editor only includes `imgui_impl_sdl3.h` and `imgui_impl_opengl3.h`, which declare the SDL types themselves, so no SDL header is included outside `Engine/Platform`. The OpenGL3 backend saves and restores the OpenGL state it changes, and the renderer sets its own state at the start of every frame.

## Theme

Panels take every colour and size from the tokens of `defaultTheme()` (for example `colors.warning`, `framePadding`) instead of writing literals. The theme is dark with a teal accent. The UI font is Segoe UI at 17 px (`C:/Windows/Fonts/segoeui.ttf`); when that file does not exist, ImGui's built-in font is used.

## Panels

A panel derives from `IEditorPanel` and implements `id()` (stable, never shown), `displayName()` (window title, which ImGui also uses to remember the docking, so it must not change) and `onImGui()` (the content, called only while the window is visible). `fillsWindow()` returning true removes the window padding and scroll bars. Panels get the `EditorContext` (and whatever engine service they need) and are added once at startup (from `Editor/Application/EditorApplication.cpp`):

```cpp
m_panels.emplace<HierarchyPanel>(m_context);
m_viewport = &m_panels.emplace<ViewportPanel>(renderer(), m_context);
m_panels.emplace<InspectorPanel>(m_context);
```

The registry gives every panel a close button and a check-marked entry in the **View** menu to open it again. The open/closed state is not saved yet; every panel is open at startup.

## Viewport and camera

The viewport shows the scene through the editor camera, which is independent of the scene's cameras. Controls while the pointer is over the viewport:

| Input | Action |
|---|---|
| Hold right mouse button + move | Look around (fly) |
| W/A/S/D while flying | Move forward, left, back, right; Q/E down and up; Shift moves 4× faster |
| Alt + left mouse button + move | Orbit around the point in front of the camera |
| Middle mouse button + move | Pan |
| Mouse wheel | Move towards or away from that point |
| Left click | Select the object under the pointer; clicking empty space or the sky clears the selection |
| Ctrl+click / Shift+click | Add or remove the object / add it; a miss changes nothing |
| F | Frame the selected objects (also double-click one in the hierarchy) |
| W / E / R | Gizmo: move, rotate, scale (not while flying) |
| X | Gizmo axes: switch between world and local |
| Ctrl while dragging the gizmo | Snap to the steps |
| Ctrl+P / Ctrl+Shift+P (anywhere) | Play or stop / pause or resume |

The camera keeps a pivot point a set distance in front of it: orbiting circles the pivot, panning moves the pivot with the mouse, and the wheel changes the distance (0.1 m to 10 km). Flying moves the pivot along with the camera. Looking up or down stops just short of vertical. Once a drag has started in the viewport it continues when the pointer leaves it, until the button is released. Framing keeps the view direction and moves the camera so the object's bounding sphere fills the view's height.

## Selection and picking

Any number of objects can be selected (`EditorContext::selection`, GUIDs in the order they were selected). The last one selected is the **active** object: the gizmo pivots on it, and the inspector edits all selected objects together. The hierarchy highlights every selected object and the viewport outlines the bounding box of each one's mesh in the accent colour, the active one in the lighter accent. Operations on the selection (delete, duplicate, gizmos) act on `selectedRoots()`: the selected objects that still exist and have no selected ancestor, since children follow their parent. **Edit → Select All** (Ctrl+A) selects every object.

Clicking in the viewport casts a ray from the editor camera through the pointer (`viewportToImage` then `cameraRay`; points on the black bars of a fixed aspect ratio hit nothing) and tests it against the triangles of every active object whose mesh and material are registered, which are the objects the scene renderer draws. `ResourceRegistry` keeps a copy of every mesh's positions and indices for this. Each object's box is tested first, so only objects the ray passes near cost a triangle test. Triangles count from both sides. Objects without a mesh (lights, cameras, empty objects, folders) cannot be clicked in the viewport; select them in the hierarchy.

## Gizmos

The selection (without folders, which have no transform) gets an [ImGuizmo](https://github.com/CedricGuillemet/ImGuizmo) gizmo in the viewport. The toolbar at the viewport's top left chooses **Move**, **Rotate** or **Scale**, **World** or **Local** axes (scaling always uses the object's own axes) and **Snap**; right-click Snap to set the steps (0.5 m, 15°, 0.1 by default). The settings are `EditorContext::gizmo` (`GizmoSettings`) and are not saved yet.

How a drag becomes one undo step: ImGuizmo edits a copy of the object's world matrix. Each frame it changes, `applyGizmo()` turns it into a local transform under the parent's world matrix and takes over only what the operation changes (position, rotation or scale), so the other values keep their exact numbers. The viewport runs a `SetPropertiesCommand` with all three Transform properties; the history merges them, and the viewport calls `endEdit()` when the drag starts and ends. Undo names the step "Change Transform".

With several objects selected, the gizmo sits on the active object (or the last selected root when the active object is inside another selected object or a folder). Each frame the change of the pivot's matrix (`manipulated * inverse(pivot)`) is applied to every selected root's world matrix, so they move together, rotate around the pivot, and scale along the pivot's axes and away from it. The per-object `SetPropertiesCommand`s run as one `CommandGroup` ("Change Transform of 3 Objects"), which merges with the next frame's group, so the drag is still one undo step.

ImGuizmo gets its own conventional OpenGL projection with the camera's field of view, near and far planes and the image's aspect ratio, because the renderer's reverse-Z projection does not suit it, and its rectangle is the image inside any black bars (`viewportImageRect`). `ImGuizmo::BeginFrame()` runs after `ImGuiLayer::beginFrame()`. While the camera is being steered, or Alt is held for orbiting, the gizmo ignores the mouse; clicks on the gizmo never change the selection. ImGuizmo only starts a drag when no ImGui item was hovered in this or the previous frame, so the viewport leaves its full-size input button out while the mouse rests on a handle and submits it again once the drag has started (then it takes the click, so a floating viewport window does not move).

## Render preset

The drop-down at the right of the viewport toolbar switches the look between the presets of `renderPresets()` (Authentic PS1, Enhanced Retro, Modern Low-Poly; see [Renderer.md](Renderer.md)). Choosing one replaces `EditorContext::renderSettings` with the preset but keeps the debug view; fog comes from the scene. It also works while playing. The choice is not saved; the editor starts with Modern Low-Poly.

## Play mode

**Play** runs the game in the viewport on a copy of the scene (`PlayMode`, `Editor/Application/PlayMode.h`, held by `EditorContext::play`). The copy is made by saving the scene to rm.scene text and loading it into a new `Scene`, so it is exactly what a saved and reloaded scene would be, with the same GUIDs. While playing:

- `EditorApplication::onUpdate` advances the game on the copy: for now the showcase animation (`ShowcaseScene::update`), the same logic the runtime runs. Each session starts it from the beginning. **Pause** freezes it.
- The viewport shows the copy through its first active primary camera, as the runtime does (through the editor camera if it has none). The gizmo, the selection outline, clicking to select and the camera controls are off.
- The hierarchy and inspector show the copy (`EditorContext::activeScene()`); the selection carries over because the GUIDs are the same. The inspector is read-only.
- Undo, redo, delete and the Create menu are unavailable: they work on the edited scene, which is not shown, and the history never refers to the copy.

**Stop** discards the copy, so the edited scene, the undo history and the selection are as they were before Play. If the copy cannot be loaded, Play logs the error and does not start.

## Hierarchy

The hierarchy lists the scene's objects as a tree in their order. Inactive objects (or objects under an inactive parent) are shown muted, and folders in the accent colour and open at first. Clicking a name selects it, Ctrl+click adds or removes it, Shift+click selects every visible row between the last plain or Ctrl-clicked row and this one, clicking the arrow opens or closes it, double-clicking frames it in the viewport, and clicking the empty space below clears the selection. Objects cannot be moved or renamed here yet.

## Create menu

**Create** adds a new root object at the camera's pivot and selects it: Empty Object, Folder, Cube, Sphere, Cylinder, Plane (10 m), Point Light, Spot Light, Directional Light (both pointing down) or Camera. The primitives use the built-in meshes and the default material. The list, labels and tooltips are in `Editor/Scene/ObjectFactory.cpp`. Creating an object can be undone.

## Undo and redo

Every change the editor makes to the scene is an `ICommand` run through `EditorContext::history` (`CommandHistory`). A command has a `name()` (shown as "Undo Change Position" in the Edit menu), `execute()` (also used to redo) and `undo()`. Commands refer to objects by GUID, never by pointer or handle, because undoing a deletion recreates the object with the same GUID but a new entity. Running a new command clears what could be redone; the history keeps the last 500 steps.

| Command | Keeps |
|---|---|
| `SetPropertiesCommand` | Object GUID, component name, and the before and after value of each changed property |
| `CreateObjectsCommand` | The new objects as `serializeObjects()` text; undo destroys them |
| `DeleteObjectsCommand` | The objects and their children as `serializeObjects()` text and each one's position among its siblings (restored in ascending order) |
| `CommandGroup` | Several commands that run in order and undo in reverse as one step; merges with a group whose commands all merge with its own (`canMergeWith`), so a merge is all or nothing |
| `ComponentCommand` | The component name and, for a removal, every property value |

The Create menu builds the new object in a scratch scene, saves it with `serializeObjects()` and runs a `CreateObjectsCommand` with that text, so creating, undoing and redoing always produce the same object with the same GUID.

**One step per interaction.** While an edit is open, `CommandHistory::execute()` lets the previous command absorb the new one through `ICommand::mergeWith()`; `SetPropertiesCommand` merges with a later change of the same properties of the same component. `endEdit()` closes the edit: the inspector calls it when a widget becomes active and when all its widgets are released, so dragging a value across many frames, or typing a name, undoes in one step. Undo and redo close the edit too.

Write a new command when a new kind of edit appears; never change the scene directly from a panel.

## Inspector

The inspector shows the selected object's registered components in registration order (Object, Transform, Mesh Renderer, Camera, Light), each as a collapsible section whose tooltip is the component's description and documentation link. Every property is drawn from its `PropertyInfo`, so a newly registered component appears without inspector code:

| Property type | Widget |
|---|---|
| Bool | Checkbox |
| Int, Float, Vec3 | Drag fields, clamped to the property's minimum and maximum |
| Color | Colour editor in display (sRGB) values; stored linear |
| Quat | Three drag fields in degrees (X, Y, Z) |
| String | Text field (up to 255 characters) |
| Enum | Drop-down of the enum options |
| Guid | Read-only text (choosing assets comes with the asset browser) |

Rotations are edited as Euler angles. The angles last typed are kept while they still describe the object's rotation, so the fields show what was entered rather than an equivalent set recomputed from the quaternion; after an undo or another change of the rotation they are recomputed.

Before a change is made, the new value is written into the component, the whole component is checked with `TypeInfo::check()` (limits and rules involving several properties, such as near plane < far plane) and the old value is put back. A refused change is not made; its reason is shown in red under the component until the next accepted change.

**Add Component** at the bottom lists the registered components the object does not have; right-clicking a component's header offers **Remove Component**. Scene-managed components (Object) and Transform cannot be added or removed. Folders have no Add Component button, and prefab instances can neither add nor remove components.

**Several objects.** With more than one object selected the inspector shows only the components every selected object has (`sharedComponents` in `Editor/Inspector/InspectorRules.h`), with a note naming the active object. A value that differs between them is drawn muted with a tooltip; changing it sets it on all of them (for Vec3 fields only the dragged axis, so dragging Position Y keeps each object's X and Z). Every object's component is checked separately and all changes run as one `CommandGroup`, so one undo puts them all back. Remove and Add Component act on every selected object; Add Component lists the components at least one of them lacks and adds the chosen one to those that lack it.

**Property editor and drawers.** The widgets live in `PropertyEditor` (`Editor/Inspector/PropertyEditor.h`): it draws one property over any number of targets and hands each change to a callback that builds the command, so the components and the environment share it. A component can have a custom drawer, registered by component name in `InspectorDrawers` (`Editor/Inspector/InspectorDrawers.h`); a drawer gets the selected objects and a function that draws one property with the normal widget. Built in:

| Component | Drawer |
|---|---|
| Light | Shows only the properties the light type uses (`lightPropertyApplies`): Range for point and spot lights, the cone angles and Casts Shadows for spot lights. With several lights selected a property shows when it applies to at least one. |
| Camera | All properties plus **Align with Scene View**, which moves and turns each selected camera to the Scene View camera's pose as one undo step. |

**Scene environment.** With nothing selected the inspector edits the scene's sky and fog. Each has a checkbox that switches it on or off and its properties below; every change runs as a `SetEnvironmentCommand` (`Editor/Commands/SceneCommands.h`), and dragging one value merges into one undo step ("Change Sky", "Change Fog").

## Console

The console (`ConsolePanel`) shows every log message since the editor started, from a `LogBuffer` (`Editor/Diagnostics/LogBuffer.h`) that the editor creates first and that registers itself as a log sink. Each line has the local time, the category and the text; a message logged several times in a row is shown once with a count, such as "(x3)". Warnings are drawn in the warning colour and errors in the error colour. The buffer keeps the last 5000 messages and can be read from any thread.

The toolbar has **Clear** (the log file keeps the messages), check boxes for messages, warnings and errors with their counts, **Auto-scroll** (follow new messages while scrolled to the bottom) and a search field that matches the text or the category, ignoring case. Right-click a message to copy its text.

## Diagnostics

The diagnostics panel shows the editor's frame time with a graph of the last 240 frames (recorded while the panel is shown), the renderer's statistics for the latest frame (`Renderer::stats()`: CPU and GPU time, GPU time per pass, draw calls, triangles, shadow maps, texture and buffer memory), the number of objects in the scene, and the graphics card (`Renderer::info()`). GPU times arrive a few frames late, because the renderer never waits for the graphics card.

## Workspaces and layout

The dock area covers the window below the main menu. A workspace (`Editor/UI/Workspaces.h`) is a set of open panels with its own dock layout:

| Workspace | Panels | Default layout |
|---|---|---|
| World Building | Hierarchy, Viewport, Inspector, Console | Hierarchy left, Inspector right, Console below, Viewport in the middle (Diagnostics opens as a tab next to the Console) |
| Performance | Viewport, Diagnostics, Console | Diagnostics right (Hierarchy and Inspector open as tabs there), Console below, a large Viewport |

**View → Workspace** switches. The current layout is saved, and the other workspace's saved layout is loaded at the start of the next frame (ImGui can only load layouts between frames); a workspace without a saved layout gets its default one. The panels of the workspace are opened and the others closed. **View → Reset Layout** restores the current workspace's default layout and panels.

`WorkspaceManager` saves each layout to `Layouts/<workspace id>.ini` and the chosen workspace to `Workspace.txt` in the user's settings folder (`Platform::userDataDirectory("Editor")`, on Windows `%APPDATA%/RetroModern/Editor`), whenever ImGui reports a change and when the editor closes. ImGui's own ini saving is switched off. If the folder cannot be created, a warning is logged and nothing is saved. The window titles that layouts refer to are in `panel_names` (`Editor/UI/Dockspace.h`); renaming a panel loses its place in saved layouts.

To add a workspace, add an entry with its panel ids and a layout function to the table in `Editor/UI/Workspaces.cpp`.

## Welcome screen and projects

The editor starts on the welcome screen (`Editor/UI/WelcomeScreen`), drawn instead of the dock area and panels while no project is open. It lists recent projects (click to open, right-click to remove; missing ones are marked "not found"), opens any `.rmproject` file through the system's file dialog (`Platform::showOpenFileDialog`), and creates a project from a name and a location (default `Documents/RetroModern`, **Browse...** uses `Platform::showOpenFolderDialog`). Names are checked with `projectNameProblem()` as they are typed.

A project is a folder with `<Name>.rmproject` (rm.project v1: `name` and `startupScene`, see `Engine/Serialization/ProjectSerializer.h`) and the standard folders of `ENGINE_ARCHITECTURE.md`. `createProject()` (`Editor/Project/Project.h`) makes the folders, saves the starting scene (the showcase objects) as `Scenes/Main.rmscene` and writes the project file; it refuses a folder that exists and is not empty. Opening loads the startup scene (an empty scene, with a warning, if the file is missing), clears the undo history and selection, and puts the project at the top of the recent list (`RecentProjects`, `%APPDATA%/RetroModern/Editor/RecentProjects.txt`, one UTF-8 path per line, at most 10).

Unsaved changes are tracked by `CommandHistory::isModified()`: undoing back to the saved state counts as unchanged. The window title shows the project name and `*` while there are changes. Leaving the project or closing the window with changes shows **Save / Don't Save / Cancel** (`Application::onCloseRequested` lets the editor ask before quitting).

## Menus

- **File → New Project...** closes the project and shows the welcome screen; **Open Project...** (Ctrl+O) opens the system's file dialog; **Close Project** goes back to the welcome screen.
- **File → Save Scene** (Ctrl+S) saves the scene to the project's startup scene file.
- **File → Exit** closes the editor. New, Open, Close, Exit and closing the window first ask whether to save unsaved changes.
- **Edit → Undo** (Ctrl+Z) and **Redo** (Ctrl+Y or Ctrl+Shift+Z) step through the history; the entries name the step.
- **Edit → Duplicate** (Ctrl+D) copies the selected objects with their children (`duplicateObjects()`: `serializeObjects()` text with every copied GUID replaced by a new one, so references between the copies point to the copies) under the same parents, at the end of their siblings, and selects the copies.
- **Edit → Delete** (Del) deletes the selected objects and their children as one step.
- **Edit → Select All** (Ctrl+A) selects every object.
- **Create → *object*** adds an object (see above).
- **Play / Stop** (Ctrl+P) and **Pause / Resume** (Ctrl+Shift+P), in the middle of the menu bar, run the game (see "Play mode"). While playing, the Edit and Create entries are unavailable.
- **View → *panel name*** opens or closes that panel.
- **View → Workspace → *name*** switches to that workspace.
- **View → Reset Layout** restores the current workspace's default layout.

## Troubleshooting

- **A project does not open**: the error is shown on the welcome screen and in the log, with the file and the JSON location of the problem.
- **The recent list or layouts are wrong**: delete the files in `%APPDATA%/RetroModern/Editor`.
- **The text looks pixelated**: Segoe UI was not found and ImGui's small built-in font is used.
- **Panels are in odd places after an update, or a new panel floats**: use **View → Reset Layout**, or delete the files in `%APPDATA%/RetroModern/Editor/Layouts`.
- **A panel is missing**: open it from the View menu; switching workspaces closes the panels the new workspace does not use.
- **The viewport stays dark**: check that it is not closed (View menu) and look for shader errors in `Logs/RetroModernEditor.log`.
- **The editor closes at startup**: check `Logs/RetroModernEditor.log`; a failed ImGui backend start is logged as an error.
- **A value snaps back in the inspector**: the change broke a rule of the component; the reason is shown under it.
- **The inspector is greyed out, or nothing can be selected in the viewport**: the game is playing; press Stop (Ctrl+P).
- **Play does nothing and an error is logged**: the scene could not be copied (saved and reloaded); the message names the problem, which would also stop the scene from loading from a file.
- **Ctrl+Z does nothing while typing**: text fields keep their own undo while they are being edited; click elsewhere first.

## Not yet available

- Editing while playing (the inspector is read-only), selecting by clicking in the viewport while playing, a free camera while playing, keeping changes made while playing, playing in a separate window, physics and scripts (Phase 8; the showcase animation is the only game logic).
- Saving the chosen render preset, and fine-tuning individual render settings in the editor.
- Pivot choice (selection centre or active object; it is always the active object), saving gizmo settings, box selection in the viewport.
- Saving which panels are open (switching or restarting opens the workspace's panels), user-defined workspaces, the Terrain, Gameplay, Materials and Cinematics workspaces (their panels do not exist yet).
- Console commands, filtering the console by category, and the console of a running game (play mode).
- Dragging or renaming objects in the hierarchy (rename in the inspector); placing duplicates right after their originals.
- Choosing meshes and materials in the inspector (Phase 6 asset browser), colours brighter than 1.0 (use the light's intensity), resetting a component to its defaults, copying component values between objects.
- Several scenes per project, Save As, choosing another startup scene, project settings, opening a project from the command line, the asset folders' contents (Phase 6).
- Opening collapsed hierarchy nodes when an object inside them is clicked in the viewport.
- Locking the mouse pointer while flying: it is hidden, but turning stops when it reaches the screen edge.
- Scaling the interface for high-DPI displays: the font size is fixed.
