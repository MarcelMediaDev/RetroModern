// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-14
//  File:        Runtime/Application/ProjectPlayer.h
//  Description: Runs the scenes and authored assets of a development project.
// =====================================================================================================================

#pragma once

#include "Engine/Assets/AssetDatabase.h"
#include "Engine/Assets/ImporterRegistry.h"
#include "Engine/Assets/ResourceRegistry.h"
#include "Engine/Geometry/GeometryLibrary.h"
#include "Engine/Geometry/TerrainLibrary.h"
#include "Engine/Scene/ComponentRegistry.h"
#include "Engine/Scene/GeometrySystem.h"
#include "Engine/Scene/SceneRenderer.h"
#include "Engine/Scripting/ScriptWorld.h"
#include "Engine/UI/UiBuilder.h"

#include <filesystem>
#include <memory>

namespace rm
{

class AudioWorld;
class InputState;
class PhysicsWorld;
class Scene;

class ProjectPlayer
{
public:
    ProjectPlayer();
    ~ProjectPlayer();

    Result<void> start(const std::filesystem::path& descriptor, Renderer& renderer);
    void stop();
    [[nodiscard]] bool wantsRelativeMouse() const { return m_scripts && m_scripts->wantsRelativeMouse(); }
    void fixedUpdate(float seconds);
    void update(float seconds, const InputState& input, std::optional<ScriptPointer> pointer = {});
    void render(FrameView& frame, Renderer& renderer, const InputState& input, float alpha, float pixelDensity);

private:
    Result<void> openScene(const std::filesystem::path& path, int arrival = 0);

    std::filesystem::path m_root;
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
};

} // namespace rm
