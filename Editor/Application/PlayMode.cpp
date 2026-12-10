// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Application/PlayMode.cpp
//  Description: Implementation of play-in-editor.
// =====================================================================================================================

#include "Editor/Application/PlayMode.h"

#include "Engine/Core/Assert.h"
#include "Engine/Core/Log.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Serialization/SceneSerializer.h"

#include <string>

namespace rm::editor
{

PlayMode::PlayMode() = default;
PlayMode::~PlayMode() = default;

Result<void> PlayMode::start(const Scene& scene, const ComponentRegistry& registry, const ShowcaseScene& logic)
{
    if (isPlaying())
    {
        return {};
    }
    const std::string text = serializeScene(scene, registry);
    auto copy = std::make_unique<Scene>();
    if (Result<void> loaded = deserializeScene(text, "play copy", registry, *copy); !loaded)
    {
        return loaded;
    }
    m_scene = std::move(copy);
    m_logic = logic;
    m_paused = false;
    RM_LOG_INFO("Editor", "Playing");
    return {};
}

void PlayMode::stop()
{
    if (!isPlaying())
    {
        return;
    }
    m_scene.reset();
    m_paused = false;
    RM_LOG_INFO("Editor", "Stopped playing; the scene is back as it was before Play");
}

void PlayMode::setPaused(bool paused)
{
    m_paused = paused && isPlaying();
}

Scene& PlayMode::scene()
{
    RM_ASSERT(isPlaying(), "PlayMode::scene() called while not playing");
    return *m_scene;
}

const Scene& PlayMode::scene() const
{
    RM_ASSERT(isPlaying(), "PlayMode::scene() called while not playing");
    return *m_scene;
}

void PlayMode::update(float deltaSeconds)
{
    if (isPlaying() && !m_paused)
    {
        m_logic.update(*m_scene, deltaSeconds);
    }
}

} // namespace rm::editor
