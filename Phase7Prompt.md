# RetroModern — Phase 7 Plan Revision: Accessible World Building & Geometry Tools

We are revising the planned scope and direction of Phase 7.

**Do not begin implementation. Your task is to reassess the original Phase 7 plan, investigate the existing engine architecture, and produce a revised, detailed Phase 7 development plan.**

This is an important change in direction. Read the entire prompt before proceeding.

---

# 1. The vision

RetroModern is intended to be a custom game engine that makes creating games and environments approachable.

I want someone with little or no prior knowledge of:
- Game development.
- Game engines.
- 3D modelling.
- Mesh topology.
- Technical level design.

...to be able to open RetroModern and start creating an environment without feeling overwhelmed.

The engine should guide people towards creating things rather than requiring them to understand complicated technical concepts first.

**Ease of use must be a first-class design requirement, not an afterthought.**

The objective of Phase 7 is to build an accessible World Building system that allows users to create, shape and construct game environments using intuitive tools.

We are deliberately prioritising game-engine world-building workflows over recreating Blender inside RetroModern.

Traditional mesh editing capabilities may be required internally, but they should not dictate the user experience.

The user should think:

"I want to make a ramp."

Not:

"I need to create a mesh, manipulate its vertices, adjust topology and calculate its normals."

The engine should handle the technical complexity wherever possible.

---

# 2. New Phase 7 direction

Rename Phase 7 from:

Terrain System

To:

**World Building & Geometry Tools**

Terrain remains part of Phase 7, but it is no longer the primary focus or the starting point.

The revised phase should establish a foundation for creating complete environments through a combination of:

1. Procedural geometry.
2. Accessible primitive creation.
3. Intuitive geometry shaping.
4. Environmental construction tools.
5. Heightmap terrain creation and sculpting.
6. Materials and surface workflows.

These systems should feel like parts of one coherent World Building experience.

---

# 3. Core feature requirements

## A. Accessible primitive creation

Users should be able to create useful geometry without needing to model it themselves.

Start with a useful library of configurable shapes:

- Cube.
- Plane.
- Sphere.
- Cylinder.
- Wedge.
- Ramp.
- Curved ramp.
- Stairs.
- Steps.
- Wall.
- Platform.
- Pillar.
- Arch, if practical.
- Custom extruded shapes, if practical.

These should be available through an intuitive creation interface.

For example, creating a ramp should not require creating a cube and manually modifying its geometry.

A user should select Ramp, place it in the scene, and adjust intuitive properties:

- Width.
- Length.
- Height.
- Slope.
- Subdivisions.

Where practical, users should be able to manipulate important dimensions directly using viewport handles rather than relying entirely on Inspector values.

The procedural shapes should remain editable through their parameters until the user explicitly chooses to convert them into editable geometry.

Investigate the best architecture for this.

## B. Intuitive geometry shaping

This is an important part of the new direction.

I want users to be able to take existing geometry and reshape it without having to understand traditional 3D modelling terminology.

Consider tools such as:

- Push and pull.
- Raise and lower.
- Smooth.
- Flatten.
- Inflate.
- Extrude.
- Cut.
- Subdivide.
- Resize and reshape.
- Surface adjustment.

Think about the experience of shaping an environment rather than the experience of editing a mesh.

For example:

A user creates a large platform, selects a shaping tool, clicks and drags over the surface, and raises part of it to create a hill.

Or they create a ramp and adjust its shape using simple viewport controls.

The underlying system may need editable mesh topology, but expose this through intuitive tools and contextual controls.

Do not assume every object needs to be converted into a fully editable mesh immediately.

Investigate which operations should work on procedural geometry, which require conversion, and how this transition should work without losing the original object.

## C. World-building tools

I want users to be able to construct environments quickly.

Investigate and plan tools for:

- Grid snapping.
- Surface snapping.
- Object alignment.
- Duplicate and repeat.
- Rotation and placement controls.
- Modular construction.
- Placement previews.
- Surface placement.
- Object distribution.
- Simple road and path construction.
- Walls, fences and boundaries.

These should integrate with the existing Scene View, hierarchy, gizmos, selection and undo/redo systems.

