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

#include <cstdint>
#include <string>
#include <utility>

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

    // What E would do for the player (its target's prompt); empty for nothing. Shown near the bottom of the view while
    // the player has the mouse. A stand-in until the game has its own interface (Phase 8.7).
    void setPrompt(std::string prompt) { m_prompt = std::move(prompt); }

private:
    void updateCapture();
    void drawCaptureHint() const;
    void drawPrompt() const;
    void release();

    const Renderer& m_renderer;
    ViewFrame m_view;
    bool m_hasCamera = false;
    bool m_captureAllowed = false;
    bool m_playerRuns = false;
    bool m_captured = false;
    std::string m_prompt;
};

} // namespace rm::editor
