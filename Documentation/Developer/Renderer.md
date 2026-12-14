# Renderer: frames, cameras, meshes, materials and shaders

For a surface-backed host with its own view textures, pair `beginSurfaceOverlay(width, height)` and `endSurfaceOverlay(pixels)` around the host UI. Pass the nonzero drawable dimensions in pixels. The independent RGBA8 colour attachment can be resized without invalidating the sampled view handles. The end call restores framebuffer zero and reads bottom-up BGRA32 into a span of exactly width × height pixels. The runtime reads its existing full-window output directly. Both routes incur a GPU readback and a desktop copy.

This page explains how to draw 3D objects with the renderer as it exists after Phase 3 (render settings, resolution, texture filtering, affine texture mapping, vertex snapping, colour depth, dithering, fog, depth precision and presets). Textures cannot be loaded from image files until the asset pipeline (Phase 6). See `ROADMAP.md`.

## Overview

The renderer (`Engine/Renderer/Renderer.h`) owns everything on the GPU. Other code never touches OpenGL; it holds **handles** (`MeshHandle`, `ShaderHandle`, `TextureHandle`, `MaterialHandle`), small IDs that name a resource the renderer owns.

Once per frame, the application describes what to draw in a `FrameView`:

- the window size and background (clear) colour, filled in by `rm::Application`;
- a `Camera`: position, rotation, field of view and near/far distances;
- a list of `DrawItem`s, each a mesh (the shape), a material (how its surface looks) and a transform matrix (where the object is, how it is rotated and scaled);
- optionally, a floor grid, a sky, lights and shadows (see below).

The renderer draws the list, sorted by shader, material and mesh, with depth testing (nearer objects hide farther ones) and back-face culling (the inside of closed shapes is not drawn, unless the material is two-sided).

## Example

