# Renderer: frames, cameras, meshes and shaders

This page explains how to draw 3D objects with the renderer as it exists after the first slice of Phase 2. Lighting, materials, textures and the sky are not available yet (see `ROADMAP.md`).

## Overview

The renderer (`Engine/Renderer/Renderer.h`) owns everything on the GPU. Other code never touches OpenGL; it holds **handles** (`MeshHandle`, `ShaderHandle`), small IDs that name a resource the renderer owns.

Once per frame, the application describes what to draw in a `FrameView`:

- the window size and background (clear) colour, filled in by `rm::Application`;
- a `Camera`: position, rotation, field of view and near/far distances;
- a list of `DrawItem`s, each a mesh, a shader and a transform matrix (where the object is, how it is rotated and scaled).

The renderer draws the list, sorted by shader and mesh, with depth testing (nearer objects hide farther ones) and back-face culling (the inside of closed shapes is not drawn).

## Example

From `Engine/Application/PrimitiveShowcase.cpp`, which is what the editor and runtime currently show:

```cpp
const Result<ShaderHandle> shader = renderer.loadShader("Debug/NormalShaded");
```

```cpp
const Result<MeshHandle> mesh = renderer.createMesh(meshes[index]);
if (!mesh)
{
    return std::unexpected(mesh.error());
}
m_draws[index] = DrawItem{*mesh, *shader, glm::mat4(1.0f)};
```

Each frame the transforms and camera are updated and handed to the frame:

```cpp
m_camera.position = {kOrbitRadius * std::sin(angle), kOrbitHeight, kOrbitRadius * std::cos(angle)};
m_camera.lookAt({0.0f, 0.5f, 0.0f});
```

```cpp
void PrimitiveShowcase::buildFrame(FrameView& frame) const
{
    frame.camera = m_camera;
    frame.draws = m_draws;
}
```

The draw list is a view (`std::span`) of memory owned by the caller, which must stay alive until `render()` returns.

## Cameras

`rm::Camera` uses the engine conventions: with no rotation it looks down **-Z**, **+Y** is up and **+X** is to the right; distances are in metres. `lookAt(target)` turns it to face a point. The field of view is in radians (`glm::radians(60.0f)` by default).

The projection uses **reverse-Z**: the near plane maps to depth 1 and the far plane to depth 0. Floating-point numbers are more precise near 0, so this spreads depth precision evenly and avoids flickering between distant surfaces. Code that reads depth must remember that larger values are nearer.

## Meshes and primitives

A mesh is a list of `Vertex` values (position, normal, texture coordinate, colour) and a list of indices, three per triangle. Triangles are **counter-clockwise** when seen from the front; clockwise triangles are treated as back faces and not drawn.

`Engine/Renderer/Primitives.h` generates ready-made meshes, centred on the origin with white vertex colour:

| Function | Shape |
|---|---|
| `primitives::cube(size)` | Cube with flat faces |
| `primitives::plane(size, subdivisions)` | Flat square on the ground (XZ), facing up |
| `primitives::sphere(radius, segments, rings)` | Smooth sphere |
| `primitives::cylinder(radius, height, segments)` | Upright cylinder with flat caps |

Low segment counts give the faceted, low-poly look.

## Shaders

Shaders live in `Engine/Renderer/Shaders/` and are copied next to each executable on every build. `loadShader("Debug/NormalShaded")` loads `Debug/NormalShaded.vert` and `Debug/NormalShaded.frag`.

- **Includes:** after the `#version` line, a shader can write `#include "Common/Frame.glsl"`. Paths are relative to the shader folder. Each file is included once per shader, even if several files include it.
- **Bindings:** attribute locations and uniform-block numbers come from `Engine/Renderer/ShaderBindings.h` and are available as defines such as `RM_ATTRIB_POSITION` and `RM_UBO_FRAME`. Never write the numbers by hand.
- **Shared data:** `Common/Frame.glsl` provides the camera matrices (`uView`, `uProjection`, `uViewProjection`, `uCameraPosition`), and `Common/Object.glsl` provides the object's `uModel` and `uNormalMatrix`.

`Debug/NormalShaded` darkens surfaces by the angle they face so shapes are readable. It is a debug aid, not lighting.

## Troubleshooting

- **An object is bright magenta.** Its shader failed to build. The log contains an error such as `Shader 'Debug/NormalShaded' (fragment stage) failed to compile. Source files: 0 = Debug/NormalShaded.frag` followed by `0(22) : error ...`. The first number is the file from the "Source files" list, the number in brackets is the line.
- **`loadShader` returns `NotFound`.** The `.vert` or `.frag` file does not exist in the deployed `Shaders` folder. Check the name and rebuild.
- **An object is missing.** Check that its triangles are counter-clockwise from the outside (clockwise faces are culled) and that it is in front of the camera, between the near and far distances.
