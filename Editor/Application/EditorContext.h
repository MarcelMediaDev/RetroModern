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
#include "Editor/Assets/Thumbnails.h"
#include "Editor/Commands/CommandHistory.h"
#include "Editor/Scene/Selection.h"
#include "Editor/Viewport/EditorCamera.h"
#include "Editor/Viewport/Gizmo.h"
#include "Engine/Assets/AssetDatabase.h"
#include "Engine/Assets/ImporterRegistry.h"
#include "Engine/Assets/ResourceRegistry.h"
#include "Engine/Renderer/RenderPresets.h"
#include "Engine/Renderer/RenderTypes.h"
#include "Engine/Scene/ComponentRegistry.h"
#include "Engine/Scene/Scene.h"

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
    RenderSettings renderSettings = modernLowPolyPreset();
    // The aspect ratio of the Game View's image when it was last rendered; the Scene View shapes camera markers with
    // it.
    float gameAspectRatio = 16.0f / 9.0f;
    // The Asset Browser's model thumbnails; EditorApplication renders those asked for.
    ThumbnailCache thumbnails;

    // The scene the panels show: the running copy while playing, otherwise the edited scene.
    [[nodiscard]] Scene& activeScene() { return play.isPlaying() ? play.scene() : scene; }
    [[nodiscard]] const Scene& activeScene() const { return play.isPlaying() ? play.scene() : scene; }
};

} // namespace rm::editor
