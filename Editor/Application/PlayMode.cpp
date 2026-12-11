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
#include "Engine/Gameplay/Interaction.h"
#include "Engine/Input/InputState.h"
#include "Engine/Input/InputTypes.h"
#include "Engine/Physics/PhysicsWorld.h"
#include "Engine/Scene/PlayerComponents.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/ScriptComponents.h"
#include "Engine/Serialization/SceneSerializer.h"

#include <string>
#include <utility>

namespace rm::editor
{

PlayMode::PlayMode() = default;
PlayMode::~PlayMode() = default;

Result<void> PlayMode::start(const Scene& scene, const ComponentRegistry& registry, const ShowcaseScene& logic,
                             const ResourceRegistry& resources, std::filesystem::path projectRoot, AudioOutput audio)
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
    m_physics = std::make_unique<PhysicsWorld>();
    m_audio = std::make_unique<AudioWorld>(resources, audio);
    m_registry = &registry;
    m_projectRoot = std::move(projectRoot);
    m_scripts = std::make_unique<ScriptWorld>(*m_scene, registry, m_projectRoot,
                                              ScriptServices{m_physics.get(), m_audio.get()});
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
    m_scripts.reset(); // ends the scripts while the objects they work on still exist
    m_audio.reset();
    m_physics.reset();
    m_scene.reset();
    m_paused = false;
    m_prompt.clear();
    RM_LOG_INFO("Editor", "Stopped playing; the scene is back as it was before Play");
}

void PlayMode::setPaused(bool paused)
{
    m_paused = paused && isPlaying();
    if (m_audio)
    {
        m_audio->setPaused(m_paused);
    }
}

void PlayMode::reloadScripts()
{
    if (!isPlaying())
    {
        return;
    }
    m_scripts.reset(); // onDestroy of every instance, while the objects still exist
    m_scripts = std::make_unique<ScriptWorld>(*m_scene, *m_registry, m_projectRoot,
                                              ScriptServices{m_physics.get(), m_audio.get()});
    RM_LOG_INFO("Editor", "Scripts reloaded");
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

bool PlayMode::hasPlayer() const
{
    RM_ASSERT(isPlaying(), "PlayMode::hasPlayer() called while not playing");
    return !m_scene->registry().view<PlayerControllerComponent>().empty();
}

bool PlayMode::wantsInput() const
{
    RM_ASSERT(isPlaying(), "PlayMode::wantsInput() called while not playing");
    return hasPlayer() || !m_scene->registry().view<ScriptComponent>().empty();
}

void PlayMode::update(float deltaSeconds, const PlayerInput& input, const InputState* keys)
{
    if (isPlaying() && !m_paused)
    {
        m_logic.update(*m_scene, deltaSeconds);
        m_scripts->update(deltaSeconds, keys);
        updatePlayerControllers(*m_scene, *m_physics, input, deltaSeconds);
        // E uses what the player looks at, which is judged after the player has turned this frame.
        const InteractionTarget target = findInteractionTarget(*m_scene, *m_physics);
        m_prompt = target.prompt;
        m_scripts->setFocus(target.object);
        if (target.object.isValid() && keys != nullptr && keys->wasKeyPressed(Key::E))
        {
            m_scripts->interact(target.object, findPlayer(*m_scene).guid());
        }
        m_audio->update(*m_scene);
    }
}

void PlayMode::click(const Guid& button)
{
    if (isPlaying() && !m_paused)
    {
        m_scripts->click(button);
    }
}

void PlayMode::fixedUpdate(float stepSeconds, const GeometrySystem& geometry, const geometry::GeometryLibrary& library,
                           const geometry::TerrainLibrary& terrains, const ResourceRegistry& resources)
{
    if (isPlaying() && !m_paused)
    {
        m_scripts->fixedUpdate(stepSeconds);
        m_physics->step(*m_scene, geometry, library, terrains, resources, stepSeconds);
        m_scripts->physicsStepped();
    }
}

void PlayMode::interpolate(float alpha)
{
    if (isPlaying() && !m_paused)
    {
        m_physics->interpolate(*m_scene, alpha);
    }
}

} // namespace rm::editor
