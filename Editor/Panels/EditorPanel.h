// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Panels/EditorPanel.h
//  Description: Interface of an editor panel: a dockable window drawn by the PanelRegistry.
// =====================================================================================================================

#pragma once

#include <string_view>

namespace rm::editor
{

// The size of a panel's window the first time it is shown, in pixels at 100% display scaling; 0 lets ImGui choose.
struct PanelSize
{
    float width = 0.0f;
    float height = 0.0f;
};

class IEditorPanel
{
public:
    virtual ~IEditorPanel() = default;

    // Stable identifier, used to find the panel and in saved workspaces. Never shown.
    [[nodiscard]] virtual std::string_view id() const = 0;
    // Window title. ImGui also uses it to remember where the window is docked, so it must not change at run time.
    [[nodiscard]] virtual const char* displayName() const = 0;
    // Where a panel that is not docked starts. Docked panels take the size of their dock.
    [[nodiscard]] virtual PanelSize defaultSize() const { return {}; }
    // True for panels whose content fills the whole window (no padding, no scroll bars), such as the viewport.
    [[nodiscard]] virtual bool fillsWindow() const { return false; }

    // Draws the content inside the panel's window. Called only while the window is open and visible.
    virtual void onImGui() = 0;

    [[nodiscard]] bool isOpen() const { return m_open; }
    void setOpen(bool open) { m_open = open; }

private:
    bool m_open = true;
};

} // namespace rm::editor
