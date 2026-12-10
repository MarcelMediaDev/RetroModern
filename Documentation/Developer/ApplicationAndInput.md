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
6. A `FrameView` is prepared with the window size and clear colour, `onRender(frame)` sets its camera and draw list and the renderer draws it. Then `onRenderOverlay()` can draw on top (the editor draws its interface there), and the frame is presented. See [Renderer.md](Renderer.md).

Libraries that need SDL's own events and handles (the editor's Dear ImGui backends) get them without including SDL: `platform().setEventHook(function)` is called with every `SDL_Event` (as a `const void*`) before the engine handles it, and `window().nativeWindow()` / `nativeGLContext()` return the `SDL_Window` and its GL context as `void*`. See [Editor.md](Editor.md).

`platform().executableDirectory()` is the folder of the running executable (deployed engine data such as shaders). `platform().userDataDirectory("Editor")` is the current user's settings folder for that application (`%APPDATA%/RetroModern/Editor` on Windows), created when missing; it is empty, with a warning, when the system has none. `platform().documentsDirectory()` is the user's documents folder.

`platform().showOpenFileDialog(filterName, ".ext", callback)` and `showOpenFolderDialog(startFolder, callback)` open the system's dialogs and return at once. The system reports the choice on a thread of its own; the platform queues it and calls `callback(path)` from the next `pollEvents()` on the main thread. Cancelling calls nothing; failures are logged.

Closing the window (or the system asking the program to quit) calls the virtual `Application::onCloseRequested()`, which quits by default; the editor overrides it to ask about unsaved changes and calls `requestQuit()` afterwards.

While the window is minimised, rendering is skipped and the loop sleeps briefly to avoid using CPU and GPU for nothing.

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
