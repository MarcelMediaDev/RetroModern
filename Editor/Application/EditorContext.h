// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Application/EditorContext.h
//  Description: The editor's shared state that panels work on: the edited scene and its resources, the selection,
//               the viewport camera and the render settings.
// =====================================================================================================================

#pragma once

#include "Editor/Scene/Selection.h"
#include "Editor/Viewport/EditorCamera.h"
#include "Engine/Assets/ResourceRegistry.h"
#include "Engine/Renderer/RenderPresets.h"
#include "Engine/Renderer/RenderTypes.h"
#include "Engine/Scene/Scene.h"

namespace rm::editor
{

struct EditorContext
{
    ResourceRegistry resources;
    Scene scene;
    Selection selection;
    EditorCamera camera;
    RenderSettings renderSettings = modernLowPolyPreset();
};

} // namespace rm::editor
