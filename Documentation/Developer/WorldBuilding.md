# World Building

How shapes, editable meshes and the world-building tools work. The design and the reasons are in `WorldBuildingPlan.md`; this page describes what exists now.

## Shapes

A **Shape** component (`ShapeComponent`) makes an object a solid shape from a *kind* and a *size* (X width, Y height, Z length in metres, origin at the bottom centre). Create one from the Create menu → Shapes. The shape needs no MeshRenderer: the `GeometrySystem` builds its meshes every frame it changes and draws them.

- Changing the kind keeps the size. The inspector shows only the settings the kind uses (`usesParameter` in `Engine/Geometry/Shapes.h`; the rule is `shapePropertyApplies`): *Steps* for stairs, *Opening* for walls, *Curve Angle* for curved ramps, and so on.
- Every kind fills its size box. A **Curved Ramp** turns through its *Turn Angle* along an ellipse fitted so its outer and inner edges reach the box's sides; *Lane Width* is the width of the slope, kept a little under what the box allows. Scene files before `rm.scene` v4 (and prefabs before `rm.prefab` v2) stored a circular turn with an inner radius; loading converts them to the box that turn filled.
- The **Resize** tool (T) shows a handle on each face of the one selected shape. Dragging a face changes the size along that axis; the origin moves so the opposite face stays where it is. One drag is one undo step. Shapes made editable have no handles. Kinds with `hasSlope` (Ramp, Stairs, Steps) add a slope handle on the high end, dragged up and down and rounded to whole degrees (5 with snapping); kinds using Steps add a handle at the nose of the lowest step that slides along the slope line from the foot, and `steps` becomes the slope length over the handle's distance, rounded and clamped to 1 to 64.
- The Shape drawer shows the derived **Slope** (`slopeDegrees`, `heightForSlope` in `Engine/Geometry/Shapes.h`; not stored, so it cannot disagree with the size) and **Detail** as Low / Medium / High (2 m, 1 m, 0.5 m faces). Technical settings (the face size) go under **More settings**; every More settings fold shares one open state, `ui::Guidance::moreSettingsOpen`, saved in the editor preferences.
- **Surface Materials** gives the top, sides, bottom and trim their own material (nothing selected uses the default material). *Texture Size* sets how many metres one repeat of a texture covers, so textures look the same size on a small and a large shape.
- Identical shapes share their meshes. The meshes of sizes you passed while dragging are recycled, so editing does not grow GPU memory.

## Placing shapes

The **Shapes** panel (left, below the Hierarchy) lists every shape kind with a picture. Click one to start the **Place** tool (shortcut B); click in the Scene View to put the shape on the surface under the pointer, or on the ground. The tool keeps placing until you press Escape. Each placement is one undo step and selects the new shape.

- *Snap to grid* (Tool Settings) rounds the position along the ground to the grid size.
- `[` and `]` turn the next shape in 15 degree steps; the outline shows where and how it will land.
- The pictures are rendered from a small private scene by `PaletteThumbnails` (`Editor/Assets`). It builds the shape with the editor's `GeometrySystem`, not one of its own: shape meshes are registered under GUIDs derived from their content, so two systems on one registry would collide on every shape they both draw.
- A **Plane** is a thin slab (its height is its thickness, 5 cm by default), not a sheet. Every shape's bounds start at its origin, so placing, sliding over surfaces and Drop to Ground leave the plane's surface its thickness above the floor instead of in the floor's plane, where the two would fight over the pixels. The Authentic PS1 preset rounds depth to 5 cm steps, so surfaces closer than that still fight there, as on the console.

## Surfaces and materials

Every shape has up to four **surfaces**: Top, Sides, Bottom and Trim. Each kind names the ones it uses (a Ramp has Slope, Sides and Bottom; a Wall has Surface, Edges, Base and Opening; `ShapeInfo::slotNames`), and the **Surface Materials** inspector shows only those, under those names.

- The **Materials** section of the Shapes panel lists the ten **starter materials**: Grass, Dirt, Sand, Rock, Concrete, Brick, Wood Planks, Roof Tiles, Metal and Water. Their 64 x 64 textures are generated in code (`Engine/Assets/StarterMaterials`), so no image files ship with the engine, and their GUIDs are fixed (`builtin::kGrassMaterial`, ...). New shapes start as Concrete.
- Drag a material from the panel onto a shape in the Scene View: it is applied to the surface under the pointer only (a tooltip names the surface while you drag). One drop is one undo step.
- The material pickers in the inspector list the starter materials after the Default material.

