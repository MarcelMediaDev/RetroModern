// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Application/EditorApplication.h
//  Description: The editor application: the welcome screen, projects, and the editor UI (main menu, dock area and
//               panels) editing a project's scene and playing it in the Scene and Game views.
// =====================================================================================================================

#pragma once

#include "Editor/Application/EditorContext.h"
#include "Editor/Application/EditorPreferences.h"
#include "Editor/Diagnostics/LogBuffer.h"
#include "Editor/Panels/GameViewPanel.h"
#include "Editor/Panels/GraphPanel.h"
#include "Editor/Panels/PanelRegistry.h"
#include "Editor/Panels/ViewportPanel.h"
#include "Editor/Project/Project.h"
#include "Editor/Project/RecentProjects.h"
#include "Editor/UI/Dockspace.h"
#include "Editor/UI/ImGuiLayer.h"
#include "Editor/UI/WelcomeScreen.h"
#include "Editor/UI/Workspaces.h"
#include "Engine/Application/Application.h"
#include "Engine/Application/ShowcaseScene.h"
#include "Engine/Scene/GeometrySystem.h"
#include "Engine/Scene/SceneRenderer.h"
#include "Engine/UI/UiBuilder.h"

#include <cstdint>
#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <string_view>

namespace rm::editor
{

enum class UiKind : uint8_t;

class EditorApplication final : public Application
{
public:
    EditorApplication();

protected:
    Result<void> onInit() override;
    void onFixedUpdate(float stepSeconds) override;
    void onUpdate(float deltaSeconds) override;
    uint32_t refreshImports();
#if defined(RM_ENABLE_ASSERTS)
    ReloadResult onReloadProject() override;
    LiveWorld liveWorld(bool guest) override;
#endif
    void onRender(FrameView& frame) override;
    void onRenderOverlay() override;
    void onCloseRequested() override;
    void onShutdown() override;

private:
    void handleWelcomeRequest(const WelcomeRequest& request);
    void chooseProjectToOpen();
    // Replaces the open project (if any) with the one in `file` and loads its startup scene. On failure the error is
    // logged and shown on the welcome screen, and the open project stays.
    bool openProject(const std::filesystem::path& file);
    bool saveCurrentScene();
    void closeProject();
    void reportProjectError(std::string_view what, std::string_view why);
    // Runs `action` now, or once the user has chosen to save or discard the scene's unsaved changes.
    void afterSavingChanges(std::function<void()> action);
    void drawUnsavedChangesPopup();
    void updateWindowTitle();

    void drawMainMenu();
    void drawFileMenuItems();
    void drawPlayControls();
    void togglePlay();
    void bringToFront(const IEditorPanel& panel);
    // Renders the Game View's frame when the view is visible.
    void renderGameView(const glm::vec4& clearColor);
    // Builds the game's interface for the scene on show (the play copy while playing): lays it out, reacts to the
    // mouse and passes button clicks on to the game. `captured` is whether the player has the mouse.
    void updateInterface(bool captured);
    // Creates an interface object of `kind` below the selected interface object, or below a new canvas.
    void createInterfaceObject(UiKind kind);
    void drawEditMenuItems();
    void drawCreateMenuItems();
    void handleShortcuts();
    void deleteSelection();
    void duplicateSelection();
    void selectAll();

    // First, so it receives the messages logged while the editor starts.
    LogBuffer m_log;
    EditorContext m_context;
    GeometrySystem m_geometry;
    SceneRenderer m_sceneRenderer;
    UiBuilder m_interface;
    UiFrame m_interfaceFrame;
    ShowcaseScene m_showcase;
    ImGuiLayer m_ui;
    Dockspace m_dockspace;
    WorkspaceManager m_workspaces;
    PanelRegistry m_panels;
    ViewportPanel* m_viewport = nullptr;
    GameViewPanel* m_gameView = nullptr;
    GraphPanel* m_graph = nullptr;
    bool m_mouseCaptured = false; // the window has the mouse captured for the player
    RecentProjects m_recent;
    EditorPreferences m_preferences;
    std::optional<WelcomeScreen> m_welcome;
    std::optional<EditorProject> m_project;
    // Set by the file dialog, opened at the start of the next UI frame.
    std::optional<std::filesystem::path> m_chosenProject;
    std::function<void()> m_afterSaving;
    std::string m_windowTitle;
    float m_secondsSinceAssetCheck = 0.0f;
};

} // namespace rm::editor
