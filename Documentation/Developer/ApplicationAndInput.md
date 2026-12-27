# Application lifecycle, platform and input

This page explains how a RetroModern program starts, runs its frame loop and reads input. It covers the code added in Phase 1.

## Overview

Both executables (`RetroModernRuntime` and `RetroModernEditor`) are subclasses of `rm::Application` (`Engine/Application/Application.h`). The base class owns the platform layer, window, renderer, input and frame clock; a subclass only fills in the hooks it needs.

## Startup and shutdown

`Application::run()` performs these steps, stopping with a logged error if any of them fails:

1. Initialise SDL (`rm::Platform::initialize`). Only one `Platform` may exist at a time.
2. Open the log file `Logs/<name>.log` next to the executable. The file is recreated on every start.
3. Create the window with an OpenGL 4.5 core context. Debug and dev builds request a debug context so driver messages appear in the log under the `GL` category.
4. Create the renderer. Shaders are loaded from the `Shaders/` folder next to the executable; the build copies `Engine/Renderer/Shaders/` there automatically.
5. Call `onInit()`. Returning an error aborts startup.

On exit, `onShutdown()` runs first, then everything is destroyed in reverse order.

## The frame loop

Each frame:

1. Input from the previous frame becomes "previous state", so `wasPressed` / `wasReleased` work.
2. SDL events are processed. Closing the window or calling `requestQuit()` ends the loop.
3. The frame clock measures the time since the last frame. Long pauses (breakpoints, window dragging) are clamped to 0.25 seconds.
4. `onFixedUpdate(step)` runs zero or more times at a fixed rate (60 Hz by default, `ApplicationDesc::fixedStepSeconds`). If the program falls far behind, at most 8 steps run and the rest of the backlog is dropped. Physics will use this hook.
5. `onUpdate(deltaSeconds)` runs once per frame.
   If a queued scene change succeeds, the player and editor resume the frame clock at the start of the new scene's zero-time script update. The next delta includes drawing the first frame and excludes the preceding load. The monitor still measures the entire transition in wall time.
6. A `FrameView` is prepared with the window size and clear colour, `onRender(frame)` sets its camera and draw list and the renderer draws it. Then `onRenderOverlay()` can draw on top (the editor draws its interface there), and the frame is presented. See [Renderer.md](Renderer.md).

Libraries that need SDL's own events and handles (the editor's Dear ImGui backends) get them without including SDL: `platform().setEventHook(function)` is called with every `SDL_Event` (as a `const void*`) before the engine handles it, and `window().nativeWindow()` / `nativeGLContext()` return the `SDL_Window` and its GL context as `void*`. See [Editor.md](Editor.md).

`platform().executableDirectory()` is the folder of the running executable (deployed engine data such as shaders). `platform().userDataDirectory("Editor")` is the current user's settings folder for that application (`%APPDATA%/RetroModern/Editor` on Windows), created when missing; it is empty, with a warning, when the system has none. `platform().documentsDirectory()` is the user's documents folder.

`platform().showOpenFileDialog(filterName, ".ext", callback)` and `showOpenFolderDialog(startFolder, callback)` open the system's dialogs and return at once. The system reports the choice on a thread of its own; the platform queues it and calls `callback(path)` from the next `pollEvents()` on the main thread. Cancelling calls nothing; failures are logged.

Closing the window (or the system asking the program to quit) calls the virtual `Application::onCloseRequested()`, which quits by default; the editor overrides it to ask about unsaved changes and calls `requestQuit()` afterwards.

While the window is minimised, rendering is skipped and the loop sleeps briefly to avoid using CPU and GPU for nothing.

## Development input

The Debug and Dev bridge command `engine.simulate_input` applies validated controls to the gameplay InputState after platform polling. Its parameters are `kind`, optional `control`, and the coordinates or values in the table below. While paused, each accepted command advances one update. The development helper never sends desktop events or types into another application. It affects gameplay and screens that consume the same snapshot. It does not drive ImGui through the SDL event hook.