### Your own materials

A material you make is a `.rmmat` file (`rm.material` v2) in `Assets/Materials`: a *colour* (as a colour picker shows it), an *image* (the GUID of a registered texture: an image asset, or a texture part of an imported model) and *both sides*. It is a normal asset (GUID in its `.meta`), listed in the material pickers by file name. Version 1 files named the image by a path relative to the file; `loadMaterial` turns it into the image's GUID by reading the image's `.meta` file, and the next save writes v2.

- **New Material** in the Asset Browser writes `New Material.rmmat`; select it to change colour, image and sides in the details area under the tiles. A change is written to the file once the control is let go (a colour drag is one write), as one undo step (`EditMaterialCommand`); an undo rewrites the file and the details show it again.
- Dragging an image asset onto a surface in the Scene View makes `<image name>.rmmat` (reusing it if one already shows exactly that image) and puts it on that surface.
- Drag a material asset from the Asset Browser onto a surface (Scene View) or a material field (Inspector).
- **Make editable copy** next to a model's material part (Asset Browser details) writes a `.rmmat` with that material's colour, texture part and sidedness (`AssetDatabase::findMaterialDescription`) and selects it. Imported materials themselves stay read-only.
- The asset database imports material files after every other asset, so the textures they draw are registered. A material shows the missing texture while its texture is not registered, and is imported again when an asset whose texture it draws is imported again or removed.

## Editable shapes

**Make Editable** (Shape component) copies the shape's polygon mesh into the project and adds an **Editable Mesh** component. The mesh is saved as `Assets/World/Shape-<id>.rmgeo` (with a `.meta` file holding its GUID) when you save the scene. **Reset to Shape** removes the Editable Mesh and shows the shape again; both can be undone, and undoing a reset brings the edits back.

- Duplicating an object gives the copy its own mesh.
- A mesh no object uses is not saved. Deleting an object leaves its `.rmgeo` file in place.
- If the `.rmgeo` file is missing the object shows its shape and the console says so once.
- The standalone runtime does not draw editable meshes yet; it loads project assets in Phase 10. Play in the editor does.
- Meshes may have up to 20,000 faces.

## Brushes

The **Brush** tool (U) shapes the selected shape like clay. Drag over it to **Raise**, **Smooth**, **Flatten** (to the height where the stroke began) or **Inflate**; hold Ctrl (or tick Opposite) to dig and shrink instead. Size, strength and softness are in Tool Settings, and `[` and `]` change the size in the Scene View.

- The first stroke on a shape that is not editable cuts it into faces of about 25 cm / 50 cm / 1 m (Face size under More settings, capped at 6000 faces) and makes it editable as its own undo step; the shape keeps its slot materials.
- A stroke moves points only. Each frame's moves are stored as small point deltas and merge into one **Shape with Brush** undo step per drag.
- A step that would collapse a face to nothing is rejected, so the saved `.rmgeo` always loads again.
- Not measured yet: the cost of the per-frame mesh upload on a 6000 face shape (`updateMesh` recreates storage).

## Face tool

The **Face** tool (G) works on whole faces. Click a face to select the flat area around it (faces turned less than one degree from the clicked one, connected across shared edges; **Single face** takes only the clicked one), then drag it along its normal: **Push/Pull** moves the face and the sides next to it stretch. Hold Shift when you start the drag, or tick **Add new section**, to build out a new section instead (**extrude**): the face gets copies of its points and new side faces (slot Sides) join it to the old outline. Negative distances dig in. Ctrl, or the Snap setting, drags in Move-step units. Tool Settings also has a typed **Distance** with *Push/Pull by distance* and *Add section*, and **Split face** to split the selected faces (`subdivideFaces`).

- Face numbers survive push/pull and extrude, so the same faces stay selected and can be dragged again. Split face, undo and brush strokes change the mesh, so the selection is dropped.
- A change that would collapse a face to nothing or pass the 20,000 face limit is not applied; the overlay shows why.
- A shape that is not editable yet is converted on the first change (without subdividing; its own faces are used), as its own undo step.
- Each drag is one **Push/Pull** or **Add Section** undo step (`ReplaceGeometryCommand`, which stores the whole mesh before and after, so it is bounded by the face limit).
- The CPU parts are in `Engine/Geometry/FaceOps` (`raycastFaces`, `flatRegion`, `regionOutline`, `pushPullFaces`, `extrudeFaces`).

