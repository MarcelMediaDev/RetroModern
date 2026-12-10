// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/UI/Dockspace.cpp
//  Description: Dockspace drawing and the default layout: hierarchy left, inspector right, console below, viewport in
//               the middle.
// =====================================================================================================================

#include "Editor/UI/Dockspace.h"

#include <imgui.h>
#include <imgui_internal.h>

namespace rm::editor
{

namespace
{

constexpr float kHierarchyWidth = 0.18f;
constexpr float kInspectorWidth = 0.24f;
constexpr float kConsoleHeight = 0.25f;

void buildDefaultLayout(ImGuiID dockspace, const ImGuiViewport& viewport)
{
    ImGui::DockBuilderRemoveNode(dockspace);
    ImGui::DockBuilderAddNode(dockspace, ImGuiDockNodeFlags_DockSpace);
    ImGui::DockBuilderSetNodeSize(dockspace, viewport.WorkSize);

    ImGuiID center = dockspace;
    const ImGuiID left = ImGui::DockBuilderSplitNode(center, ImGuiDir_Left, kHierarchyWidth, nullptr, &center);
    const ImGuiID right = ImGui::DockBuilderSplitNode(center, ImGuiDir_Right,
                                                      kInspectorWidth / (1.0f - kHierarchyWidth), nullptr, &center);
    const ImGuiID bottom = ImGui::DockBuilderSplitNode(center, ImGuiDir_Down, kConsoleHeight, nullptr, &center);

    ImGui::DockBuilderDockWindow(panel_names::kHierarchy, left);
    ImGui::DockBuilderDockWindow(panel_names::kInspector, right);
    ImGui::DockBuilderDockWindow(panel_names::kConsole, bottom);
    ImGui::DockBuilderDockWindow(panel_names::kViewport, center);
    ImGui::DockBuilderFinish(dockspace);
}

} // namespace

void Dockspace::draw()
{
    const ImGuiViewport& viewport = *ImGui::GetMainViewport();
    const ImGuiID dockspace = ImGui::GetID("MainDockspace");
    if (m_resetRequested || ImGui::DockBuilderGetNode(dockspace) == nullptr)
    {
        buildDefaultLayout(dockspace, viewport);
        m_resetRequested = false;
    }
    ImGui::DockSpaceOverViewport(dockspace, &viewport, ImGuiDockNodeFlags_PassthruCentralNode);
}

} // namespace rm::editor
