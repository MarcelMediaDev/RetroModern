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
#include "Engine/Geometry/GeometryLibrary.h"
#include "Engine/Geometry/TerrainLibrary.h"
#include "Engine/Renderer/RenderPresets.h"
#include "Engine/Renderer/RenderTypes.h"
#include "Engine/Scene/ComponentRegistry.h"
#include "Engine/Scene/Scene.h"

#include <filesystem>
#include <functional>
#include <utility>
#include <vector>

namespace rm
{
class Platform;
} // namespace rm

namespace rm::editor
{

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
    RenderSettings renderSettings = modernLowPolyPreset();
    // The aspect ratio of the Game View's image when it was last rendered; the Scene View shapes camera markers with
    // it.
    float gameAspectRatio = 16.0f / 9.0f;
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

    // The scene the panels show: the running copy while playing, otherwise the edited scene.
    [[nodiscard]] Scene& activeScene() { return play.isPlaying() ? play.scene() : scene; }
    [[nodiscard]] const Scene& activeScene() const { return play.isPlaying() ? play.scene() : scene; }
};

} // namespace rm::editor