## Building workflow

- **Saved settings:** the Snap toggle and steps, the gizmo space, Surface/Objects toggles and the Place grid, the More settings state and the dismissed first-use hints are written to `Preferences.txt` in the editor's user data folder whenever they change (`EditorPreferences`; unknown lines are ignored).
- **Surface** (toolbar or Move tool settings): with the Move tool, dragging a selected object itself, not an arrow, makes it follow `pickSurface` under the pointer (other objects, never the dragged ones or their children). The object keeps its grab offset along the ground and its bottom stays on the surface; *Stand on the surface* (right-click the button) turns a single object to the surface normal. Ctrl or Snap rounds to the Move step.
- **Objects:** while moving with the arrows, the selection's world box is compared with the boxes of all other objects that are next to it on the other two axes (`snapToObjects`, 0.2 m); a face that touches or lines up with one is snapped and the matched boxes are outlined. Duplicate (Ctrl+D) then places the copy beside the original, along the world X or Z axis the camera's right points at most, by the selection's box size.
- **Arrange** menu: Align (per axis: lowest side, centre, highest side of the active object), Distribute evenly (three or more, equal gaps, outer two stay), **Drop to ground** (End: five footprint samples, rests on the highest surface below, else height 0). Each is one undo step.
- **Repeat** (Y): along a line (direction, gap, turn per copy) or around a circle (radius, which side the middle is on, face outwards), live preview in the Scene View, Enter or *Make copies* creates them as one undo step, up to 600 objects at once. Folders are copied but not moved.
- Not done: snapping objects to a terrain, Scatter (7.4.3, later).

## Terrain

**Create → Terrain** makes a flat square of ground (Small 64 m, Medium 128 m, Large 256 m, Huge 512 m, one point per metre) and switches to the **Terrain** tool (N). The ground is a `Heightfield` (`Engine/Geometry/Heightfield`): `cells + 1` points on each side with a height each, and one of four **layers** for every cell. It is kept in the `TerrainLibrary` by GUID and saved as `Assets/World/Terrain-<id>.rmterrain` (`rm.terrain` v1) with a `.meta` file when the scene is saved; only terrains that a scene uses are written.

- **Sculpting:** Raise (Ctrl lowers), Smooth, Flatten (Ctrl+click picks the height, or it levels to where the stroke began) and Set Height, with size, strength and softness shared with the Brush tool. `[` and `]` change the size. One drag is one undo step (`EditTerrainCommand` keeps only the points the stroke changed).
- **Painting:** the Paint mode gives the cells under the brush one of four layers. A layer is shown with the material in the matching surface slot of the Surface Materials component (Grass, Dirt, Rock and Sand to start with), named Layer 1 to 4. The layers have hard edges; the blended terrain shader of the plan was not built.
- **Chunks:** the terrain is drawn as 32 x 32 cell chunks, one renderer mesh for each chunk and layer, keyed by the chunk's revision (`terrainChunkKey`). An edit rebuilds only the chunks it touched; at most 24 chunks are built per update and the old chunk stays visible until its replacement is ready.
- **Inspector:** *Detail* resamples the terrain to 0.5, 1, 2 or 4 m between points, *Reset to Flat* levels it, *Sculpt Terrain* picks the tool. Both are undo steps (`ReplaceTerrainCommand`).
- **Limits:** up to 512 x 512 cells, spacing up to 16 m, heights within +-2000 m.
- Not done: terrain physics, stitching neighbouring terrains, holes, distance-based detail, noise and erosion brushes. The standalone runtime does not load project terrains yet (Phase 10).

## Heightmaps

The terrain inspector imports and exports greyscale pictures of the heights. **Import** reads a PNG (8 or 16 bit) or a square `.raw`/`.r16` file (16-bit little endian) of 3 to 513 points a side; black and white stand for the two heights in the *Heightmap* range. The terrain keeps its size on the ground and takes the number of points from the picture (spacing may not exceed 16 m); the layers are carried over. **Export** writes `Exports/Terrain-<id>.png` (8 bit, for looking at) and `.raw` (16 bit, for other programs) into the project and logs the height range, which has to be entered again to import it back. Code: `Engine/Assets/HeightmapIO`, `heightfieldFromSamples`, `samplesFromHeightfield`.

## Paths

