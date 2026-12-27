# Assets

## Project player

Runtime metadata reads skip duplicate-content hashing and overlap sidecar reads for large catalogues. Registration stays ordered. importSceneAssets matches quoted GUIDs in the serialized scene, expands model parts to their source and reads material texture dependencies before importing materials. Declare assets selected by scripts as scene properties. A GUID constructed only in Lua cannot trigger an import. Imported resources stay resident until shutdown. Use importAll for the editable catalogue.

This page explains how a project's asset files (images, models and sounds) become resources the engine can use, for contributors. It describes what exists so far: the importer registry, `.meta` sidecar files, the asset database, the PNG/JPEG texture importer, the OBJ and glTF/GLB model importers, the WAV/OGG sound importer, reimporting with dependency tracking and hot reload, and the stand-ins for missing resources.

## Overview

An **asset** is a source file in a project's `Assets` folder that an importer can read, such as `Assets/Textures/crate.png`. Every asset has a **GUID** (a 128-bit identifier) that scenes and other assets use to refer to it, so references do not depend on the file's name or folder. The GUID is stored in a **sidecar file** next to the asset, named after it with `.meta` appended (`crate.png.meta`).

| Part | File | Job |
|---|---|---|
| `AssetMeta` | `Engine/Assets/AssetMeta.h` | The contents of a `.meta` file: GUID, importer, importer version, import settings, GUIDs of the asset's parts. |
| `rm.meta` serializer | `Engine/Serialization/AssetMetaSerializer.h` | Reading and writing `.meta` files. |
| `IAssetImporter` | `Engine/Assets/AssetImporter.h` | The interface every importer implements. |
| `ImporterRegistry` | `Engine/Assets/ImporterRegistry.h` | The importers, looked up by file extension or id; `registerBuiltinImporters` adds the engine's. |
| `TextureImporter` | `Engine/Assets/TextureImporter.h` | PNG and JPEG images as RGBA8 textures (stb_image). |
| `ObjImporter` | `Engine/Assets/ObjImporter.h` | OBJ models with their MTL materials and textures (tinyobjloader). |
| `GltfImporter` | `Engine/Assets/GltfImporter.h` | glTF and GLB models: node hierarchy, meshes, materials, textures (fastgltf). |
| `AudioImporter` | `Engine/Assets/AudioImporter.h` | Checks WAV and OGG Vorbis sounds and reads their format, through `readAudioInfo` in `Engine/Audio/AudioDecoder.h` (miniaudio, stb_vorbis). |
| `FontImporter` | `Engine/Assets/FontImporter.h` | Checks TrueType and OpenType fonts (`.ttf`, `.otf`) and keeps their bytes (`ImportedAsset::font`); `Engine/Assets/FontBaker.h` (stb_truetype) draws a font's characters onto an atlas at one pixel size for the game interface. |
| `AssetDatabase` | `Engine/Assets/AssetDatabase.h` | Finds a project's assets, creates `.meta` files, reports problems, imports assets into the `ResourceRegistry`, keeps each model's object hierarchy. |
| `ResourceRegistry` | `Engine/Assets/ResourceRegistry.h` | Turns GUIDs into renderer handles (meshes, materials, textures, sounds, fonts). |

The flow: source file → importer (CPU data) → asset database uploads it to the renderer → `ResourceRegistry` under the asset's GUID. Importers never touch the renderer or the registry, so a failed import changes nothing.

There is no processed-asset cache yet: the editor imports every asset from its source file when a project opens. The `Cache/` folder and loading processed assets in the runtime come with packaging (Phase 10). The standalone player can import project sources in memory with `--project`. Read-only mode requires prepared `.meta` files and existing sub-asset GUIDs.

## Example

From `Tests/Renderer/RendererGpuTests.cpp`:

```cpp
rm::ImporterRegistry importers;
rm::registerBuiltinImporters(importers);
rm::ResourceRegistry resources;
rm::AssetDatabase database;
database.refresh(project.path(), importers);
REQUIRE(database.assets().size() == 2);
CHECK(database.importAll(importers, *context.renderer, resources) == 1);

const rm::AssetRecord* crate = database.findByPath("Assets/Textures/crate.png");
CHECK(resources.findTexture(crate->id).isValid());
```

The editor does the same when it opens a project (`EditorApplication::openProject`) and calls `unload` when it closes it or opens another one.

## Meta files

