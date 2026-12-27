// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Application/EditorContext.h
//  Description: The editor's shared state that panels work on: the edited scene, its resources, the project's
//               assets and component metadata, the undo history, play mode, the selection, the viewport camera, the
//               gizmo settings, the render settings and the Asset Browser's thumbnails.
// =====================================================================================================================

#pragma once

#include "Editor/Application/PlayMode.h"
#include "Editor/Assets/PaletteThumbnails.h"
#include "Editor/Assets/Thumbnails.h"
#include "Editor/Commands/CommandHistory.h"
#include "Editor/Scene/Selection.h"
#include "Editor/Tools/PlaceSettings.h"
#include "Editor/Tools/ToolManager.h"
#include "Editor/UI/Widgets.h"
#include "Editor/Viewport/EditorCamera.h"
#include "Editor/Viewport/Gizmo.h"
#include "Engine/Assets/AssetDatabase.h"
#include "Engine/Assets/ImporterRegistry.h"
#include "Engine/Assets/ResourceRegistry.h"
#include "Engine/Core/Assert.h"
#include "Engine/Geometry/GeometryLibrary.h"
#include "Engine/Geometry/TerrainLibrary.h"
#include "Engine/Renderer/RenderPresets.h"
#include "Engine/Renderer/RenderTypes.h"
#include "Engine/Scene/ComponentRegistry.h"
#include "Engine/Scene/Scene.h"

#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace rm
{
class Platform;
} // namespace rm

namespace rm::editor
{

// The index in renderPresets() of the look a new editor starts with, Modern Low-Poly.
[[nodiscard]] inline std::size_t defaultRenderPreset()
{
    const std::span<const RenderPresetInfo> presets = renderPresets();
    const auto modern = std::ranges::find(presets, &modernLowPolyPreset, &RenderPresetInfo::settings);
    RM_ASSERT(modern != presets.end(), "Modern Low-Poly is one of the render presets");
    return static_cast<std::size_t>(modern - presets.begin());
}

struct EditorContext
{
    ResourceRegistry resources;
    ImporterRegistry importers = []
    {
        ImporterRegistry registry;
        registerBuiltinImporters(registry);
        return registry;
    }();
    // The open project's assets, registered in `resources`.
    AssetDatabase assets;
    // The editable meshes of the open project; filled from `assets`, saved with the scene.
    geometry::GeometryLibrary geometry;
    geometry::TerrainLibrary terrains;
    // The system's file dialogs; set once the application has started.
    Platform* platform = nullptr;
    ComponentRegistry components = []
    {
        ComponentRegistry registry;
        registerSceneTypes(registry);
        return registry;
    }();
    Scene scene;
    // Edits of `scene` go through here so they can be undone. Declared after the scene its commands refer to.
    CommandHistory history;
    // Holds the running copy of `scene` while playing; edits and undo never reach the copy.
    PlayMode play;
    Selection selection;
    EditorCamera camera;
    GizmoSettings gizmo;
    // The Scene View's tools; the transform gizmo shown follows the active tool.
    ToolManager tools;
    // What the Place tool places; the Shapes panel chooses it.
    PlaceSettings place;
    ui::Guidance guidance;
    // The Scene View look and default Game View look, and the entry of renderPresets() it was made from (the
    // debug view aside). The editor remembers the preset between sessions.
    std::size_t renderPreset = defaultRenderPreset();
    RenderSettings renderSettings = renderPresets()[renderPreset].settings();
    // The aspect ratio of the Game View's image when it was last rendered; the Scene View shapes camera markers with
    // it.
    float gameAspectRatio = 16.0f / 9.0f;
    // Scene View inspection only. Never saved into a scene or used to render Game View.
    // Keep the full set available for editing. In Play follow the primary camera by default,
    // including scripted cinematics and paused frames. Each mode remembers its own toolbar choice.
    bool inspectEditCulling = false;
    bool inspectPlayCulling = true;
    [[nodiscard]] bool& gameCullingToggle() { return play.isPlaying() ? inspectPlayCulling : inspectEditCulling; }

    std::optional<Camera> inspectedCamera;
    std::size_t cullingCandidates = 0;

    void prepareSceneView(FrameView& frame, bool hasCamera)
    {
        inspectedCamera.reset();
        frame.cullingViewProjection.reset();
        cullingCandidates = frame.draws.size();
        if (gameCullingToggle() && hasCamera)
        {
            inspectedCamera = frame.camera;
            frame.cullingViewProjection = frame.camera.projectionMatrix(gameAspectRatio) * frame.camera.viewMatrix();
        }
        frame.camera = camera.camera();
    }
    // The Asset Browser's model thumbnails; EditorApplication renders those asked for.
    ThumbnailCache thumbnails;
    // The Shapes panel's thumbnails of the shape kinds.
    PaletteThumbnails paletteThumbnails;

    // Asks the editor to look for changed asset files at the next update instead of waiting for the next regular check,
    // and runs them once it has imported them (null for nothing).
    void requestAssetRefresh(std::function<void()> then = {})
    {
        refreshAssetsNow = true;
        if (then)
        {
            afterAssetRefresh.push_back(std::move(then));
        }
    }
    bool refreshAssetsNow = false;
    std::vector<std::function<void()>> afterAssetRefresh;
    // The open project's folder; empty while no project is open.
    std::filesystem::path projectRoot;
    std::string projectRenderPreset;
    // A visual script ("Scripts/Lua/door.rmgraph") the Inspector asks the editor to open; the application shows it in
    // the Visual Script panel and clears this.
    std::string graphToOpen;

    // The scene the panels show: the running copy while playing, otherwise the edited scene.
    [[nodiscard]] Scene& activeScene() { return play.isPlaying() ? play.scene() : scene; }
    [[nodiscard]] const Scene& activeScene() const { return play.isPlaying() ? play.scene() : scene; }

    [[nodiscard]] RenderSettings gameRenderSettings() const
    {
        RenderSettings settings = renderSettings;
        const auto& name = activeScene().environment().renderPreset;
        const auto* preset = findRenderPreset(name);
        if (!preset)
        {
            preset = findRenderPreset(projectRenderPreset);
        }
        if (preset)
        {
            settings = preset->settings();
            settings.debugView = renderSettings.debugView;
        }
        if (play.isPlaying())
        {
            play.applyPresentation(settings);
        }
        return settings;
    }
};

} // namespace rm::editor
