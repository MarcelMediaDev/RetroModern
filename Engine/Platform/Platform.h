// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Platform/Platform.h
//  Description: Owns the platform layer (SDL3) for the lifetime of the application: initialisation, the per-frame
//               event pump that feeds InputState, gamepad connection tracking, well-known directories and the
//               system's file and folder dialogs and opening files in their default program.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Result.h"

#include <filesystem>
#include <functional>
#include <memory>
#include <string_view>
#include <utility>

namespace rm
{

class InputState;

struct PlatformEvents
{
    bool quitRequested = false;
    bool windowResized = false;
};

class Platform
{
    struct PrivateTag
    {
    };

public:
    // Only one Platform may exist at a time.
    [[nodiscard]] static Result<std::unique_ptr<Platform>> initialize();

    explicit Platform(PrivateTag);
    ~Platform();

    Platform(const Platform&) = delete;
    Platform& operator=(const Platform&) = delete;
    Platform(Platform&&) = delete;
    Platform& operator=(Platform&&) = delete;

    // Processes all pending OS events, updating `input`. Call once per frame after InputState::beginFrame().
    PlatformEvents pollEvents(InputState& input);

    // Called by pollEvents() with every OS event (an SDL_Event) before the engine handles it, for libraries that need
    // the native events, such as the editor's UI. An empty function removes the hook.
    using NativeEventHook = std::function<void(const void* nativeEvent)>;
    void setEventHook(NativeEventHook hook) { m_eventHook = std::move(hook); }

    // Directory containing the running executable (engine data such as shaders is deployed beside it).
    [[nodiscard]] std::filesystem::path executableDirectory() const;

    // Start an independent process, passing a single file option without invoking a shell.
    [[nodiscard]] Result<void> launchWithFile(const std::filesystem::path& program, const char* option,
                                              const std::filesystem::path& file) const;

    // A folder for the current user's settings of `application` (on Windows `%APPDATA%/RetroModern/<application>`),
    // created when missing. Empty, with a warning, when the system cannot provide one.
    [[nodiscard]] std::filesystem::path userDataDirectory(const char* application) const;

    // The current user's documents folder. Empty, with a warning, when the system has none.
    [[nodiscard]] std::filesystem::path documentsDirectory() const;

    // Opens the system's dialog for choosing one existing file whose name ends in `extension` (for example
    // ".rmproject"), listed as `filterName`, and returns at once. When a file is chosen, `onChosen` is called with its
    // path from a later pollEvents(); it is not called when the dialog is cancelled or fails (failures are logged).
    using PathCallback = std::function<void(const std::filesystem::path& path)>;
    void showOpenFileDialog(std::string_view filterName, std::string_view extension, PathCallback onChosen);
    // The same for choosing a folder, starting in `startFolder` when it is not empty.
    void showOpenFolderDialog(const std::filesystem::path& startFolder, PathCallback onChosen);

    // Opens an existing file in the program the system has for its type (a Lua file in the user's text editor), and
    // returns at once. False, with a warning, when the file does not exist or the system could not open it.
    [[nodiscard]] bool openFileWithDefaultProgram(const std::filesystem::path& file) const;

private:
    struct Gamepads;
    struct Dialogs;
    std::unique_ptr<Gamepads> m_gamepads;
    std::shared_ptr<Dialogs> m_dialogs;
    NativeEventHook m_eventHook;
};

} // namespace rm
