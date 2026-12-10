// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Application/EditorContext.h
//  Description: The editor's shared state that panels work on: the edited scene, its resources and component
//               metadata, the undo history, the selection, the viewport camera, the gizmo settings and the render
//               settings.
// =====================================================================================================================

#pragma once

#include "Editor/Commands/CommandHistory.h"
#include "Editor/Scene/Selection.h"
#include "Editor/Viewport/EditorCamera.h"
#include "Editor/Viewport/Gizmo.h"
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
    ComponentRegistry components = []
    {
        ComponentRegistry registry;
        registerSceneTypes(registry);
        return registry;
    }();
    Scene scene;
    // Edits of `scene` go through here so they can be undone. Declared after the scene its commands refer to.
    CommandHistory history;
    Selection selection;
    EditorCamera camera;
    GizmoSettings gizmo;
    RenderSettings renderSettings = modernLowPolyPreset();
};

} // namespace rm::editor
