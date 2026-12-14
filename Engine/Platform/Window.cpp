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

#include <algorithm>
#include <cmath>
#include <utility>

namespace rm
{

namespace
{

std::pair<int, int> scaledWindowSize(const WindowDesc& desc)
{
    const SDL_DisplayID display = SDL_GetPrimaryDisplay();
    float scale = display != 0 ? SDL_GetDisplayContentScale(display) : 0.0f;
    if (scale <= 0.0f)
    {
        scale = 1.0f;
    }
    int width = static_cast<int>(std::lround(static_cast<float>(desc.width) * scale));
    int height = static_cast<int>(std::lround(static_cast<float>(desc.height) * scale));
    // The size excludes the title bar and borders, so leave room for them.
    constexpr float kMaxUsableFraction = 0.9f;
    if (SDL_Rect usable{}; display != 0 && SDL_GetDisplayUsableBounds(display, &usable))
    {
        width = std::min(width, static_cast<int>(static_cast<float>(usable.w) * kMaxUsableFraction));
        height = std::min(height, static_cast<int>(static_cast<float>(usable.h) * kMaxUsableFraction));
    }
    return {std::max(width, 1), std::max(height, 1)};
}

} // namespace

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
    if (desc.hidden || desc.surfacePresentation)
    {
        flags |= SDL_WINDOW_HIDDEN;
    }

    const auto [width, height] = scaledWindowSize(desc);
    SDL_Window* window = SDL_CreateWindow(desc.title.c_str(), width, height, flags);
    if (window == nullptr)
    {
        return makeError(ErrorCode::Internal, "Could not create window: {}", SDL_GetError());
    }
    SDL_SetWindowPosition(window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);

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

    auto result = std::make_unique<Window>(PrivateTag{}, window, context);
    if (desc.surfacePresentation)
    {
        SDL_SetHint(SDL_HINT_FRAMEBUFFER_ACCELERATION, "0");
        SDL_Window* display = SDL_CreateWindow(desc.title.c_str(), width, height, flags & ~SDL_WINDOW_OPENGL);
        if (!display)
        {
            return makeError(ErrorCode::Internal, "Cannot create display window: {}", SDL_GetError());
        }
        result->m_offscreen = window;
        result->m_window = display;
        if (!desc.hidden)
        {
            SDL_ShowWindow(display);
        }
    }
    return result;
}

Window::Window(PrivateTag, SDL_Window* window, SDL_GLContextState* context)
    : m_window(window)
    , m_context(context)
{
}

Window::~Window()
{
    SDL_GL_DestroyContext(m_context);
    if (m_offscreen)
    {
        SDL_DestroyWindow(m_offscreen);
    }
    SDL_DestroyWindow(m_window);
}

float Window::pixelDensity() const
{
    const float density = SDL_GetWindowPixelDensity(m_window);
    return density > 0.0f ? density : 1.0f;
}

float Window::displayScale() const
{
    const float scale = SDL_GetWindowDisplayScale(m_window);
    return scale > 0.0f ? scale : 1.0f;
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

bool Window::presentSurface(std::span<const uint32_t> pixels, PixelSize size)
{
    SDL_Surface* surface = SDL_GetWindowSurface(m_window);
    if (!surface || surface->w != static_cast<int>(size.width) || surface->h != static_cast<int>(size.height) ||
        pixels.size() != static_cast<size_t>(size.width) * size.height)
    {
        return false;
    }
    const int stride = surface->w * 4;
    const auto* top = pixels.data() + pixels.size() - size.width;
    return SDL_ConvertPixels(surface->w, surface->h, SDL_PIXELFORMAT_BGRA32, top, -stride, surface->format,
                             surface->pixels, surface->pitch) && SDL_UpdateWindowSurface(m_window);
}

void Window::setMouseCaptured(bool captured)
{
    SDL_SetWindowRelativeMouseMode(m_window, captured);
}

void* Window::getGLProcAddress(const char* name)
{
    return reinterpret_cast<void*>(SDL_GL_GetProcAddress(name));
}

} // namespace rm
