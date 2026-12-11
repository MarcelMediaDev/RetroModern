// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Panels/ViewportPanel.h
//  Description: The Scene View: shows the scene through the editor camera, steers that camera with the mouse and
//               keyboard while the pointer is over it, selects objects by clicking, outlines the selection, moves,
//               rotates and scales it with a gizmo, switches the render preset and adds models dropped on it from
//               the Asset Browser. While playing it shows the running game through the editor camera, which can still
//               be steered.
// =====================================================================================================================

#pragma once

#include "Editor/Panels/EditorPanel.h"
#include "Editor/Panels/ViewFrame.h"
#include "Editor/Viewport/Picking.h"
#include "Engine/Core/Guid.h"

#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace rm
{
class GameObject;
class Renderer;
} // namespace rm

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

    // Size in pixels to render the next frame at (see ViewFrame).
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
    // Draws every active camera of the shown scene (with its whole frustum when selected) and keeps where the markers
    // were drawn for selectAt.
    void drawCameraMarkers(const glm::vec2& topLeft);
    // The camera whose marker passes within a few pixels of `point` (in the view), the nearest one if several.
    [[nodiscard]] std::optional<Guid> cameraMarkerAt(const glm::vec2& point) const;
    void drawSelectionBoxes(const glm::vec2& topLeft);
    void drawSelectionBox(const glm::vec2& topLeft, const GameObject& object, bool active);
    // Returns true while the gizmo is under the mouse or being dragged, so clicks go to it.
    bool drawGizmo(const glm::vec2& topLeft);
    void drawToolbar(const glm::vec2& topLeft);
    void drawPresetSwitch();
    void drawShortcutOverview();
    void drawStarterCard(const glm::vec2& topLeft, const glm::vec2& bottomRight);
    // The active tool's first-use hint in the top right corner, until the user dismisses it.
    void drawFirstUseHint(const glm::vec2& topLeft, const glm::vec2& bottomRight);
    // Align, distribute and drop to ground for the selected objects.
    void drawArrangeMenu();
    void dropSelectionToGround();
    // Tool shortcuts, Escape back to Select and X for the gizmo's space.
    void handleToolKeys();
    // Gives the active tool this frame's input and lets it draw its overlay. `canPress` is false while the mouse is
    // not free for a new click (navigating, over a gizmo handle, outside the view).
    void runTool(const glm::vec2& topLeft, bool canPress);
    // The active tool's hint at the bottom of the view.
    void drawHintBar(const glm::vec2& topLeft, const glm::vec2& bottomRight);
    // Takes models dragged from the Asset Browser anywhere over the view.
    void acceptDrop(const glm::vec2& topLeft, const glm::vec2& bottomRight);
    // Adds a model's objects where `point` (in the view) looks at, as one undo step, and selects them.
    void addModel(const Guid& asset, const glm::vec2& point);
    // A material dragged over the view: names the surface it would go on, and on drop gives the surface the material.
    void applyMaterial(const Guid& material, const glm::vec2& point, bool drop);
    // The same for an image: its material (made when it has none) goes on the surface.
    void applyTexture(const Guid& texture, const glm::vec2& point, bool drop);

    const Renderer& m_renderer;
    EditorContext& m_context;
    std::size_t m_preset = 0; // into renderPresets()
    Navigation m_navigation = Navigation::None;
    bool m_gizmoDragging = false;
    ViewFrame m_view;

    // While moving with Snap to objects: the boxes of the other objects, the selection's box and the gizmo's position
    // when the drag began, and the boxes it is snapped to now (drawn as feedback).
    std::vector<WorldBox> m_snapTargets;
    std::optional<WorldBox> m_dragStartBox;
    glm::vec3 m_dragStartPivot{0.0f};
    std::vector<WorldBox> m_snapMatched;

    struct DrawnMarker
    {
        Guid object;
        std::vector<ViewportSegment> lines; // in the view, origin top-left
    };
    std::vector<DrawnMarker> m_cameraMarkers;
};

// Moves the editor camera so the selected objects fill the view. Does nothing without a selection or for folders.
void focusSelection(EditorContext& context);

} // namespace rm::editor
