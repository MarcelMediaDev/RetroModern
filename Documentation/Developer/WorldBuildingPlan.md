# Phase 7 — World Building & Geometry Tools: development specification

> **Status: approved 2026-12-10 and being implemented slice by slice** (the user approved the plan with one refinement,
> geometry independent of the renderer, §4.2, and asked for the whole phase to be built in one run). Slice status is
> tracked in `ROADMAP.md`; this document describes the design and is corrected where the build departs from it.
> Nothing in this document is implemented unless it is marked **exists today** or ticked in the roadmap. It replaces the original Phase 7 "Terrain" plan, which is kept in `ROADMAP.md` under "Previous
> Phase 7 plan (superseded)". Decisions marked **D1–D12** need approval before the slice that uses them starts. When a
> slice is built, the parts it implements move into the subsystem documents (`Scene.md`, `Renderer.md`, `Assets.md`,
> `Editor.md`, the new `WorldBuilding.md`) and this plan is updated to say so.

## Contents

1. [Summary](#1-summary)
2. [Vision](#2-vision)
3. [What exists today](#3-what-exists-today)
4. [Architecture assessment](#4-architecture-assessment)
5. [Implementation roadmap](#5-implementation-roadmap)
6. [Feature breakdown](#6-feature-breakdown)
7. [Technical risks](#7-technical-risks)
8. [User experience specification](#8-user-experience-specification)
9. [Testing strategy](#9-testing-strategy)
10. [Acceptance criteria](#10-acceptance-criteria)
11. [Technical debt register](#11-technical-debt-register)
12. [Documentation and rules plan](#12-documentation-and-rules-plan)
13. [Decisions needing approval](#13-decisions-needing-approval)
14. [Why the direction changed](#14-why-the-direction-changed)

---

## 1. Summary

Phase 7 is renamed from **Terrain** to **World Building & Geometry Tools**. It gives a beginner a short loop for
building places: **choose a shape → place it → adjust it with handles → shape it with brushes → give it surfaces →
repeat**. Terrain is still in the phase, but comes after that loop works, and reuses its brushes.

The architecture rests on four ideas:

1. **One polygon mesh type for every kind of world geometry** (`PolyMesh`, in a new CPU-only `Engine/Geometry` module).
   Procedural shapes generate it, editable shapes store it, paths sweep it, and one function turns it into the renderer's
   `MeshData`. Converting a shape into an editable one is a copy, not a translation.
2. **Shapes stay parameters until the user shapes them.** A `ShapeComponent` (ramp, stairs, wall …) is saved as plain
   component properties like every other component. Brushes and face tools convert it to an editable shape on first use,
   and the original parameters are kept, so **Reset to Ramp** always works.
3. **Generated meshes are a cache, not data.** A scene system (`GeometrySystem`) builds the renderer meshes from the
   components every frame they are missing, keyed by their content. It recycles renderer mesh slots so the renderer's
   current inability to free memory (see TD-1) does not turn into a leak.
4. **Tools are registered, input-driven objects.** A small viewport tool framework (`IViewportTool`) carries placement,
   handles, brushes, face tools and terrain tools with one consistent interaction model. Each tool turns plain input
   data into the existing `ICommand`s, so its logic is unit tested without the UI.

The phase is planned as **7 stages with 26 slices** (one slice per task, as in earlier phases). **21 slices are
essential** (marked in bold in §5); the other five are marked **later** or **stretch** and are cut first if the phase
runs long.

## 2. Vision

RetroModern should let someone who has never used a game engine, a modelling program or a level editor open a blank
project and build a place they can walk around in. They should think "I want a ramp here", not "I need a mesh with
these vertices and normals".

What we are building:

- **A shape library** of game-building pieces (platforms, ramps, stairs, walls, arches, pillars …) that are placed
  with a preview, sized with handles and stay editable through plain settings.
- **Shaping tools** that work like modelling clay rather than mesh editing: raise, lower, smooth, flatten, inflate,
  push/pull faces, add detail.
- **Building helpers**: snapping to the grid, to surfaces and to other pieces, aligning, repeating, scattering, paths
  for roads, walls and fences.
- **Terrain** that starts as flat ground and is painted into hills and textured with brushes, with every technical
  setting hidden behind **More settings**.
- **Surfaces**: a starter set of materials (grass, rock, brick, wood …) that are dragged onto a shape's top or sides,
  and the user's own materials made from their textures.

What we are deliberately not building: a general modelling application. No edge loops, no UV editor, no modifier
stack, no boolean operations, no sculpting with dynamic topology. Internally the engine has an editable polygon mesh,
but users see shapes, faces and brushes.

**Why this order:** terrain alone produces landscapes, but most game spaces (rooms, platforms, ramps, bridges, streets)
are built from pieces. Pieces first gives a beginner something useful in minutes and builds the placement, handle,
brush, material and undo foundations that terrain then reuses.

## 3. What exists today

These foundations are reused as they are. Nothing in Phase 7 replaces them.

| Foundation | Where | How Phase 7 uses it |
|---|---|---|
| Scenes, `GameObject`, GUIDs, hierarchy, folders | `Engine/Scene` | Every shape, terrain and path is an ordinary object. Path points are child objects. |
| `ComponentRegistry`, `TypeInfo`, `PropertyValue` | `Engine/Scene/TypeInfo.h` | New components are registered like the existing ones, so the inspector, serializer and undo work without new code. Limitation: no list or 2D vector property types. |
| Light drawer pattern (`lightPropertyApplies`) | `Editor/Inspector` | The same pattern shows only the settings of the selected shape kind. |
| `SceneRenderer::buildFrame`, `drawnResources` | `Engine/Scene/SceneRenderer.h` | Extended to draw generated meshes. It stays the only place that turns components into draws. |
| `ResourceRegistry` with CPU triangles | `Engine/Assets/ResourceRegistry.h` | Generated meshes are registered here, so picking, bounds and (later) physics see them. |
| `Renderer::createMesh`/`updateMesh`/`updateMaterial` | `Engine/Renderer/Renderer.h` | Uploading and updating generated meshes. `updateMesh` re-creates the buffer storage every call (see R3). |
| `rm::primitives` (cube, plane, sphere, cylinder) | `Engine/Renderer/Primitives.h` | The built-in meshes keep their fixed GUIDs. The sphere generator is reused by the shape library. |
| `AssetDatabase`, `.meta` files, hot reload, stand-ins | `Engine/Assets` | Editable-shape, terrain and material files are project assets with GUIDs in `.meta` files (D5, D6). |
| `ICommand`, `CommandHistory`, `CommandGroup`, scene commands | `Editor/Commands` | Every Phase 7 edit is a command. Strokes and drags merge into one step through `endEdit()`. |
| Picking, `dropPoint`, `projectToViewport` | `Editor/Viewport/Picking.h`, `Editor/Scene/ModelObjects.h` | Placement, handles, brush previews and face hover. |
| ImGuizmo gizmo, `GizmoSettings` snapping | `Editor/Viewport/Gizmo.h` | Unchanged; it becomes the Move/Rotate/Scale tools of the tool framework. |
| `ThumbnailCache` | `Editor/Assets/Thumbnails.h` | Renders the shape palette's icons from the real generated shapes. |
| Asset Browser drag payloads | `Editor/Assets/AssetCatalog.h` | Dragging materials and textures onto surfaces. |
| `duplicateObjects` | `Editor/Scene/Duplicate.h` | Extended so duplicated editable shapes get their own geometry copy. |
| Play mode on a serialized copy | `Editor/Application/PlayMode.h` | Works unchanged: generated meshes are keyed by content, so the copy shares them. |

Gaps found during the investigation that Phase 7 has to deal with:

- No `Engine/Physics` module exists yet (Jolt is only built and smoke tested). Phase 7 prepares collision data and does
  not integrate Jolt.
- The renderer has **no frustum culling**: every draw is submitted every frame. This matters for chunked terrain.
- `MeshRendererComponent` has **one material**. Shapes need a top and sides with different materials.
- There is **no transparency**, so placement previews cannot be see-through ghosts. They are drawn as outlines.
- `Editor/UI/Widgets` and `ui::helpTooltip` are required by the editor rule but **do not exist**. Phase 7 creates them.
- `Projects/Sandbox`, where the testing rule expects sample scenes, **does not exist**.
- Prefabs exist in the engine (`PrefabLibrary`) but **are not usable from the editor** (no asset integration).

## 4. Architecture assessment

### 4.1 Three kinds of geometry

| Kind | Example | Authoritative data | Stored in | Drawn through |
|---|---|---|---|---|
| **Standard mesh** (exists today) | Imported model parts, built-in cube | The asset file / code | Asset files; scene stores the GUID | `MeshRendererComponent` → `ResourceRegistry` |
| **Procedural shape** | Ramp 2 × 1 × 4 m | Parameters | `ShapeComponent` properties in the scene file | `GeometrySystem` generates → `GeneratedMeshComponent` |
| **Editable shape** | The ramp after it was shaped into a curve | A `PolyMesh` | An `.rmgeo` asset file (D5); scene stores its GUID | `GeometrySystem` triangulates → `GeneratedMeshComponent` |
| **Terrain** | 128 m landscape | Height and paint grids | An `.rmterrain` asset file (D5) | `GeometrySystem` builds chunks → `GeneratedMeshComponent` |

Standard meshes stay exactly as they are. The other three share one pipeline: CPU data → `PolyMesh` or heightfield →
triangulation → renderer mesh slots → draws. An object has either a Mesh Renderer or generated geometry. The inspector
does not offer Add Mesh Renderer on a shape, so the two are not mixed by accident.

### 4.2 New module: `Engine/Geometry` (D1)

A directory in `rm_engine`, **CPU only and scene-free**, so it can be unit tested without a GPU or a scene and used later
by physics and packaging tools:

- May include only `Engine/Core` and GLM. It must not include the renderer (not even `RenderTypes.h`), `Engine/Scene`,
  `Engine/Assets` or EnTT. Enforced by a new entry in `Tools/check_includes.py` (refinement requested on 2026-12-10).
- **Geometry-owned output.** Everything geometry computes is expressed in geometry's own types: `PolyMesh` for authored
  shapes and `TriangleMesh` (positions, normals, UVs, colours and 32-bit indices as separate arrays) for triangulated
  results. The only conversion to the renderer's `MeshData` is one small function, `toMeshData(const TriangleMesh&)`,
  in `Engine/Scene/GeometryConversion.h`, called by `GeometrySystem` at the point where meshes are uploaded. The same
  `TriangleMesh` feeds picking triangles and (in Phase 8) physics, so neither depends on renderer types.
- Contents (each one added by the slice that needs it, never ahead of it):
  - `PolyMesh`: shared vertex positions, faces as loops of vertex indices (mostly quads, any simple polygon allowed), a
    surface slot per face, and a smoothing angle. Adjacency (edge → faces) is built on demand for the face tools, not
    stored. This is simpler than a half-edge mesh and enough for push/pull, extrude and subdivide.
  - `triangulate(const PolyMesh&) -> SurfaceMeshes`: one `TriangleMesh` per used surface slot; ear clipping for concave
    faces; normals flat or smooth by the smoothing angle; **UVs projected in metres** (box projection by face normal,
    scaled by the object's texture scale), so a 10 m platform repeats a grass texture ten times instead of stretching it.
  - `validate(const PolyMesh&)`: finite positions, indices in range, at least three distinct vertices per face, no
    zero-area faces, and the detail budget (§4.5). Generators and loaders both call it.
  - Generator building blocks: `sweepProfile` (a 2D outline moved along a straight line or a sequence of frames: wedge,
    ramp, stairs, walls, arches, curved ramps, roads), `boxGrid` (a box with an even grid of faces, used by platforms
    and for shaping detail) and `revolve` where `rm::primitives` does not already cover the shape.
  - Later slices add `Heightfield` (heights, spacing, sampling, ray casting), brush falloff maths and the path spline.

### 4.3 Procedural shapes (D2)

**One component, not one system per shape.** `ShapeComponent` follows the existing `LightComponent` pattern: a `kind`
enum plus a flat list of properties, of which the inspector drawer shows only those that apply to the kind
(`shapePropertyApplies`). Every property is a normal registered property, so the inspector, serialization, undo and
multi-editing work without new code.

- **Every shape lives in a box**: `size` (width X, height Y, length Z) is common to all kinds. Kind-specific
  properties add the rest: `steps`, `thickness`, `opening` (none, door, window, arch) with its width and height,
  `angle` and `innerRadius` for curved ramps, `roundness` (segments) for round shapes, `detail`. Because the box is
  shared, **changing the kind keeps the size**: a platform can be turned into a ramp of the same footprint in one
  click. The final instruction of the brief ("create a platform, turn it into a ramp") is a direct use case.
- **Derived values are not stored.** A ramp's slope is shown and edited in degrees but stored as its height and
  length; editing the slope changes the height. This avoids two properties that can disagree.
- **Origin at the bottom centre**, so a shape placed on the ground or a platform sits on it without adjustment.
- **Detail** is shown as Low / Medium / High plus a number under More settings. It sets the face size (default about
  1 m on surfaces that are likely to be shaped). Small faces also limit affine texture warping in the Authentic PS1
  preset (ENGINE_ARCHITECTURE risk 6).
- **Generators** are plain functions `generate<Kind>(const ShapeComponent&) -> PolyMesh` built from the shared building
  blocks above, listed in one table (kind → label, icon, tooltip, generator, defaults). Adding a shape means adding a
  row and a function, not touching callers.

**Surfaces and materials.** `SurfaceMaterialsComponent` (shared by shapes, editable shapes and paths) holds four fixed
material slots and a texture scale. The drawer names the slots after the shape: "Top", "Sides", "Bottom", "Trim" for
a platform, "Steps" and "Sides" for stairs, "Road" and "Edges" for a road. Four fixed `Guid` properties fit the existing
property system, which has no list type. Generators assign each face a slot.

### 4.4 Generated meshes and renderer integration (D3, D4)

`GeometrySystem` (in `Engine/Scene`, because it reads scenes) runs once per frame before `SceneRenderer::buildFrame`.
The editor calls it for every scene it renders (edit scene, play copy, thumbnails) and the runtime calls it too, so
both executables draw shapes the same way.

1. For each active object with a `ShapeComponent`, it computes a **content key**: a 128-bit hash of the kind, every
   property and the texture scale (floats hashed by their exact bits, with −0 normalised to 0). For an editable shape
   the key is the geometry asset's GUID plus its revision number; for a terrain chunk it is the terrain GUID, chunk
   index and chunk revision.
2. If no mesh is registered under that key, it generates the `PolyMesh`, validates it, triangulates it and uploads one
   renderer mesh per surface slot. It registers each one in `ResourceRegistry` under a GUID derived from the key and the
   slot, so picking, bounds and physics find the triangles exactly as they find imported meshes.
3. It writes the derived GUIDs and the slot materials into the runtime-only `GeneratedMeshComponent` (never
   serialized, like `WorldTransformComponent`). The component holds GUIDs, not renderer handles, as the ECS rule
   requires.
4. `drawnResources` and picking's `drawnGeometry` take the object instead of only its Mesh Renderer and return one entry
   per part (a public `Engine/Scene` interface change, D3). `buildFrame` adds one `DrawItem` per part. It stays the
   only place that turns components into draws.
5. Keys not used for a few frames are released: unregistered, the slot is shrunk with `updateMesh` to a one-triangle
   mesh (which frees its old buffers) and returned to a **slot pool**. New meshes take slots from the pool before the
   renderer creates new ones (D4).

Why content keys:

- **Play mode** copies the scene with the same GUIDs. Identical shapes give identical keys, so the copy shares meshes
  with the edited scene and nothing has to be kept per scene.
- **Duplicates and undo** need no lifetime bookkeeping. Deleting an object simply stops its key from being used.
- **Identical pieces share one mesh**: fifty identical wall segments upload once.
- **Dragging a slider** produces a new key each frame. The previous key's slot is released and reused at once, so a drag
  costs one mesh slot, not hundreds.

The full pass over all shapes each frame matches the approved "no dirty tracking" decision. Hashing about 20 values per
shape is cheap next to building the frame. It is measured in slice 7.1.2 against a budget of 0.5 ms for 2000 shapes.

**Upload cost.** `updateMesh` recreates immutable buffer storage. That is fine for parameter changes but may not be
for brushes updating a 20,000-face mesh every frame. Slice 7.1.4 benchmarks it. If a stroke frame costs more than about
2 ms, a renderer addition `updateMeshVertices(handle, firstVertex, vertices)` (same topology, dynamic storage) is
proposed for approval (D4b). Terrain chunks keep vertex counts small either way.

**Culling (D10).** The renderer keeps each mesh slot's bounding box (it has the data at upload) and skips draws outside
the frustum of the pass (camera for the opaque pass, each light's frustum for shadows), counting them in a new
`RendererStats::culledDraws`. Doing it in the renderer, not the scene renderer, is needed because the editor sets the
camera after `buildFrame`, and shadow maps need objects the camera cannot see.

### 4.5 Editable shapes (D5)

- **In memory**: `GeometryLibrary` (in `Engine/Geometry`, like `PrefabLibrary`) holds the loaded `PolyMesh`es by GUID
  with a revision counter that every change increments. The editor changes them only through commands.
- **On disk**: `rm.geometry` v1 (`.rmgeo`), versioned JSON with the standard header. Large arrays (positions, face
  indices, face sizes, slots) are stored as base64 of little-endian binary inside the JSON, keeping the "versioned JSON"
  rule while staying about four times smaller and much faster than number arrays. Files live in `Assets/World/`, named
  after the object ("Hill Platform.rmgeo"). The editor writes the `.meta` file with the GUID it chose.
- **Saving** happens with **Save Scene**: changed geometry files are written atomically first, then the scene. Don't
  Save discards both. Unsaved edits never touch the disk.
- **Loading** is a new importer ("geometry") that fills the `GeometryLibrary` through `AssetDatabase`, so GUIDs,
  missing-file stand-ins, the Asset Browser and hot reload work as for other assets. The database must know which files
  the editor just wrote (their stamp and hash) so its 0.5 s poll does not reimport them over newer edits (risk R6).
- **Validation** on load and after every tool operation: `validate()` plus a **detail budget** (initial target 20,000
  faces per editable shape, to be confirmed by the 7.1.4 benchmark). Tools refuse an operation that would exceed it and
  explain why in plain words.
- **Memory**: a 20,000-face shape is about 1 MB on the CPU (positions, faces, adjacency while a face tool is active)
  and 2–4 MB on the GPU after triangulation (corners are split for flat shading and UVs).

### 4.6 From shape to editable shape

| Operation | Works on procedural shapes | Needs an editable shape |
|---|---|---|
| Size, kind, steps, openings, detail, slope | Yes (parameters and handles) | No: editable shapes are resized with the Scale tool |
| Surfaces and materials, texture scale | Yes | Yes |
| Move, rotate, scale, duplicate, repeat, snap, align | Yes | Yes |
| Raise, lower, smooth, flatten, inflate (brushes) | No | Yes |
| Push/pull, extrude, subdivide (face tools) | No | Yes |

**Conversion** happens when a brush or face tool is first used on a procedural shape. It is one undo step that:

1. generates the shape's `PolyMesh` at the brush-friendly detail level (subdividing large faces so brushes have points
   to move; the user can change the level in the tool settings first),
2. creates the geometry in the `GeometryLibrary` under a new GUID,
3. adds `EditableMeshComponent{geometry}`, and
4. **keeps the `ShapeComponent`**, marked as the shape this one was made from.

The inspector then shows "Editable shape (made from a Ramp)" with **Reset to Ramp**, which removes the editable part and
brings back the parametric ramp (undoable). Keeping the original costs a few dozen bytes in the scene file. A notice in
the viewport says what happened: "This ramp is now an editable shape. Undo, or use Reset to Ramp, to go back."

**Duplicates** of an editable shape get their own copy of the geometry (`duplicateObjects` is extended), so shaping one
does not change the other. Linked copies are a stretch goal.

### 4.7 Terrain

- `TerrainComponent`: size in metres, detail (spacing), up to four layer materials, texture scale. The data lives in
  `rm.terrain` v1 (`.rmterrain`, D5): a height grid (float32) and paint weights (four 8-bit weights per point), stored
  like `.rmgeo`.
- `Heightfield` (in `Engine/Geometry`): sampling, normals, ray casting by walking the grid (fast, used by brushes and
  placement), brush operations on a rectangle of points.
- **Chunks** of 32 × 32 cells are built by `GeometrySystem` (per-chunk revisions, so a stroke rebuilds only the chunks it
  touched), with shared vertices and smooth normals. Users never see chunks.
- **Painting (D7)**: weights go into the vertex colour of the chunk meshes, and a new `Lit/Terrain` shader blends up to
  four layer textures by them. It uses the shared `Common/` includes, so per-vertex lighting, shadows, fog, affine mapping,
  vertex snapping and depth precision behave as on every other surface. Per-vertex blending is soft at 1 m spacing and
  matches the PS1-era look. `MaterialDesc` gains up to four layer textures, an additive renderer API change.
- **Sizes**: Small 64 m, Medium 128 m (default), Large 256 m at 1 m spacing. Up to 513 × 513 points (512 m at 1 m, or
  1 km at 2 m) under More settings. Several terrains side by side are allowed. Their edges are not stitched in Phase 7.
- **Heightmaps**: import 8- and 16-bit greyscale PNG (stb_image) and RAW16; export RAW16 and 8-bit PNG. stb_image_write
  is part of the approved stb library but is compiled only in the tests today. Using it in `Engine/Assets` needs D12.
  16-bit PNG export is a later item.

### 4.8 Paths: roads, walls and fences

A path is an object with a `PathComponent` (profile: road, wall, fence or boundary; width, height, thickness, post
spacing, "follow the ground") whose **control points are its child objects**. This fits a property system without lists
and reuses the hierarchy, gizmos, selection, undo and serialization unchanged. No scene format change is needed. A
Catmull-Rom spline through the points is sampled and the profile is swept along it with `sweepProfile`, the same block
the shapes use. "Follow the ground" drops each sample onto the surface below by ray casting (terrain or shapes). Custom
extruded shapes ("outline shapes") use the same point-child idea with a closed outline, so they share the path editing
tool.

### 4.9 Materials and surfaces (D6)

- **Starter materials** (Grass, Dirt, Sand, Rock, Concrete, Brick, Wood Planks, Roof Tiles, Metal, Water-blue): built-in
  materials with fixed GUIDs in `BuiltinResources.h`, whose 64 × 64 textures are **generated in code** (deterministic
  noise and patterns). There are no binary files to ship and no licences to check, and the low resolution suits the retro
  look. They are listed first in pickers and in the palette's Materials tab.
- **User materials**: `rm.material` v1 (`.rmmat`, a format the serialization rule already plans): name, base colour,
  base texture GUID, texture scale, two-sided. An importer registers them through `AssetDatabase`. A simple material
  section in the inspector edits the one selected in the Asset Browser.
- **Dragging a texture onto a surface** creates a `.rmmat` from it automatically ("brick.rmmat") and assigns it, the
  quickest path for a beginner. **Make editable copy** on an imported model's material creates a `.rmmat` copy and
  switches the object to it, which partly resolves TD-4 without making imported materials writable.

### 4.10 Serialization

| Data | Format | Change |
|---|---|---|
| `ShapeComponent`, `SurfaceMaterialsComponent`, `EditableMeshComponent`, `TerrainComponent`, `PathComponent` | `rm.scene` v3, ordinary registered components | **No version bump**: new components are new keys. Older builds keep them as unknown components and write them back. |
| Editable shapes | `rm.geometry` v1 (`.rmgeo`) | New format (D5), fixture `Tests/Data/Serialization/rm.geometry/v1.json` |
| Terrain | `rm.terrain` v1 (`.rmterrain`) | New format (D5), fixture |
| Materials | `rm.material` v1 (`.rmmat`) | New, already planned format (D6), fixture |
| Snap settings, tool settings | User settings file in `%APPDATA%/RetroModern/Editor` | Editor user data, like layouts |

All references stay GUIDs: scene → geometry, terrain and material assets by asset GUID; generated meshes by derived
GUIDs that are never saved.

### 4.11 Undo and redo

| Edit | Command | What it keeps |
|---|---|---|
| Shape settings, handles, materials | `SetPropertiesCommand` (exists) | Before/after values; a drag merges into one step |
| Create shape, terrain, path | `CreateObjectsCommand` (exists) + geometry creation | Object text; for terrain the initial (flat) data is regenerated, not stored |
| Convert / Reset to shape | `CommandGroup` of a new `GeometryAssetCommand` (create/remove a library entry with its data) and `ComponentCommand` | The geometry once |
| Brush stroke on an editable shape | new `EditGeometryCommand` | Only the moved points: indices, before and after positions; merged over the stroke |
| Face tools (push/pull, extrude, subdivide) | `EditGeometryCommand` (topology variant) | The whole mesh before and after if topology changes; budget-limited |
| Terrain stroke | new `EditTerrainCommand` | 16 × 16-point tiles touched, before and after |
| Repeat, scatter, align | `CommandGroup` of existing commands | As for those commands |

**Memory budget (D8).** `CommandHistory` keeps 500 steps today with no size limit. `ICommand::memoryBytes()` (default a
small constant) and a budget (initial target 256 MB) are added. When over budget, the oldest steps are dropped, as they
are today beyond 500. A typical stroke on a 20,000-face shape stores well under 1 MB, and one on a 513² terrain at most
about 2 MB.

Every new command gets the required test: execute → undo → redo gives identical serialized scene **and identical
geometry bytes**.

### 4.12 Editor tool architecture (D9)

- `IViewportTool` (`Editor/Tools/`): `id`, display name, icon, tooltip and hint text, `appliesTo(selection)`,
  `onInput(const ViewportInput&, ToolContext&)` (plain data: pointer ray, buttons, modifiers, wheel, key presses, hit
  under the pointer), `drawOverlay` (ImGui draw-list lines projected with `projectToViewport`, as selection boxes and
  camera markers are drawn today) and `drawSettings` (its section in the Tool Settings panel).
- `ToolManager` (in `EditorContext`) holds the registered tools and the active one. Escape always returns to **Select**.
  The existing Select/Move/Rotate/Scale behaviour becomes the first four tools with no behaviour change (slice 7.1.3), so
  everything after that is added by registration, as the architecture rule asks.
- **Tool Settings panel**: shows the active tool's settings, or the selection's contextual tools when Select is active.
  **Shapes panel** (palette): shapes and materials as tiles.
- **Hint bar** at the bottom of the Scene View: one sentence for the active tool and its modifiers.
- **Handles** (`Editor/Viewport/Handles`): screen-space hit testing and drag maths (closest point between the pointer ray
  and the handle's axis), unit tested. They follow the ImGuizmo lesson from Phase 5.1: while a handle is hovered, no
  ImGui item may cover it.
- `Editor/UI/Widgets` and `ui::helpTooltip(text, docLink)`, which the editor rule already requires, are created here and
  used by every new panel.
- **Icons**: shape icons are live thumbnails of the actual generated shape (`ThumbnailCache`); tool icons are small
  vector drawings in `Editor/UI/Icons`. No icon font or new dependency.

Because tools receive `ViewportInput` and produce commands, their logic (placement snapping, handle drags, brush strokes)
is unit tested by feeding input sequences. This matters because the tooling used for live checks cannot hold modifier
keys while clicking (seen in Phase 5.1).

### 4.13 Physics readiness

Phase 7 does not create `Engine/Physics`. The data contract for Phase 8:

| Geometry | Collision in Phase 8 | Data available after Phase 7 |
|---|---|---|
| Procedural box-like shapes | Jolt box shape | `ShapeComponent` size |
| Other shapes, editable shapes, paths | Jolt mesh shape (static) or convex hull (dynamic) | Triangles in `ResourceRegistry::findMeshGeometry` for each generated part |
| Terrain | Jolt height field shape | `Heightfield` heights and spacing in the `GeometryLibrary` |

The editor's own surface queries (placement, brushes, "follow the ground") use picking and `Heightfield::raycast` in
Phase 7. Phase 8 may move them onto physics ray casts.

### 4.14 Proposed new files (overview)

| Path | Contents | Slice |
|---|---|---|
| `Engine/Geometry/PolyMesh.h`, `Triangulate.h`, `Validate.h`, `Sweep.h` | Core geometry | 7.1.1 |
| `Engine/Geometry/Shapes.h` | Shape table and generators | 7.1.1–7.2.1 |
| `Engine/Geometry/GeometryLibrary.h` | Loaded editable shapes and terrains | 7.1.4 / 7.5.1 |
| `Engine/Geometry/Heightfield.h`, `Brush.h`, `Spline.h` | Terrain, brush and path maths | 7.3.1, 7.5.1, 7.6.1 |
| `Engine/Scene/WorldComponents.h`, `GeometrySystem.h` | Components and the generated-mesh system | 7.1.2 |
| `Engine/Serialization/GeometrySerializer.h`, `MaterialSerializer.h` | `rm.geometry`, `rm.terrain`, `rm.material` | 7.1.4, 7.2.5, 7.5.1 |
| `Engine/Assets/GeometryImporter.h`, `MaterialImporter.h`, `StarterMaterials.h` | Importers, starter library | 7.1.4, 7.2.4–5, 7.5.1 |
| `Engine/Renderer/Shaders/Lit/Terrain.*` | Layered terrain shader | 7.5.3 |
| `Editor/Tools/` (`ViewportTool.h`, `ToolManager.h`, `PlaceTool`, `BrushTool`, `FaceTool`, `TerrainTools`, `PathTool`, …) | Tools | 7.1.3 onwards |
| `Editor/Viewport/Handles.h` | Handle maths | 7.2.3 |
| `Editor/Panels/ShapesPanel.h`, `ToolSettingsPanel.h` | Panels | 7.1.3, 7.2.2 |
| `Editor/UI/Widgets.h`, `Editor/UI/Icons.h` | Shared widgets, icons | 7.1.3 |
| `Editor/Commands/GeometryCommands.h` | Geometry and terrain commands | 7.1.4, 7.3.1, 7.5.2 |

### 4.15 Deliberately not built in Phase 7

- A modifier stack (non-destructive operation lists). Conversion with Reset covers the main need with far less code.
- Boolean operations (subtract a box from a wall). Walls get openings as parameters instead.
- Dynamic-topology sculpting, edge loops, UV editing, vertex painting of colours.
- Instanced foliage. Scatter creates ordinary objects. Instancing needs renderer work and moves to a later phase.
- Jolt integration (Phase 8), runtime loading of project assets (Phase 10).

## 5. Implementation roadmap

Seven stages, each a set of slices; **one slice per task**. A slice starts only when the slices it depends on are
verified and its decisions are approved. "Later" and "stretch" slices are planned but cut first.

### Stage 7.1 — World Building foundation

The pipeline end to end with two shapes, before any breadth.

| Slice | Content | Depends on | Decisions |
|---|---|---|---|
| **7.1.1** Geometry core | `Engine/Geometry`: `PolyMesh`, `validate`, `triangulate` (slots, flat/smooth normals, metre UVs, ear clipping), `sweepProfile`, `boxGrid`; Box and Ramp generators. Unit tests only. | — | D1 |
| **7.1.2** Shapes in scenes | `ShapeComponent` (Box, Ramp), `SurfaceMaterialsComponent`, `GeneratedMeshComponent`, `GeometrySystem` (content keys, slot pool), `drawnResources` and picking per part, both executables call it; save/load round trip; play mode. **Create → Shapes → Box/Ramp** (temporary entries, replaced in 7.2.2). | 7.1.1 | D2, D3, D4 |
| **7.1.3** Tool framework | `IViewportTool`, `ToolManager`, Select/Move/Rotate/Scale as tools (no behaviour change), Tool Settings panel, hint bar, `Editor/UI/Widgets` + `ui::helpTooltip`, `Editor/UI/Icons`, command memory accounting. | — | D8, D9 |
| **7.1.4** Editable shapes | `GeometryLibrary`, `rm.geometry` v1 + importer + saving with the scene, editor-written files in `AssetDatabase`, `EditableMeshComponent`, **Make Editable** / **Reset to shape** commands, independent duplicates; `updateMesh` stroke benchmark. | 7.1.2 | D5 (D4b if the benchmark fails) |

### Stage 7.2 — Shapes and placement

| Slice | Content | Depends on | Decisions |
|---|---|---|---|
| **7.2.1** Shape library | Cube, Plane, Sphere, Cylinder, Wedge, Ramp, Curved Ramp, Stairs, Steps, Wall (with door/window opening), Platform, Pillar (round/square, optional base and cap), Arch. Defaults, limits, cross-property rules, generator tests. | 7.1.2 | — |
| **7.2.2** Shapes panel and placement | Palette with live thumbnails; **Place** tool: outline preview on the surface under the pointer (`dropPoint`), grid snap, rotate in 15° steps, click to place (one undo step), keep placing until Esc. Create menu lists the same table; its Cube/Sphere/Cylinder/Plane entries become shapes (old scenes unchanged; built-in meshes stay in the Mesh list). | 7.1.3, 7.2.1 | — |
| **7.2.3** Contextual settings and handles | Shape drawer (basic settings, **More settings**), `shapePropertyApplies`, **Change kind** keeping the size, derived slope; dimension handles (width, height, length, slope, step count) with snapping and live size labels; one undo step per drag. | 7.1.3, 7.2.1 | — |
| **7.2.4** Surfaces and starter materials | Slot names per shape; 10 starter materials with code-generated textures; Materials tab in the palette; drag a material onto the surface under the pointer to set that slot; texture scale. | 7.2.1 | D6 (starter part) |
| **7.2.5** Your own materials | `rm.material` v1 `.rmmat` + importer, material editing in the inspector, drag a texture onto a surface to create and assign a material, **Make editable copy** of imported materials. | 7.2.4 | D6 |

### Stage 7.3 — Shaping tools

| Slice | Content | Depends on | Decisions |
|---|---|---|---|
| **7.3.1** Brushes | Brush framework (size, strength, falloff, invert toggle and Shift, preview circle on the surface); **Raise/Lower, Smooth, Flatten, Inflate/Deflate** on editable shapes; automatic conversion with notice; `EditGeometryCommand` with sparse deltas; normals and picking triangles refreshed per stroke frame. | 7.1.3, 7.1.4 | — |
| **7.3.2** Face tools | Face hover and selection inside a selected editable shape; **Push/Pull** (move a face along its direction, with **Add new section** = extrude), distance snapping and typed distance; **Subdivide** faces. | 7.3.1 | — |
| 7.3.3 *(later)* | **Split** a face between two edges, **Bevel** edges, moving single points and edges for advanced users, **Mirror**. | 7.3.2 | — |

### Stage 7.4 — Building workflow

| Slice | Content | Depends on | Decisions |
|---|---|---|---|
| **7.4.1** Snapping | Saved snap settings; surface snapping while moving (follow the surface under the pointer, optional align to it); **Drop to ground** (End); **Snap to objects**: an object's box faces snap to a neighbour's box faces (modular building). | 7.1.3 | — |
| **7.4.2** Arrange and repeat | **Align** (min, centre, max per axis, to the active object), **Distribute evenly**; duplicates placed beside the original when snapping to objects; **Repeat** tool (count, spacing, rotation step, along a line or around a circle, live preview, one undo step). | 7.4.1 | — |
| 7.4.3 *(later)* | **Scatter** brush: paint copies of the selected objects or a palette shape onto surfaces (density, random turn and size, align to surface), erase mode; copies go under a "Scattered …" parent object. | 7.3.1, 7.4.1 | — |

### Stage 7.5 — Terrain

| Slice | Content | Depends on | Decisions |
|---|---|---|---|
| **7.5.1** Terrain object | `TerrainComponent`, `rm.terrain` v1 + importer, `Heightfield`, chunks in `GeometrySystem`, renderer frustum culling, **Create → Terrain** with size presets and a grass surface, picking and ray casting, save/load, undoable creation. | 7.1.2, 7.1.4 | D5, D10 |
| **7.5.2** Sculpting | The 7.3.1 brushes on terrain: Raise/Lower, Smooth, Flatten (Ctrl+click picks the height), **Set height**; per-chunk updates; `EditTerrainCommand` with tiles. | 7.3.1, 7.5.1 | — |
| **7.5.3** Painting | `Lit/Terrain`, four layers from materials, **Paint** brush with layer choice, weights in vertex colours. | 7.2.4, 7.5.2 | D7 |
| **7.5.4** Heightmaps | Import 8/16-bit PNG and RAW16, export RAW16 and 8-bit PNG, height range, **Change detail** (resample) under More settings, **Reset to flat**. | 7.5.1 | D12 |
| 7.5.5 *(later)* | Stitched neighbouring terrains, holes, distance-based detail (LOD), noise, erosion and terrace brushes (from the original plan). | 7.5.2 | — |

### Stage 7.6 — Paths, roads and boundaries

| Slice | Content | Depends on | Decisions |
|---|---|---|---|
| **7.6.1** Paths | `PathComponent` with child control points, spline sampling, **Path** tool (click surfaces to add points, drag points, insert and delete), profiles **Road**, **Wall**, **Fence**, **Boundary**; **follow the ground**. | 7.1.2, 7.2.4, 7.5.1 | — |
| 7.6.2 *(later)* | **Flatten terrain under road** (one step), **Outline shapes** (custom extrusion from a closed outline of points). | 7.6.1 | — |
| 7.6.3 *(stretch)* | Road junctions, kerbs, distributing a model or prefab along a path. | 7.6.1 | — |

### Stage 7.7 — Integration and polish

| Slice | Content | Depends on |
|---|---|---|
| **7.7.1** Guidance and consistency | Empty-scene starter card, first-use hints per tool (dismissable, remembered per user), tooltip and terminology audit, shortcut overview (`?` button on the Scene View), **Terrain** workspace. | all essential slices |
| **7.7.2** Performance and robustness | Benchmarks against the budgets in §9, a large-scene check (2000 shapes, a 512 m terrain, 20 paths), memory checks across project open/close cycles. | all essential slices |
| **7.7.3** Sample and documentation | `Projects/Sandbox` world-building sample scene, user guides and the first tutorial (see §12). | all essential slices |

**Changes to the proposed sequencing and why:**

- **Placement moved into 7.2.** "Select Ramp, place it in the scene" is part of creating a primitive. Snapping beyond
  the grid stays in 7.4.
- **Materials moved earlier (7.2.4–7.2.5).** Every shape needs surfaces from the start, and terrain painting needs
  materials to paint with. In the draft they only appeared in 7.6.
- **Shaping split into brushes (7.3.1) and face tools (7.3.2).** Brushes need no sub-object selection. Face tools do,
  which is a significant new interaction. Cut moved to "later" because a robust knife is a modelling-tool problem.
- **Paths moved after terrain (7.6).** Roads that follow the ground need something to follow, and paths reuse both the
  shape sweep and the terrain ray casts.
- **Terrain reuses the brush framework.** Two concrete users justify the brush abstraction.

## 6. Feature breakdown

| Area | Essential (Phase 7 is not done without it) | Later (planned in Phase 7, cut first) | Stretch / later phase |
|---|---|---|---|
| Geometry core | PolyMesh, triangulation, validation, metre UVs, sweep, content-keyed generated meshes, slot recycling | — | — |
| Shapes | Cube, Plane, Sphere, Cylinder, Wedge, Ramp, Curved Ramp, Stairs, Steps, Wall with openings, Platform, Pillar, Arch; change kind; handles | Outline shapes (custom extrusion) | Spiral stairs, rounded edges, roofs |
| Surfaces | Four slots, starter materials, drag material onto surface, `.rmmat` user materials, texture → material | Make editable copy of imported materials | Per-face material painting on editable shapes |
| Shaping | Raise/Lower, Smooth, Flatten, Inflate; Push/Pull, extrude, Subdivide; conversion with Reset | Split, Bevel, point/edge moves, Mirror | Linked duplicates, modifier stack, booleans |
| Building | Grid, surface and object snapping, Drop to ground, Align, Distribute, Repeat | Scatter | Instanced foliage, prefab kits in the palette |
| Paths | Road, Wall, Fence, Boundary along points; follow the ground | Flatten terrain under road | Junctions, kerbs, objects along paths |
| Terrain | Create with presets, sculpt (Raise/Lower, Smooth, Flatten, Set height), 4-layer painting, heightmap import/export, culling, save/load | — | Stitched tiles, holes, LOD, noise/erosion/terrace, 16-bit PNG export |
| UX | Tool framework, Tool Settings, hint bar, palette with live icons, starter card, first-use hints, undo everywhere | Shortcut overview | Guided tutorials with progress (Phase 10) |
| Physics | Collision data contract, editor ray casts | — | Jolt colliders (Phase 8) |

## 7. Technical risks

| # | Risk | Likelihood / impact | Mitigation |
|---|---|---|---|
| R1 | **Scope.** 26 slices (21 essential) is the largest phase so far. | High / high | Essential list above; one slice per task; later and stretch slices cut first; re-plan after stage 7.3. |
| R2 | **Brushes on coarse or irregular shapes look poor** (a 6-point ramp cannot become a hill). | High / high | Conversion subdivides to a brush-friendly detail; Detail choice before shaping; terrain for large landscapes; honest hint when a shape is too coarse. |
| R3 | **Upload cost during strokes**: `updateMesh` recreates buffer storage every call. | Medium / medium | Benchmark in 7.1.4; detail budget; D4b partial vertex update if needed; terrain chunks keep updates small. |
| R4 | **Ray cast cost per frame** for brush previews on dense shapes (picking tests every triangle inside the box). | Medium / medium | Terrain uses grid walking; editable shapes get a simple uniform grid acceleration if 20,000-face hover exceeds 1 ms. |
| R5 | **Handles and ImGuizmo hover interplay** (the Phase 5.1 grab bug). | Medium / medium | Handles do their own hit testing; no ImGui item over a hovered handle; real-input checks per slice. |
| R6 | **Editor-written asset files vs. hot reload**: a poll could reimport a just-saved file over newer edits. | Medium / high | The database records stamps and hashes of files the editor writes; regression test with an edit inside the poll window. |
| R7 | **Undo memory** for large geometry and terrain. | Medium / medium | Sparse deltas, tiles, D8 budget, tests measuring command sizes. |
| R8 | **Triangulation robustness** for concave outlines (arches, outline shapes). | Medium / medium | Ear clipping with tests on every generator over its parameter range; validation refuses self-intersecting outlines. |
| R9 | **Retro look artefacts** (affine warping on large faces). | Medium / low | Default detail around 1 m; documented in user docs. |
| R10 | **Verification limits**: the input tooling cannot hold modifiers while clicking; there is no UI automation. | High / medium | Every modifier action also has a toolbar toggle (also better for beginners); tool logic tested through `ViewportInput` sequences; scripted real-input checklists per slice. |
| R11 | **Terrain draw count** without culling or LOD. | Medium / medium | D10 culling in 7.5.1; 32 × 32 chunks; 513² limit in Phase 7. |
| R12 | **Terrain shader must keep every retro feature.** | Medium / medium | Shared `Common/` includes only; GPU read-back tests per preset. |
| R13 | **Content-key hashing** mistakes (two different shapes sharing a mesh). | Low / high | 128-bit hash of a canonical byte layout; test that every property changes the key. |
| R14 | **Unexplained display freeze** seen in Phase 5.1 slice 4 (Game View stopped updating; cause unknown). | Unknown / medium | Not in Phase 7 scope; watched during live checks; reported if seen again. |

## 8. User experience specification

### 8.1 The building loop

**Choose → Place → Adjust → Shape → Dress → Repeat.** Each step has one obvious place in the interface:

| Step | Where | What the user does |
|---|---|---|
| Choose | **Shapes** panel (tiles with live pictures) or **Create** menu | Clicks "Ramp". |
| Place | Scene View | Moves the pointer; an outline of the ramp follows the surface under it, snapped to the grid. Clicks to place; keeps placing until Esc. |
| Adjust | Handles on the shape, **Inspector** | Drags the height handle; reads "1.5 m" next to it. Changes Slope to 20°. |
| Shape | **Tool Settings** (brushes, face tools) | Picks Raise and drags across the surface. |
| Dress | **Shapes → Materials** tab | Drags Grass onto the top, Rock onto the sides. |
| Repeat | Repeat, Duplicate, Snap to objects | Makes five more wall pieces snapped end to end. |

### 8.2 Interaction rules (the same for every tool)

| Input | Meaning everywhere |
|---|---|
| Left click / drag | Apply the tool (place, drag a handle, paint a stroke) |
| Shift (or the tool's **Opposite** toggle) | The opposite action: lower instead of raise, deflate instead of inflate, erase instead of paint |
| Ctrl (or the **Snap** toggle) | Snap or pick: snap to steps, pick the height to flatten to |
| `[` and `]` | Brush smaller / bigger |
| Esc | Cancel what is in progress; a second Esc returns to Select |
| Right mouse, Alt+left, middle mouse, wheel | The camera, unchanged from today |
| Ctrl+Z / Ctrl+Y | Undo / redo; each stroke, drag, placement or conversion is one step |

Every action reachable by a modifier also has a visible button or toggle, so nothing depends on knowing a shortcut.

### 8.3 Contextual controls and progressive disclosure

- **Selection decides what is shown.** A ramp selected: the inspector's Shape section shows Kind, Size and Slope, and the
  Tool Settings panel offers the tools that apply to shapes. Terrain selected: Sculpt, Paint and terrain settings. A
  brush active: its size, strength, softness and Opposite toggle.
- **At most about six controls are visible by default** per tool or section. The rest are under **More settings**,
  collapsed. Its open state is remembered per user.
- **Derived, friendly values**: slope in degrees, terrain size in metres with presets, detail as Low / Medium / High.

### 8.4 Words

The interface avoids engine and modelling terms. Code and developer documentation keep the technical names.

| Internal term | Shown to users |
|---|---|
| Mesh, procedural mesh | Shape |
| Editable mesh / PolyMesh | Editable shape |
| Face | Face ("a flat side of a shape", explained in the tooltip) |
| Subdivisions, resolution, vertex spacing | Detail |
| UVs, texture coordinates | Texture scale |
| Normal | Surface direction |
| Heightmap | Height image |
| Splat map, layer weights | Paint layers |
| Chunk, LOD | Not shown |
| Extrude | Push/Pull with **Add new section** |

### 8.5 Visual feedback

- **Hover first**: the shape, face or surface a click would affect is highlighted before clicking.
- **Placement outline** in the accent colour (no transparency exists), with a small grid patch under it while snapping.
- **Brush circle** drawn on the surface, in the accent colour when raising or painting and the warning colour when
  lowering or erasing; the inner ring shows where full strength ends.
- **Live numbers** beside a dragged handle ("4.0 m", "20°") and the step count on stairs.
- **Hint bar**: "Drag across the surface to raise the ground. Hold Shift or switch on Opposite to lower it."
- **Plain refusals** instead of silent no-ops: "This shape already has as much detail as it can hold. Use a Terrain for
  large landscapes."

### 8.6 Sensible defaults

| New object | Default |
|---|---|
| Cube | 1 × 1 × 1 m, Concrete |
| Platform | 8 × 0.5 × 8 m, Medium detail (1 m faces on the top), Grass top, Dirt sides |
| Ramp / Wedge | 2 m wide, 4 m long, 1 m high (about 14°), Concrete |
| Curved Ramp | 2 m wide, 4 m inner radius, 90°, 1 m rise |
| Stairs / Steps | 1.2 m wide, 8 steps of 18 cm rise and 28 cm depth (comfortable real stairs), Concrete / Wood |
| Wall | 4 m long, 3 m high, 0.25 m thick, Brick, no opening |
| Pillar | 0.5 m diameter, 3 m high, round, base and cap on |
| Arch | 3 m wide, 3.5 m high, 0.5 m deep, 2 m opening, Brick |
| Terrain | Medium (128 m square, 1 m detail), flat at height 0, Grass, centred under the camera's view |
| Road | 4 m wide, follows the ground, Concrete; Wall 2 m high; Fence 1.2 m high with posts every 2 m |

All sizes land on the 0.5 m grid so pieces fit together without adjustment.

### 8.7 Safety

- Everything is undoable, including conversion, Reset, terrain strokes and heightmap import.
- Converting a shape never loses the original (**Reset to Ramp**).
- No modal dialogs for normal work; warnings appear in the hint bar and console.

### 8.8 Onboarding

- **Empty scene card** in the Scene View: "Start building: **Add ground**, **Add terrain**, **Browse shapes**."
- **First-use hint** for each tool, one or two sentences, dismissed with a click and remembered per user.
- Tooltips on every control through `ui::helpTooltip`, linking to the user guide's heading.

### 8.9 Beginner walk-through (the acceptance scenario)

1. Open a new project; the empty scene card offers **Add ground** → an 8 × 8 m grass platform appears in front of the
   camera.
2. Shapes panel → **Ramp** → click the platform's edge → a ramp sits on the ground against it.
3. Select the platform → Inspector **Kind → Ramp** turns the platform itself into a ramp of the same footprint; Ctrl+Z
   turns it back.
4. Tool Settings → **Raise**, drag across the platform → a hill grows (the platform becomes an editable shape; the
   notice explains Reset).
5. Shapes → **Road**, click four points around the hill → a road follows the ground.
6. Shapes → **Wall**, place four walls snapped end to end into a small building, and set one wall's opening to
   **Door**.
7. **Create → Terrain**, **Raise** around the edges → hills; **Paint** rock on the steep parts.
8. **Save Scene**, close the project, reopen it: everything is as it was.

Target: a first-time user completes steps 1–4 within 10 minutes without reading documentation (checked in 7.7 with a
real beginner, §9.5).

## 9. Testing strategy

### 9.1 Unit tests (`Tests/Unit/Geometry`, `Tests/Unit/Editor`)

- **Generator invariants for every shape over a grid of its parameter range**: `validate()` passes; the mesh is closed
  where the shape is solid; every face points outwards (signed volume > 0); bounds match `size` and the origin is at the
  bottom centre; UVs are in metres (a 1 m edge spans 1 texture repeat at scale 1); no degenerate triangles; vertex
  counts within the detail budget.
- **Triangulation**: convex and concave faces, collinear points, the arch outline, refused self-intersecting outlines.
- **Content keys**: every property and the texture scale change the key; identical components give identical keys;
  −0/0 give the same key.
- **GeometrySystem with a fake registry**: generation, sharing between identical shapes, release and slot reuse, play
  copy sharing.
- **Brush maths**: falloff curve, strength scaling with time step, smooth and flatten converge without overshoot.
- **Heightfield**: sampling, normals, ray casts against known heights, tile undo bounds.
- **Serialization**: round trips of each new component; `rm.geometry`, `rm.terrain`, `rm.material` fixtures; malformed
  files (bad base64, wrong counts, indices out of range, non-finite values) return errors naming the file and JSON
  location.
- **Undo for every new command**: execute → undo → redo gives identical serialized scene and identical geometry bytes;
  command `memoryBytes()` within expected sizes.
- **Tools through `ViewportInput` sequences**: placement snapping, handle drags (including under rotated and scaled
  parents), brush strokes producing one undo step, face push/pull distances, Esc behaviour.

### 9.2 Renderer and GPU tests (`Tests/Renderer`, `[gpu]`)

- Generated shapes render without warnings in every debug view and preset.
- **Bounded memory**: 1000 parameter changes and 200 create/delete/undo cycles leave `RendererStats` buffer memory and
  the mesh slot count bounded (the slot pool works).
- Culling: draws outside the view are counted as culled, and shadow casters outside the view still cast.
- `Lit/Terrain`: read back known pixel colours for single-layer and blended weights, with fog and per-vertex lighting.
- Partial updates (if D4b is approved): contents and statistics after updates; refused updates change nothing.

### 9.3 Integration tests (`Tests/Integration`)

- A project with shapes, an editable shape, a terrain, a path and user materials: save, close, reopen, compare scene
  text and geometry bytes.
- Hot reload interplay: an edit made just after saving survives the next poll (R6).
- Missing `.rmgeo` / `.rmterrain` / `.rmmat` files show the stand-ins and are reported once.

### 9.4 Real editor interaction checks

As in Phases 5.1 and 6, each slice ends with a scripted checklist run in the Debug editor with real mouse input,
screenshots attached to the slice report, and the log checked for warnings. Each checklist covers the slice's acceptance
criteria and undo of every new action. Steps that need modifiers use the toolbar toggles (R10). The full walk-through in
§8.9 is run at the end of 7.7.

### 9.5 Performance budgets (checked in 7.7.2, measured from the slice that introduces each)

| Measurement | Budget (Debug build, RTX 5080) |
|---|---|
| `GeometrySystem` pass, 2000 unchanged shapes | ≤ 0.5 ms |
| Regenerating a typical shape during a handle drag | ≤ 1 ms |
| Brush stroke frame on a 20,000-face editable shape (move, normals, upload) | ≤ 4 ms |
| Terrain stroke frame touching 4 chunks (513² terrain) | ≤ 2 ms |
| Brush hover ray cast | ≤ 1 ms |
| Scene with a 512 m terrain and 2000 shapes | Editor stays above 60 fps at 1080p, Modern Low-Poly |

### 9.6 Beginner usability check (7.7)

A person who has not used a game engine follows only the in-editor guidance through §8.9 steps 1–4 while being observed.
Pass: done within 10 minutes without help. Every point where they hesitate is recorded and fixed or listed.

## 10. Acceptance criteria

A stage is complete when every essential slice in it meets its criteria, the build and all tests pass in Debug and
Release, the real-input checklist passed, and `ROADMAP.md`, `CHANGELOG.md` and the documents in §12 are updated.

**7.1 Foundation**

- A Box and a Ramp can be created, resized through the inspector, saved, reloaded, played and undone, in the editor;
  identical shapes share one renderer mesh.
- 1000 parameter changes and 200 create/delete/undo cycles keep GPU memory bounded (GPU test).
- Select/Move/Rotate/Scale work exactly as before through the tool framework; the Tool Settings panel and hint bar show
  the active tool.
- **Make Editable** and **Reset to shape** work and undo; an editable shape survives save, close and reopen; a duplicate
  is independent; an edit made right after saving is not lost to hot reload.
- The stroke-upload benchmark result is recorded and D4b decided.

**7.2 Shapes and placement**

- All 13 essential shapes pass the generator invariant tests over their parameter ranges and appear in the palette
  with live pictures.
- Placing a shape on a surface or the ground with grid snapping takes one click and one undo step.
- Every shape shows only its own settings; changing the kind keeps the size; handles resize with live numbers and
  undo in one step.
- Dragging a starter material onto a shape's top changes only that surface; dragging a texture onto a surface creates
  and assigns a `.rmmat`; materials survive save and reload.

**7.3 Shaping tools**

- Raising, lowering, smoothing, flattening and inflating work on a platform with a visible brush preview; each stroke is
  one undo step; the first stroke converts the shape with a notice, and Reset brings the original back.
- Push/Pull moves a face, **Add new section** extrudes it, Subdivide adds detail; all undoable; the detail budget is
  enforced with a plain message.

**7.4 Building workflow**

- An object moved with surface snapping follows the surface; Drop to ground works; walls snap end to end with Snap to
  objects.
- Align, Distribute and Repeat produce the expected layouts in one undo step each; snap settings persist.

**7.5 Terrain**

- **Create → Terrain** makes a grass landscape with no setting required; Raise/Lower, Smooth, Flatten and Set height
  sculpt it within the stroke budget; four layers can be painted; every stroke is one undo step.
- Heightmap import and export round-trip a test image within the format's precision.
- The terrain survives save, close and reopen; culling reduces draws when looking away.

**7.6 Paths**

- A road placed by clicking points follows terrain and platforms; points can be moved, inserted and deleted with undo;
  walls and fences along paths generate correctly.

**7.7 Integration**

- The §8.9 walk-through completes in the editor; the beginner check passes; all performance budgets are met or their
  misses are recorded as known limitations; `Projects/Sandbox` contains a world-building sample scene; the user guides
  in §12 exist.

## 11. Technical debt register

Debt from earlier phases, and gaps found during this investigation, with what Phase 7 does about each. Nothing here is
fixed by this plan document; fixes happen in the named slices.

| ID | Debt | Origin | Effect on Phase 7 | Decision |
|---|---|---|---|---|
| TD-1 | **The renderer cannot free GPU resources**; handles are indices into growing arrays. | Phase 2, noted in Phase 6 | **High**: shapes are created, deleted, undone and regenerated constantly; without care every change leaks a mesh. | **Mitigate in 7.1.2** with the `GeometrySystem` slot pool (release shrinks a slot to one triangle and reuses it), with no renderer API change (D4). A real `destroy*` API stays open for Phase 10 packaging or earlier if textures need it. Project close keeps slots in the pool for the next project. |
| TD-2 | **A failed multi-resource upload can leave earlier parts updated.** | Phase 6 slice 5 | **Low**: generated meshes are validated on the CPU before any upload; the only renderer refusal left is out of GPU memory. | **Mitigate**: `GeometrySystem` validates every part of an object before uploading any. Not fixed in general. |
| TD-3 | **Model objects do not pick up changed model node layouts.** | Phase 6 slice 4–5 | **Low–medium**: modular kits built from imported models keep their old layout when the model file changes. Phase 7 kits are built from shapes. | **Defer.** Documented in the user guide; prefab-based kits (which would solve it) are outside Phase 7. |
| TD-4 | **Imported materials are not editable.** | Phase 6 slice 4 | **Medium**: users want to change surfaces. | **Partly addressed in 7.2.5**: `.rmmat` user materials, texture → material, **Make editable copy**. Imported materials stay read-only. |
| TD-5 | **The runtime does not load project assets** (Phase 10). | Phase 6 | **Low now**: the runtime does not load project scenes either. Procedural shapes and paths work in it (generated from parameters); editable shapes, terrain and user materials will not until Phase 10. | **Defer**; formats are designed for packaging (binary-friendly payloads). |
| TD-6 | **No frustum culling.** | Phase 2 | **Medium**: terrain chunks and large scenes. | **Fix in 7.5.1** (D10). |
| TD-7 | **`updateMesh` recreates storage on every call.** | Phase 6 slice 5 | **Medium**: brush strokes. | **Measure in 7.1.4**, then D4b if needed. |
| TD-8 | **`Editor/UI/Widgets` and `ui::helpTooltip` are required by the editor rule but do not exist.** | Phase 5 | **Medium**: every new panel needs them. | **Fix in 7.1.3.** |
| TD-9 | **Gizmo and snap settings are not saved.** | Phase 5 slice 5 | **Low**: snapping is central to building. | **Fix in 7.4.1.** |
| TD-10 | **`CommandHistory` has no memory limit.** | Phase 5 slice 4 | **Medium**: geometry and terrain undo. | **Fix in 7.1.3** (D8). |
| TD-11 | **`Projects/Sandbox` does not exist** although the testing rule requires sample scenes there. | Rules vs. reality | **Low**: the sample scene requirement. | **Fix in 7.7.3** (world-building sample). |
| TD-12 | **Prefabs cannot be used from the editor.** | Phase 4 slice 6 | **Low**: kits and repeated buildings would benefit. | **Defer** to a later phase; noted as a stretch item. |
| TD-13 | **No transparency.** | Phase 2 | **Low**: previews are outlines instead of ghosts. | **Accept** for Phase 7. |

Not affecting Phase 7: the unresolved display freeze from Phase 5.1 slice 4 (watched, R14) and the open sandbox
checklist items (unrelated to Phase 7).

## 12. Documentation and rules plan

### Documents to create

| Document | Audience | When |
|---|---|---|
| `Documentation/Developer/WorldBuilding.md` | Contributors: `Engine/Geometry`, `GeometrySystem`, components, tools, commands, formats | Started in 7.1.1, extended by every slice |
| `Documentation/User/WorldBuilding/README.md` | Beginners: shapes, placing, handles, shaping, materials, snapping, paths (the subsystem template: Overview, What it's for, Beginner tutorial, Step-by-step workflow, Example, Troubleshooting, Advanced details) | Sections added as their slices land; complete in 7.7.3 |
| `Documentation/User/Terrain/README.md` | Beginners: terrain (same template) | 7.5, complete in 7.7.3 |
| `Documentation/Tutorials/01-BuildYourFirstPlace.md` | The §8.9 walk-through as a tutorial | 7.7.3 |

These are the first documents in `Documentation/User/` and `Documentation/Tutorials/`, whose structure the
documentation rule already defines.

### Documents to update

- `ENGINE_ARCHITECTURE.md`: `Engine/Geometry` in the layer and target tables, the geometry and terrain designs, new
  formats in §8, the `Assets/World/` folder in the project layout, risks, and each approved decision in the decision log.
- `Documentation/Developer/Scene.md`: new components, `GeometrySystem`, `drawnResources` per part.
- `Documentation/Developer/Renderer.md`: culling, layered terrain material, slot recycling, partial updates (if added).
- `Documentation/Developer/Assets.md`: geometry, terrain and material importers, editor-written assets, starter materials.
- `Documentation/Developer/Editor.md`: tool framework, Shapes and Tool Settings panels, handles, hint bar, new commands,
  Terrain workspace, and its "Not yet available" list.
- `ROADMAP.md` (ticks and slice notes) and `CHANGELOG.md` (`Unreleased`) in every slice.

### Rule updates to propose before or with implementation

Rules describe the code as it is, so each update is made in the slice that makes it true. Proposed:

- **New `.cursor/rules/world-building.mdc`** (globs `Engine/Geometry/**`, `Editor/Tools/**`, `Engine/Scene/GeometrySystem*`):
  every generated surface goes through `PolyMesh` → `triangulate`; only `GeometrySystem` uploads generated meshes and
  owns the slot pool; content keys; detail budgets; conversion always keeps the original shape; tools take
  `ViewportInput` and change data only through commands; the modifier conventions of §8.2; the terminology of §8.4.
- `architecture.mdc` and `Tools/check_includes.py`: the `Engine/Geometry` boundary (D1).
- `ecs-and-scene.mdc`: world components, runtime-only `GeneratedMeshComponent`, `drawnResources` per part, path points
  as child objects.
- `renderer.mdc`: layered materials, culling, recycled slots, partial vertex updates (if D4b).
- `serialization.mdc`: `rm.geometry`, `rm.terrain`, `rm.material`; the base64 little-endian convention for bulk arrays.
- `asset-pipeline.mdc`: editor-authored assets and written-file stamps; starter materials; `Assets/World/`.
- `editor-ui.mdc`: tool framework, Widgets now exist, hint bar, palette, first-use hints; remove them from "Not yet
  existing".
- `testing-and-quality.mdc`: generator invariant tests for every shape; geometry bytes in undo tests.
- `documentation.mdc`: allow plan documents such as this one in `Documentation/Developer/`, clearly labelled as
  proposals (today the rule only says planned features belong in `ROADMAP.md`).

## 13. Decisions needing approval

Each is needed before the slice listed. The recommendation is given first; alternatives are what was considered.

| ID | Decision | Needed by | Recommendation | Alternatives considered |
|---|---|---|---|---|
| D1 | New `Engine/Geometry` directory in `rm_engine`, CPU-only, depending only on `Engine/Core` and GLM (no renderer types: it produces its own `TriangleMesh`, converted to `MeshData` in `Engine/Scene`), with an include-check boundary | 7.1.1 | Approve | Put geometry in `Engine/Scene` (mixes scene and maths, harder to test); a separate library target (no second consumer yet) |
| D2 | `ShapeComponent` with a kind and a flat property list; `SurfaceMaterialsComponent` with four fixed slots | 7.1.2 | Approve | One component per shape kind (13 components, no "change kind"); a list property type (serializer and inspector change for one use) |
| D3 | Generated meshes registered in `ResourceRegistry` under content-derived GUIDs; runtime-only `GeneratedMeshComponent`; `drawnResources`/picking take the object and return parts (public `Engine/Scene` change) | 7.1.2 | Approve | Per-object mesh GUIDs (bookkeeping on delete, duplicate, undo and play copies); renderer handles in components (forbidden) |
| D4 | Mesh slot recycling inside `GeometrySystem` instead of a renderer destroy API | 7.1.2 | Approve for Phase 7 | `Renderer::destroyMesh` with generation-checked handles (cleaner, but a renderer API and handle change); accept the leak (not acceptable for editing) |
| D4b | *(conditional)* `Renderer::updateMeshVertices` for same-topology updates with dynamic storage | 7.1.4 if the benchmark fails | Decide on measurements | Chunking editable shapes; lower detail budgets |
| D5 | Editable shapes and terrains as editor-written project assets: `rm.geometry` v1 (`.rmgeo`) and `rm.terrain` v1 (`.rmterrain`), versioned JSON with base64 binary arrays, in `Assets/World/`, saved with Save Scene | 7.1.4, 7.5.1 | Approve | Inside the scene file (scene format change, multi-megabyte scenes); scene-owned data folder outside `Assets/` (not reusable, a second loading path); plain JSON number arrays (about 4× larger, slow) |
| D6 | Starter materials with code-generated textures under fixed GUIDs; `rm.material` v1 (`.rmmat`) user materials | 7.2.4, 7.2.5 | Approve | Shipping PNG textures with the engine (binary files, licences); deferring user materials (users stuck with imported ones) |
| D7 | `MaterialDesc` gains up to four layer textures; new `Lit/Terrain` shader with per-vertex weights | 7.5.3 | Approve | Splat texture per terrain (sharper paint, more memory and a texture per terrain); one material per layer drawn in passes (needs blending) |
| D8 | `ICommand::memoryBytes()` and a 256 MB undo budget in addition to 500 steps | 7.1.3 | Approve | Step count only (unbounded memory with geometry) |
| D9 | Viewport tool framework (`IViewportTool`, `ToolManager`), Tool Settings and Shapes panels, hint bar; existing gizmo modes become tools | 7.1.3 | Approve | Adding each tool's input handling to `ViewportPanel` directly (the panel is already the largest editor file) |
| D10 | Frustum culling in the renderer with per-slot bounds; `RendererStats::culledDraws` | 7.5.1 | Approve | Culling in `SceneRenderer` (does not know the editor camera or shadow frusta) |
| D11 | No `rm.scene` version bump: new components are new keys; path points are child objects | 7.1.2 | Approve | A scene v4 with list properties |
| D12 | stb_image_write compiled in `Engine/Assets` (moved from the tests) for heightmap export | 7.5.4 | Approve | Export RAW16 only; a hand-written PNG writer |

## 14. Why the direction changed

The original Phase 7 was **Terrain**: heightmap terrain with chunking, sculpt tools (raise/lower, smooth, flatten, ramp,
noise, erode, terrace), layered material painting and foliage painting with instancing. It was a complete subsystem for
landscapes, but it did not help a beginner build the rest of a game space: rooms, platforms, ramps, stairs, walls,
streets. It also made terrain the first user of brushes, handles, editable data and large undo steps, so those
foundations would have been designed around one heightfield only.

The revised phase puts the general building foundations first (shapes, placement, handles, materials, shaping) and
makes terrain one consumer of them. Where the original items went:

| Original item | In the revised plan |
|---|---|
| Heightmap terrain with chunking | 7.5.1 (essential) |
| Sculpt: raise/lower, smooth, flatten | 7.5.2 (essential), sharing the brush framework from 7.3.1 |
| Sculpt: ramp | Replaced by the Ramp and Curved Ramp shapes (7.2.1) and Flatten with a picked height |
| Sculpt: noise, erode, terrace | 7.5.5 (later) |
| Layered material painting | 7.5.3 (essential) |
| Foliage painting with instancing and culling | Culling in 7.5.1; object scatter in 7.4.3 (later); instanced foliage moved to a later phase |
