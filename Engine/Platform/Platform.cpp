// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Platform/Platform.cpp
//  Description: SDL3 initialisation, event pumping, gamepad hot-plug handling, directories and file dialogs.
// =====================================================================================================================

#include "Engine/Platform/Platform.h"

#include "Engine/Core/FileSystem.h"
#include "Engine/Core/Log.h"
#include "Engine/Input/InputState.h"
#include "Engine/Input/SdlInputTranslation.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <atomic>
#include <cctype>
#include <format>
#include <mutex>
#include <string>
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

// The system calls back with a dialog's result on a thread of its choosing; results wait here until pollEvents()
// hands them over on the main thread.
struct Platform::Dialogs
{
    struct Outcome
    {
        PathCallback onChosen;
        std::filesystem::path path;
        std::string error; // not empty when the dialog failed
    };

    // Owned by SDL from the call that opens the dialog until its callback, which deletes it.
    struct Request
    {
        std::shared_ptr<Dialogs> dialogs;
        PathCallback onChosen;
        std::string filterName;
        std::string pattern;
        std::string startFolder;
        SDL_DialogFileFilter filter{};
    };

    std::mutex mutex;
    std::vector<Outcome> finished;

    static void SDLCALL onDone(void* userData, const char* const* files, int /*filter*/)
    {
        const std::unique_ptr<Request> request(static_cast<Request*>(userData));
        Outcome outcome{.onChosen = std::move(request->onChosen), .path = {}, .error = {}};
        if (files == nullptr)
        {
            outcome.error = SDL_GetError();
        }
        else if (files[0] == nullptr)
        {
            return; // cancelled
        }
        else
        {
            outcome.path = pathFromUtf8(files[0]);
        }
        const std::scoped_lock lock(request->dialogs->mutex);
        request->dialogs->finished.push_back(std::move(outcome));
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
    , m_dialogs(std::make_shared<Dialogs>())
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

    std::vector<Dialogs::Outcome> finished;
    {
        const std::scoped_lock lock(m_dialogs->mutex);
        finished.swap(m_dialogs->finished);
    }
    for (const Dialogs::Outcome& outcome : finished)
    {
        if (!outcome.error.empty())
        {
            RM_LOG_WARN("Platform", "The file dialog failed: {}", outcome.error);
        }
        else if (outcome.onChosen)
        {
            outcome.onChosen(outcome.path);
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

Result<void> Platform::launchWithFile(const std::filesystem::path& program, const char* option,
                                      const std::filesystem::path& file) const
{
    if (!program.is_absolute() || !option || !*option || file.empty())
    {
        return makeError(ErrorCode::InvalidArgument, "Expected an absolute executable path, an option and a file");
    }
    std::error_code error;
    const auto absolute = std::filesystem::absolute(file, error);
    if (error || !std::filesystem::is_regular_file(absolute, error))
    {
        return makeError(ErrorCode::NotFound, "Cannot open {}", pathToUtf8(file));
    }
    const auto executable = pathToUtf8(program);
    const auto argument = pathToUtf8(absolute);
    const char* args[] = {executable.c_str(), option, argument.c_str(), nullptr};
    SDL_Process* process = SDL_CreateProcess(args, false);
    if (!process)
    {
        return makeError(ErrorCode::IoError, "Cannot launch {} ({})", executable, SDL_GetError());
    }
    SDL_DestroyProcess(process); // Release our handle. The child owns its lifetime.
    return {};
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

std::filesystem::path Platform::documentsDirectory() const
{
    const char* documents = SDL_GetUserFolder(SDL_FOLDER_DOCUMENTS);
    if (documents == nullptr)
    {
        RM_LOG_WARN("Platform", "SDL_GetUserFolder failed ({}); there is no documents folder", SDL_GetError());
        return {};
    }
    return pathFromUtf8(documents);
}

void Platform::showOpenFileDialog(std::string_view filterName, std::string_view extension, PathCallback onChosen)
{
    if (extension.starts_with('.'))
    {
        extension.remove_prefix(1);
    }
    auto request = std::make_unique<Dialogs::Request>(Dialogs::Request{.dialogs = m_dialogs,
                                                                       .onChosen = std::move(onChosen),
                                                                       .filterName = std::string(filterName),
                                                                       .pattern = std::string(extension),
                                                                       .startFolder = {},
                                                                       .filter = {}});
    request->filter = SDL_DialogFileFilter{.name = request->filterName.c_str(), .pattern = request->pattern.c_str()};
    Dialogs::Request* owned = request.release();
    SDL_ShowOpenFileDialog(&Dialogs::onDone, owned, nullptr, &owned->filter, 1, nullptr, false);
}

void Platform::showOpenFolderDialog(const std::filesystem::path& startFolder, PathCallback onChosen)
{
    auto request = std::make_unique<Dialogs::Request>(Dialogs::Request{.dialogs = m_dialogs,
                                                                       .onChosen = std::move(onChosen),
                                                                       .filterName = {},
                                                                       .pattern = {},
                                                                       .startFolder = pathToUtf8(startFolder),
                                                                       .filter = {}});
    Dialogs::Request* owned = request.release();
    SDL_ShowOpenFolderDialog(&Dialogs::onDone, owned, nullptr,
                             owned->startFolder.empty() ? nullptr : owned->startFolder.c_str(), false);
}

bool Platform::openFileWithDefaultProgram(const std::filesystem::path& file) const
{
    std::error_code error;
    if (!std::filesystem::is_regular_file(file, error))
    {
        RM_LOG_WARN("Platform", "Cannot open {}: there is no such file", pathToUtf8(file));
        return false;
    }
    // A file URL: slashes and the usual path characters stay, every other byte (spaces, non-ASCII text) is %XX.
    const std::string path = pathToUtf8(std::filesystem::absolute(file, error).generic_string());
    std::string url = "file:///";
    for (const char c : path)
    {
        const auto byte = static_cast<unsigned char>(c);
        if (std::isalnum(byte) != 0 || c == '/' || c == ':' || c == '-' || c == '_' || c == '.' || c == '~')
        {
            url.push_back(c);
        }
        else
        {
            url += std::format("%{:02X}", byte);
        }
    }
    if (!SDL_OpenURL(url.c_str()))
    {
        RM_LOG_WARN("Platform", "Cannot open {} ({})", pathToUtf8(file), SDL_GetError());
        return false;
    }
    return true;
}

} // namespace rm
