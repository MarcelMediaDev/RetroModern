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
        release();
        return;
    }
    if (m_hasCamera)
    {
        m_view.drawImage(m_renderer.outputTexture(view_targets::kGame));
        updateCapture();
        drawCaptureHint();
        drawPrompt();
        return;
    }
    release();
    const ImVec2 padding = ImGui::GetStyle().WindowPadding;
    ImGui::SetCursorScreenPos(ImVec2(m_view.topLeft().x + padding.x, m_view.topLeft().y + padding.y));
    ImGui::PushTextWrapPos(m_view.bottomRight().x - padding.x);
    ImGui::TextColored(defaultTheme().colors.textMuted,
                       "No camera. The game is seen through the first active camera with Primary ticked; add a "
                       "Camera component to an object (Create > Camera) or tick Primary on one.");
    ImGui::PopTextWrapPos();
}

void GameViewPanel::setCaptureAllowed(bool allowed, bool player)
{
    m_captureAllowed = allowed;
    m_playerRuns = player;
    if (!allowed)
    {
        release();
    }
}

void GameViewPanel::updateCapture()
{
    if (!m_captureAllowed)
    {
        return;
    }
    if (m_captured)
    {
        if (ImGui::IsKeyPressed(ImGuiKey_Escape, false))
        {
            release();
        }
        return;
    }
    const ImVec2 topLeft(m_view.topLeft().x, m_view.topLeft().y);
    const ImVec2 bottomRight(m_view.bottomRight().x, m_view.bottomRight().y);
    if (ImGui::IsWindowHovered() && ImGui::IsMouseHoveringRect(topLeft, bottomRight) &&
        ImGui::IsMouseClicked(ImGuiMouseButton_Left))
    {
        m_captured = true;
        // Space would press whichever button the keyboard navigation last stopped on.
        ImGui::GetIO().ConfigFlags &= ~ImGuiConfigFlags_NavEnableKeyboard;
    }
}

void GameViewPanel::release()
{
    if (m_captured)
    {
        m_captured = false;
        ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    }
}

void GameViewPanel::drawCaptureHint() const
{
    if (!m_captureAllowed)
    {
        return;
    }
    const char* hint =
        m_playerRuns
            ? (m_captured ? "WASD to move, Space to jump, Shift to sprint, E to use, Esc to give the mouse back"
                          : "Click here to control the player")
            : (m_captured ? "Esc to give the mouse back" : "Click here to use the keys and the mouse");
    const float pad = ImGui::GetStyle().WindowPadding.x;
    const ImVec2 size = ImGui::CalcTextSize(hint);
    const ImVec2 corner(m_view.topLeft().x + pad, m_view.bottomRight().y - size.y - pad * 2.0f);
    ImDrawList& drawList = *ImGui::GetWindowDrawList();
    drawList.AddRectFilled(ImVec2(corner.x - pad * 0.5f, corner.y - pad * 0.5f),
                           ImVec2(corner.x + size.x + pad * 0.5f, corner.y + size.y + pad * 0.5f),
                           ImGui::ColorConvertFloat4ToU32(ImVec4(0.0f, 0.0f, 0.0f, 0.55f)), 3.0f * uiScale());
    drawList.AddText(corner, ImGui::ColorConvertFloat4ToU32(defaultTheme().colors.text), hint);
}

void GameViewPanel::drawPrompt() const
{
    if (!m_captured || m_prompt.empty())
    {
        return;
    }
    const std::string text = "[E] " + m_prompt;
    const float pad = ImGui::GetStyle().WindowPadding.x;
    const ImVec2 size = ImGui::CalcTextSize(text.c_str());
    const float centre = (m_view.topLeft().x + m_view.bottomRight().x) * 0.5f;
    const float height = m_view.bottomRight().y - m_view.topLeft().y;
    const ImVec2 corner(centre - size.x * 0.5f, m_view.bottomRight().y - height * 0.2f - size.y);
    ImDrawList& drawList = *ImGui::GetWindowDrawList();
    drawList.AddRectFilled(ImVec2(corner.x - pad, corner.y - pad * 0.5f),
                           ImVec2(corner.x + size.x + pad, corner.y + size.y + pad * 0.5f),
                           ImGui::ColorConvertFloat4ToU32(ImVec4(0.0f, 0.0f, 0.0f, 0.65f)), 3.0f * uiScale());
    drawList.AddText(corner, ImGui::ColorConvertFloat4ToU32(defaultTheme().colors.text), text.c_str());
}

} // namespace rm::editor
