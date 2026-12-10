// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Panels/GameViewPanel.h
//  Description: The Game View: shows the scene through its primary camera, as the runtime would, both while editing
//               and while playing. The editor renders its frame only while the panel is visible.
// =====================================================================================================================

#pragma once

#include "Editor/Panels/EditorPanel.h"
#include "Editor/Panels/ViewFrame.h"

#include <cstdint>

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

private:
    const Renderer& m_renderer;
    ViewFrame m_view;
    bool m_hasCamera = false;
};

} // namespace rm::editor
