// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Panels/ViewportPanel.h
//  Description: The scene viewport: shows the renderer's output texture, steers the editor camera with the mouse
//               and keyboard while the pointer is over it, selects objects by clicking, outlines the selection and
//               moves, rotates and scales it with a gizmo.
// =====================================================================================================================

#pragma once

#include "Editor/Panels/EditorPanel.h"

#include <glm/vec2.hpp>

#include <cstdint>

namespace rm
{
class Renderer;
}

namespace rm::editor
{

struct EditorContext;

class ViewportPanel final : public IEditorPanel
{
public:
    ViewportPanel(const Renderer& renderer, EditorContext& context);

    [[nodiscard]] std::string_view id() const override { return "viewport"; }
    [[nodiscard]] const char* displayName() const override;
    [[nodiscard]] bool fillsWindow() const override { return true; }
    void onImGui() override;

    // Size in pixels to render the next frame at: the viewport's area in the latest UI frame, or 0 x 0 when the
    // viewport was not visible in it (then nothing needs rendering).
    [[nodiscard]] uint32_t frameWidth() const;
    [[nodiscard]] uint32_t frameHeight() const;

private:
    enum class Navigation : uint8_t
    {
        None,
        Fly,   // right mouse button held: look around, WASD/QE to move
        Orbit, // Alt + left mouse button held
        Pan,   // middle mouse button held
    };

    void navigate(bool hovered, float viewportHeight);
    void selectAt(const glm::vec2& point);
    void drawSelectionBox(const glm::vec2& topLeft);
    // Returns true while the gizmo is under the mouse or being dragged, so clicks go to it.
    bool drawGizmo(const glm::vec2& topLeft);
    void drawToolbar(const glm::vec2& topLeft);
    void handleGizmoKeys();

    const Renderer& m_renderer;
    EditorContext& m_context;
    Navigation m_navigation = Navigation::None;
    bool m_gizmoDragging = false;
    uint32_t m_width = 0;
    uint32_t m_height = 0;
    int m_drawnInFrame = -1;
};

// Moves the editor camera so the selected object fills the view. Does nothing without a selection or for folders.
void focusSelection(EditorContext& context);

} // namespace rm::editor
