# Editor

This page explains how the editor (`RetroModernEditor`) is built, for contributors. It covers the first slice of Phase 5: the Dear ImGui interface, the theme and the dock area. Panels (viewport, hierarchy, inspector, console) follow in the next slices; see `ROADMAP.md`.

## Overview

The editor is an `rm::Application` like the runtime (see [ApplicationAndInput.md](ApplicationAndInput.md)). It draws the scene with the same renderer, then draws its interface on top with [Dear ImGui](https://github.com/ocornut/imgui) (docking branch). All editor code lives in `Editor/`; the runtime never links it.

| Part | File | Job |
|---|---|---|
| `ImGuiLayer` | `Editor/UI/ImGuiLayer.h` | Owns the ImGui context and its SDL3 and OpenGL3 backends; starts and finishes each UI frame. |
| `EditorTheme` | `Editor/UI/Theme.h` | Design tokens: colours, spacing, rounding, font. `applyTheme()` maps them onto ImGui's style. |
| `Dockspace` | `Editor/UI/Dockspace.h` | The dock area that fills the window below the main menu, and the default layout. |
| `EditorApplication` | `Editor/Application/EditorApplication.h` | Wires these together and draws the main menu. |

## How a frame is drawn

1. `Platform::pollEvents` passes every SDL event to the hook the editor installed in `onInit()`, which forwards it to `ImGuiLayer::processEvent`. The same events still reach the engine's input.
2. `onRender` fills the frame from the scene as before; the renderer draws it into the window.
3. `onRenderOverlay` runs `ImGuiLayer::beginFrame()`, the main menu, `Dockspace::draw()` and `ImGuiLayer::endFrame()`, which draws the interface into the window's back buffer on top of the scene.

The ImGui backends are compiled by vcpkg (`imgui` features `sdl3-binding` and `opengl3-binding`); the editor only includes `imgui_impl_sdl3.h` and `imgui_impl_opengl3.h`, which declare the SDL types themselves, so no SDL header is included outside `Engine/Platform`. The OpenGL3 backend saves and restores the OpenGL state it changes.

## Theme

Panels take every colour and size from the tokens of `defaultTheme()` (for example `colors.warning`, `framePadding`) instead of writing literals. The theme is dark with a teal accent. The UI font is Segoe UI at 17 px (`C:/Windows/Fonts/segoeui.ttf`); when that file does not exist, ImGui's built-in font is used.

## Layout

The dock area covers the window below the main menu. Its centre lets the frame behind it show through. The default layout puts the Hierarchy on the left, the Inspector on the right, the Console at the bottom and the Viewport in the middle (window names in `panel_names`, `Editor/UI/Dockspace.h`); those areas stay invisible until the panels exist.

ImGui saves the layout and window positions to `Settings/EditorLayout.ini` next to the executable and restores it on the next start. **View → Reset Layout** brings back the default layout. If the folder cannot be created, a warning is logged and the layout is not saved.

## Menus

- **File → Exit** closes the editor.
- **View → Reset Layout** restores the default layout.

## Troubleshooting

- **The text looks pixelated**: Segoe UI was not found and ImGui's small built-in font is used.
- **Panels are in odd places after an update**: use **View → Reset Layout**, or delete `Settings/EditorLayout.ini`.
- **The editor closes at startup**: check `Logs/RetroModernEditor.log`; a failed ImGui backend start is logged as an error.

## Not yet available

- Panels, the scene viewport, selection, gizmos, undo and play mode (later Phase 5 slices).
- Scaling the interface for high-DPI displays: the font size is fixed.
- Saving the layout per user (it is saved beside the executable); workspaces with their own layouts come in slice 6.
