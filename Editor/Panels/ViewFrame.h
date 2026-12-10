// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Panels/ViewFrame.h
//  Description: The image area of a view panel (the Scene and Game views): records its size for the next rendered
//               frame and draws the renderer's output texture into it.
// =====================================================================================================================

#pragma once

#include <glm/vec2.hpp>

#include <cstdint>

namespace rm::editor
{

// FrameView::target of each view, so the renderer keeps their images and statistics apart.
namespace view_targets
{
inline constexpr uint32_t kScene = 0;
inline constexpr uint32_t kGame = 1;
} // namespace view_targets

class ViewFrame
{
public:
    // Call first in the panel's onImGui(). Takes the window's remaining content area as the size of the next frame;
    // returns false when it is empty (nothing to draw).
    bool begin();
    // Draws `texture` (Renderer::outputTexture()) over the area; nothing when it is 0. The texture holds the previous
    // frame, so while the panel is being resized it is stretched for one frame.
    void drawImage(uint64_t texture) const;

    // The area in the latest begin(), in screen pixels.
    [[nodiscard]] glm::vec2 topLeft() const { return m_topLeft; }
    [[nodiscard]] glm::vec2 bottomRight() const { return m_topLeft + glm::vec2(m_width, m_height); }
    [[nodiscard]] uint32_t width() const { return m_width; }
    [[nodiscard]] uint32_t height() const { return m_height; }

    // Size in pixels to render the next frame at: the area in the latest UI frame, or 0 x 0 when the panel was not
    // drawn in it (closed or hidden behind another tab; then nothing needs rendering).
    [[nodiscard]] uint32_t frameWidth() const;
    [[nodiscard]] uint32_t frameHeight() const;

private:
    glm::vec2 m_topLeft{0.0f};
    uint32_t m_width = 0;
    uint32_t m_height = 0;
    int m_drawnInFrame = -1;
};

} // namespace rm::editor
