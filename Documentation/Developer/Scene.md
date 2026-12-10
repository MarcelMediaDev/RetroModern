# Scenes and GameObjects

This page explains the scene system as it exists after the third slice of Phase 4: scenes, objects, components, the hierarchy, world transforms, drawing a scene and component metadata. Scenes cannot be saved yet (slice 4). See `ROADMAP.md`.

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
| `TransformComponent` | `position`, `rotation` (a quaternion) and `scale`, relative to the parent. |
| `HierarchyComponent` | The parent's GUID and the ordered list of children. The scene manages it; change it with `setParent()`. |
| `WorldTransformComponent` | Runtime only: the world matrix as of the last `Scene::updateWorldTransforms()`. |

`IdComponent`, `MetadataComponent` and `HierarchyComponent` cannot be added or removed by hand.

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
- `destroy()` removes the object and everything below it.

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

Until the asset pipeline (Phase 6), anything else is created with the renderer and added with `resources.addMesh(id, handle)` or `resources.addMaterial(id, handle)`, using a GUID that stays the same every run.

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

## Troubleshooting

- **An object is not drawn**: check the log for "is not drawn: its mesh/material is not registered", check that it and all its parents are active, and that it has a `MeshRendererComponent`.
- **The view does not come from my camera**: only the first active camera with `primary` set is used; check the order of objects and the `primary` flag on the others.

- **An assert says "Using an invalid GameObject"**: the object was destroyed, or the handle was never set. Look the object up again by GUID.
- **The world position is wrong after `setParent(parent, false)`**: with `false` the local values are kept, so the object moves with its new parent. Use the default to keep it in place.
- **Scale looks skewed after reparenting**: an object under a parent that is scaled differently along different axes and also rotated cannot be represented exactly; the shear is dropped.
