// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Panels/ViewportPanel.cpp
//  Description: Implementation of the scene viewport panel.
// =====================================================================================================================

#include "Editor/Panels/ViewportPanel.h"

#include "Editor/UI/Dockspace.h"
#include "Engine/Renderer/Renderer.h"

#include <imgui.h>

#include <algorithm>

namespace rm::editor
{

namespace
{

float keyAxis(ImGuiKey negative, ImGuiKey positive)
{
    return (ImGui::IsKeyDown(positive) ? 1.0f : 0.0f) - (ImGui::IsKeyDown(negative) ? 1.0f : 0.0f);
}

} // namespace

ViewportPanel::ViewportPanel(const Renderer& renderer)
    : m_renderer(renderer)
{
}

const char* ViewportPanel::displayName() const
{
    return panel_names::kViewport;
}

void ViewportPanel::onImGui()
{
    const ImVec2 area = ImGui::GetContentRegionAvail();
    m_width = static_cast<uint32_t>(std::max(area.x, 0.0f));
    m_height = static_cast<uint32_t>(std::max(area.y, 0.0f));
    m_drawnInFrame = ImGui::GetFrameCount();
    if (m_width == 0 || m_height == 0)
    {
        return;
    }

    // The texture holds the previous frame, so while the panel is being resized it is stretched for one frame.
    const ImVec2 topLeft = ImGui::GetCursorScreenPos();
    const ImVec2 bottomRight(topLeft.x + area.x, topLeft.y + area.y);
    if (const uint64_t texture = m_renderer.outputTexture(); texture != 0)
    {
        // Texture rows start at the bottom; ImGui's start at the top.
        ImGui::GetWindowDrawList()->AddImage(ImTextureRef(static_cast<ImTextureID>(texture)), topLeft, bottomRight,
                                             ImVec2(0.0f, 1.0f), ImVec2(1.0f, 0.0f));
    }
    // Takes the mouse buttons, so dragging in the viewport never moves the window.
    ImGui::InvisibleButton("##ViewportInput", area,
                           ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight |
                               ImGuiButtonFlags_MouseButtonMiddle);
    const bool hovered = ImGui::IsItemHovered();
    navigate(hovered, area.y);
}

uint32_t ViewportPanel::frameWidth() const
{
    return m_drawnInFrame == ImGui::GetFrameCount() ? m_width : 0;
}

uint32_t ViewportPanel::frameHeight() const
{
    return m_drawnInFrame == ImGui::GetFrameCount() ? m_height : 0;
}

void ViewportPanel::navigate(bool hovered, float viewportHeight)
{
    const ImGuiIO& io = ImGui::GetIO();
    if (m_navigation == Navigation::None && hovered)
    {
        if (ImGui::IsMouseClicked(ImGuiMouseButton_Right))
        {
            m_navigation = Navigation::Fly;
        }
        else if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) && io.KeyAlt)
        {
            m_navigation = Navigation::Orbit;
        }
        else if (ImGui::IsMouseClicked(ImGuiMouseButton_Middle))
        {
            m_navigation = Navigation::Pan;
        }
        if (io.MouseWheel != 0.0f)
        {
            m_camera.dolly(io.MouseWheel);
        }
    }

    const glm::vec2 mouseDelta(io.MouseDelta.x, io.MouseDelta.y);
    switch (m_navigation)
    {
    case Navigation::None:
        return;
    case Navigation::Fly:
        if (!ImGui::IsMouseDown(ImGuiMouseButton_Right))
        {
            m_navigation = Navigation::None;
            return;
        }
        m_camera.fly(
            mouseDelta,
            {keyAxis(ImGuiKey_A, ImGuiKey_D), keyAxis(ImGuiKey_Q, ImGuiKey_E), keyAxis(ImGuiKey_S, ImGuiKey_W)},
            io.DeltaTime, io.KeyShift);
        ImGui::SetMouseCursor(ImGuiMouseCursor_None);
        return;
    case Navigation::Orbit:
        if (!ImGui::IsMouseDown(ImGuiMouseButton_Left))
        {
            m_navigation = Navigation::None;
            return;
        }
        m_camera.orbit(mouseDelta);
        return;
    case Navigation::Pan:
        if (!ImGui::IsMouseDown(ImGuiMouseButton_Middle))
        {
            m_navigation = Navigation::None;
            return;
        }
        m_camera.pan(mouseDelta, viewportHeight);
        return;
    }
}

} // namespace rm::editor
