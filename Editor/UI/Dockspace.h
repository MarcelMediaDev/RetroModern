// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/UI/Dockspace.h
//  Description: The dock area that fills the editor window below the main menu, built from a workspace's default
//               layout when it has none.
// =====================================================================================================================

#pragma once

namespace rm::editor
{

struct Workspace;

// Window titles of the panels (ImGui identifies docked windows by name).
namespace panel_names
{
inline constexpr const char* kViewport = "Scene View";
inline constexpr const char* kGameView = "Game View";
inline constexpr const char* kHierarchy = "Hierarchy";
inline constexpr const char* kShapes = "Shapes";
inline constexpr const char* kInspector = "Inspector";
inline constexpr const char* kToolSettings = "Tool Settings";
inline constexpr const char* kConsole = "Console";
inline constexpr const char* kGraph = "Visual Script";
inline constexpr const char* kAssets = "Asset Browser";
inline constexpr const char* kDiagnostics = "Diagnostics";
} // namespace panel_names

class Dockspace
{
public:
    // Call once per UI frame after the main menu bar and before any panel. Builds the workspace's default layout when
    // there is no layout or a reset was requested. Its background covers the window, which the renderer leaves alone.
    void draw(const Workspace& workspace);

    // The default layout replaces the current one on the next draw().
    void resetLayout() { m_resetRequested = true; }

private:
    bool m_resetRequested = false;
};

} // namespace rm::editor
