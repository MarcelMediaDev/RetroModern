// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Editor/UI/Widgets.cpp
//  Description: Implementation of the shared editor controls.
// =====================================================================================================================

#include "Editor/UI/Widgets.h"

#include "Editor/UI/Theme.h"

#include <imgui.h>

#include <string>

namespace rm::editor::ui
{

void helpTooltip(const char* text, std::string_view docLink)
{
    if (!ImGui::BeginItemTooltip())
    {
        return;
    }
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 30.0f);
    ImGui::TextUnformatted(text);
    if (!docLink.empty())
    {
        const std::string link(docLink);
        ImGui::TextColored(defaultTheme().colors.textMuted, "More in %s", link.c_str());
    }
    ImGui::PopTextWrapPos();
    ImGui::EndTooltip();
}

bool toolButton(const char* label, bool active, const char* tooltip, std::string_view docLink)
{
    const EditorTheme& theme = defaultTheme();
    if (active)
    {
        ImGui::PushStyleColor(ImGuiCol_Button, theme.colors.accent);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, theme.colors.accentHover);
    }
    const bool pressed = ImGui::Button(label);
    if (active)
    {
        ImGui::PopStyleColor(2);
    }
    helpTooltip(tooltip, docLink);
    return pressed;
}

bool moreSettings(bool& open, const char* tooltip)
{
    ImGui::SetNextItemOpen(open, ImGuiCond_Always);
    open = ImGui::CollapsingHeader("More settings", ImGuiTreeNodeFlags_SpanAllColumns);
    helpTooltip(tooltip);
    return open;
}

} // namespace rm::editor::ui
