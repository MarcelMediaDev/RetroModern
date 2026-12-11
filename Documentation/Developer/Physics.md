# Physics (developer notes)

Phase 8.1.1 and 8.1.2. User guide: [User/Physics](../User/Physics/README.md).

## Pieces

- `Engine/Scene/PhysicsComponents.h`: `RigidBodyComponent` (`BodyMotion` Static / Moving / Scripted, mass, friction, bounciness) and `ColliderComponent` (`ColliderShape` Box / Sphere / Capsule / Mesh, size, radius, height, offset), registered in `SceneTypes.cpp` under the Physics category and saved like every other component (no `rm.scene` version change). `PhysicsBodyComponent` is runtime only (not registered, never saved): the Jolt body ID, the key the body was made from, and the poses used for writing back and interpolating.
- `Engine/Physics/PhysicsWorld`: the only code that includes Jolt (`Tools/check_includes.py` enforces it; `Jolt::Jolt` is linked privately into `rm_engine`). The header has no Jolt types. Jolt's allocator, factory and type registry are global, so the first `PhysicsWorld` sets them up and the last one tears them down.
- Two object layers: still (static bodies) and moving (moving and scripted bodies). Still bodies are never tested against each other.

## Stepping

`PhysicsWorld::step(scene, geometrySystem, library, terrains, resources, seconds)` runs once per fixed step (`Application::onFixedUpdate`, 60 Hz):

1. `scene.updateWorldTransforms()`, then for every object with a transform: what it collides as (below), its motion and its world placement. Inactive objects and objects scaled to zero on an axis have no body.
2. A body key hashes the solid (source and world scale) with the motion and the Rigid Body settings. A body whose key is unchanged is kept: static bodies are moved when their world matrix changes, scripted bodies get `MoveKinematic` every step (so they stop when their transform stops), and moving bodies are teleported, at rest, when their `TransformComponent` differs from the one the simulation last wrote. A changed key makes a new body.
3. Bodies whose objects are gone (destroyed, or a cleared or reloaded scene) are removed; solids no body uses are dropped from the cache; after 64 or more new bodies the broad phase is optimised.
4. `PhysicsSystem::Update`, then every moving body's pose is written into its transform (local to its parent, keeping its scale). A moving body's scale is taken from its body while its transform is the one last written: the scale read back from a turned matrix differs in the last bits, which would change the key and restart the body at rest every step.

`interpolate(scene, alpha)` writes moving bodies between their poses before and after the last step; the editor and runtime call it every frame with `Application::fixedStepAlpha()`.

## What collides as what

In this order:

- A `ColliderComponent` with shape Mesh: the `ResourceRegistry` meshes (`findMeshGeometry`) of the object's Mesh Renderer and those of the active objects under it, skipping objects with their own Rigid Body or Collider and everything under them. Each is placed by the product of local transforms down from the object (never world matrices, so a moving body's key does not drift). Still and scripted bodies get one `MeshShape` of all the triangles (winding swapped under mirrored placements); moving bodies get one `ConvexHullShape` of all the points, which Jolt reduces to at most 256 points. The key hashes each mesh GUID, its `MeshGeometry::revision` (new on every registration, so a reimport rebuilds the solid) and its placement. A Mesh collider with no loaded mesh is reported once. The material does not matter.
- Any other `ColliderComponent`: the box, sphere or capsule at the object's scale (spheres take the largest axis, capsules the largest across and the height axis; a capsule shorter than its two caps becomes a sphere), moved by `offset` times the scale.
- Terrain: a `HeightFieldShape` of the heightfield (Jolt pads the sample count itself). Terrain cannot be moving; it is made static with one warning.
- An editable shape (its library mesh), a shape (`generateShape`) or a path (`GeometrySystem::pathMesh`, which keeps the polygons of each built path; a path collides from the step after it is first drawn): a `MeshShape` of its triangles (`triangulateFace`), or for a moving body a `ConvexHullShape` of its corners (except a moving Sphere shape with equal sides, which collides as a true sphere so it rolls instead of tipping from face to face). The unscaled solid is cached by the same content keys the geometry system uses, so identical shapes share one solid; other scales wrap it in a `ScaledShape`.
- Anything else does not collide; an object with a Rigid Body but nothing to collide as is reported once.

## Triggers, events and queries (8.1.2)

- A `ColliderComponent` with `isTrigger` becomes a Jolt sensor. Its motion is forced to Scripted, whatever its Rigid Body says, because a static sensor loses a body's contact whenever the body falls asleep (false exits for a crate resting in the zone) and a kinematic one never sleeps. Triggers are in the moving layer; they see dynamic bodies only (kinematic and static ones need `CollideKinematicVsNonDynamic`, which would also make a trigger report the ground under it).
- `ContactCollector` is the `JPH::ContactListener`: Jolt calls it from worker threads, so it only records raw added/removed contacts under a mutex. After `Update`, `State::collectEvents` (one thread) turns them into `PhysicsEvent`s in `State::events`, which `PhysicsWorld::events()` returns until the next step.
- Jolt reports one contact per pair of sub shapes, so `State::contacts` counts them per body pair and an event is made when a pair's count goes from 0 to 1 and from 1 to 0. A body that falls asleep makes Jolt report its contacts as removed: such a pair is kept as `asleep` with no event, goes back to touching silently when the body wakes and touches again, and gets its exit when the bodies are awake and no longer touch. Contacts of bodies removed this step are dropped without events (`State::gone`); events only name objects that still have bodies. Trigger events log at info level in the `Physics` category.
- `bodies` maps Jolt body IDs to the owning object's GUID; events and ray hits use it.
- `raycast` and `sphereCast` use `NarrowPhaseQuery` with `RayFilter`, which skips sensors and the `ignore` object. They see the bodies as the last step left them (nothing before the first step). `RayHit::normal` is the surface normal for rays and the opposite of the penetration axis for sphere casts.

## Where it runs

- Editor: `PlayMode` makes a `PhysicsWorld` with the play copy and discards it on Stop; `fixedUpdate` and `interpolate` do nothing while paused. Nothing is simulated while editing.
- Runtime: `RuntimeApplication` owns one for its scene.
- The Scene View outlines the colliders of selected objects (`ViewportPanel`, overlay lines). The Rigid Body drawer shows Mass only for moving bodies; the Collider drawer shows only the sizes the shape uses and has **Fit to Object** (the box around `drawnGeometry`), one undo step. A Mesh collider shows only its shape, no Fit button and no outline.

## Limitations

- Resting bodies sink up to 2 cm into what they rest on (Jolt's default penetration slop).
- Moving a static body does not wake moving bodies resting on it; use Scripted for things that move.
- No character controller yet (8.1.3). Rays and contacts are not drawn: nothing casts rays yet, and a ray lasts one step; draw them when the first caller (interaction, 8.4) exists. Trigger volumes are drawn.
- Triggers do not see static or scripted bodies.
- Tested by `Tests/Unit/Physics/PhysicsWorldTests.cpp` (a box landing on a shape and on terrain, a ball rolling down a slope, a box falling through the gap in a still Mesh collider's model, a trigger's enter and exit, one collision enter for a body that settles and sleeps, rays and sphere casts); the editor side has not been tried by hand.
