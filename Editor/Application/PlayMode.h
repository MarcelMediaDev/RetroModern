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

#include "Engine/Application/ShowcaseScene.h"
#include "Engine/Core/Result.h"

#include <memory>

namespace rm
{
class ComponentRegistry;
class Scene;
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
    // a copy of `logic` on it. Fails, without starting, when the copy cannot be loaded. Does nothing while playing.
    [[nodiscard]] Result<void> start(const Scene& scene, const ComponentRegistry& registry, const ShowcaseScene& logic);
    // Discards the copy and everything that happened to it.
    void stop();

    [[nodiscard]] bool isPlaying() const { return m_scene != nullptr; }
    [[nodiscard]] bool isPaused() const { return m_paused; }
    void setPaused(bool paused);

    // The running copy. Only valid while playing.
    [[nodiscard]] Scene& scene();
    [[nodiscard]] const Scene& scene() const;

    // Advances the game by one frame unless paused.
    void update(float deltaSeconds);

private:
    std::unique_ptr<Scene> m_scene;
    ShowcaseScene m_logic;
    bool m_paused = false;
};

} // namespace rm::editor
