// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-19
//  File:        Engine/Application/ProjectWorld.h
//  Description: Runs the scenes and authored assets of a development project read from disk.
// =====================================================================================================================

#pragma once

#include "Engine/Application/GuestWorld.h"
#include "Engine/Assets/AssetDatabase.h"
#include "Engine/Assets/ImporterRegistry.h"
#include "Engine/Assets/ResourceRegistry.h"
#include "Engine/Core/FrameClock.h"
#include "Engine/Geometry/GeometryLibrary.h"
#include "Engine/Geometry/TerrainLibrary.h"
#include "Engine/Scene/ComponentRegistry.h"
#include "Engine/Scene/GeometrySystem.h"
#include "Engine/Scene/SceneRenderer.h"
#include "Engine/Scripting/ScriptWorld.h"
#include "Engine/UI/UiBuilder.h"

#include <filesystem>
#include <memory>
#include <optional>

namespace rm
{

class AudioWorld;
class InputState;
class PhysicsWorld;
class Scene;

struct RuntimeWork;

enum class ProjectRole
{
    Host,  // owns the documents and may run a guest from its Games folder
    Guest, // borrows the host document renderer and cannot start another guest
};

// Owns everything one project needs to play independently: its asset catalogue and resources, the current scene and
// that scene's physics, audio and Lua worlds. A host also owns the guest its scripts start, which ends with the scene.
class ProjectWorld
{
public:
    ProjectWorld();
    ~ProjectWorld();
    ProjectWorld(const ProjectWorld&) = delete;
    ProjectWorld& operator=(const ProjectWorld&) = delete;

    Result<void> start(const std::filesystem::path& descriptor, Renderer& renderer,
                       AudioOutput audio = AudioOutput::Device, ProjectRole role = ProjectRole::Host);
    void stop();
#if defined(RM_ENABLE_ASSERTS)
    uint32_t reloadResources(uint32_t& failed);
#endif
#if defined(RM_ENABLE_ASSERTS)
    [[nodiscard]] Scene* liveScene() const { return m_scene.get(); }
    [[nodiscard]] const ComponentRegistry& liveTypes() const { return m_types; }
    [[nodiscard]] const AssetDatabase& liveAssets() const { return m_assets; }
    [[nodiscard]] const ResourceRegistry& liveResources() const { return m_resources; }
    [[nodiscard]] ProjectWorld* guest() const { return m_guest.active(); }
#endif
    void profile(RuntimeWork* work) { m_work = work; }
    [[nodiscard]] std::string_view sceneName() const { return m_sceneName; }
    [[nodiscard]] bool wantsRelativeMouse() const { return m_scripts && m_scripts->wantsRelativeMouse(); }
    [[nodiscard]] RenderSettings renderSettings() const;
    // The current scene's scripts, or null before a scene opened.
    [[nodiscard]] ScriptWorld* scripts() { return m_scripts.get(); }
    void fixedUpdate(float seconds);
    // A successful scene change returns the start of the incoming scene's zero-time update.
    std::optional<FrameClock::Clock::time_point> update(float seconds, const InputState& input,
                                                       std::optional<ScriptPointer> pointer = {});
    void render(FrameView& frame, Renderer& renderer, const InputState& input, float alpha, float pixelDensity);

private:
    Result<void> openScene(const std::filesystem::path& path, int arrival = 0);

    std::filesystem::path m_root;
#if defined(RM_ENABLE_ASSERTS)
    std::filesystem::path m_descriptor;
#endif
    AudioOutput m_audioOutput = AudioOutput::Device;
    ProjectRole m_role = ProjectRole::Host;
    RuntimeWork* m_work = nullptr;
    std::string m_sceneName;
    std::string m_defaultRenderPreset;
    Renderer* m_renderer = nullptr;
    ImporterRegistry m_importers;
    AssetDatabase m_assets;
    ResourceRegistry m_resources;
    ComponentRegistry m_types;
    geometry::GeometryLibrary m_geometryLibrary;
    geometry::TerrainLibrary m_terrainLibrary;
    GeometrySystem m_geometry;
    SceneRenderer m_sceneRenderer;
    UiBuilder m_ui;
    UiFrame m_uiFrame;
    std::unique_ptr<Scene> m_scene;
    std::unique_ptr<PhysicsWorld> m_physics;
    std::unique_ptr<AudioWorld> m_audio;
    std::unique_ptr<ScriptWorld> m_scripts;
    GuestWorld m_guest;
};

} // namespace rm