Games and the editor normally do not fill the frame by hand: they put objects in a scene and let `SceneRenderer` build the draws, lights, camera, sky and fog from it (see [Scenes and GameObjects](Scene.md#drawing-a-scene)). Underneath, this is what the renderer receives. From the GPU tests: first a shader, meshes and a material,

```cpp
const auto shader = context.renderer->loadShader("Lit/Standard");
const auto cube = context.renderer->createMesh(rm::primitives::cube());
const auto floor = context.renderer->createMesh(rm::primitives::plane(20.0f, 4));
const rm::MaterialHandle material = makeMaterial(context, {.shader = *shader});
```

then the draw list and lights, which the frame refers to:

```cpp
const std::array draws{rm::DrawItem{*cube, material, glm::translate(glm::mat4(1.0f), {0.0f, 0.5f, 0.0f})},
                       rm::DrawItem{*floor, material, glm::mat4(1.0f)}};
const std::array<rm::Light, 1> lights{rm::Light{
    .type = rm::LightType::Spot, .position = {0.0f, 3.0f, 0.0f}, .intensity = 5.0f, .castsShadows = true}};
```

```cpp
rm::FrameView frame{.width = options.width,
                    .height = options.height,
                    .clearColor = {0.1f, 0.1f, 0.1f, 1.0f},
                    .draws = draws,
                    .grid = options.grid,
                    .sky = options.sky,
                    .lights = options.lights,
                    .settings = options.settings};
frame.camera.position = {0.0f, 2.0f, 5.0f};
frame.camera.lookAt({0.0f, 0.0f, 0.0f});
context.renderer->render(frame);
```

`frame.settings` (`RenderSettings`) controls how the frame looks rather than what is in it: resolution and upscaling, texture filtering, retro vertex effects, colour depth and dithering, fog, depth precision, lighting mode, shadows and debug views. Each setting is described below and works on its own.

The draw list is a view (`std::span`) of memory owned by the caller, which must stay alive until `render()` returns.

## Floor grid

Setting `frame.grid` draws a reference grid on the ground plane (Y = 0) for that frame; leaving it empty draws none. The grid follows the camera, so it looks endless, and fades out towards `fadeDistance`. Objects hide it, and it is drawn over any floor at Y = 0 without flickering.

| Field | Default | Meaning |
|---|---|---|
| `cellSize` | 1 m | Distance between minor lines (must be > 0) |
| `majorLineEvery` | 10 | Every n-th line is a major line (1 makes every line major) |
| `minorLineColor` / `majorLineColor` | light / dark grey | Linear colours; alpha is the line opacity |
| `fadeDistance` | 50 m | Distance from the camera at which the grid has faded out (must be > 0) |

Lines stay about one pixel wide at every distance and fade where they would be too dense to see. The grid is a helper for building and judging scale; once scenes exist, the editor viewport turns it on and the game runtime leaves it off.

## Sky and sunlight

Setting `frame.sky` replaces the plain background with a procedural sky and lights the scene with it. The sky is computed per pixel from how sunlight scatters in an Earth-like atmosphere, so it is blue overhead, paler and hazier towards the horizon, glows around the sun and turns orange and red when the sun is low. Below the horizon it shows sunlit ground seen through the haze.

| Field | Default | Meaning |
|---|---|---|
| `sunDirection` | afternoon sun, about 37° high | Direction from the ground towards the sun; any length except zero. Negative `y` puts the sun below the horizon (night: no sunlight, a dark sky) |
| `sunIntensity` | 10 | Strength of the sunlight; scales the sky and the light on objects together |
| `haze` | 1 | Dust and moisture in the air. 0 is perfectly clear, larger values give a whiter sky, a bigger glow and a weaker, redder sun |
| `exposure` | 1 | Brightness multiplier, like a camera's exposure. Raise it for sunsets, which are much darker than midday |

The same model also runs on the CPU (`evaluateSkyLighting` in `Engine/Renderer/Sky.h`) to work out the **sunlight colour** (white at midday, orange at sunset, nothing at night) and the **sky light** falling on the ground (bluish). Shaders receive both, already multiplied by the exposure, in `Common/Frame.glsl` as `uSunDirection`, `uSunColor` and `uAmbientColor`. Without a sky, the renderer uses a neutral white light from above instead.

Bright values such as the sun cannot be stored directly in the 8-bit scene image, so the sky and lit shaders finish with `tonemap()` from `Common/Tonemap.glsl`, which leaves normal colours almost unchanged and gently compresses highlights.

Not included yet: clouds, stars and a moon, a time-of-day clock (set `sunDirection` yourself), and automatic exposure.

## Lights

Besides the sun, a frame can carry up to 16 lights in `frame.lights` (a view of an array the caller owns, like the draw list). Lights after the 16th are ignored and a warning is logged once.

```cpp
m_lights[kWarmLight] = Light{.type = LightType::Point,
                             .position = {0.0f, 1.2f, 1.6f},
                             .color = fromSrgb(1.0f, 0.6f, 0.3f),
                             .intensity = 12.0f,
                             .range = 8.0f};
```

| Type | Uses | Behaviour |
|---|---|---|
| `Directional` | `direction` | Parallel light from far away, like a second sun |
| `Point` | `position`, `range` | Shines in every direction; gets dimmer with distance (inverse square) and reaches zero at `range` |
| `Spot` | `position`, `direction`, `range`, `innerConeAngle`, `outerConeAngle` | A cone of light: full brightness inside the inner angle, fading to nothing at the outer angle (half-angles in radians, below 90°) |

`direction` is the way the light shines (a spotlight pointing at the floor has `{0, -1, 0}`). `color` is linear; `intensity` is the brightness on a surface facing the light (for point and spot lights, at 1 m). Like the sun, lights are scaled by the sky's `exposure`. In daylight the sun is about 5 on this scale, so lights need comparable values to show.

Lighting is diffuse only: surfaces are lit by how directly they face each light, with no shiny highlights. Every light affects every object. Only the sun and spot lights can cast shadows (see "Shadows" below).

`frame.settings.lightingMode` chooses where lighting is calculated:

- `LightingMode::PerPixel` (default): for every pixel, giving smooth light pools.
- `LightingMode::PerVertex`: only at the corners of each triangle, blended across it, the way PlayStation-era games lit scenes. Light pools become blocky and can vanish on large triangles, so meshes need enough vertices where lights fall. The showcase floor and the built-in plane have one vertex per metre for this reason.

In the runtime, press **L** to switch between the two.

## Shadows

Set `frame.settings.shadows` to let objects block light:

```cpp
frame.settings.shadows = ShadowSettings{};                                 // soft shadows, 2048-texel map, 40 m
frame.settings.shadows = ShadowSettings{.resolution = 512, .soft = false}; // blocky, pixelated retro shadows
m_lights[kSpotLight].castsShadows = true;                                  // this spot light casts shadows too
```

| Setting | Meaning |
|---|---|
| `resolution` | Size of the sun's shadow map in texels (a power of two from 256 to 8192). Higher is sharper but uses more memory and time. Spot lights use half of it. |
| `distance` | How far from the camera, in metres, the sun casts shadows. Shadows fade out towards the end. A smaller distance gives sharper shadows near the camera. |
| `soft` | `true`: edges are smoothed. `false`: each shadow-map texel is a hard square, for a deliberately pixelated look. |

What casts shadows:

- **The sun** (or the neutral light when the frame has no sky), whenever it is above the horizon.
- **Spot lights** that set `castsShadows = true`, up to 4 per frame (the first 4 in the light list). Further ones still light the scene, just without shadows, and a warning is logged once. Point and directional lights do not cast shadows; their `castsShadows` is ignored.

Every object casts and receives shadows; there is no per-object switch yet. Shadows only block the light that causes them: sky light and the lights without shadows still reach shadowed areas, so shadows are never pitch black in daylight.

In per-vertex lighting mode the light is still calculated at the vertices, but shadows are looked up for every pixel, so shadow shapes stay crisp.

The sun has one shadow map that covers the area around the camera, so shadows far away are coarser than shadows close by. In the runtime, press **K** to switch shadows off and on.

## Resolution and upscaling

Retro games ran at around 320×240 pixels. `frame.settings` can draw the scene at such a low **internal resolution** and scale it up to the window:

```cpp
frame.settings.internalHeight = 240;                       // 240 pixels tall; the width follows the window's shape
frame.settings.aspectRatio = 4.0f / 3.0f;                  // optional: keep a 4:3 image, black bars at the sides
frame.settings.upscaleFilter = UpscaleFilter::Nearest;     // sharp square pixels (Bilinear: smoothed)
frame.settings.integerScaling = true;                      // every pixel exactly 2×, 3×, … the same size
```

| Setting | Default | Meaning |
|---|---|---|
| `internalHeight` | 0 | Height of the image in pixels (up to 4320). 0 draws at the window's resolution. |
| `aspectRatio` | empty | Width / height of the image. Empty: the window's shape, no bars. Otherwise the image keeps this shape and the rest of the window is black. |
| `upscaleFilter` | `Nearest` | `Nearest` shows each pixel as a sharp square; `Bilinear` blends neighbouring pixels. |
| `integerScaling` | false | Scale only by whole multiples so all pixels are the same size, with black around the image. Ignored if the image is larger than the window. |

Everything in the scene, including the sky, grid and shadows, is drawn at the internal resolution, so lines and edges become blocky too. In a 16:9 window, 240 pixels tall gives a 427×240 image.

## Rendering into a texture

By default the finished image goes into the window. With `frame.output = FrameOutput::Texture` it goes into an offscreen texture of `frame.width`×`frame.height` instead, with the same upscaling and black bars, and the window is not touched. The editor viewport uses this (code from `Editor/Application/EditorApplication.cpp`):

```cpp
frame.width = m_viewport->frameWidth();
frame.height = m_viewport->frameHeight();
frame.output = FrameOutput::Texture;
```

`renderer.outputTexture()` returns the texture's OpenGL name as a `uint64_t` (0 before the first such frame). It is RGBA8 and already display-encoded, its first row is the bottom of the image, and the name changes when the size changes, so ask for it every frame.

### Several output targets

`frame.target` (default 0) picks which set of render targets the frame uses. Each target has its own internal-resolution image, output texture and statistics, so two views of different sizes can be rendered every frame without resizing each other's textures. The editor renders its Scene View into target 0 and its Game View into target 1:

```cpp
frame.output = FrameOutput::Texture;
frame.target = view_targets::kGame;
renderer().render(frame);
const uint64_t texture = renderer().outputTexture(view_targets::kGame);
```

A target is created the first time a frame uses it and keeps its textures afterwards. `outputTexture(target)` is 0 for a target that was never rendered.

`render()` sets the OpenGL state it depends on (scissor, blending, colour mask, polygon mode and others) at the start of each frame, so other code drawing on the same context between frames, like the editor's interface, cannot break it.

## Texture filtering

`frame.settings.textureFilter` chooses how textures are read:

| Filter | Look |
|---|---|
| `Trilinear` (default) | Smooth texels, blended between smaller copies of the texture (mipmaps) in the distance, so far textures do not shimmer. Modern look. |
| `Bilinear` | Smooth texels, no mipmaps: distant textures shimmer and sparkle. |
| `Nearest` | Every texel a sharp square, no mipmaps. PlayStation-era look. |

In the runtime, **R** cycles the internal resolution (window, 480, 240), **U** the upscaling (nearest, bilinear, integer) and **T** the texture filtering; the showcase cube has a checker texture to show the difference.

## Retro vertex effects

PlayStation-era hardware drew textures without perspective correction and placed vertices on a coarse grid, which made textures swim and geometry jitter. Three settings recreate this:

```cpp
frame.settings.affineTextureMapping = 1.0f; // textures warp along triangle edges (0 = correct, 1 = fully affine)
frame.settings.vertexSnapPixels = 1.0f;     // vertices jump from internal pixel to internal pixel
frame.settings.vertexPrecision = 0.01f;     // vertex positions rounded to 1 cm steps around the camera
```

| Setting | Default | Meaning |
|---|---|---|
| `affineTextureMapping` | 0 | From 0 to 1. 0 maps textures correctly; 1 interpolates them in screen space like the PS1, so the texture bends along each triangle's diagonal when seen at an angle; values in between blend the two. |
| `vertexSnapPixels` | 0 | Size of the screen grid that vertices snap to, in internal pixels (0 = off). 1 is PS1-like; larger values give a stronger jitter. Combine with a low internal resolution for the authentic look. |
| `vertexPrecision` | 0 | Step, in metres, that vertex positions relative to the camera are rounded to (0 = off). Moving objects and the camera then wobble slightly. |

Together, snapping and precision produce the familiar "wobble" when the camera or objects move; there is no separate wobble setting. The effects apply to every surface drawn with `Lit/Standard` and in the debug views (the UV view shows the affine UVs). The sky, grid and shadow maps are not affected, so shadows do not wobble.

Affine warping is strongest on large triangles close to the camera, and triangles cut by the screen edge warp differently from the original hardware. Meshes with more, smaller triangles warp less, as in PS1 games.

In the runtime, **A** switches affine texture mapping on and off, **V** cycles vertex snapping (off, 1, 2 internal pixels) and **P** switches 1 cm vertex precision on and off.

## Colour depth and dithering

The PlayStation drew with 15-bit colour (5 bits per channel), so smooth gradients such as the sky showed visible bands, softened by a fine dither pattern:

```cpp
frame.settings.colorBitsPerChannel = 5; // 32 shades per channel, like the PS1
frame.settings.dithering = true;        // 4x4 ordered dither pattern hides the bands
```

| Setting | Default | Meaning |
|---|---|---|
| `colorBitsPerChannel` | 0 | Bits per red, green and blue channel, 1 to 8 (0 = full colour). Fewer bits give stronger bands; 1 leaves only 8 colours. |
| `dithering` | false | Mixes the two nearest shades in a repeating 4x4 pattern (the PS1's), so on average the colour is right and bands turn into fine texture. On its own it dithers to the image's 8 bits, which removes faint banding in dark gradients. |

Both apply to the finished image at the internal resolution, after the sky and grid and before upscaling, so each dither dot becomes a block of window pixels at low resolutions. Shades are spaced evenly in display (sRGB) brightness, like the hardware's. The debug views are reduced too. They run in an extra pass (`RenderPass::Post`) that only exists while one of them is on; it uses the built-in `Post/RetroColor` shader, and if that is missing an error is logged once and the image is shown unreduced.

In the runtime, **C** cycles the colour depth (full, 5 bits, 3 bits) and **D** switches dithering on and off.

## Fog

Retro games hid their short draw distance behind fog. Set `frame.settings.fog` to fade surfaces into a colour with distance:

```cpp
frame.settings.fog = FogSettings{.color = glm::convertSRGBToLinear(glm::vec3(0.8f, 0.82f, 0.85f)),
                                 .start = 6.0f,
                                 .end = 30.0f};
```

| Field | Default | Meaning |
|---|---|---|
| `color` | light grey-blue | Linear colour surfaces fade to. |
| `start` | 10 m | Distance from the camera where fog begins (≥ 0). |
| `end` | 40 m | Distance where surfaces are fully fog colour (more than `start`). Between the two the fog thickens evenly. |
| `skyAmount` | 1 | How much of the sky the fog colour replaces. 1 gives a plain fog-coloured background so distant objects melt into it, as in PS1 games; 0 leaves the sky untouched; values in between tint it. |

Fog applies to every surface drawn with `Lit/Standard`, to the floor grid and to the sky, after lighting, so its colour is exactly what you set. It is calculated per pixel from the straight-line distance to the camera, so turning the camera does not change it. The debug data views show no fog.

In the runtime, **F** switches fog on and off.

## Depth precision

Early 3D hardware sorted surfaces with little depth precision, so surfaces close to each other poked through one another and flickered. `frame.settings.depthPrecision` recreates this:

```cpp
frame.settings.depthPrecision = 0.05f; // depth is only known to 5 cm
```

With a step set (in metres, 0 = off), the depth of every surface pixel is rounded to that step from the camera before it is compared, so surfaces less than a step apart can show through each other, and objects standing on the floor get ragged bottom edges. The image is otherwise unchanged; the real depth buffer keeps its full precision.

Shaders opt in with `Common/RetroDepth.glsl`: inside `#ifdef RM_RETRO_DEPTH` they write `gl_FragDepth = retroDepth(0.0);`. The renderer builds every shader that mentions `RM_RETRO_DEPTH` twice and uses the second version only while `depthPrecision` is set, because writing the depth makes the graphics card skip its early depth test; frames without the effect keep the faster version. `Lit/Standard`, `Debug/View` and the floor grid opt in; the grid stays just in front of a floor at the same rounded depth.

In the runtime, **Z** cycles the depth precision (full, 5 cm, 25 cm).

## Presets

`Engine/Renderer/RenderPresets.h` has three ready-made starting points. Each returns a plain `RenderSettings` value that you can use as it is or adjust afterwards:

```cpp
frame.settings = authenticPs1Preset();
frame.settings.fog = FogSettings{}; // presets leave fog off; add it per scene
```

| Preset | Look |
|---|---|
| `authenticPs1Preset()` | 240 lines at 4:3 with black bars, sharp upscaling and textures, fully affine textures, vertices snapped to whole pixels and to 1 cm, 15-bit colour with dithering, 5 cm depth precision, per-vertex lighting, no shadows. |
| `enhancedRetroPreset()` | 480 lines at the window's shape, sharp upscaling, bilinear textures, slight affine warping, 18-bit colour with dithering, per-pixel lighting, hard 1024-texel shadows. |
| `modernLowPolyPreset()` | Window resolution, trilinear textures, no retro effects, per-pixel lighting, soft 2048-texel shadows. |

Presets never set fog or a debug view, because those belong to the scene and to the person debugging it. The renderer itself does not know about presets: it only reads the individual settings, so any mix of values works.

`renderPresets()` lists the three with a name, a one-line description and the function, from the most retro to the most modern, for tools that offer a choice. In the runtime, **1**, **2** and **3** apply them in that order (keeping the current fog and debug view); the editor has a drop-down in the viewport toolbar ([Editor.md](Editor.md#render-preset)). Both start with Modern Low-Poly.

## Interface layer

`FrameView::ui` is a list of `UiQuad`s (position and size in output pixels from the top-left, an RGBA colour that is already display-encoded, an optional texture with UVs, and whether to sample it smoothly). The renderer draws them after the image has been scaled into the output, in order, with alpha blending, no depth test and sRGB writing off (the colours are already encoded), so the interface is as sharp as the output whatever the internal resolution and is not affected by retro colour depth or dithering. Consecutive quads with the same texture and filter are one draw call (counted in the statistics); a quad without a texture is a plain colour. Fonts and layout are built by `UiBuilder` (see [UI](UI.md)); the renderer only draws rectangles. The shaders are `Ui/Quad`, and the quads are one storage buffer indexed by `gl_VertexID`.

## Debug views

Set `frame.settings.debugView` to see what the renderer is working with. In the runtime, **Tab** cycles through them.

| View | Shows |
|---|---|
| `None` | The normal image. |
| `Wireframe` | The normal image with every triangle edge drawn in black, to see how detailed meshes are. |
| `Normals` | Which way each surface faces, as colour: red = +X, green = +Y (up), blue = +Z. A floor is light green. |
| `Uvs` | Texture coordinates as red (U) and green (V), with a checker pattern: stretched or squashed squares mean a texture would be stretched there. |
| `Depth` | Distance from the camera: white is near, darker is farther. |
| `LightingOnly` | Every surface painted white, so you see only the light and shadows reaching it (in the current lighting mode). |
| `Shadows` | White where the sun and shadow-casting spot lights reach, black where something blocks them. |

All views except `None` and `Wireframe` draw every object with the built-in `Debug/View` shader instead of its material's shader, and hide the sky and grid in front of a dark background. If `Debug/View` is missing, an error is logged once and frames render normally.

## Renderer statistics

`renderer.stats(target)` describes the most recent `render()` call for that output target (0 by default; all zeros for a target never rendered). The memory fields are the renderer's total over all targets:

```cpp
const RendererStats& stats = renderer().stats();
RM_LOG_INFO("Game", "{} draws, {:.2f} ms GPU", stats.drawCalls, stats.gpuMilliseconds);
```

| Field | Meaning |
|---|---|
| `drawCalls`, `triangles` | Everything drawn in the frame, including shadow maps, the sky and the grid. Each object costs one draw call per shadow map plus one for the scene (two in the wireframe view). |
| `shadowMapPasses` | How many shadow maps were drawn (sun plus shadowed spot lights). |
| `cpuMilliseconds` | Time spent inside `render()` on the CPU. |
| `gpuMilliseconds`, `passGpuMilliseconds` | Time the graphics card spent on the frame, in total and per `RenderPass` (shadows, opaque, sky, grid, post, present). Measured without making the CPU wait, so they describe a frame from a few frames ago and are 0 for the first frames. |
| `textureBytes`, `bufferBytes` | GPU memory the renderer allocated: textures with their mip levels, the scene and retro colour targets and shadow maps; meshes and uniform buffers. |

The runtime shows these in its window title. The editor's diagnostics panel shows them for the Scene View and the Game View.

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

A texture (`TextureData`) is a width, a height and `width * height * 4` bytes of RGBA pixels, starting with the **bottom** row. `createTexture` fails with a clear message if the sizes do not match. Textures repeat outside the 0–1 UV range and are filtered as `frame.settings.textureFilter` says (see "Texture filtering").

For example, a 2x2 grey texture on a material:

```cpp
const Result<TextureHandle> texture =
    renderer.createTexture(TextureData{.width = 2, .height = 2, .pixels = std::vector<uint8_t>(2 * 2 * 4, 200)});
MaterialDesc{.shader = *shader, .baseColorTexture = *texture};
```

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

The scene is drawn into an offscreen image with an sRGB colour buffer and a 32-bit floating-point depth buffer at the internal resolution, then scaled into the window.

## Shaders

Shaders live in `Engine/Renderer/Shaders/` and are copied next to each executable on every build. `loadShader("Lit/Standard")` loads `Lit/Standard.vert` and `Lit/Standard.frag`.

- **Includes:** after the `#version` line, a shader can write `#include "Common/Frame.glsl"`. Paths are relative to the shader folder. Each file is included once per shader, even if several files include it.
- **Bindings:** attribute locations and uniform-block numbers come from `Engine/Renderer/ShaderBindings.h` and are available as defines such as `RM_ATTRIB_POSITION` and `RM_UBO_FRAME`. Never write the numbers by hand.
- **Shared data:** `Common/Frame.glsl` provides the camera matrices (`uView`, `uProjection`, `uViewProjection`, `uCameraPosition`) and the sun and sky light (`uSunDirection`, `uSunColor`, `uAmbientColor`), `Common/Object.glsl` provides the object's `uModel` and `uNormalMatrix`,, `Common/Material.glsl` provides `uBaseColor` and `uBaseColorTexture`, `Common/Lights.glsl` provides the light list and `uLightingMode`, and `Common/Shadows.glsl` provides the shadow maps and `sunShadow()` / `spotShadow()`.

`Lit/Standard` is the standard surface shader: it multiplies the material colour, texture and vertex colour and lights the result (see "Lights" above). New lit shaders should include `Common/Lighting.glsl` rather than computing light themselves: call `surfaceLight(position, normal)` (in the vertex shader for per-vertex mode, in the fragment shader for per-pixel mode) and pass the result to `shadowedIrradiance(light, position, normal)` in the fragment shader to apply shadows.

### Editing shaders while the program runs

In Debug and Dev builds, the editor and runtime read shaders straight from `Engine/Renderer/Shaders` in the source folder (the log line `Shaders from ...` shows which folder is used). Save a `.vert`, `.frag` or `.glsl` file and every shader that uses it is rebuilt within half a second; the log says `Reloaded shader 'Lit/Standard'`. Nothing else changes: objects keep their materials.

If the edited shader does not compile, the error is logged as usual and the shader keeps drawing its previous version until you fix it. A grid, sky, shadow or debug-view shader that was missing at start is picked up once its files appear.

Release builds read the copy of the shaders beside the executable and do not watch for changes; rebuild to update that copy. Code that creates its own renderer can call `renderer.reloadChangedShaders()` itself; it returns how many shaders it rebuilt.

## Troubleshooting

- **An object is bright magenta.** Its shader failed to build. The log contains an error such as `Shader 'Lit/Standard' (fragment stage) failed to compile. Source files: 0 = Lit/Standard.frag` followed by `0(22) : error ...`. The first number is the file from the "Source files" list, the number in brackets is the line.
- **`loadShader` returns `NotFound`.** The `.vert` or `.frag` file does not exist in the shader folder named in the `Shaders from ...` log line. Check the name (in Release, also rebuild).
- **A saved shader edit does not show up.** Check that it is a Debug or Dev build and that the log line `Shaders from ...` names the source folder. If the log says the shader `keeps its previous version`, the edit does not compile; the error above it gives the file and line.
- **An object is missing.** Check that its triangles are counter-clockwise from the outside (clockwise faces are culled, unless the material uses `CullMode::None`) and that it is in front of the camera, between the near and far distances.
- **Colours look washed out or too bright.** A display colour was passed without `glm::convertSRGBToLinear`, or a colour image was created with `srgb = false`.
- **The sky is missing or the scene is very dark.** If the background is the plain clear colour, the log says the `Environment/Sky` shader files are missing (objects are still lit by the sky's light). If everything is dark, the sun is below or near the horizon; raise `exposure`.
- **A light has no visible effect.** It is beyond the 16th light, its `range` does not reach the surface, the surface faces away, or the sun outshines it (try a higher `intensity` or switch the sky off). In per-vertex mode, the light may fall between the vertices of a large triangle.
- **No shadows.** `frame.settings.shadows` is not set, the sun is below the horizon, the spot light lacks `castsShadows` or is beyond the 4th shadow-casting spot, or the object is farther than `distance` from the camera. If `Shadow/Depth` is missing from the shader folder, an error is logged once and shadows stay off.
- **Blocky or jagged shadow edges.** Raise `resolution`, lower `distance`, or set `soft = true`.
- **The grid does not appear.** The frame's `grid` is not set, or the log says the `Environment/Grid` shader files are missing from the shader folder (the grid stays off until the files appear, or until restart in Release). A floor placed above Y = 0 hides the grid.
- **`createMaterial` fails.** The shader or texture handle came from another renderer or was never created; check the error message.
