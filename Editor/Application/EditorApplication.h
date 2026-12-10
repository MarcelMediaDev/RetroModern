// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Application/EditorApplication.h
//  Description: The editor application. For now it only opens the editor window and shows the showcase scene;
//               the editor interface is added in Phase 5.
// =====================================================================================================================

#pragma once

#include "Engine/Application/Application.h"
#include "Engine/Application/ShowcaseScene.h"
#include "Engine/Assets/ResourceRegistry.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/SceneRenderer.h"

namespace rm::editor
{

class EditorApplication final : public Application
{
public:
    EditorApplication();

protected:
    Result<void> onInit() override;
    void onUpdate(float deltaSeconds) override;
    void onRender(FrameView& frame) override;

private:
    ResourceRegistry m_resources;
    Scene m_scene;
    SceneRenderer m_sceneRenderer;
    ShowcaseScene m_showcase;
};

} // namespace rm::editor
