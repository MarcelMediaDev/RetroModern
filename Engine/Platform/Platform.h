// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Platform/Platform.h
//  Description: Owns the platform layer (SDL3) for the lifetime of the application: initialisation, the per-frame
//               event pump that feeds InputState, gamepad connection tracking and well-known directories.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Result.h"

#include <filesystem>
#include <memory>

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

    // Directory containing the running executable (engine data such as shaders is deployed beside it).
    [[nodiscard]] std::filesystem::path executableDirectory() const;

private:
    struct Gamepads;
    std::unique_ptr<Gamepads> m_gamepads;
};

} // namespace rm