| kind | control | x and y |
| --- | --- | --- |
| key | Space, W, Enter or another input key | x is 1 for down or 0 for up |
| mouse | Left, Middle, Right, X1 or X2 | x is 1 for down or 0 for up |
| gamepad | South, Start or another positional button | x is 1 for down or 0 for up |
| move | empty | Absolute window coordinates |
| delta, wheel | empty | Add to this frame's motion or scroll |
| axis | LeftX, LeftY, RightX, RightY, LeftTrigger, RightTrigger | x ranges from -1 to 1 for sticks and 0 to 1 for triggers |
| reset | empty | Releases simulated controls |

Apply down and up on separate simulation frames to observe both edges. The last absolute position persists. A reset restores simulated axes when unchanged by the player and disconnects a synthetic gamepad. A timeout clears simulated controls after 600 input frames with no accepted input command. Avoid competing physical and simulated input on the same control. The snapshot cannot distinguish a physical press during an existing simulated hold.

## Input

Code reads **actions** and **axes** by name rather than checking specific keys, so bindings can change without touching gameplay code. One action can have any number of keyboard, mouse and gamepad bindings.

Example from `Runtime/Application/RuntimeApplication.cpp`:

```cpp
InputMap& map = input().map();
map.bindAction("Quit", Key::Escape);
map.bindAction("Quit", GamepadButton::Back);
map.bindAction("ToggleSky", Key::Space);
map.bindAction("ToggleSky", GamepadButton::South);
```

```cpp
if (input().wasActionPressed("Quit"))
{
    requestQuit();
}
```

Axes return a value from -1 to 1 and combine key pairs (`KeyAxisBinding{Key::A, Key::D}`) with gamepad sticks (`GamepadAxisBinding{GamepadAxis::LeftX}`, with a 0.2 dead zone by default). Asking for an action or axis name that was never bound returns "not pressed" / 0 and logs a warning once, which catches typos.

Notes:

- Keys are identified by **physical position** (SDL scancodes), so `Key::W` is the same physical key on QWERTY and AZERTY keyboards. That suits movement controls.
- Gamepad buttons use positional names: `South` is A on Xbox and Cross on PlayStation.
- Only one gamepad is read at a time: the first one connected. Unplugging it switches to another connected gamepad if there is one.
- When the window loses focus, all held keys and buttons are released so nothing stays "stuck".
- SDL types never leave `Engine/Platform` and `Engine/Input`; `Tools/check_includes.py` enforces this.

**Not yet available:** bindings are set in code. Loading them from project settings and rebinding them in the editor come with the project system and editor (Phases 5–6).

## GPU selection

On machines with an integrated and a dedicated GPU, every executable exports the `NvOptimusEnablement` and `AmdPowerXpressRequestHighPerformance` symbols (`Engine/Platform/Windows/DiscreteGpuSelection.cpp`), which ask the NVIDIA/AMD drivers to use the dedicated GPU. The `[Renderer]` line in the log shows the GPU that was actually chosen.

## Troubleshooting

- **The program closes immediately.** Open `Logs/<name>.log` next to the executable; the reason is logged as an error.
- **"Failed to open shader file".** The `Shaders/` folder next to the executable is missing. Rebuild the target; the copy happens after linking.
- **"OpenGL 4.5 is required".** The GPU or driver is too old, or Windows selected a GPU without OpenGL 4.5 support. Update the graphics driver.

## Live runtime monitor

Press **F8** in the standalone player to show or hide the monitor. It stays on across scene changes. **F7** holds or resumes the display while play continues. **F6** pins the slowest recent frame and highlights its graph column in white. Press it again to resume. During a transition, the pinned view separates file parsing, asset import and scene setup. Other frames show a closer look at CPU rendering.

**F4** opens the Render CPU page directly or switches between it and the overview. The eight bars divide the overview's Render row into CPU wall time per stage. Amber marks the largest share. Culling and object uploads have a separate row. Readback and window presentation also sit outside Render. The window title's render CPU number includes culling.

