// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Panels/GameViewPanel.h
//  Description: The Game View: shows the scene through its primary camera, as the runtime would, both while editing
//               and while playing. While the game runs a click in it takes the mouse and keyboard for the player until
//               Esc. The editor renders its frame only while the panel is visible.
// =====================================================================================================================

#pragma once

#include "Editor/Panels/EditorPanel.h"
#include "Editor/Panels/ViewFrame.h"
#include "Engine/UI/UiBuilder.h"

#include <glm/vec4.hpp>

#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

namespace rm
{
class Renderer;
} // namespace rm

namespace rm::editor
{

class GameViewPanel final : public IEditorPanel
{
public:
    explicit GameViewPanel(const Renderer& renderer);

    [[nodiscard]] std::string_view id() const override { return "game"; }
    [[nodiscard]] const char* displayName() const override;
    [[nodiscard]] bool fillsWindow() const override { return true; }
    void onImGui() override;

    // Size in pixels to render the next frame at (see ViewFrame).
    [[nodiscard]] uint32_t frameWidth() const { return m_view.frameWidth(); }
    [[nodiscard]] uint32_t frameHeight() const { return m_view.frameHeight(); }

    // Whether the latest frame found a camera to show the game through; without one the view explains why it is
    // empty instead of showing an image.
    void setHasCamera(bool hasCamera) { m_hasCamera = hasCamera; }

    // Whether a click in the view may take the keys and the mouse for the game (it is running and has a player or
    // scripts). When it is not, a taken mouse is given back. `player` tells the hint which keys steer the game.
    void setCaptureAllowed(bool allowed, bool player = false);
    // Whether the player has the mouse: hidden and held in the window, its movement steering the player.
    [[nodiscard]] bool captured() const { return m_captured; }

    // The mouse over the game's picture, in frame pixels, as of the latest UI frame; empty when it is somewhere else
    // or the player has it. Meant for the game's interface (see UiBuilder).
    [[nodiscard]] const std::optional<UiMouse>& mouse() const { return m_mouse; }
    // Whether the mouse is over a button of the game's interface. A click on one is the button's, so it does not take
    // the mouse for the player.
    void setOverButton(bool over) { m_overButton = over; }
    // Rectangles in frame pixels (x, y, width, height) to outline over the picture, such as the selected interface
    // elements.
    void setOutlines(std::vector<glm::vec4> outlines) { m_outlines = std::move(outlines); }

private:
    void updateCapture();
    void drawCaptureHint() const;
    void drawOutlines() const;
    void release();

    const Renderer& m_renderer;
    ViewFrame m_view;
    bool m_hasCamera = false;
    bool m_captureAllowed = false;
    bool m_playerRuns = false;
    bool m_captured = false;
    std::optional<UiMouse> m_mouse;
    bool m_overButton = false;
    std::vector<glm::vec4> m_outlines;
};

} // namespace rm::editor
