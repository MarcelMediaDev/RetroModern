// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Panels/ViewFrame.cpp
//  Description: Implementation of the view panels' image area.
// =====================================================================================================================

#include "Editor/Panels/ViewFrame.h"

#include <imgui.h>

#include <algorithm>

namespace rm::editor
{

bool ViewFrame::begin()
{
    const ImVec2 area = ImGui::GetContentRegionAvail();
    const ImVec2 cursor = ImGui::GetCursorScreenPos();
    m_topLeft = {cursor.x, cursor.y};
    m_width = static_cast<uint32_t>(std::max(area.x, 0.0f));
    m_height = static_cast<uint32_t>(std::max(area.y, 0.0f));
    m_drawnInFrame = ImGui::GetFrameCount();
    return m_width != 0 && m_height != 0;
}

void ViewFrame::drawImage(uint64_t texture) const
{
    if (texture == 0)
    {
        return;
    }
    const glm::vec2 bottom = bottomRight();
    // Texture rows start at the bottom; ImGui's start at the top.
    ImGui::GetWindowDrawList()->AddImage(ImTextureRef(static_cast<ImTextureID>(texture)),
                                         ImVec2(m_topLeft.x, m_topLeft.y), ImVec2(bottom.x, bottom.y),
                                         ImVec2(0.0f, 1.0f), ImVec2(1.0f, 0.0f));
}

uint32_t ViewFrame::frameWidth() const
{
    return m_drawnInFrame == ImGui::GetFrameCount() ? m_width : 0;
}

uint32_t ViewFrame::frameHeight() const
{
    return m_drawnInFrame == ImGui::GetFrameCount() ? m_height : 0;
}

} // namespace rm::editor
