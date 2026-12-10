// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Panels/GameViewPanel.cpp
//  Description: Implementation of the Game View panel.
// =====================================================================================================================

#include "Editor/Panels/GameViewPanel.h"

#include "Editor/UI/Dockspace.h"
#include "Editor/UI/Theme.h"
#include "Engine/Renderer/Renderer.h"

#include <imgui.h>

namespace rm::editor
{

GameViewPanel::GameViewPanel(const Renderer& renderer)
    : m_renderer(renderer)
{
}

const char* GameViewPanel::displayName() const
{
    return panel_names::kGameView;
}

void GameViewPanel::onImGui()
{
    if (!m_view.begin())
    {
        return;
    }
    if (m_hasCamera)
    {
        m_view.drawImage(m_renderer.outputTexture(view_targets::kGame));
        return;
    }
    const ImVec2 padding = ImGui::GetStyle().WindowPadding;
    ImGui::SetCursorScreenPos(ImVec2(m_view.topLeft().x + padding.x, m_view.topLeft().y + padding.y));
    ImGui::PushTextWrapPos(m_view.bottomRight().x - padding.x);
    ImGui::TextColored(defaultTheme().colors.textMuted,
                       "No camera. The game is seen through the first active camera with Primary ticked; add a "
                       "Camera component to an object (Create > Camera) or tick Primary on one.");
    ImGui::PopTextWrapPos();
}

} // namespace rm::editor
