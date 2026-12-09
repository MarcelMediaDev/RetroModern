# RetroModern

A custom 3D game engine and editor that combines authentic PlayStation-era visuals with modern rendering, built to be approachable for people making their first game.

**Authentic retro visuals. Modern functionality. Accessible development.**

## Status

RetroModern has finished **Phase 1 (core application)**. Both executables open an OpenGL 4.5 window and draw a test triangle; keyboard, mouse and gamepad input work through named actions. The editor has **no user interface yet** (that is Phase 5), and there is no scene, camera or asset loading yet (Phases 2–6). See [ROADMAP.md](ROADMAP.md) for what exists and what is planned, and [ENGINE_ARCHITECTURE.md](ENGINE_ARCHITECTURE.md) for how the engine is organised.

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

- `Build\windows-debug\Runtime\RetroModernRuntime.exe` — press **Space** (gamepad **A/Cross**) to change the background colour, **Escape** (gamepad **Back**) to quit.
- `Build\windows-debug\Editor\RetroModernEditor.exe` — currently just a window with the test triangle; close it with the window's **X** button.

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
