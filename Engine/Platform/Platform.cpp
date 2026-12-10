// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Platform/Platform.cpp
//  Description: SDL3 initialisation, event pumping and gamepad hot-plug handling.
// =====================================================================================================================

#include "Engine/Platform/Platform.h"

#include "Engine/Core/Log.h"
#include "Engine/Input/InputState.h"
#include "Engine/Input/SdlInputTranslation.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <atomic>
#include <vector>

namespace rm
{

namespace
{

std::atomic<bool> g_platformAlive = false;

} // namespace

struct Platform::Gamepads
{
    std::vector<SDL_Gamepad*> open;
    SDL_JoystickID active = 0;

    ~Gamepads()
    {
        for (SDL_Gamepad* gamepad : open)
        {
            SDL_CloseGamepad(gamepad);
        }
    }

    void add(SDL_JoystickID id, InputState& input)
    {
        SDL_Gamepad* gamepad = SDL_OpenGamepad(id);
        if (gamepad == nullptr)
        {
            RM_LOG_WARN("Input", "Could not open gamepad {}: {}", id, SDL_GetError());
            return;
        }
        open.push_back(gamepad);
        RM_LOG_INFO("Input", "Gamepad connected: {}", SDL_GetGamepadName(gamepad));
        if (active == 0)
        {
            active = id;
            input.setGamepadConnected(true);
        }
    }

    void remove(SDL_JoystickID id, InputState& input)
    {
        const auto it =
            std::ranges::find_if(open, [id](SDL_Gamepad* gamepad) { return SDL_GetGamepadID(gamepad) == id; });
        if (it != open.end())
        {
            RM_LOG_INFO("Input", "Gamepad disconnected: {}", SDL_GetGamepadName(*it));
            SDL_CloseGamepad(*it);
            open.erase(it);
        }
        if (id == active)
        {
            input.setGamepadConnected(false);
            active = open.empty() ? 0 : SDL_GetGamepadID(open.front());
            if (active != 0)
            {
                input.setGamepadConnected(true);
            }
        }
    }
};

Result<std::unique_ptr<Platform>> Platform::initialize()
{
    if (g_platformAlive.exchange(true))
    {
        return makeError(ErrorCode::Internal, "Platform is already initialised");
    }
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD))
    {
        g_platformAlive = false;
        return makeError(ErrorCode::Internal, "SDL_Init failed: {}", SDL_GetError());
    }
    const int version = SDL_GetVersion();
    RM_LOG_INFO("Platform", "SDL {}.{}.{} initialised", SDL_VERSIONNUM_MAJOR(version), SDL_VERSIONNUM_MINOR(version),
                SDL_VERSIONNUM_MICRO(version));
    return std::make_unique<Platform>(PrivateTag{});
}

Platform::Platform(PrivateTag)
    : m_gamepads(std::make_unique<Gamepads>())
{
}

Platform::~Platform()
{
    m_gamepads.reset();
    SDL_Quit();
    g_platformAlive = false;
}

PlatformEvents Platform::pollEvents(InputState& input)
{
    PlatformEvents result;
    SDL_Event event;
    while (SDL_PollEvent(&event))
    {
        if (m_eventHook)
        {
            m_eventHook(&event);
        }
        if (applySdlKeyboardMouseEvent(event, input))
        {
            continue;
        }

        switch (event.type)
        {
        case SDL_EVENT_QUIT:
        case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
            result.quitRequested = true;
            break;
        case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
            result.windowResized = true;
            break;
        case SDL_EVENT_WINDOW_FOCUS_LOST:
            input.releaseAll();
            break;
        case SDL_EVENT_GAMEPAD_ADDED:
            m_gamepads->add(event.gdevice.which, input);
            break;
        case SDL_EVENT_GAMEPAD_REMOVED:
            m_gamepads->remove(event.gdevice.which, input);
            break;
        case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
        case SDL_EVENT_GAMEPAD_BUTTON_UP:
            if (event.gbutton.which == m_gamepads->active)
            {
                applySdlGamepadEvent(event, input);
            }
            break;
        case SDL_EVENT_GAMEPAD_AXIS_MOTION:
            if (event.gaxis.which == m_gamepads->active)
            {
                applySdlGamepadEvent(event, input);
            }
            break;
        default:
            break;
        }
    }
    return result;
}

std::filesystem::path Platform::executableDirectory() const
{
    const char* basePath = SDL_GetBasePath();
    if (basePath == nullptr)
    {
        RM_LOG_WARN("Platform", "SDL_GetBasePath failed ({}); using the working directory", SDL_GetError());
        return std::filesystem::current_path();
    }
    return std::filesystem::path(reinterpret_cast<const char8_t*>(basePath));
}

std::filesystem::path Platform::userDataDirectory(const char* application) const
{
    char* prefPath = SDL_GetPrefPath("RetroModern", application);
    if (prefPath == nullptr)
    {
        RM_LOG_WARN("Platform", "SDL_GetPrefPath failed ({}); user settings are not available", SDL_GetError());
        return {};
    }
    std::filesystem::path path(reinterpret_cast<const char8_t*>(prefPath));
    SDL_free(prefPath);
    return path;
}

} // namespace rm
