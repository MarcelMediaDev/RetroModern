# Assets

This page explains how a project's asset files (images, and in later Phase 6 slices models and sounds) become resources the renderer can use, for contributors. It describes what exists so far: the importer registry, `.meta` sidecar files, the asset database and the PNG/JPEG texture importer.

## Overview

An **asset** is a source file in a project's `Assets` folder that an importer can read, such as `Assets/Textures/crate.png`. Every asset has a **GUID** (a 128-bit identifier) that scenes and other assets use to refer to it, so references do not depend on the file's name or folder. The GUID is stored in a **sidecar file** next to the asset, named after it with `.meta` appended (`crate.png.meta`).

| Part | File | Job |
|---|---|---|
| `AssetMeta` | `Engine/Assets/AssetMeta.h` | The contents of a `.meta` file: GUID, importer, importer version, import settings, GUIDs of the asset's parts. |
| `rm.meta` serializer | `Engine/Serialization/AssetMetaSerializer.h` | Reading and writing `.meta` files. |
| `IAssetImporter` | `Engine/Assets/AssetImporter.h` | The interface every importer implements. |
| `ImporterRegistry` | `Engine/Assets/ImporterRegistry.h` | The importers, looked up by file extension or id; `registerBuiltinImporters` adds the engine's. |
| `TextureImporter` | `Engine/Assets/TextureImporter.h` | PNG and JPEG images as RGBA8 textures (stb_image). |
| `AssetDatabase` | `Engine/Assets/AssetDatabase.h` | Finds a project's assets, creates `.meta` files, reports problems, imports assets into the `ResourceRegistry`. |
| `ResourceRegistry` | `Engine/Assets/ResourceRegistry.h` | Turns GUIDs into renderer handles (meshes, materials, textures). |

The flow: source file → importer (CPU data) → asset database uploads it to the renderer → `ResourceRegistry` under the asset's GUID. Importers never touch the renderer or the registry, so a failed import changes nothing.

There is no processed-asset cache yet: the editor imports every asset from its source file when a project opens. The `Cache/` folder and loading processed assets in the runtime come with packaging (Phase 10). The runtime does not load project assets yet.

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
| `subAssets` | GUIDs of assets made from parts of the file (a model's meshes and materials, from slice 2), by a key the importer chooses. Empty for textures. |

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
| `ImportFailed` | The file cannot be imported or uploaded | The asset stays in the list, but nothing is registered |

Settings the importer does not have, or with the wrong type, are warned about and ignored (the default is used).

`importAll(importers, renderer, resources)` imports every asset and registers the result under the asset's GUID; `unload(resources)` removes those registrations. The renderer cannot free resources yet, so an unloaded project's textures stay in GPU memory until the editor closes.

## Importers

An importer implements `IAssetImporter`: `id()` (stored in `.meta` files, never change it), `version()` (increment it when the same file and settings would import differently), `type()`, `extensions()` (lowercase with the dot), `settings()` (names and defaults) and `import(source, meta)`, which returns an `ImportedAsset` or an error naming the file and the reason. `importSetting(meta.settings, name, fallback)` reads a setting. Register it in `registerBuiltinImporters` (`Engine/Assets/ImporterRegistry.cpp`); adding a format never changes the database.

| Importer | Files | Settings |
|---|---|---|
| `texture` | `.png`, `.jpg`, `.jpeg` | `srgb` (default `true`): the image holds colours. Set it to `false` for data such as masks. |

Images are decoded to RGBA8 with the bottom row first (stb_image, whose implementation is compiled in `TextureImporter.cpp` only).

## Troubleshooting

- **"... its .meta file has the same GUID as ..."**: a file was copied together with its `.meta` file. Delete the copy's `.meta` file; it gets a new GUID the next time the project opens.
- **"... its asset ... is missing"**: the file was moved or deleted outside the editor. Move it back, or delete the `.meta` file if the asset is no longer needed (references to it stop working).
- **"... not a readable PNG or JPEG image"**: the file is damaged or in another format with the wrong extension.
- **A `.meta` file cannot be read**: fix or delete it; the editor never overwrites a broken `.meta` file, because it holds the asset's GUID.

## Not yet available

- Models (OBJ, glTF) and sounds (WAV, OGG) — Phase 6 slices 2 and 3.
- The Asset Browser and choosing assets in the inspector — slice 4.
- Reimporting when a file or its settings change, dependencies between assets, fallbacks for missing assets, hot reload — slice 5.
- Renaming and moving assets from the editor, editing import settings in the editor, the processed-asset cache (Phase 10).
