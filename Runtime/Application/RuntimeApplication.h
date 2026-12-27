// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Runtime/Application/RuntimeApplication.h
//  Description: The standalone player for an explicit development project or the built-in showcase.
// =====================================================================================================================

#pragma once

#include "Engine/Application/Application.h"
#include "Engine/Application/ProjectWorld.h"
#include "Engine/Application/ShowcaseScene.h"
#include "Engine/Assets/ResourceRegistry.h"
#include "Engine/Geometry/GeometryLibrary.h"
#include "Engine/Geometry/TerrainLibrary.h"
#include "Engine/Physics/PhysicsWorld.h"
#include "Engine/Scene/ComponentRegistry.h"
#include "Engine/Scene/GeometrySystem.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/SceneRenderer.h"

#include "Runtime/Application/RuntimeMonitor.h"
#include "Runtime/Application/RuntimeProfile.h"

#include <chrono>
#include <filesystem>

namespace rm
{

class RuntimeApplication final : public Application
{
public:
    explicit RuntimeApplication(std::filesystem::path projectFile = {}, uint32_t profileFrames = 0,
                                bool native = true, bool filtered = false, bool probePresentation = true);
    // Set when native presentation left the client area black and the player should restart on the surface path.
    [[nodiscard]] bool surfaceFallback() const { return m_surfaceFallback; }

protected:
    Result<void> onInit() override;
    void onFixedUpdate(float stepSeconds) override;
    void onUpdate(float deltaSeconds) override;
#if defined(RM_ENABLE_ASSERTS)
    ReloadResult onReloadProject() override;
    LiveWorld liveWorld(bool guest) override;
#endif
    void onRender(FrameView& frame) override;
    void onFramePresented(const FrameView& frame, float total, float readback, float present) override;
    void onShutdown() override;

private:
    std::filesystem::path m_projectFile;
    void startProfile(uint32_t capacity);
    void finishProfile();
    uint32_t m_profileFrames;
    RuntimeMonitor m_monitor;
    RuntimeWork m_work;
    std::unique_ptr<RuntimeProfile> m_profile;
    float m_peakFrame = 0;
    ProjectWorld m_project;
    ResourceRegistry m_resources;
    ComponentRegistry m_types;
    Scene m_scene;
    // F5 saves the scene here and F9 loads it (Scenes/Showcase.rmscene beside the executable).
    std::filesystem::path m_scenePath;
    GeometrySystem m_geometry;
    // Empty until the runtime loads project assets (Phase 10): editable meshes are not drawn by the standalone player
    // yet.
    geometry::GeometryLibrary m_geometryLibrary;
    geometry::TerrainLibrary m_terrainLibrary;
    SceneRenderer m_sceneRenderer;
    PhysicsWorld m_physics;
    ShowcaseScene m_showcase;
    // Starts as the Modern Low-Poly preset; keys change single fields or switch presets. Fog comes from the scene.
    RenderSettings m_settings;
    bool m_relativeMouse = false;
    bool m_probePresentation = false;
    bool m_surfaceFallback = false;
    uint32_t m_blackFrames = 0;
    std::chrono::steady_clock::time_point m_statsStart{};
    uint32_t m_statsFrames = 0;
};

} // namespace rm