The objective is to make constructing an environment feel intuitive and efficient.

## D. Terrain creation and sculpting

Terrain is still important, but should follow the geometry foundation.

The terrain system should eventually support:

- Creating terrain from scratch.
- Heightmap import and export.
- Raise and lower brushes.
- Smooth brushes.
- Flatten brushes.
- Terrain material painting.
- Multiple surface layers.
- Brush size and strength controls.
- Terrain collision.
- Large terrain sections.
- Terrain persistence and serialization.

The user experience should be approachable.

For example, a user should be able to select Terrain, create a landscape, choose Raise, and simply paint hills into the landscape.

They should not need to understand heightmap resolution, vertex spacing or terrain chunking to get started.

Advanced settings can exist, but should be progressively disclosed.

---

# 4. The most important requirement: User experience

This section is mandatory and should influence every architectural decision.

We are not building a professional modelling application.

We are building a game engine that should be approachable to someone who has never used a game engine before.

Consider the following principles:

### Progressive complexity

Show simple controls first.

Advanced geometry settings should be available when needed, but should not overwhelm beginners.

### Contextual controls

When someone selects a ramp, show ramp-related controls.

When someone selects terrain, show terrain-related tools.

When someone selects a sculpting tool, show its brush settings.

Avoid presenting users with dozens of unrelated options.

### Visual interaction

Where practical, allow users to perform operations directly in the viewport.

Use handles, brush previews, placement previews and clear visual feedback.

### Sensible defaults

New objects should have useful default dimensions, materials and settings.

Users should be able to create something useful immediately without configuring everything.

### Discoverability

Tools should have understandable names, icons, tooltips and short explanations.

Avoid exposing internal engine terminology unless necessary.

### Undo and redo

Every meaningful editing operation must integrate with the existing command history.

Users must feel safe experimenting.

### Beginner onboarding

Consider contextual guidance and small hints.

For example:

"Drag across the surface to raise the ground."

Do not make users read technical documentation just to understand basic tools.

### Consistent interaction

Tools should behave predictably across different object types.

Do not introduce a completely different interaction model for every subsystem unless there is a compelling reason.

---

# 5. Architecture requirements

Before producing the revised plan, inspect the existing implementation.

Pay particular attention to:

- Engine/Renderer.
- Engine/Scene.
- Engine/Assets.
- Engine/Serialization.
- Editor/Scene.
- Editor/Panels.
- Editor/Commands.
- Editor/Inspector.
- Existing viewport and gizmo systems.
- AssetDatabase and ResourceRegistry.
- Existing scene serialization and GUID architecture.

We have already built significant foundations.

Do not propose rebuilding systems that already exist.

The new World Building system must integrate with the existing architecture.

Investigate the following architectural decisions:

### Geometry representation

We need to distinguish between:

1. Standard meshes — imported or existing resources.
2. Procedural geometry — generated from editable parameters.
3. Editable geometry — geometry that can be modified directly.

Determine how these should coexist.

### Procedural geometry

Investigate a reusable procedural geometry architecture that supports ramps, wedges, stairs, platforms and other shapes.

Avoid implementing each primitive as a completely separate and disconnected system.

### Editable geometry

Determine how editable mesh data should be represented, stored, validated and updated.

Consider performance and memory implications.

### Renderer integration

Geometry changes must update rendering resources safely.

Consider how mesh updates interact with GPU resource lifetime, resource handles and the existing hot-reload system.

### Undo and redo

Geometry operations must integrate with the existing ICommand and CommandHistory architecture.

Large mesh operations should not make undo history unreasonably expensive.

### Serialization

Procedural parameters and editable geometry must survive saving, closing and reopening a project.

Persistent references must continue using GUIDs.

### Asset integration

World Building should use the existing AssetDatabase, materials, textures and ResourceRegistry.

Do not create another asset system.

### Physics

Consider how generated and modified geometry will eventually integrate with Jolt Physics.

We do not necessarily need a complete physics integration in Phase 7, but the architecture must not prevent it.

---

# 6. Proposed Phase 7 structure

Use this as an initial direction, not an inflexible implementation specification.

I want you to evaluate and improve the sequencing based on the existing codebase.

