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
#include "Engine/Assets/BuiltinResources.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Serialization/SceneSerializer.h"

#include <imgui.h>

// ImGuizmo.h needs imgui.h first.
#include <ImGuizmo.h>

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

void EditorApplication::onRender(FrameView& frame)
{
    frame.settings = m_context.renderSettings;
    m_sceneRenderer.buildFrame(m_context.scene, m_context.resources, frame);
    frame.grid = GridSettings{};
    frame.camera = m_context.camera.camera();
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
    ImGui::EndMainMenuBar();
}

void EditorApplication::drawEditMenuItems()
{
    CommandHistory& history = m_context.history;
    const std::string undo = history.canUndo() ? "Undo " + history.undoName() : std::string("Undo");
    if (ImGui::MenuItem(undo.c_str(), "Ctrl+Z", false, history.canUndo()))
    {
        history.undo();
    }
    const std::string redo = history.canRedo() ? "Redo " + history.redoName() : std::string("Redo");
    if (ImGui::MenuItem(redo.c_str(), "Ctrl+Y", false, history.canRedo()))
    {
        history.redo();
    }
    ImGui::Separator();
    const bool selected = m_context.scene.findByGuid(m_context.selection.object()).isValid();
    if (ImGui::MenuItem("Delete", "Del", false, selected))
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
        if (ImGui::MenuItem(info.label))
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
