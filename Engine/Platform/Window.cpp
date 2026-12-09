// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Platform/Window.cpp
//  Description: SDL3 window and OpenGL 4.5 core context creation.
// =====================================================================================================================

#include "Engine/Platform/Window.h"

#include "Engine/Core/Log.h"

#include <SDL3/SDL.h>

namespace rm
{

Result<std::unique_ptr<Window>> Window::create(const WindowDesc& desc)
{
    SDL_GL_ResetAttributes();
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 5);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, desc.debugContext ? SDL_GL_CONTEXT_DEBUG_FLAG : 0);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);

    SDL_WindowFlags flags = SDL_WINDOW_OPENGL | SDL_WINDOW_HIGH_PIXEL_DENSITY;
    if (desc.resizable)
    {
        flags |= SDL_WINDOW_RESIZABLE;
    }
    if (desc.hidden)
    {
        flags |= SDL_WINDOW_HIDDEN;
    }

    SDL_Window* window =
        SDL_CreateWindow(desc.title.c_str(), static_cast<int>(desc.width), static_cast<int>(desc.height), flags);
    if (window == nullptr)
    {
        return makeError(ErrorCode::Internal, "Could not create window: {}", SDL_GetError());
    }

    SDL_GLContext context = SDL_GL_CreateContext(window);
    if (context == nullptr)
    {
        const std::string reason = SDL_GetError();
        SDL_DestroyWindow(window);
        return makeError(ErrorCode::Unsupported, "Could not create an OpenGL 4.5 core context: {}", reason);
    }

    if (!SDL_GL_SetSwapInterval(desc.vsync ? 1 : 0))
    {
        RM_LOG_WARN("Platform", "Could not set swap interval: {}", SDL_GetError());
    }

    return std::make_unique<Window>(PrivateTag{}, window, context);
}

Window::Window(PrivateTag, SDL_Window* window, SDL_GLContextState* context)
    : m_window(window)
    , m_context(context)
{
}

Window::~Window()
{
    SDL_GL_DestroyContext(m_context);
    SDL_DestroyWindow(m_window);
}

PixelSize Window::pixelSize() const
{
    int width = 0;
    int height = 0;
    if (!SDL_GetWindowSizeInPixels(m_window, &width, &height) || (SDL_GetWindowFlags(m_window) & SDL_WINDOW_MINIMIZED))
    {
        return {};
    }
    return {static_cast<uint32_t>(width), static_cast<uint32_t>(height)};
}

void Window::setTitle(const std::string& title)
{
    SDL_SetWindowTitle(m_window, title.c_str());
}

void Window::show()
{
    SDL_ShowWindow(m_window);
}

void Window::swapBuffers()
{
    SDL_GL_SwapWindow(m_window);
}

void* Window::getGLProcAddress(const char* name)
{
    return reinterpret_cast<void*>(SDL_GL_GetProcAddress(name));
}

} // namespace rm
