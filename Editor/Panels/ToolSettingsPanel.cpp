// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Editor/Panels/ToolSettingsPanel.cpp
//  Description: Implementation of the Tool Settings panel.
// =====================================================================================================================

#include "Editor/Panels/ToolSettingsPanel.h"

#include "Editor/Application/EditorContext.h"
#include "Editor/Tools/ToolManager.h"
#include "Editor/UI/Dockspace.h"
#include "Editor/UI/Theme.h"

#include <imgui.h>

namespace rm::editor
{

const char* ToolSettingsPanel::displayName() const
{
    return panel_names::kToolSettings;
}

void ToolSettingsPanel::onImGui()
{
    IViewportTool& tool = m_context.tools.active();
    ImGui::TextUnformatted(tool.displayName());
    ImGui::PushStyleColor(ImGuiCol_Text, defaultTheme().colors.textMuted);
    ImGui::TextWrapped("%s", tool.tooltip());
    ImGui::PopStyleColor();
    ImGui::Separator();
    ImGui::BeginDisabled(m_context.play.isPlaying());
    tool.drawSettings(m_context);
    ImGui::EndDisabled();
}

} // namespace rm::editor
