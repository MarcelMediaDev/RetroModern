// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Panels/HierarchyPanel.cpp
//  Description: Implementation of the hierarchy panel.
// =====================================================================================================================

#include "Editor/Panels/HierarchyPanel.h"

#include "Editor/Application/EditorContext.h"
#include "Editor/Panels/ViewportPanel.h"
#include "Editor/UI/Dockspace.h"
#include "Editor/UI/Theme.h"
#include "Engine/Scene/GameObject.h"

#include <imgui.h>

#include <algorithm>
#include <cstdint>
#include <functional>
#include <vector>

namespace rm::editor
{

HierarchyPanel::HierarchyPanel(EditorContext& context)
    : m_context(context)
{
}

const char* HierarchyPanel::displayName() const
{
    return panel_names::kHierarchy;
}

void HierarchyPanel::onImGui()
{
    Scene& scene = m_context.activeScene();
    if (scene.objectCount() == 0)
    {
        ImGui::TextColored(defaultTheme().colors.textMuted, "The scene is empty. Add objects from the Create menu.");
        return;
    }
    m_lastRows = std::move(m_rows);
    m_rows.clear();
    for (const Guid& root : scene.rootObjects())
    {
        drawObject(scene.findByGuid(root));
    }
    // Clicking the empty space below the objects clears the selection.
    if (ImGui::IsWindowHovered() && !ImGui::IsAnyItemHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
    {
        m_context.selection.clear();
    }
}

void HierarchyPanel::drawObject(const GameObject& object)
{
    const std::vector<GameObject> children = object.children();
    const Guid& id = object.guid();
    m_rows.push_back(id);
    ImGuiTreeNodeFlags flags =
        ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_OpenOnDoubleClick | ImGuiTreeNodeFlags_SpanAvailWidth;
    if (children.empty())
    {
        flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
    }
    if (object.isFolder())
    {
        flags |= ImGuiTreeNodeFlags_DefaultOpen;
    }
    if (m_context.selection.isSelected(id))
    {
        flags |= ImGuiTreeNodeFlags_Selected;
    }

    const EditorTheme& theme = defaultTheme();
    const bool muted = !object.isActiveInHierarchy();
    if (muted)
    {
        ImGui::PushStyleColor(ImGuiCol_Text, theme.colors.textMuted);
    }
    else if (object.isFolder())
    {
        ImGui::PushStyleColor(ImGuiCol_Text, theme.colors.accent);
    }
    // The GUID is the ImGui id, so open state follows the object, not its name or position.
    const auto treeId = reinterpret_cast<const void*>(static_cast<uintptr_t>(std::hash<Guid>{}(id)));
    const bool open = ImGui::TreeNodeEx(treeId, flags, "%s", object.name().c_str());
    if (muted || object.isFolder())
    {
        ImGui::PopStyleColor();
    }
    if (ImGui::IsItemClicked(ImGuiMouseButton_Left) && !ImGui::IsItemToggledOpen())
    {
        click(id);
    }
    if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
    {
        focusSelection(m_context);
    }
    if (muted)
    {
        ImGui::SetItemTooltip("Inactive: this object or one of its parents is switched off, so it is not drawn.");
    }

    if (open && !children.empty())
    {
        for (const GameObject& child : children)
        {
            drawObject(child);
        }
        ImGui::TreePop();
    }
}

void HierarchyPanel::click(const Guid& id)
{
    Selection& selection = m_context.selection;
    const ImGuiIO& io = ImGui::GetIO();
    if (io.KeyShift)
    {
        // Every visible row between the anchor and the clicked one, with the clicked one active.
        const auto anchor = std::ranges::find(m_lastRows, m_rangeAnchor);
        const auto clicked = std::ranges::find(m_lastRows, id);
        if (anchor != m_lastRows.end() && clicked != m_lastRows.end())
        {
            std::vector<Guid> range(std::min(anchor, clicked), std::max(anchor, clicked) + 1);
            std::erase(range, id);
            range.push_back(id);
            selection.set(range);
            return;
        }
    }
    m_rangeAnchor = id;
    if (io.KeyCtrl)
    {
        selection.toggle(id);
    }
    else
    {
        selection.select(id);
    }
}

} // namespace rm::editor
