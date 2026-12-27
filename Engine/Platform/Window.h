// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Platform/Window.h
//  Description: An OS window with an OpenGL 4.5 core context. Provides the GL function loader for the renderer,
//               the drawable size in pixels, buffer swapping and a check that the client area shows the frame.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Result.h"

#include <cstdint>
#include <memory>
#include <span>
#include <string>

struct SDL_Window;
struct SDL_GLContextState;

namespace rm
{

struct WindowDesc
{
    std::string title = "RetroModern";
    // The size at 100% display scaling. The window is created this size times the primary display's scale, limited
    // to 90% of the display's usable area, and centred.
    uint32_t width = 1280;
    uint32_t height = 720;
    bool resizable = true;
    bool vsync = true;
    bool hidden = false;
    bool surfacePresentation = false;
    // Requests a debug GL context so the driver reports errors and warnings through the renderer's log.
    bool debugContext = false;
};

struct PixelSize
{
    uint32_t width = 0;
    uint32_t height = 0;
};

class Window
{
    struct PrivateTag
    {
    };

public:
    // Requires an initialised Platform. Creates the window and makes its GL context current on this thread.
    [[nodiscard]] static Result<std::unique_ptr<Window>> create(const WindowDesc& desc);

    Window(PrivateTag, SDL_Window* window, SDL_GLContextState* context);
    ~Window();

    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;
    Window(Window&&) = delete;
    Window& operator=(Window&&) = delete;

    // Size of the drawable area in pixels (accounts for display scaling). Zero while minimised.
    [[nodiscard]] PixelSize pixelSize() const;
    // Drawable pixels per window coordinate, for mapping mouse events to the framebuffer.
    [[nodiscard]] float pixelDensity() const;

    // The scale of the display the window is on, as set in the operating system (1.5 at 150%); 1 if unknown. Window
    // and pixel sizes are not scaled by it, so UI drawn in pixels must multiply its sizes by it.
    [[nodiscard]] float displayScale() const;

    void setTitle(const std::string& title);
    void show();
    void swapBuffers();
    [[nodiscard]] bool presentSurface(std::span<const uint32_t> pixels, PixelSize size);
    // After a native swap, true when the OpenGL front buffer has colour and the Windows client area is still black.
    [[nodiscard]] bool clientStayedBlack() const;
    // True when the Windows client area shows a non-black pixel. False while the frame is black or cannot be read.
    [[nodiscard]] bool clientShowsFrame() const;

    // While captured the mouse cursor is hidden and held in the window, and only its movement is reported (see
    // InputState::mouseDelta), so the player can turn without limit.
    void setMouseCaptured(bool captured);

    // The SDL_Window and its SDL_GLContext, for libraries that need them (the editor's UI backends).
    [[nodiscard]] void* nativeWindow() const { return m_window; }
    [[nodiscard]] void* nativeGLContext() const { return m_context; }

    // Matches the renderer's ProcAddressLoader signature. Valid while a Window's GL context is current.
    [[nodiscard]] static void* getGLProcAddress(const char* name);

private:
    SDL_Window* m_window = nullptr;
    SDL_Window* m_offscreen = nullptr;
    SDL_GLContextState* m_context = nullptr;
};

} // namespace rm
