// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Application/EditorApplication.cpp
//  Description: Implementation of the editor application.
// =====================================================================================================================

#include "Editor/Application/EditorApplication.h"

#include "Editor/Commands/SceneCommands.h"
#include "Editor/Panels/ConsolePanel.h"
#include "Editor/Panels/DiagnosticsPanel.h"
#include "Editor/Panels/HierarchyPanel.h"
#include "Editor/Panels/InspectorPanel.h"
#include "Editor/Scene/ObjectFactory.h"
#include "Editor/UI/Theme.h"
#include "Engine/Assets/BuiltinResources.h"
#include "Engine/Core/Log.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Serialization/SceneSerializer.h"

#include <imgui.h>

// ImGuizmo.h needs imgui.h first.
#include <ImGuizmo.h>

#include <algorithm>
#include <memory>
#include <span>
#include <string>

namespace rm::editor
{

namespace
{

ApplicationDesc editorDesc()
{
    ApplicationDesc desc;
    desc.name = "RetroModernEditor";
    desc.window.title = "RetroModern Editor";
    desc.window.width = 1600;
    desc.window.height = 900;
    return desc;
}

} // namespace

EditorApplication::EditorApplication()
    : Application(editorDesc())
{
}

Result<void> EditorApplication::onInit()
{
    if (Result<void> builtins = registerBuiltinResources(renderer(), m_context.resources); !builtins)
    {
        return builtins;
    }
    if (Result<void> showcase = ShowcaseScene::registerResources(renderer(), m_context.resources); !showcase)
    {
        return showcase;
    }
    m_showcase.create(m_context.scene);

    if (Result<void> ui = m_ui.initialize(window()); !ui)
    {
        return ui;
    }
    platform().setEventHook([this](const void* nativeEvent) { m_ui.processEvent(nativeEvent); });
    m_workspaces.initialize(platform().userDataDirectory("Editor"));

    m_panels.emplace<HierarchyPanel>(m_context);
    m_viewport = &m_panels.emplace<ViewportPanel>(renderer(), m_context);
    m_panels.emplace<InspectorPanel>(m_context);
    m_panels.emplace<ConsolePanel>(m_log);
    m_panels.emplace<DiagnosticsPanel>(renderer(), m_context);
    m_panels.showOnly(m_workspaces.current().panels);
    return {};
}

void EditorApplication::onShutdown()
{
    m_workspaces.save();
    platform().setEventHook({});
    m_ui.shutdown();
}

void EditorApplication::onUpdate(float deltaSeconds)
{
    m_context.play.update(deltaSeconds);
}

void EditorApplication::onRender(FrameView& frame)
{
    frame.settings = m_context.renderSettings;
    const bool hasGameCamera = m_sceneRenderer.buildFrame(m_context.activeScene(), m_context.resources, frame);
    frame.grid = GridSettings{};
    // While playing, the game is seen through its own camera, as in the runtime.
    if (!m_context.play.isPlaying() || !hasGameCamera)
    {
        frame.camera = m_context.camera.camera();
    }
    // The viewport's size from the latest UI frame; 0 x 0 (nothing rendered) while it is closed or hidden.
    frame.width = m_viewport->frameWidth();
    frame.height = m_viewport->frameHeight();
    frame.output = FrameOutput::Texture;
}

void EditorApplication::onRenderOverlay()
{
    if (const Workspace* switched = m_workspaces.beforeFrame())
    {
        m_panels.showOnly(switched->panels);
    }
    m_ui.beginFrame();
    ImGuizmo::BeginFrame();
    handleShortcuts();
    drawMainMenu();
    m_dockspace.draw(m_workspaces.current());
    m_panels.draw();
    m_ui.endFrame();
    m_workspaces.afterFrame();
}

void EditorApplication::drawMainMenu()
{
    if (!ImGui::BeginMainMenuBar())
    {
        return;
    }
    if (ImGui::BeginMenu("File"))
    {
        if (ImGui::MenuItem("Exit", "Alt+F4"))
        {
            requestQuit();
        }
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Edit"))
    {
        drawEditMenuItems();
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Create"))
    {
        drawCreateMenuItems();
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("View"))
    {
        m_panels.drawMenuItems();
        ImGui::Separator();
        if (ImGui::BeginMenu("Workspace"))
        {
            const std::span<const Workspace> all = workspaces();
            for (std::size_t index = 0; index < all.size(); ++index)
            {
                if (ImGui::MenuItem(all[index].name, nullptr, index == m_workspaces.currentIndex()))
                {
                    m_workspaces.select(index);
                }
                ImGui::SetItemTooltip("%s", all[index].tooltip);
            }
            ImGui::EndMenu();
        }
        ImGui::SetItemTooltip("Switch to another set of panels with its own layout. Each workspace remembers its "
                              "layout.");
        if (ImGui::MenuItem("Reset Layout"))
        {
            m_dockspace.resetLayout();
            m_panels.showOnly(m_workspaces.current().panels);
        }
        ImGui::SetItemTooltip("Put this workspace's panels back where they were when it was first opened.");
        ImGui::EndMenu();
    }
    drawPlayControls();
    ImGui::EndMainMenuBar();
}

void EditorApplication::drawPlayControls()
{
    PlayMode& play = m_context.play;
    // Centred in the menu bar, away from the menus.
    const ImGuiStyle& style = ImGui::GetStyle();
    const float width = ImGui::CalcTextSize("Stop").x + ImGui::CalcTextSize("Resume").x + style.FramePadding.x * 4.0f +
                        style.ItemSpacing.x;
    ImGui::SetCursorPosX(std::max(ImGui::GetCursorPosX(), (ImGui::GetWindowWidth() - width) * 0.5f));
    const EditorTheme& theme = defaultTheme();
    if (play.isPlaying())
    {
        ImGui::PushStyleColor(ImGuiCol_Button, theme.colors.accent);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, theme.colors.accentHover);
    }
    if (ImGui::Button(play.isPlaying() ? "Stop" : "Play"))
    {
        togglePlay();
    }
    if (play.isPlaying())
    {
        ImGui::PopStyleColor(2);
    }
    ImGui::SetItemTooltip("%s", play.isPlaying()
                                    ? "Stop playing and return to the scene as it was before Play (Ctrl+P)."
                                    : "Play the scene in the viewport. Play runs on a copy: everything that "
                                      "happens while playing is discarded when you stop (Ctrl+P).");
    ImGui::BeginDisabled(!play.isPlaying());
    if (ImGui::Button(play.isPaused() ? "Resume" : "Pause"))
    {
        play.setPaused(!play.isPaused());
    }
    ImGui::SetItemTooltip("Freeze or continue the game while playing (Ctrl+Shift+P).");
    ImGui::EndDisabled();
}

void EditorApplication::togglePlay()
{
    PlayMode& play = m_context.play;
    if (play.isPlaying())
    {
        play.stop();
        return;
    }
    m_context.history.endEdit();
    if (Result<void> started = play.start(m_context.scene, m_context.components, m_showcase); !started)
    {
        RM_LOG_ERROR("Editor", "Could not start playing: {}", started.error().message);
    }
}

void EditorApplication::drawEditMenuItems()
{
    // The menu edits the scene being worked on, which is not shown while playing.
    const bool editing = !m_context.play.isPlaying();
    CommandHistory& history = m_context.history;
    const std::string undo = history.canUndo() ? "Undo " + history.undoName() : std::string("Undo");
    if (ImGui::MenuItem(undo.c_str(), "Ctrl+Z", false, editing && history.canUndo()))
    {
        history.undo();
    }
    const std::string redo = history.canRedo() ? "Redo " + history.redoName() : std::string("Redo");
    if (ImGui::MenuItem(redo.c_str(), "Ctrl+Y", false, editing && history.canRedo()))
    {
        history.redo();
    }
    ImGui::Separator();
    const bool selected = m_context.scene.findByGuid(m_context.selection.object()).isValid();
    if (ImGui::MenuItem("Delete", "Del", false, editing && selected))
    {
        deleteSelection();
    }
    ImGui::SetItemTooltip("Remove the selected object and everything below it.");
}

void EditorApplication::drawCreateMenuItems()
{
    for (const ObjectKindInfo& info : objectKinds())
    {
        if (info.startsGroup)
        {
            ImGui::Separator();
        }
        if (ImGui::MenuItem(info.label, nullptr, false, !m_context.play.isPlaying()))
        {
            // Built in a scratch scene and copied in by the command, so undo and redo recreate the same object.
            Scene scratch;
            // New objects appear at the point the viewport camera orbits around.
            const Guid id = createObject(scratch, info.kind, m_context.camera.pivot()).guid();
            m_context.history.execute(std::make_unique<CreateObjectsCommand>(
                m_context.scene, m_context.components,
                serializeObjects(scratch, std::span(&id, 1), m_context.components),
                std::string("Create ") + info.label));
            m_context.selection.select(id);
        }
        ImGui::SetItemTooltip("%s", info.tooltip);
    }
}

void EditorApplication::handleShortcuts()
{
    // Text fields handle these keys themselves while they are being edited.
    if (ImGui::GetIO().WantTextInput)
    {
        return;
    }
    if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_P, ImGuiInputFlags_RouteGlobal))
    {
        togglePlay();
    }
    if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_P, ImGuiInputFlags_RouteGlobal))
    {
        m_context.play.setPaused(!m_context.play.isPaused());
    }
    if (m_context.play.isPlaying())
    {
        return;
    }
    if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_Z, ImGuiInputFlags_RouteGlobal))
    {
        m_context.history.undo();
    }
    if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_Y, ImGuiInputFlags_RouteGlobal) ||
        ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_Z, ImGuiInputFlags_RouteGlobal))
    {
        m_context.history.redo();
    }
    if (ImGui::Shortcut(ImGuiKey_Delete, ImGuiInputFlags_RouteGlobal))
    {
        deleteSelection();
    }
}

void EditorApplication::deleteSelection()
{
    const Guid id = m_context.selection.object();
    if (!m_context.scene.findByGuid(id).isValid())
    {
        return;
    }
    m_context.history.execute(std::make_unique<DeleteObjectCommand>(m_context.scene, m_context.components, id));
    m_context.selection.clear();
}

} // namespace rm::editor
