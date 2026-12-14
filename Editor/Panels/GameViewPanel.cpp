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
        m_mouse.reset();
        return;
    }
    if (m_hasCamera)
    {
        m_view.drawImage(m_renderer.outputTexture(view_targets::kGame));
        const ImVec2 topLeft(m_view.topLeft().x, m_view.topLeft().y);
        const ImVec2 bottomRight(m_view.bottomRight().x, m_view.bottomRight().y);
        if ((!m_captured || !m_playerRuns) && ImGui::IsWindowHovered() &&
            ImGui::IsMouseHoveringRect(topLeft, bottomRight))
        {
            const ImVec2 mouse = ImGui::GetMousePos();
            m_mouse = UiMouse{.position = {mouse.x - topLeft.x, mouse.y - topLeft.y},
                              .down = ImGui::IsMouseDown(ImGuiMouseButton_Left)};
        }
        else
        {
            m_mouse.reset();
        }
        updateCapture();
        drawCaptureHint();
        drawOutlines();
        return;
    }
    release();
    m_mouse.reset();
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
        ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !m_overButton)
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

void GameViewPanel::drawOutlines() const
{
    ImDrawList& drawList = *ImGui::GetWindowDrawList();
    const ImU32 color = ImGui::ColorConvertFloat4ToU32(ImVec4(1.0f, 0.8f, 0.2f, 1.0f));
    for (const glm::vec4& rect : m_outlines)
    {
        const ImVec2 topLeft(m_view.topLeft().x + rect.x, m_view.topLeft().y + rect.y);
        drawList.AddRect(topLeft, ImVec2(topLeft.x + rect.z, topLeft.y + rect.w), color, 0.0f, 0, 2.0f * uiScale());
    }
}
} // namespace rm::editor
