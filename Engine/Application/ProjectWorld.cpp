// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-19
//  File:        Engine/Application/ProjectWorld.cpp
//  Description: Loads project assets and runs the scene lifecycle of a project read from disk.
// =====================================================================================================================

#include "Engine/Application/ProjectWorld.h"

#include "Engine/Application/RuntimeWork.h"
#include "Engine/Assets/AssetDatabase.h"
#include "Engine/Assets/BuiltinResources.h"
#include "Engine/Assets/ImporterRegistry.h"
#include "Engine/Audio/AudioWorld.h"
#include "Engine/Core/FileSystem.h"
#include "Engine/Core/Log.h"
#include "Engine/Input/InputState.h"
#include "Engine/Physics/PhysicsWorld.h"
#include "Engine/Renderer/RenderPresets.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scripting/ScriptWorld.h"
#include "Engine/Serialization/ProjectSerializer.h"
#include "Engine/Serialization/SceneSerializer.h"
#include "Engine/UI/WorldScreens.h"

#include <algorithm>
#include <utility>

namespace rm
{

#define RM_PROFILE_SCOPE(field) const RuntimeScope timer(m_work ? &m_work->field : nullptr)

ProjectWorld::ProjectWorld() = default;
ProjectWorld::~ProjectWorld() = default;

Result<void> ProjectWorld::start(const std::filesystem::path& descriptor, Renderer& renderer, AudioOutput audio,
                                 ProjectRole role)
{
    m_audioOutput = audio;
    m_role = role;
    std::error_code error;
    const auto file = std::filesystem::absolute(descriptor, error);
    if (error)
    {
        return makeError(ErrorCode::IoError, "Cannot resolve project path: {}", error.message());
    }
    const auto project = loadProject(file);
    if (!project)
    {
        return std::unexpected(project.error());
    }
    m_defaultRenderPreset = project->defaultRenderPreset;
    m_root = file.parent_path();
#if defined(RM_ENABLE_ASSERTS)
    m_descriptor = file;
#endif
    registerSceneTypes(m_types);
    if (auto result = registerBuiltinResources(renderer, m_resources); !result)
    {
        return result;
    }

    m_renderer = &renderer;
    registerBuiltinImporters(m_importers);
    m_assets.refresh(m_root, m_importers, AssetMetadataAccess::Runtime);
    RM_LOG_INFO("Runtime", "Indexed {} source files", m_assets.assets().size());
    for (const auto& issue : m_assets.problems())
    {
        if (issue.kind == AssetProblemKind::DuplicateId)
        {
            return makeError(ErrorCode::InvalidArgument, "{}: {}", issue.path, issue.message);
        }
    }
    return openScene(m_root / pathFromUtf8(project->startupScene));
}

Result<void> ProjectWorld::openScene(const std::filesystem::path& path, int arrival)
{
    auto scene = std::make_unique<Scene>();
    std::string source;
    {
        RM_PROFILE_SCOPE(files);
        auto data = readTextFile(path);
        if (!data)
            return std::unexpected(data.error());
        source = std::move(*data);
        if (auto loaded = deserializeScene(source, pathToUtf8(path), m_types, *scene); !loaded)
            return loaded;
    }
    const auto added = [&]
    {
        RM_PROFILE_SCOPE(imports);
        return m_assets.importSceneAssets(source, m_importers, *m_renderer, m_resources);
    }();
    if (!added)
        return std::unexpected(added.error());
    if (m_work)
        m_work->imported += static_cast<uint32_t>(added->size());
    for (const auto& id : *added)
    {
        if (const auto* mesh = m_assets.findGeometry(id))
            m_geometryLibrary.set(id, *mesh);
        if (const auto* terrain = m_assets.findTerrain(id))
            m_terrainLibrary.set(id, *terrain);
    }
    m_guest.stop();
    m_scripts.reset();
    m_physics.reset();
    if (m_audio)
    {
        // Retire even sources whose GUIDs recur on reload. Keep the device, buses and one-shot tails alive.
        Scene empty;
        m_audio->update(empty);
    }
    else
    {
        m_audio = std::make_unique<AudioWorld>(m_resources, m_audioOutput);
    }
    m_sceneName = pathToUtf8(path.stem());
    m_scene = std::move(scene);
    m_physics = std::make_unique<PhysicsWorld>();
    m_uiFrame = {};
    const bool host = m_role == ProjectRole::Host;
    m_scripts = std::make_unique<ScriptWorld>(*m_scene, m_types, m_root,
                                              ScriptServices{.physics = m_physics.get(),
                                                             .audio = m_audio.get(),
                                                             .allowSceneRequests = true,
                                                             .arrival = arrival,
                                                             .documents = true,
                                                             .allowGuests = host,
                                                             .hosted = !host});
    m_sceneRenderer = SceneRenderer{};
    m_audio->update(*m_scene);
    RM_LOG_INFO("Runtime", "Opened project scene {}", pathToUtf8(path));
    return {};
}

#if defined(RM_ENABLE_ASSERTS)
uint32_t ProjectWorld::reloadResources(uint32_t& failed)
{
    if (!m_scene || !m_renderer)
    {
        return 0;
    }
    RM_PROFILE_SCOPE(imports);
    uint32_t applied = 0;
    const auto project = loadProject(m_descriptor);
    if (!project)
    {
        ++failed;
        RM_LOG_ERROR("Live", "Project settings unchanged. {}", project.error().message);
    }
    else if (project->defaultRenderPreset != m_defaultRenderPreset)
    {
        if (project->defaultRenderPreset.empty() || findRenderPreset(project->defaultRenderPreset))
        {
            m_defaultRenderPreset = project->defaultRenderPreset;
            ++applied;
            RM_LOG_INFO("Live", "Updated default render preset for {}", pathToUtf8(m_descriptor));
        }
        else
        {
            ++failed;
            RM_LOG_ERROR("Live", "Unknown render preset '{}'. Keeping previous settings.", project->defaultRenderPreset);
        }
    }
    const auto changed = m_assets.update(m_importers, *m_renderer, m_resources);
    for (const auto& id : changed)
    {
        if (const auto* mesh = m_assets.findGeometry(id))
        {
            m_geometryLibrary.set(id, *mesh);
        }
        if (const auto* terrain = m_assets.findTerrain(id))
        {
            m_terrainLibrary.set(id, *terrain);
        }
    }
    failed += static_cast<uint32_t>(m_assets.problems().size());
    const auto count = static_cast<uint32_t>(changed.size());
    if (m_work)
    {
        m_work->imported += count;
    }
    return applied + count;
}
#endif

void ProjectWorld::stop()
{
    m_guest.stop();
    m_scripts.reset();
    m_audio.reset();
    m_physics.reset();
    m_scene.reset();
    m_uiFrame = {};
}

void ProjectWorld::fixedUpdate(float seconds)
{
    if (m_work)
        ++m_work->steps;
    {
        RM_PROFILE_SCOPE(scripts);
        m_scripts->fixedUpdate(seconds);
    }
    {
        RM_PROFILE_SCOPE(physics);
        m_physics->step(*m_scene, m_geometry, m_geometryLibrary, m_terrainLibrary, m_resources, seconds);
        m_scripts->physicsStepped();
    }
    m_guest.fixedUpdate(seconds);
}

std::optional<FrameClock::Clock::time_point> ProjectWorld::update(float seconds, const InputState& input,
                                                                std::optional<ScriptPointer> pointer)
{
    const auto requested = m_scripts->takeSceneRequest();
    if (!requested.empty())
    {
        RM_PROFILE_SCOPE(load);
        if (auto result = openScene(requested, m_scripts->destination()); !result)
        {
            RM_LOG_ERROR("Runtime", "Scene transition failed: {}", result.error().message);
        }
        else
        {
            // Start the clock with onStart, which can start a soundtrack. The first render counts
            // towards playback time, but import and teardown happened before the sound could play.
            const auto ready = FrameClock::Clock::now();
            m_scripts->update(0.0f);
            m_audio->update(*m_scene);
            return ready;
        }
        // Consume the frame's input in the outgoing scene only.
        return std::nullopt;
    }
    {
        RM_PROFILE_SCOPE(scripts);
        m_scripts->update(seconds, &input, pointer);
    }
    {
        RM_PROFILE_SCOPE(audio);
        m_audio->update(*m_scene);
    }
    // A guest's outgoing messages belong to its parent, which collects them after this update.
    if (m_role == ProjectRole::Host)
    {
        m_guest.service(*m_scripts, *m_renderer, m_audioOutput);
        m_guest.update(*m_scripts, seconds, input, pointer);
    }
    return std::nullopt;
}

RenderSettings ProjectWorld::renderSettings() const
{
    RenderSettings settings = enhancedRetroPreset();
    settings.textureFilter = TextureFilter::Nearest;
    const auto* preset = findRenderPreset(m_defaultRenderPreset);
    if (preset)
        settings = preset->settings();
    m_scripts->applyPresentation(settings, preset != nullptr);
    return settings;
}

void ProjectWorld::render(FrameView& frame, Renderer& renderer, const InputState& input, float alpha,
                          float pixelDensity)
{
    {
        RM_PROFILE_SCOPE(physics);
        m_physics->interpolate(*m_scene, alpha);
    }
    if (m_guest.render(renderer, alpha))
        m_scripts->screens().viewRendered();
    frame.settings = renderSettings();
    frame.clearColor = {0.012f, 0.008f, 0.036f, 1.0f};
    {
        RM_PROFILE_SCOPE(geometry);
        m_geometry.update(*m_scene, renderer, m_resources, m_geometryLibrary, m_terrainLibrary);
    }
    {
        RM_PROFILE_SCOPE(scene);
        auto* screens = m_scripts->screens().prepare(renderer);
        m_sceneRenderer.buildFrame(*m_scene, m_resources, frame, screens);
    }
    RM_PROFILE_SCOPE(ui);
    m_uiFrame = m_ui.build(
        *m_scene, m_resources,
        UiFrameInput{.width = frame.width,
                     .height = frame.height,
                     .mouse = UiMouse{input.mousePosition() * pixelDensity, input.isMouseButtonDown(MouseButton::Left)},
                     .prompt = {},
                     .renderer = &renderer});
    frame.ui = m_uiFrame.quads;
    for (const Guid& click : m_uiFrame.clicks)
    {
        m_scripts->click(click);
    }
}

#undef RM_PROFILE_SCOPE

} // namespace rm
