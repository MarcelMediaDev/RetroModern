// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Application/PlayMode.h
//  Description: Play-in-editor: runs the game on a copy of the edited scene, made by saving and loading it, and
//               discards the copy when playing stops, so nothing done while playing changes the edited scene.
// =====================================================================================================================

#pragma once

#include "Engine/Application/GuestWorld.h"
#include "Engine/Application/ShowcaseScene.h"
#include "Engine/Audio/AudioWorld.h"
#include "Engine/Core/FrameClock.h"
#include "Engine/Core/Result.h"
#include "Engine/Gameplay/PlayerControllers.h"
#include "Engine/Scripting/ScriptWorld.h"

#include <filesystem>
#include <memory>
#include <optional>
#include <string>

namespace rm
{
class ComponentRegistry;
class GeometrySystem;
class InputState;
class PhysicsWorld;
class Renderer;
class ResourceRegistry;
class Scene;

namespace geometry
{
class GeometryLibrary;
class TerrainLibrary;
} // namespace geometry
} // namespace rm

namespace rm::editor
{

class PlayMode
{
public:
    PlayMode();
    ~PlayMode();
    PlayMode(const PlayMode&) = delete;
    PlayMode& operator=(const PlayMode&) = delete;

    // Copies `scene` through the scene file format (so the copy is what a saved and reloaded scene would be) and runs
    // a copy of `logic` on it, with its sounds played from `resources` (which must outlive the session) and its scripts
    // read from the project in `projectRoot` (empty when no project is open, so scripts cannot be found). Fails,
    // without starting, when the copy cannot be loaded. Does nothing while playing.
    [[nodiscard]] Result<void> start(const Scene& scene, const ComponentRegistry& registry, const ShowcaseScene& logic,
                                     const ResourceRegistry& resources, std::filesystem::path projectRoot,
                                     AudioOutput audio = AudioOutput::Device);
    // Discards the copy and everything that happened to it.
    void stop();

    [[nodiscard]] bool isPlaying() const { return m_scene != nullptr; }
    [[nodiscard]] bool isPaused() const { return m_paused; }
    void setPaused(bool paused);

    // Ends the scripts (onDestroy) and starts them again from the files on disk (onCreate, onStart): scripts that were
    // changed take effect. What the scripts did to the scene stays; what they remembered (variables) is lost. Does
    // nothing while not playing.
    void reloadScripts();
#if defined(RM_ENABLE_ASSERTS)
    [[nodiscard]] ScriptWorld* scripts() const { return m_scripts.get(); }
#endif

    // The running copy. Only valid while playing.
    [[nodiscard]] Scene& scene();
    [[nodiscard]] const Scene& scene() const;

    // Whether the running copy has a player that takes input. Only valid while playing.
    [[nodiscard]] bool hasPlayer() const;
    [[nodiscard]] WorldScreens* screens() const { return m_scripts ? &m_scripts->screens() : nullptr; }
    [[nodiscard]] bool wantsRelativeMouse() const { return hasPlayer() || (m_scripts && m_scripts->wantsRelativeMouse()); }
    // Whether the running copy does something with the keys and the mouse: it has a player, or an object with a script
    // (which may read them). Only valid while playing.
    [[nodiscard]] bool wantsInput() const;

    // Advances the game by one frame unless paused: the scripts run (reading `keys`, null when nothing is pressed),
    // the players act on `input`, the player's target is found (E in `keys` uses it) and the sounds are brought in line
    // with the scene. On a scene change, return the start of the incoming scene's zero-time update.
    std::optional<FrameClock::Clock::time_point> update(float deltaSeconds, const PlayerInput& input = {},
                                                       const InputState* keys = nullptr,
                                                       std::optional<ScriptPointer> pointer = {});
    // Runs the scripts' fixed update, advances the physics by one fixed step and tells the scripts what happened in it,
    // unless paused.
    void fixedUpdate(float stepSeconds, const GeometrySystem& geometry, const geometry::GeometryLibrary& library,
                     const geometry::TerrainLibrary& terrains, const ResourceRegistry& resources);
    // What pressing E would do for the player right now (the prompt of the Interactable it looks at); empty when there
    // is nothing to use.
    [[nodiscard]] const std::string& interactionPrompt() const { return m_prompt; }

    void applyPresentation(RenderSettings& settings) const
    {
        if (m_scripts)
        {
            m_scripts->applyPresentation(settings, true);
        }
    }

    // The player clicked the interface button: its script gets onClick. Does nothing unless the game runs.
    void click(const Guid& button);

    // Draws simulated objects `alpha` (0 to 1) of the way from the last fixed step to the next.
    void interpolate(float alpha);

    // Starts or stops the guest project the scripts asked for (rm.guest) and draws it for their documents. Call before
    // the session's documents are prepared. The guest ends with the scene.
    void renderGuest(Renderer& renderer, float alpha);
    [[nodiscard]] const GuestWorld& guest() const { return m_guest; }

private:
    void installScene(std::unique_ptr<Scene> scene, int arrival = 0);
    std::unique_ptr<Scene> m_scene;
    // Made with the copy and discarded with it, so every session starts from the scene as it was edited.
    std::unique_ptr<PhysicsWorld> m_physics;
    std::unique_ptr<AudioWorld> m_audio;
    std::unique_ptr<ScriptWorld> m_scripts;
    const ComponentRegistry* m_registry = nullptr; // the editor's, which outlives the session
    const ResourceRegistry* m_resources = nullptr;
    AudioOutput m_audioOutput = AudioOutput::Device;
    std::filesystem::path m_projectRoot;
    ShowcaseScene m_logic;
    bool m_paused = false;
    std::string m_prompt;
    GuestWorld m_guest;
};

} // namespace rm::editor
