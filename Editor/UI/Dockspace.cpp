// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/UI/Dockspace.cpp
//  Description: Dockspace drawing and building a workspace's default layout.
// =====================================================================================================================

#include "Editor/UI/Dockspace.h"

#include "Editor/UI/Workspaces.h"

#include <imgui.h>
#include <imgui_internal.h>

namespace rm::editor
{

void Dockspace::draw(const Workspace& workspace)
{
    const ImGuiViewport& viewport = *ImGui::GetMainViewport();
    const ImGuiID dockspace = ImGui::GetID("MainDockspace");
    if (m_resetRequested || ImGui::DockBuilderGetNode(dockspace) == nullptr)
    {
        ImGui::DockBuilderRemoveNode(dockspace);
        ImGui::DockBuilderAddNode(dockspace, ImGuiDockNodeFlags_DockSpace);
        ImGui::DockBuilderSetNodeSize(dockspace, viewport.WorkSize);
        workspace.buildLayout(dockspace);
        ImGui::DockBuilderFinish(dockspace);
        m_resetRequested = false;
    }
    ImGui::DockSpaceOverViewport(dockspace, &viewport);
}

} // namespace rm::editor
