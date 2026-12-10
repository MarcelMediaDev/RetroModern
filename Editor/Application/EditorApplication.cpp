// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Application/EditorApplication.cpp
//  Description: Implementation of the editor application.
// =====================================================================================================================

#include "Editor/Application/EditorApplication.h"

#include "Editor/Panels/HierarchyPanel.h"
#include "Editor/Scene/ObjectFactory.h"
#include "Engine/Assets/BuiltinResources.h"
#include "Engine/Scene/GameObject.h"

#include <imgui.h>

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

    if (Result<void> ui = m_ui.initialize(window(), platform().executableDirectory() / "Settings" / "EditorLayout.ini");
        !ui)
    {
        return ui;
    }
    platform().setEventHook([this](const void* nativeEvent) { m_ui.processEvent(nativeEvent); });
    m_panels.emplace<HierarchyPanel>(m_context);
    m_viewport = &m_panels.emplace<ViewportPanel>(renderer(), m_context);
    return {};
}

void EditorApplication::onShutdown()
{
    platform().setEventHook({});
    m_ui.shutdown();
}

void EditorApplication::onUpdate(float deltaSeconds)
{
    m_showcase.update(m_context.scene, deltaSeconds);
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
    m_ui.beginFrame();
    drawMainMenu();
    m_dockspace.draw();
    m_panels.draw();
    m_ui.endFrame();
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
    if (ImGui::BeginMenu("Create"))
    {
        drawCreateMenuItems();
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("View"))
    {
        m_panels.drawMenuItems();
        ImGui::Separator();
        if (ImGui::MenuItem("Reset Layout"))
        {
            m_dockspace.resetLayout();
        }
        ImGui::SetItemTooltip("Put every panel back where it was when the editor was first started.");
        ImGui::EndMenu();
    }
    ImGui::EndMainMenuBar();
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
            // New objects appear at the point the viewport camera orbits around.
            const GameObject object = createObject(m_context.scene, info.kind, m_context.camera.pivot());
            m_context.selection.select(object.guid());
        }
        ImGui::SetItemTooltip("%s", info.tooltip);
    }
}

} // namespace rm::editor
