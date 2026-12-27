// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-19
//  File:        Engine/Application/GuestWorld.h
//  Description: Runs a second project inside a host world and shows its image in the host's documents.
// =====================================================================================================================

#pragma once

#include "Engine/Audio/AudioWorld.h"
#include "Engine/Input/InputState.h"
#include "Engine/Scripting/ScriptWorld.h"

#include <cstdint>
#include <memory>
#include <optional>

namespace rm
{

class ProjectWorld;
class Renderer;

// The project a host's scripts start with rm.guest.start. It keeps its own assets, scene, physics, audio and Lua state
// and renders into its own target, which host pages show through the image guest.view. The two worlds' scripts talk
// through rm.guest and rm.host messages.
class GuestWorld
{
public:
    // Above the editor's view and thumbnail targets.
    static constexpr uint32_t kTarget = 0x20000;
    static constexpr uint32_t kWidth = 1014;
    static constexpr uint32_t kHeight = 570;

    GuestWorld();
    ~GuestWorld();
    GuestWorld(const GuestWorld&) = delete;
    GuestWorld& operator=(const GuestWorld&) = delete;

    // Acts on the latest request of `host`'s scripts and tells them whether a guest runs. `renderer` must outlive the
    // guest.
    void service(ScriptWorld& host, Renderer& renderer, AudioOutput audio);
    void stop();
#if defined(RM_ENABLE_ASSERTS)
    [[nodiscard]] ProjectWorld* active() const { return m_world.get(); }
#endif
    [[nodiscard]] bool running() const { return m_world != nullptr; }

    void fixedUpdate(float seconds);
    // Call after `host`'s scripts updated. Moves the host's messages in, steps the guest and moves its messages out.
    // The guest gets `input`, and `hostPointer`'s button over the guest.view image, only while the host's scripts focus
    // it; otherwise nothing is pressed.
    void update(ScriptWorld& host, float seconds, const InputState& input, std::optional<ScriptPointer> hostPointer);
    // Draws the guest into kTarget and returns whether it did. Call before the host's documents are prepared, and tell
    // them with WorldScreens::viewRendered so pages showing guest.view redraw.
    bool render(Renderer& renderer, float alpha);

private:
    std::unique_ptr<ProjectWorld> m_world;
    InputState m_input;
    std::optional<ScriptPointer> m_pointer;
    Renderer* m_renderer = nullptr;
    bool m_shown = false;
};

} // namespace rm