A `.meta` file is versioned JSON (`rm.meta` version 1), written when the asset database first finds the source file:

```json
{
  "format": "rm.meta",
  "version": 1,
  "data": {
    "id": "f0798ea8da7d48f99148b22ddb95f638",
    "importer": "texture",
    "importerVersion": 1,
    "settings": {
      "srgb": true
    },
    "subAssets": {}
  }
}
```

| Field | Meaning |
|---|---|
| `id` | The asset's GUID. Created once and never regenerated. |
| `importer` | The importer that reads the file (`IAssetImporter::id()`). |
| `importerVersion` | The importer version the asset was last imported with. |
| `settings` | Import settings by name: `true`/`false` or a number. New files get every setting of the importer with its default. |
| `subAssets` | GUIDs of the parts of the file (a model's meshes, materials and textures) by a key the importer chooses, such as `mesh/Body` or `material/Red`. Empty for textures. |

Keep `.meta` files next to their assets and put them under version control: deleting one gives the asset a new GUID, which breaks every reference to it.

## The asset database

`AssetDatabase::refresh(projectRoot, importers)` scans `<projectRoot>/Assets` and all its subfolders:

- Every file whose extension an importer reads (case does not matter) becomes an asset (`AssetRecord`: GUID, project-relative path with `/`, type, meta, FNV-1a hash of the contents). Other files are ignored.
- A file without a `.meta` file gets a new GUID and a `.meta` file with the importer's default settings ("New asset ..." in the log).
- Files are visited in sorted path order, so when two assets clash, the first in that order is kept.

Problems are kept in `problems()` and logged as warnings in the **Assets** category:

| Problem | When | What happens |
|---|---|---|
| `InvalidMeta` | The `.meta` file is not valid `rm.meta` | The asset is left out; the file is not changed |
| `MissingSource` | A `.meta` file whose asset is gone | Reported only |
| `DuplicateId` | A `.meta` file with the GUID of another asset (a file copied with its `.meta`) | The asset is left out; delete its `.meta` file to give it a new GUID |
| `DuplicateContent` | The same contents as another asset | Both are kept |
| `WrongImporter` | The `.meta` file is for another importer, or from a newer importer version | The asset is left out |
| `MetaNotSaved` | A new `.meta` file could not be written | The asset is left out |
| `ImportFailed` | The file cannot be imported or uploaded | The asset stays in the list; nothing is registered, or, when it failed on a reimport, its previous import stays in use |

Settings the importer does not have, or with the wrong type, are warned about and ignored (the default is used).

`importAll(importers, renderer, resources)` imports every asset and registers what it produced; `unload(resources)` removes those registrations. A texture asset is registered under its own GUID. A model's meshes, materials and textures are registered under the GUIDs in its `.meta` file's `subAssets`: a part seen for the first time gets a new GUID, and the `.meta` file is saved with it, so references to a part survive reopening the project (if saving fails, a `MetaNotSaved` problem says so). An asset is registered completely or not at all: everything is uploaded first, and a part whose GUID is already registered (other than by the asset's own previous import) fails the import. Model materials use the `Lit/Standard` shader; a material whose texture file could not be read (`ImportedMaterial::missingTexture`) gets `builtin::kMissingTexture`. After an import the `.meta` file's `importerVersion` is set to the importer's version. `findModel(id)` returns a model's objects (`ModelDescription`: name, parent, position, rotation, scale and the GUIDs of its mesh and material; a nil material means the default one), which the Asset Browser turns into scene objects.

The renderer cannot free resources yet, so an unloaded project's meshes, materials and textures, and parts a reimport dropped, stay in GPU memory until the editor closes.

## Reimport and hot reload

`update(importers, renderer, resources)` brings the registry up to date with the files on disk and returns the GUIDs of the assets it imported, imported again or removed. Debug and Dev editors call it on project notifications or an explicit refresh. Release Editor polls every 0.5 s (`EditorApplication::onUpdate`). It is cheap when nothing changed: it lists the Assets folder with each file's write time and size and checks the stamps of every asset's dependencies, and returns at once if all are the same as last time. Otherwise it scans again (only files whose stamp changed are hashed again) and then:

- assets whose file is gone are unregistered ("Removed ..."), and their `.meta` files are reported as `MissingSource`;
- new assets are imported;
- an asset is imported again ("Imported again: ...") when its contents hash, its `.meta` file (settings, importer version), or one of its dependencies changed. An asset whose import failed is also retried when a file was added to the folder, since the file it lacked may have arrived.

A reimport keeps every GUID and handle: parts that still exist are updated behind their renderer handles (`Renderer::updateMesh`, `updateTexture`, `updateMaterial`), and a mesh's triangles in the registry are replaced, so scene objects and picking see the new version at once. New parts get GUIDs saved to the `.meta` file, parts the file no longer has are unregistered (objects using them show the stand-ins). If the reimport fails, the previous version stays registered and `ImportFailed` says so. Problems are logged only when they are new, so a broken file does not repeat its warning on every check.

**Dependencies** are the other files an import read or looked for (`ImportedAsset::dependencies`, absolute paths, including missing ones): an OBJ's MTL files and textures, a glTF's buffer and image files. `dependencies(id)` returns them project-relative (or absolute when outside the project) with whether each exists; the Asset Browser lists them. Importers must record every file they open other than the source, or changes to it will not be noticed. A dependency that is itself an asset (a texture next to the model) is also imported as its own asset.

### Development player reload

The shared project watcher requests a check between updates and rendering. In Debug and Dev, `ProjectWorld::reloadResources` reads the descriptor with the project serializer and applies a changed, known default render preset. The scene and script overrides still take precedence. Changing the startup scene takes effect on the next launch. Invalid descriptors and unrecognized changes keep the last preset.

`AssetDatabase::update` in Runtime metadata mode checks the source, sidecar and importer dependencies of resident assets only. It reuses the registered importer and existing renderer handles. Replacing a texture updates all materials drawing that handle. Shape and terrain libraries receive the new CPU data. Audio metadata and font bytes update in the registry. Already playing sounds and baked glyphs can still use the previous version. No metadata is authored by this path. A missing file, incompatible identity, changed model part set or failed import leaves the previous registration in place. Restore the files and save again to retry. Reopen the project for catalogue changes and newly referenced textures that are not resident.

Debug and Dev compare Windows file IDs and metadata change times as well as file size and modification time. A same-size atomic replacement with the old modification time is therefore visible even to the editor's hash cache. These checks query metadata without rereading the asset payload. Filesystems without usable file IDs or change times can still miss a same-stamp edit. Release retains the original stamp comparison.

Import and GPU work remain synchronous during a check. `Renderer::uploadBatch` retains the previous GPU objects while uploading one asset's textures, materials and meshes. On failure it restores replaced slots in reverse order, discards new slots and restores memory counters. The original registry entries are untouched until all uploads succeed. Successful commits release the old objects. The extra memory during the check is proportional to changed parts. This scope covers a single asset. It does not rewind a successful previous asset, the shader cache, source files or sidecars.

 The runtime checks use the existing project and importer formats. Unregistered JSON files are not interpreted as gameplay configuration.

For a GPU regression run the `[reload]` tests. The texture test reads actual preview pixels through valid, malformed, deleted and restored files, checks the original handle and sidecar, and confirms an unused texture stays unloaded.

## Missing resources

An object whose Mesh Renderer refers to something that is not registered is still drawn, with built-in stand-ins (`Engine/Assets/BuiltinResources.h`):

| Missing | Drawn with |
|---|---|
| The mesh | `builtin::kErrorMesh` (a 1 m cube) with `kErrorMaterial` |
| The material | Its mesh with `kErrorMaterial` (`Lit/Standard` with `kMissingTexture`, a magenta and black checker) |
| A model material's texture file | That material with `kMissingTexture` |

`drawnResources(meshRenderer, resources)` (`Engine/Scene/SceneRenderer.h`) makes this choice for the scene renderer, which warns once per object, and for picking in the editor, so stand-ins can be selected and fixed. An object with a nil mesh draws nothing; a nil material means the default material. The stand-ins are not offered in the inspector's lists.

## Asset Browser

The editor's **Asset Browser** panel (`Editor/Panels/AssetBrowserPanel`, World Building workspace, a tab beside the Console) shows the open project's assets: folders on the left ("All assets" or one folder's own files), tiles on the right, a warning line with every problem (hover it for the list), and below the tiles the selected asset's path, type, GUID, sound format, problems, the files it uses (missing ones in red) and, for models, their meshes, materials and textures. Assets that failed to import have a red outline.

- **Thumbnails**: an image tile shows the texture itself (`Renderer::previewTexture`, which shows sRGB textures' stored colours). A model tile shows a 128 × 128 render of the model (`ThumbnailCache`: each model gets its own renderer target from 2 up, one thumbnail is rendered per frame from `EditorApplication::onRender` with the Modern Low-Poly preset and no shadows, `thumbnailCamera` frames the model's registered meshes). A sound tile shows its encoding and length. Thumbnails are forgotten when a project opens or closes; a model that is imported again is rendered again (`ThumbnailCache::invalidate`), keeping its old image until then.
- **Drag and drop** (payloads in `Editor/Assets/AssetCatalog.h`, each one `Guid`): drag a model tile (`RM_MODEL`) into the Scene View to add it, or a mesh or material part (`RM_MESH`, `RM_MATERIAL`) onto the Mesh or Material field of a Mesh Renderer in the inspector. Textures and sounds cannot be dragged, because nothing takes them yet.
- **Adding a model** (`Editor/Scene/ModelObjects`): `createModelObjects` builds a root object named after the file with one object per model node below it (names, hierarchy and transforms from the model; a Mesh Renderer with the node's mesh and material, or the default material). The objects do not refer back to the model, so they keep working, and keep their GUIDs, if the model changes. `dropPoint` puts the root where the pointer looks: on the surface it hits, otherwise on the ground (Y = 0) when looking down at it, otherwise at the camera pivot. The objects are created by one `CreateObjectsCommand` ("Add <name>") and selected.
- **Choosing meshes and materials**: the Mesh Renderer drawer uses `PropertyEditor::drawChoice`, a list of `resourceChoices` (registered built-ins first, then every asset's parts named "box.obj: Lid", sorted) that also takes dropped parts. Each choice is validated and undone like any other property edit. A reference that is registered but comes from neither (for example a material created by code) shows as "Unlisted (…)", one that is not registered as "Missing (…)".

## Importers

An importer implements `IAssetImporter`: `id()` (stored in `.meta` files, never change it), `version()` (increment it when the same file and settings would import differently), `type()`, `extensions()` (lowercase with the dot), `settings()` (names and defaults) and `import(source, meta)`, which returns an `ImportedAsset` or an error naming the file and the reason. `importSetting(meta.settings, name, fallback)` reads a setting. Register it in `registerBuiltinImporters` (`Engine/Assets/ImporterRegistry.cpp`); adding a format never changes the database.

| Importer | Files | Settings |
|---|---|---|
| `texture` | `.png`, `.jpg`, `.jpeg` | `srgb` (default `true`): the image holds colours. Set it to `false` for data such as masks. |
| `material` | `.rmmat` | `water`, `display`, `wind`, `relief`, `glazing`, `window` and `particle` all default to `false`. Enable at most one effect in the material’s `.meta` settings. With none selected the renderer uses `Lit/Standard`. |
| `obj` | `.obj` | `scale` (default `1`): multiplies every position. |
| `gltf` | `.gltf`, `.glb` | `scale` (default `1`): multiplies every position and node translation. |
| `audio` | `.wav`, `.ogg` | None. |

Images are decoded to RGBA8 with the bottom row first (stb_image, whose implementation is compiled in `TextureImporter.cpp` only).

These material effects reuse the material's existing texture GUID. Set the colour space on the **texture's** `.meta` file.

- **Relief** (`"relief": true`, `Lit/Relief`) uses a packed RGBA texture with `"srgb": false`. Store OpenGL tangent-space normal X and Y in red and green, each remapped from −1…1 to 0…1. Blue stores linear reflectance tinted by the mesh's vertex colours. Alpha stores perceptual roughness. Use an RGBA PNG to preserve the roughness channel.
- **Glazing** (`"glazing": true`, `Lit/Glazing`) adds specular highlights to opaque windows. Use an ordinary base colour texture with the default `"srgb": true`. The surface remains opaque.
- **Particle** (`"particle": true`, `Lit/Particle`) adds tinted light to the scene. UVs spanning the unit square give a soft radial falloff. A constant (0.5, 0.5) keeps the shape of a spark mesh. Texture alpha and vertex alpha control strength. The surface fades within 0.48 metres of opaque geometry along the viewing direction.
- **Window** (`"window": true`, `Lit/Window`) makes a thin pane transparent, with stronger reflections at grazing angles. Use one sheet with `"doubleSided": true` in the material to see through it from either side. An optional sRGB colour texture tints the reflection. The renderer blends panes after opaque surfaces and sky, testing depth without writing it or casting shadows. It preserves scene alpha for post-processing. Separate overlapping panes into individual draws for back-to-front sorting by mesh centre. Intersecting triangles within a single mesh have no per-triangle sorting.

Model importers return keyed parts (`ImportedAsset`: textures, materials, meshes, and nodes that refer to them by index, parents first). `PartKeys` makes the keys: `kind/name`, or `kind#index` for unnamed parts, with `#index` added when a name repeats. Keys must stay the same when the same file is imported again, because they hold the parts' GUIDs. A mesh without normals gets flat ones (`withFlatNormals`).

- **OBJ**: one object per `o`/`g` group. A group with several materials becomes an object with a child per material ("Box (Red)"), each with its own mesh. Materials take the MTL diffuse colour (`Kd`) and texture (`map_Kd`, sRGB); a texture that cannot be read is left out with a warning. Other MTL properties are ignored.
- **glTF/GLB**: the default scene's node hierarchy with each node's translation, rotation and scale (matrices are split into those). A mesh with several primitives becomes a child object per primitive ("Wheel (2)"). Vertex positions, normals, the first texture coordinates (flipped to the engine's bottom-left origin) and vertex colours are read. Materials take the base colour factor and texture, and `doubleSided` turns off back-face culling. Primitives that are not triangles are left out with a warning; transparent materials are drawn opaque with a warning. Buffers and images may be embedded, in the GLB binary chunk or in separate files next to the model; the importer reads separate files itself (not through fastgltf) so it can record them as dependencies. A missing buffer fails the import; a missing image only leaves its texture out with a warning.
- **WAV/OGG**: the file is opened as the format its extension names (`.ogg` must be Vorbis; Opus is refused) and its first samples are decoded, so damaged and mislabelled files fail the import. Nothing is uploaded or played: the database keeps the format (`AudioInfo`: encoding, channels, sample rate, frame count, `durationSeconds()`), returned by `findAudio(id)` for the Asset Browser. Playback comes with the audio system (Phase 8).
- **TTF/OTF**: the file is read, its table directory is checked against the file's size and `stbtt_InitFont` must accept it and it must have at least one character from space to `~`. Nothing is uploaded: the bytes are registered with `ResourceRegistry::setFont` (`FontResource::data`, shared) and the game interface bakes an atlas per size when it needs one (see [UI](UI.md)).

## Troubleshooting

- **"... its .meta file has the same GUID as ..."**: a file was copied together with its `.meta` file. Delete the copy's `.meta` file; it gets a new GUID the next time the project opens.
- **"... its asset ... is missing"**: the file was moved or deleted outside the editor. Move it back, or delete the `.meta` file if the asset is no longer needed (references to it stop working).
- **"... not a readable PNG or JPEG image"**: the file is damaged or in another format with the wrong extension.
- **A `.meta` file cannot be read**: fix or delete it; the editor never overwrites a broken `.meta` file, because it holds the asset's GUID.
- **"... the file contains no triangles"** or **"... a face refers to a vertex that does not exist"**: the OBJ file is empty or damaged.
- **"... not a readable glTF file (...)"**: the JSON is invalid.
- **"... the buffer ... could not be read"**: a buffer file the glTF names is missing or not next to it. The model is imported as soon as the file appears.
- **A magenta checker cube or surface**: the object's mesh or material is not registered (its asset was deleted, failed its first import, or the part was renamed), or a model's texture file is missing. The console names the object; the Asset Browser shows missing files in red.
- **"... not a readable OGG Vorbis file"** or **"... has no readable sound"**: the sound is damaged, empty, or in another format than its extension says (for example an Opus `.ogg` or a renamed MP3).
- **A model part lost its references**: its key changed, for example because an object or material was renamed in the modelling tool. The renamed part gets a new GUID.

## Not yet available

- Playing sounds (Phase 8); other sound formats (MP3, FLAC, Opus).
- Skinning, animation, cameras, lights, morph targets and PBR properties other than the base colour in models.
- Texture and sound fields to drop textures and sounds on (no component has one yet); editing materials.
- Runtime discovery of entirely new assets after startup.
- Freeing the GPU memory of removed parts and unloaded projects.
- Adding new model nodes to objects already placed from that model (placed objects are not linked to it).
- Renaming and moving assets from the editor, editing import settings in the editor, the processed-asset cache (Phase 10).
