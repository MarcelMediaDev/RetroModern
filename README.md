# RetroModern

A custom 3D game engine and editor that combines authentic PlayStation-era visuals with modern rendering, built to be approachable for people making their first game.

**Authentic retro visuals. Modern functionality. Accessible development.**

## Status

RetroModern has finished **Phase 1 (core application)**, **Phase 2 (renderer foundation)** and **Phase 3 (retro renderer)**; next is **Phase 4 (scenes and ECS)**. Both executables open an OpenGL 4.5 window and show a white floor with a grey grid, a cube, sphere and cylinder under a procedural sky that also lights them, plus a lamp and a spotlight, with shadows from the sun and the spotlight, seen by a slowly orbiting camera; keyboard, mouse and gamepad input work through named actions. Debug views (wireframe, normals, depth and more) and renderer statistics are available, and in Debug and Dev builds edited shaders reload while the program runs. For the retro look, the scene can be drawn at a low resolution such as 240p and scaled up with sharp pixels, textures can be sampled pixel-sharp and warp like on the PS1, vertices can snap and wobble, and the image can be reduced to 15-bit colour with dithering, with distance fog and low depth precision. Four presets (Authentic PS1, Enhanced Retro, Modern Low-Poly, PS1 Widescreen) set all of these at once. The editor has **no user interface yet** (Phase 5), and there are no scenes or asset loading yet (Phases 4–6). See [ROADMAP.md](ROADMAP.md) for what exists and what is planned, and [ENGINE_ARCHITECTURE.md](ENGINE_ARCHITECTURE.md) for how the engine is organised.

## Requirements (Windows 10/11, x64)

- Visual Studio 2022 Build Tools (or Visual Studio 2022) with the **Desktop development with C++** workload (MSVC v143, Windows SDK). The bundled vcpkg is used for dependencies.
- CMake 3.28 or newer
- Ninja
- Git
- Python 3 (runs the include-boundary check in the test suite)
- A GPU with OpenGL 4.5 support
- An internet connection for the first configure (dependencies are downloaded and built once, then cached)

## Building

Open **x64 Native Tools Command Prompt for VS 2022** (this provides the compiler and `VCPKG_ROOT`), go to the repository folder and run:

```bat
cmake --preset windows-debug
cmake --build --preset windows-debug
ctest --preset windows-debug
```

The first `cmake --preset` builds every dependency from source and takes several minutes; later configures reuse the vcpkg binary cache. Other presets: `windows-dev` (optimised, assertions on) and `windows-release`.

Build output goes to `Build/<preset>/`.

## Running

After building, start either program from the build folder:

- `Build\windows-debug\Runtime\RetroModernRuntime.exe` — press **Space** (gamepad **A/Cross**) to switch the sky off and on, **L** (gamepad **X/Square**) to switch between per-pixel and per-vertex lighting, **K** (gamepad **Y/Triangle**) to switch shadows off and on, **Tab** (gamepad **right shoulder**) to cycle through the debug views, **R** (gamepad **left shoulder**) to cycle the internal resolution (window, 480p, 240p), **U** to cycle upscaling (nearest, bilinear, integer), **T** to cycle texture filtering (trilinear, bilinear, nearest), **A** to switch affine texture mapping on and off, **V** to cycle vertex snapping (off, 1, 2 internal pixels), **P** to switch 1 cm vertex precision on and off, **C** to cycle the colour depth (full, 5 bits, 3 bits), **D** to switch dithering on and off, **F** to switch fog on and off, **Z** to cycle depth precision (full, 5 cm, 25 cm), **1**, **2**, **3** and **4** to apply the Authentic PS1, Enhanced Retro, Modern Low-Poly and PS1 Widescreen presets (it starts with Modern Low-Poly), **F5** to save the scene to `Scenes\Showcase.rmscene` and **F9** to load it back, **Escape** (gamepad **Back**) to quit. The window title shows renderer statistics (CPU and GPU time, draw calls, triangles, memory).
- `Build\windows-debug\Editor\RetroModernEditor.exe` — currently just a window with the same showcase scene; close it with the window's **X** button.

If an object appears bright magenta, one of its shaders has an error; the log file names the shader file and line.

Each program writes a log file to `Logs\<program name>.log` in its own folder. On laptops and PCs with two GPUs the dedicated NVIDIA/AMD GPU is selected automatically; the log's `[Renderer]` line shows which GPU is in use.

## Repository layout

| Folder | Contents |
|---|---|
| `Engine/` | Engine core, platform, renderer and runtime systems |
| `Editor/` | The RetroModern editor application |
| `Runtime/` | Gameplay systems and the standalone player |
| `Projects/` | Example projects (starting with `Sandbox`) |
| `Tools/` | Build and development tools |
| `Tests/` | Automated tests |
| `Documentation/` | User guides, tutorials and developer docs |

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md).
