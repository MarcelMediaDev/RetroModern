// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Application/EditorApplication.h
//  Description: The editor application: the editor UI (main menu, dock area and panels) with the showcase scene in
//               the viewport.
// =====================================================================================================================

#pragma once

#include "Editor/Panels/PanelRegistry.h"
#include "Editor/Panels/ViewportPanel.h"
#include "Editor/UI/Dockspace.h"
#include "Editor/UI/ImGuiLayer.h"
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
    void onRenderOverlay() override;
    void onShutdown() override;

private:
    void drawMainMenu();

    ResourceRegistry m_resources;
    Scene m_scene;
    SceneRenderer m_sceneRenderer;
    ShowcaseScene m_showcase;
    ImGuiLayer m_ui;
    Dockspace m_dockspace;
    PanelRegistry m_panels;
    ViewportPanel* m_viewport = nullptr;
};

} // namespace rm::editor
