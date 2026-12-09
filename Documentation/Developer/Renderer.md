# Renderer: frames, cameras, meshes, materials and shaders

This page explains how to draw 3D objects with the renderer as it exists after the second slice of Phase 2. Lighting, the floor grid and the sky are not available yet, and textures cannot be loaded from image files until the asset pipeline (Phase 6). See `ROADMAP.md`.

## Overview

The renderer (`Engine/Renderer/Renderer.h`) owns everything on the GPU. Other code never touches OpenGL; it holds **handles** (`MeshHandle`, `ShaderHandle`, `TextureHandle`, `MaterialHandle`), small IDs that name a resource the renderer owns.

Once per frame, the application describes what to draw in a `FrameView`:

- the window size and background (clear) colour, filled in by `rm::Application`;
- a `Camera`: position, rotation, field of view and near/far distances;
- a list of `DrawItem`s, each a mesh (the shape), a material (how its surface looks) and a transform matrix (where the object is, how it is rotated and scaled).

The renderer draws the list, sorted by shader, material and mesh, with depth testing (nearer objects hide farther ones) and back-face culling (the inside of closed shapes is not drawn, unless the material is two-sided).

## Example

From `Engine/Application/PrimitiveShowcase.cpp`, which is what the editor and runtime currently show. First the shader and a texture:

```cpp
const Result<ShaderHandle> shader = renderer.loadShader("Debug/NormalShaded");
```

```cpp
const Result<TextureHandle> checker = renderer.createTexture(checkerTexture());
```

Then one material per object. The floor uses the checker texture; the others only a colour:

```cpp
MaterialDesc{.shader = *shader, .baseColor = glm::vec4(1.0f), .baseColorTexture = *checker},
MaterialDesc{.shader = *shader, .baseColor = fromSrgb(0.92f, 0.55f, 0.25f)},
```

```cpp
const Result<MaterialHandle> material = renderer.createMaterial(materials[index]);
if (!material)
{
    return std::unexpected(material.error());
}
m_draws[index] = DrawItem{*mesh, *material, glm::mat4(1.0f)};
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

## Materials and textures

A material (`MaterialDesc`) is plain data:

| Field | Meaning |
|---|---|
| `shader` | The shader that draws the surface |
| `baseColor` | Surface colour (linear, see below); multiplied with the texture and the vertex colour |
| `baseColorTexture` | Optional image; when not set, plain white is used, so only `baseColor` shows |
| `cullMode` | `CullMode::Back` (default) hides the back of closed objects; `CullMode::None` draws both sides |

A texture (`TextureData`) is a width, a height and `width * height * 4` bytes of RGBA pixels, starting with the **bottom** row. `createTexture` fails with a clear message if the sizes do not match. Textures are filtered smoothly and repeat outside the 0–1 UV range; pixel-sharp retro filtering arrives with the Phase 3 render settings.

## Colour space

The renderer works in **linear** colour, which makes lighting and blending mathematically correct. Colours you see on screen or pick in a colour picker are **sRGB** (display) colours. Convert them before giving them to the renderer:

```cpp
// Material colours are linear; these are picked as display (sRGB) colours.
glm::vec4 fromSrgb(float red, float green, float blue)
{
    return glm::convertSRGBToLinear(glm::vec4(red, green, blue, 1.0f));
}
```

This applies to material colours, vertex colours and the clear colour (`Application::setClearColor`). Colour images are sRGB and are converted automatically when sampled; textures that hold other data (masks, later normal maps) set `srgb = false`.

The scene is drawn into an offscreen image with an sRGB colour buffer and a 32-bit floating-point depth buffer, then copied to the window.

## Shaders

Shaders live in `Engine/Renderer/Shaders/` and are copied next to each executable on every build. `loadShader("Debug/NormalShaded")` loads `Debug/NormalShaded.vert` and `Debug/NormalShaded.frag`.

- **Includes:** after the `#version` line, a shader can write `#include "Common/Frame.glsl"`. Paths are relative to the shader folder. Each file is included once per shader, even if several files include it.
- **Bindings:** attribute locations and uniform-block numbers come from `Engine/Renderer/ShaderBindings.h` and are available as defines such as `RM_ATTRIB_POSITION` and `RM_UBO_FRAME`. Never write the numbers by hand.
- **Shared data:** `Common/Frame.glsl` provides the camera matrices (`uView`, `uProjection`, `uViewProjection`, `uCameraPosition`), `Common/Object.glsl` provides the object's `uModel` and `uNormalMatrix`, and `Common/Material.glsl` provides `uBaseColor` and `uBaseColorTexture`.

`Debug/NormalShaded` multiplies the material colour, texture and vertex colour, then darkens surfaces by the angle they face so shapes are readable. The darkening is a debug aid, not lighting.

## Troubleshooting

- **An object is bright magenta.** Its shader failed to build. The log contains an error such as `Shader 'Debug/NormalShaded' (fragment stage) failed to compile. Source files: 0 = Debug/NormalShaded.frag` followed by `0(22) : error ...`. The first number is the file from the "Source files" list, the number in brackets is the line.
- **`loadShader` returns `NotFound`.** The `.vert` or `.frag` file does not exist in the deployed `Shaders` folder. Check the name and rebuild.
- **An object is missing.** Check that its triangles are counter-clockwise from the outside (clockwise faces are culled, unless the material uses `CullMode::None`) and that it is in front of the camera, between the near and far distances.
- **Colours look washed out or too bright.** A display colour was passed without `glm::convertSRGBToLinear`, or a colour image was created with `srgb = false`.
- **`createMaterial` fails.** The shader or texture handle came from another renderer or was never created; check the error message.