**Create → Path** makes a **Road**, **Wall**, **Fence** or **Boundary** and switches to the **Path** tool (P). A path is an object with a `Path` component (profile, width, height, post spacing, closed, follow ground); its **control points are its child objects**, in Hierarchy order, so they can be selected, moved, reordered and deleted like any object. In the Scene View, click a surface to add a point to the end, drag a point to move it, Shift+click the line to insert one and Ctrl+click a point to delete it; each is one undo step.

- The curve is a Catmull-Rom spline through the points sampled every metre (`sampleCurve`); roads, walls and boundaries sweep a rectangular section along it, fences are two rails and posts (`buildPath`). A path with fewer than two points draws nothing.
- **Follow ground** puts each sample of the line on the higher of the highest terrain there and the first shape or editable mesh hit by a ray cast down from 1 m above the line (`kShapeGroundReach` in `GeometrySystem.cpp`), so a road drawn on a platform stays on it and one under a bridge passes beneath. Where neither is below, the sample keeps its own height. The mesh key includes the terrains' revisions and the content keys and world matrices of the shapes under the path, so editing the ground under a road rebuilds the road. Shapes are updated before paths in each `GeometrySystem::update`, so a path lies on them as they are drawn in the same frame. The shapes near a path are chosen by their bounds at the last drawn frame (`WorldTransformComponent`) and then measured at their current placement, so only shapes near a path cost a world matrix; a shape moved under a path in one jump is picked up one frame later.
- The slots are named after the profile in the Surface Materials component (road: Surface, Edges, Underside; wall: Top, Sides, Underside; fence: Rails, Posts).
- Not done: flattening terrain under a road, junctions, kerbs, objects along a path.

## Starter guidance

New projects start with an empty scene. An empty scene shows a card with **Add Ground** (an 8 x 8 m grass platform in front of the camera) and **Add Terrain**. The **?** button on the Scene View toolbar lists the tools with their keys and the camera controls. Tool shortcuts are ignored while Ctrl or Alt is held, so Ctrl+P and Ctrl+Y keep their menu meaning. The **Terrain** workspace (Workspace menu) gives the Scene View most of the space with Tool Settings above the inspector.

## Performance

Measured with `rm_tests "[benchmark]"` (hidden test, 2000 shapes, a 512 m terrain, 20 paths of 10 points, RTX 5080): in Release an unchanged `GeometrySystem` update takes 0.15 ms for the shapes alone and 0.22 ms with terrain and paths, and a 1080p frame (build and render) 4.2 ms with 2850 draws culled. The Debug build is about 25 times slower (3.5 ms, 35 ms), which misses the plan's Debug budgets; nothing was optimised for Debug. Not measured: terrain and brush stroke frames, memory over open/close cycles.

## Files
`rm.geometry` v1 (`.rmgeo`) holds `smoothAngleDegrees` and four binary arrays stored as base64 text: `positions` (three little-endian floats each), `faceSizes`, `faceSlots` and `corners`. The format is specified by `Tests/Data/Serialization/rm.geometry/v1.json`.

m.terrain v1 (.rmterrain) holds cells, spacing, heights (little-endian floats, base64) and layers (one byte per cell, base64); both binary formats share Engine/Serialization/BinaryArray.h. Loading validates sizes, finite heights and layer numbers.

The sample project Projects/Sandbox is written by the hidden test m_tests "[sample]" (set RM_SAMPLE_OUT to the Projects folder); it holds shapes, a small building, a fence, a road and a hilly terrain with a road that follows it.

## Code map

| Part | Where |
|---|---|
| Polygon meshes, triangulation, validation, shapes, library | `Engine/Geometry` (CPU only, no renderer) |
| Conversion to renderer data, `GeometrySystem` | `Engine/Scene` |
| `.rmgeo` reading and writing, importer | `Engine/Serialization/GeometrySerializer`, `Engine/Assets/GeometryImporter` |
| Commands, loading and saving of meshes | `Editor/Commands/GeometryCommands`, `Editor/Scene/GeometryAssets` |
| Terrain and path maths | `Engine/Geometry/Heightfield`, `TerrainLibrary`, `Path` |
| Terrain files and heightmaps | `Engine/Serialization/TerrainSerializer`, `Engine/Assets/TerrainImporter`, `HeightmapIO` |
| Terrain commands, files | `Editor/Commands/TerrainCommands`, `Editor/Scene/GeometryAssets` |
| Tools | `Editor/Tools` (including `TerrainTool`, `PathTool`) |
