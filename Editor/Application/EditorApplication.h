// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Application/EditorApplication.h
//  Description: The editor application: the editor UI (main menu, dock area and panels) editing the showcase scene,
//               and playing it in the viewport.
// =====================================================================================================================

#pragma once

#include "Editor/Application/EditorContext.h"
#include "Editor/Diagnostics/LogBuffer.h"
#include "Editor/Panels/PanelRegistry.h"
#include "Editor/Panels/ViewportPanel.h"
#include "Editor/UI/Dockspace.h"
#include "Editor/UI/ImGuiLayer.h"
#include "Editor/UI/Workspaces.h"
#include "Engine/Application/Application.h"
#include "Engine/Application/ShowcaseScene.h"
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
    void drawPlayControls();
    void togglePlay();
    void drawEditMenuItems();
    void drawCreateMenuItems();
    void handleShortcuts();
    void deleteSelection();

    // First, so it receives the messages logged while the editor starts.
    LogBuffer m_log;
    EditorContext m_context;
    SceneRenderer m_sceneRenderer;
    ShowcaseScene m_showcase;
    ImGuiLayer m_ui;
    Dockspace m_dockspace;
    WorkspaceManager m_workspaces;
    PanelRegistry m_panels;
    ViewportPanel* m_viewport = nullptr;
};

} // namespace rm::editor
