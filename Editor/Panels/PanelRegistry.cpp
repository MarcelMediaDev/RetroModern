// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Panels/PanelRegistry.cpp
//  Description: Implementation of the panel registry.
// =====================================================================================================================

#include "Editor/Panels/PanelRegistry.h"

#include "Editor/UI/Theme.h"
#include "Engine/Core/Assert.h"

#include <imgui.h>

#include <algorithm>

namespace rm::editor
{

IEditorPanel* PanelRegistry::find(std::string_view id) const
{
    const auto found = std::ranges::find_if(m_panels, [id](const auto& panel) { return panel->id() == id; });
    return found != m_panels.end() ? found->get() : nullptr;
}

void PanelRegistry::draw()
{
    for (const std::unique_ptr<IEditorPanel>& panel : m_panels)
    {
        if (!panel->isOpen())
        {
            continue;
        }
        const bool fills = panel->fillsWindow();
        if (fills)
        {
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
        }
        if (const PanelSize size = panel->defaultSize(); size.width > 0.0f && size.height > 0.0f)
        {
            ImGui::SetNextWindowSize(ImVec2(size.width * uiScale(), size.height * uiScale()), ImGuiCond_FirstUseEver);
        }
        bool open = true;
        const ImGuiWindowFlags flags = fills ? ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse : 0;
        const bool visible = ImGui::Begin(panel->displayName(), &open, flags);
        if (fills)
        {
            ImGui::PopStyleVar();
        }
        if (visible)
        {
            panel->onImGui();
        }
        ImGui::End();
        panel->setOpen(open);
    }
}

void PanelRegistry::drawMenuItems()
{
    for (const std::unique_ptr<IEditorPanel>& panel : m_panels)
    {
        if (ImGui::MenuItem(panel->displayName(), nullptr, panel->isOpen()))
        {
            panel->setOpen(!panel->isOpen());
        }
    }
}

std::vector<std::string_view> PanelRegistry::openIds() const
{
    std::vector<std::string_view> ids;
    for (const std::unique_ptr<IEditorPanel>& panel : m_panels)
    {
        if (panel->isOpen())
        {
            ids.push_back(panel->id());
        }
    }
    return ids;
}

void PanelRegistry::add(std::unique_ptr<IEditorPanel> panel)
{
    RM_ASSERT(find(panel->id()) == nullptr, "Panel ids must be unique");
    m_panels.push_back(std::move(panel));
}

} // namespace rm::editor
