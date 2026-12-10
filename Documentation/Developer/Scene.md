# Scenes and GameObjects

This page explains the scene system as it exists after the first slice of Phase 4: scenes, objects, components, the hierarchy and world transforms. Nothing in a scene is drawn yet (slice 2), and scenes cannot be saved yet (slice 4). See `ROADMAP.md`.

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

## Troubleshooting

- **An assert says "Using an invalid GameObject"**: the object was destroyed, or the handle was never set. Look the object up again by GUID.
- **The world position is wrong after `setParent(parent, false)`**: with `false` the local values are kept, so the object moves with its new parent. Use the default to keep it in place.
- **Scale looks skewed after reparenting**: an object under a parent that is scaled differently along different axes and also rotated cannot be represented exactly; the shear is dropped.
