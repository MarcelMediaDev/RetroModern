// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/UI/Dockspace.h
//  Description: The dock area that fills the editor window below the main menu, and its default layout.
// =====================================================================================================================

#pragma once

namespace rm::editor
{

// Names of the windows placed by the default layout (ImGui identifies docked windows by name).
namespace panel_names
{
inline constexpr const char* kViewport = "Viewport";
inline constexpr const char* kHierarchy = "Hierarchy";
inline constexpr const char* kInspector = "Inspector";
inline constexpr const char* kConsole = "Console";
} // namespace panel_names

class Dockspace
{
public:
    // Call once per UI frame after the main menu bar and before any panel. Builds the default layout when there is
    // no saved one or a reset was requested. Its background covers the window, which the renderer leaves untouched.
    void draw();

    // The default layout replaces the current one on the next draw().
    void resetLayout() { m_resetRequested = true; }

private:
    bool m_resetRequested = false;
};

} // namespace rm::editor
