# Scenes and GameObjects

This page explains the scene system as it exists at the end of Phase 4: scenes, objects, components, the hierarchy, folders, world transforms, drawing one or several scenes, component metadata, scene files and prefabs. See `ROADMAP.md`.

## Overview

A **scene** (`rm::Scene`, `Engine/Scene/Scene.h`) is a collection of **objects**. An object is an empty container; everything it is or does comes from the **components** attached to it, which are plain structs of data (a position, a light colour, a mesh to draw). A **GameObject** (`rm::GameObject`, `Engine/Scene/GameObject.h`) is a small handle you use to work with one object: add and read components, rename it, or move it in the hierarchy.

Under the hood the scene stores objects and components in an [EnTT](https://github.com/skypjack/entt) registry. Gameplay and editor code should use `GameObject` and `Scene`; only engine systems that loop over many components use `Scene::registry()` directly.

## Example

```cpp
#include "Engine/Scene/GameObject.h"

rm::Scene scene;
rm::GameObject parent = scene.createGameObject("Parent");
rm::GameObject child = scene.createGameObject("Child");
parent.getTransform().position = {1.0f, 0.0f, 0.0f};
child.getTransform().position = {0.0f, 0.0f, -1.0f};
child.setParent(parent);
```

## What every object has

| Component | Contents |
|---|---|
| `IdComponent` | The object's GUID, a 128-bit identifier that never changes and is unique in the scene. |
| `MetadataComponent` | `name` and `active`. Inactive objects, and everything below them, are skipped by scene systems. `isActiveInHierarchy()` tells whether the object and all its parents are active. |
| `TransformComponent` | `position`, `rotation` (a quaternion) and `scale`, relative to the parent. `localMatrix()` combines them; `setLocalMatrix()` splits a matrix without shear back into them, keeping negative scale axes where it can. Folders do not have one. |
| `HierarchyComponent` | The parent's GUID and the ordered list of children. The scene manages it; change it with `setParent()`. |
| `WorldTransformComponent` | Runtime only: the world matrix as of the last `Scene::updateWorldTransforms()`. |

`IdComponent`, `MetadataComponent`, `HierarchyComponent`, the `FolderComponent` tag of folders and the `PrefabInstanceComponent` of prefab instances cannot be added or removed by hand.

## Components

Any struct can be a component:

```cpp
struct Health
{
    int points = 100;
};

object.addComponent<Health>(Health{.points = 42});
object.getComponent<Health>().points = 7;
if (Health* health = object.tryGetComponent<Health>()) { /* ... */ }
object.removeComponent<Health>();
```

Adding a component the object already has, or getting one it does not have, is a programming error and asserts in Debug and Dev builds; use `hasComponent<T>()` or `tryGetComponent<T>()` when unsure.

## Identity and lookup

`scene.findByGuid(id)` returns the object with that GUID, or an invalid `GameObject` (check `isValid()`). A `GameObject` is only a handle: when its object is destroyed it becomes invalid. Store GUIDs, not `GameObject`s, when you need to find an object again later.

`createGameObjectWithId(id, name)` creates an object with a GUID you choose (used when loading). It fails with an error if the GUID is nil or already used.

## Hierarchy

Objects can have a parent. A child moves, turns and scales with its parent.

- `setParent(newParent)` makes the object the last child of `newParent`; pass an invalid `GameObject` (`{}`) to make it a root object again. By default the object stays where it is in the world: its local transform is recalculated. Pass `false` as the second argument to keep the local values instead.
- `setParent` refuses (returns `false` and changes nothing) when the new parent is in another scene, is the object itself, or is one of its own children.
- `parent()` and `children()` return the neighbours in order; `scene.rootObjects()` lists the root objects in order.
- `siblingIndex()` is the object's position among its parent's children (or the root objects); `setSiblingIndex(index)` moves it there, and an index past the end makes it the last.
- `destroy()` removes the object and everything below it.

## Folders

A **folder** groups objects, for example all the lights of a level, without moving them. Create one with `scene.createFolder("Lights")` (or `createFolderWithId(id, name)` when loading); `isFolder()` tells folders from other objects.

```cpp
rm::GameObject lights = scene.createFolder("Lights");
rm::GameObject lamp = scene.createGameObject("Lamp");
lamp.setParent(lights);
```

- A folder has a GUID, a name, an active flag and children, but **no transform and no other components**: `getTransform()` and `addComponent()` assert on a folder. Objects inside a folder are placed exactly as if they were root objects.
- A folder sits at the root or inside another folder. `setParent` refuses to move a folder under an object that is not a folder; any object can be moved into a folder.
- Switching a folder off hides everything in it, and destroying it destroys its contents, like any other parent.

## World transforms

`worldMatrix()` calculates an object's world matrix from its transform and its parents' transforms whenever you call it. Systems that need every object's world matrix call `scene.updateWorldTransforms()` once per frame, which stores it in each object's `WorldTransformComponent`, parents before children. Every object is recalculated each time, because components are edited through plain references and the scene cannot know which ones changed.

## Drawing a scene

Three components make objects show up or change how the scene looks (`Engine/Scene/RenderComponents.h`):

| Component | Contents |
|---|---|
| `MeshRendererComponent` | `mesh` and `material`: GUIDs of resources registered in a `ResourceRegistry`. |
| `CameraComponent` | `verticalFov` (radians), `nearPlane`, `farPlane` (metres) and `primary`. The camera looks along the object's −Z axis; the object's scale is ignored. |
| `LightComponent` | `type` (directional, point, spot), linear `color`, `intensity`, `range`, the spot cone angles and `castsShadows`. The light sits at the object's position and shines along its −Z axis. |

Meshes and materials are referred to by GUID so that saved scenes keep working when the program restarts. A `ResourceRegistry` (`Engine/Assets/ResourceRegistry.h`) turns those GUIDs into the renderer's handles. `registerBuiltinResources(renderer, resources)` adds the built-in meshes and material under fixed GUIDs (`Engine/Assets/BuiltinResources.h`):

| GUID | Resource |
|---|---|
| `builtin::kCubeMesh` | 1 m cube |
| `builtin::kPlaneMesh` | 10 m square on Y = 0 with one vertex per metre |
| `builtin::kSphereMesh` | sphere with a 0.5 m radius |
| `builtin::kCylinderMesh` | cylinder with a 0.5 m radius, 1 m tall |
| `builtin::kDefaultMaterial` | white `Lit/Standard` material |

Until the asset pipeline (Phase 6), anything else is created with the renderer and added with `resources.addMesh(id, handle, data)` (with the `MeshData` the handle was made from) or `resources.addMaterial(id, handle)`, using a GUID that stays the same every run. The registry keeps a copy of each mesh's positions, indices and bounding box (`findMeshGeometry(id)`), which the editor uses to pick objects with the mouse. Code from `Engine/Application/ShowcaseScene.cpp`:

```cpp
const MeshData floorData = primitives::plane(kFloorSize, static_cast<uint32_t>(kFloorSize));
const Result<MeshHandle> floor = renderer.createMesh(floorData);
if (!floor)
{
    return std::unexpected(floor.error());
}
if (Result<void> added = resources.addMesh(kFloorMesh, *floor, floorData); !added)
```

The scene's **environment** (`scene.environment()`, `SceneEnvironment`) holds the sky (on by default) and the fog (off by default), both optional.

Each frame, `SceneRenderer::buildFrame(scene, resources, frame)` updates the world transforms and fills the frame. From the showcase GPU test:

```cpp
rm::SceneRenderer sceneRenderer;
rm::FrameView frame{.width = 320, .height = 240, .settings = rm::modernLowPolyPreset()};
CHECK(sceneRenderer.buildFrame(scene, resources, frame));
```

- Every active object (see `isActiveInHierarchy()`) with a mesh renderer becomes a draw at its world transform. An object whose mesh or material is not registered is skipped, and a warning is logged once for it.
- Every active light becomes a frame light.
- The first active camera with `primary` set, in hierarchy order, becomes the frame's camera. Without one, `buildFrame` returns `false` and leaves `frame.camera` as it was, so the caller can supply its own camera.
- The sky and fog come from the environment (`frame.sky`, `frame.settings.fog`). Set the rest of `frame.settings` (for example a preset) before calling `buildFrame`, and the grid after it if you want one.

The draw and light lists stay inside the `SceneRenderer` until its next `buildFrame`, so keep it alive while the frame is rendered.

### Several scenes

Several scenes can be shown together, for example a level and a separately saved set of props or lighting. Each is its own `Scene` (loaded with `loadScene`); pass them all to `buildFrame`:

```cpp
rm::Scene* const scenes[] = {&level, &props};
sceneRenderer.buildFrame(scenes, resources, frame);
```

- The draws and lights of every scene are combined, in the order of the list.
- The camera is the first active primary camera, looking through the scenes in order.
- The sky and fog come from the **first** scene only; the environments of the others are ignored.
- Scenes never refer to each other: an object cannot be parented to an object in another scene, and the same GUID may be used in two scenes.

The editor and runtime currently show `ShowcaseScene` (`Engine/Application/ShowcaseScene.h`), a sample scene built this way and animated through `GameObject`s each frame. In the runtime, **Space** switches the scene's sky off and on and **F** its fog.

## Component metadata

The **component registry** (`rm::ComponentRegistry`, `Engine/Scene/ComponentRegistry.h`) describes every component once: its name in files, display name, description, category, documentation link and properties. Each property has a name, display name, tooltip, type (bool, int, float, vec3, colour, quaternion, string, GUID or enum), optional minimum and maximum, enum option names, a default value taken from a default-constructed component, and whether it is saved. Scene files (slice 4) and the inspector (Phase 5) both read this description, so a component's property list is never written twice.

`registerSceneTypes(registry)` registers the built-in components (`Metadata`, `Transform`, `MeshRenderer`, `Camera`, `Light`) and two settings types used by the scene environment (`Sky`, `Fog`). `IdComponent` and `HierarchyComponent` are not registered: they are the scene's structure, not editable data. `WorldTransformComponent` is not registered because it is never saved.

A new component is registered with a builder that points at its members:

```cpp
registry
    .addComponent<CameraComponent>({.name = "Camera",
                                    .displayName = "Camera",
                                    .description = "A view into the scene along the object's -Z axis.",
                                    .category = "Rendering",
                                    .docLink = std::string(kRenderDocs)})
    .property("verticalFov", "Field of View", &CameraComponent::verticalFov,
              {.tooltip = "Vertical, in radians.", .minimum = 0.01f, .maximum = glm::pi<float>() - 0.01f})
    .property("primary", "Primary", &CameraComponent::primary,
              {.tooltip = "The scene is shown through the first active primary camera."})
    .validate([](const CameraComponent& camera) -> Result<void> { /* near < far */ });
```

Enum members use `enumProperty(name, displayName, member, {{"Point", value}, ...})`; colours pass `.color = true`.

With the metadata, code can work with components without knowing their C++ type. From the tests:

```cpp
const rm::ComponentInfo& light = *registry.findComponent("Light");
light.add(object);
const rm::PropertyInfo& intensity = *light.type.findProperty("intensity");
intensity.set(light.get(object), rm::PropertyValue(4.5f));
```

`TypeInfo::check(component)` reports the first problem as an error: a value outside its limits, a number that is not finite, an enum value without a name, or a broken rule from `validate` (for example a camera whose far plane is not beyond its near plane).

## Saving and loading scenes

Scenes are saved as `.rmscene` files (`Engine/Serialization/SceneSerializer.h`) with the JSON header `{"format": "rm.scene", "version": 5, "data": ...}`. Versions 1 through 4 still load. Version 5 adds the optional string `data.environment.renderPreset`. Omitting it inherits the host look. Unknown names are preserved with a warning and use the host look. The serializer reads the component registry, so every registered component and every property marked as saved is written without extra code.

```cpp
#include "Engine/Serialization/SceneSerializer.h"

rm::ComponentRegistry types;
rm::registerSceneTypes(types);

if (rm::Result<void> saved = rm::saveScene("Scenes/Level.rmscene", scene, types); !saved)
{
    RM_LOG_ERROR("Game", "{}", saved.error().message);
}
if (rm::Result<void> loaded = rm::loadScene("Scenes/Level.rmscene", types, scene); !loaded)
{
    RM_LOG_ERROR("Game", "{}", loaded.error().message);
}
```

`serializeScene(scene, types)` and `deserializeScene(text, sourceName, types, scene)` do the same with a string.

What is in the file (see `Tests/Data/Serialization/rm.scene/v2.json` for a complete example with folders):

- `data.environment`: `sky` and `fog` with all their settings, or `null` when switched off.
- `data.objects`: every object in hierarchy order (parents before children, children in order), each with its `id`, its `parent` GUID (or `null` for root objects), `"folder": true` for folders (which only have `Metadata`) and `components`, keyed by registered name, with one field per saved property. Vectors are `[x, y, z]`, rotations `[x, y, z, w]`, enums their names (`"Spot"`) and GUIDs 32 hex digits.
- Not saved: `WorldTransformComponent` (recalculated), components that are not registered, and renderer handles.

The output is the same for the same scene every time, with floats written as the shortest text that reads back to the same value, so scene files diff cleanly in version control.

Loading:

- **Replaces** the scene's contents. Every `GameObject` handle into the scene becomes invalid; look objects up again by GUID.
- Checks the whole file first. A malformed file, an unsupported version, a duplicate or missing GUID, a parent listed after its child, a wrong value type or a value that fails the component's validation returns an error naming the file and the JSON location (for example `Level.rmscene: /data/objects/2/components/Camera: Camera.farPlane must be larger than nearPlane`) and leaves the scene unchanged.
- Keeps components it does not know (from a newer build or a component that was removed) in `UnknownComponentsComponent` and writes them back when saving, with a warning. Unknown fields of known components are ignored with a warning.
- Fills missing properties with their defaults, so files written before a property existed still load.

`saveScene` writes to `<file>.tmp` first and then replaces the file, so a crash while saving never leaves half a scene behind. It creates missing folders.

In the runtime, **F5** saves the current scene to `Scenes/Showcase.rmscene` next to the executable and **F9** loads it back.

### Copying objects

`serializeObjects(scene, roots, types)` writes some objects with all their descendants as `rm.scene` text without an environment; `roots` are GUIDs of objects none of which is inside another. `deserializeObjects(text, sourceName, types, scene)` adds them to a scene **without** replacing its contents and returns the roots' GUIDs. Each object keeps its GUID and each root its parent's GUID, so the roots are appended to the same parent's children (or the root objects) again. It fails, leaving the scene unchanged, when a root's parent is not in the scene or one of the GUIDs is already used there, as well as for every error loading a scene reports. The editor keeps deleted and created objects this way for undo (see [Editor.md](Editor.md#undo-and-redo)).

## Prefabs

A **prefab** is a reusable group of objects, for example a street lamp made of a post and a light, that can be placed many times. Every placed copy is an **instance**. When the prefab changes, instances pick up the change the next time their scene is loaded, except for the properties that were changed on the instance itself (its **overrides**).

Until the asset database (Phase 6), the application loads prefabs itself and gives each one a GUID that stays the same every run:

```cpp
#include "Engine/Scene/PrefabLibrary.h"

auto content = std::make_unique<rm::Scene>();
if (rm::Result<void> loaded = rm::loadPrefab("Prefabs/StreetLamp.rmprefab", types, *content); !loaded) { /* ... */ }
rm::PrefabLibrary prefabs;
prefabs.add(kStreetLampPrefab, std::move(content)); // kStreetLampPrefab: a fixed rm::Guid

rm::Result<rm::GameObject> lamp = rm::instantiatePrefab(prefabs, kStreetLampPrefab, types, scene);
lamp->getTransform().position = {5.0f, 0.0f, -2.0f}; // an override
```

- A prefab's content is a scene with **exactly one root object** (it may be a folder); its environment is ignored. `PrefabLibrary::add` refuses anything else, and prefabs inside prefabs.
- `instantiatePrefab(prefabs, id, types, scene, parent)` copies every object of the prefab with new GUIDs, in the same order, as the last child of `parent` (or as a root object). Each copy has a `PrefabInstanceComponent` with the prefab's GUID and the GUID of the object it copies. Instances are independent: changing one changes nothing else.
- Prefab files (`.rmprefab`) have the header `{"format": "rm.prefab", "version": 2, ...}` and list the objects like a scene file, without an environment (`savePrefab`, `loadPrefab`, `serializePrefab`, `deserializePrefab`). Example: `Tests/Data/Serialization/rm.prefab/v1.json`.

To save and load scenes with instances, pass the library: `saveScene(path, scene, types, &prefabs)` and `loadScene(path, types, scene, &prefabs)`. In the scene file each object of an instance has `"prefab": {"id": ..., "source": ...}` and only the properties that differ from the prefab's object; a component that is the same is left out entirely. Loading copies the prefab's object again and applies the stored differences. Example: `Tests/Data/Serialization/rm.scene/v3.json`.

Not supported yet (interim prefabs, until Phase 6):

- Adding or removing components on an instance. A component removed from an instance comes back when the scene is loaded; a file that adds a component to an instance does not load.
- Changing the objects of an instance or of a prefab: an object destroyed in an instance is simply not saved, and objects added to a prefab later do not appear in existing instances. Property changes in the prefab do reach every instance.
- Prefabs inside prefabs.

## Troubleshooting

- **An object is not drawn**: check the log for "is not drawn: its mesh/material is not registered", check that it and all its parents are active, and that it has a `MeshRendererComponent`.
- **The view does not come from my camera**: only the first active camera with `primary` set is used; check the order of objects and the `primary` flag on the others.

- **An assert says "Using an invalid GameObject"**: the object was destroyed, the scene was loaded (which replaces every object), or the handle was never set. Look the object up again by GUID.
- **A scene file does not load**: the error names the file and the JSON location of the first problem; the scene is left as it was.
- **"prefab ... is not loaded"**: the scene has prefab instances; add the prefab to a `PrefabLibrary` and pass it to `loadScene`.
- **A warning says an object "is saved with all its properties"**: the scene was saved without the instance's prefab in the library; pass the library to `saveScene` so only the overrides are stored.
- **The world position is wrong after `setParent(parent, false)`**: with `false` the local values are kept, so the object moves with its new parent. Use the default to keep it in place.
- **Scale looks skewed after reparenting**: an object under a parent that is scaled differently along different axes and also rotated cannot be represented exactly; the shear is dropped.