### Phase 7.1 — World Building foundation

- Geometry architecture.
- Procedural geometry representation.
- Editable geometry representation.
- Geometry validation.
- Renderer integration.
- Serialization.
- Undo/redo integration.
- Editor tool architecture.

### Phase 7.2 — Primitive and procedural construction

- Expanded primitive library.
- Configurable ramps and wedges.
- Stairs and platforms.
- Walls and other construction shapes.
- Contextual Inspector controls.
- Viewport manipulation handles.
- Procedural parameter editing.

### Phase 7.3 — Accessible shaping tools

- Push and pull.
- Raise and lower.
- Smooth.
- Flatten.
- Extrude.
- Subdivide.
- Geometry conversion.
- Brush interaction and previews.

### Phase 7.4 — World-building workflow

- Grid and surface snapping.
- Alignment.
- Duplicate and repeat.
- Placement previews.
- Modular construction.
- Roads and paths, if achievable within scope.

### Phase 7.5 — Terrain

- Heightmap terrain.
- Terrain creation.
- Sculpting brushes.
- Material painting.
- Collision foundations.
- Terrain persistence.

### Phase 7.6 — Integration and polish

- Asset Browser integration.
- Material workflows.
- Scene integration.
- Undo/redo verification.
- Performance improvements.
- Beginner-friendly interaction polish.
- Documentation and examples.

---

# 7. Scope and practicality

This is a substantial phase.

Do not blindly promise every feature if the architecture or implementation complexity makes that impractical.

I want you to:

- Identify dependencies between features.
- Separate essential functionality from stretch goals.
- Identify technically risky areas.
- Suggest sensible milestones.
- Avoid building unnecessary abstractions.
- Prioritise a small number of genuinely useful tools over dozens of half-finished tools.

However, do not water down the overall vision simply to make the phase easier.

The goal is a genuinely useful world-building environment.

---

# 8. Mandatory investigation: Existing technical debt

Review the known Phase 6 limitations and determine whether any affect Phase 7:

- Renderer currently cannot fully free GPU resources.
- Failed multi-resource uploads can partially update resources.
- Existing model instances do not automatically adopt changed model node layouts.
- Imported materials are not yet fully editable.
- Runtime asset loading is deferred until Phase 10.

Determine which issues need addressing before or during Phase 7.

Do not silently ignore them.

Do not automatically expand Phase 7 to fix unrelated problems.

---

# 9. Cursor Rules and development workflow

Follow the existing `.cursor/rules/` files.

If the revised architecture reveals missing or outdated rules, propose updates before implementation.

Do not begin implementing features during this planning task.

Do not change the existing codebase simply to support your proposed plan.

The deliverable is a revised development specification.

---

# 10. Required deliverables

Produce the following:

1. **Revised Phase 7 vision:** A clear explanation of what we are building and why.
2. **Architecture assessment:** How the proposed systems fit into the existing engine.
3. **Revised implementation roadmap:** Broken into sensible, sequential stages.
4. **Feature breakdown:** Essential features, later features and stretch goals.
5. **Technical risks:** What could become difficult or expensive.
6. **User experience specification:** How the tools should behave from a beginner's perspective.
7. **Testing strategy:** Unit tests, renderer tests and real editor interaction tests.
8. **Acceptance criteria:** What must work before each stage can be considered complete.
9. **Technical debt register:** Issues from earlier phases that affect this work.
10. **Documentation plan:** Which architecture and user-facing documents need updating.

Save the finished specification in the project's documentation directory, following the existing documentation conventions.

Also update the master roadmap so that Phase 7 reflects the new direction.

Do not delete the original Phase 7 history. Preserve it as a record of the previous plan and document why the direction changed.

---

# Final instruction

Think about the person who will eventually use RetroModern.

They should be able to open a blank project, create a platform, turn it into a ramp, shape the surrounding environment, add roads and buildings, and eventually sculpt terrain — all without needing to understand how a traditional 3D modelling application works.

**We are prioritising the experience of creating a world, not the technical process of constructing geometry.**

That is the direction Phase 7 must take.

Do not implement anything yet. Present the revised architecture and plan for review first.