The lower bars zoom in on the opaque and transparent mesh loops. Material includes shader and texture binding. Mesh + UBO includes vertex array and object uniform binding. Draw submit includes range assembly and driver draw calls. Percentages use the full Render row as their denominator. The counts show the latest frame's colour draws, total triangles and material binds. These timings overlap the upper bars. Only the live F4 page requests per-draw clocks. They add some overhead, so switch back with F4 to check the baseline. Holding a frame that predates detailed timing still shows the eight stages.

On the live F4 page, **F3** compares the standard path (DIR) with fine triangle filtering (FLT). At a stationary view let the numbers settle, switch once and compare total frame time with the previous time in amber. Cull/sort includes the filter cost. The average restarts when switching. Scene changes and closing the monitor clear the comparison. F3 is inactive while a sample is held. The selection stays active after hiding the monitor.

The optional `--triangles filtered` launch setting starts in FLT. It can help when submission scales with triangle count and adds CPU work on machines that already submit geometry quickly. The player presents with an uncapped OpenGL window swap by default, so the CPU surface transfer is skipped and readback stays zero. Swap may still wait for the graphics driver. If the first frames show colour in the OpenGL buffer and black in the window, the player logs the GPU and restarts with `--display surface`. Use `--display surface` to force the compatibility window, `--display native` to force the swap with no restart, and `--triangles standard` for regular drawing.

The CMake option `RM_RUNTIME_LAPTOP_DEFAULTS` defaults to OFF. Enabling it starts the standalone player with fine triangle filtering. Both builds use native presentation unless the window stays black or the player is launched with `--display surface`. Restore the option to OFF when reusing the build directory for a regular release.

Surface presentation reads back the internal image on nearest-filtered, fixed-aspect frames up to 480 lines when the output rectangle is at least twice as large on each axis. Window expansion and black bars are counted under Present. Readback at 427 × 240 transfers 409,920 bytes per frame. When any active world screen with a valid document material is collected, the compact transfer uses four times the scene width and height to keep the document pass. For 427 × 240 this is 1708 × 960. This transfer carries both the 240-line world and the 480-line document grid at whole multiples. If the larger transfer would reach or exceed the output rectangle on either axis, use the normal window-size transfer instead. The scene keeps its original internal resolution in both cases. Exact boundaries between two texels can round differently from a driver blit.

Editor textures, bilinear output and frames with window-resolution UI use the full transfer. This includes the live monitor. Hide it with F8 and read the title bar for normal play FPS. A visible monitor is useful for comparing scene submissions but increases transfer cost.

The live numbers average the last 450 ms of the current scene. The graph and peak cover up to six seconds or 4,096 frames, whichever fits. Each column preserves its slowest frame. Amber marks over 16.67 ms and red marks over 33.33 ms. The graph saturates near 67 ms and the peak shows the full duration. Draw and triangle counts include the overlay. The cut count compares rejected draws to submitted candidates.

TOP flags a large measured stage for investigation. CPU time excludes the separately displayed readback and presentation. Readback includes waiting for GPU work and copying the image. GPU timestamps can overlap CPU work, so adding the columns double counts time. The monitor matches available timestamps to earlier frames and can flag a GPU pass when GPU time explains most of a long wait. Pending results are excluded from GPU averages. No monitor data is written to disk.

### Automated benchmark

For a repeatable frame count, run `TNRF.exe --profile-frames 1800` in the extracted playtest or `RetroModernRuntime.exe --project Projects/TNRF/TNRF.rmproject --profile-frames 1800`. The player quits after the requested number of presented frames. Initial project startup precedes frame recording. Minimized and dropped frames have no rows.

Open matching `Logs/Profile-*.txt` and `.csv` files next to the executable. Each scene segment has a numeric ID, percentiles and five slowest frames. CSV scene time is the script clock. The 60 Hz budget is 16.67 ms. Frame time runs from event polling through presentation. Renderer CPU includes preparation, shadow submission, scene drawing and finishing. Readback can block on the GPU. Presentation measures the window surface update or buffer swap. GPU queries arrive several frames later and overlap the CPU. GPU grid time also covers transparent windows and wireframe. Project scopes include fixed steps, scripting, physics, audio, geometry, scene building, UI and scene transitions. The built-in showcase has renderer and presentation timings only.
