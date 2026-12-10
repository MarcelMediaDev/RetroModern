// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Panels/ViewportPanel.h
//  Description: The scene viewport: shows the renderer's output texture and steers the editor camera with the mouse
//               and keyboard while the pointer is over it.
// =====================================================================================================================

#pragma once

#include "Editor/Panels/EditorPanel.h"
#include "Editor/Viewport/EditorCamera.h"

#include <cstdint>

namespace rm
{
class Renderer;
}

namespace rm::editor
{

class ViewportPanel final : public IEditorPanel
{
public:
    explicit ViewportPanel(const Renderer& renderer);

    [[nodiscard]] std::string_view id() const override { return "viewport"; }
    [[nodiscard]] const char* displayName() const override;
    [[nodiscard]] bool fillsWindow() const override { return true; }
    void onImGui() override;

    // Size in pixels to render the next frame at: the viewport's area in the latest UI frame, or 0 x 0 when the
    // viewport was not visible in it (then nothing needs rendering).
    [[nodiscard]] uint32_t frameWidth() const;
    [[nodiscard]] uint32_t frameHeight() const;

    [[nodiscard]] const EditorCamera& camera() const { return m_camera; }

private:
    enum class Navigation : uint8_t
    {
        None,
        Fly,   // right mouse button held: look around, WASD/QE to move
        Orbit, // Alt + left mouse button held
        Pan,   // middle mouse button held
    };

    void navigate(bool hovered, float viewportHeight);

    const Renderer& m_renderer;
    EditorCamera m_camera;
    Navigation m_navigation = Navigation::None;
    uint32_t m_width = 0;
    uint32_t m_height = 0;
    int m_drawnInFrame = -1;
};

} // namespace rm::editor
