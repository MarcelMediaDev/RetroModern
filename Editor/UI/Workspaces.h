// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/UI/Workspaces.h
//  Description: Workspaces: named sets of open panels with their own dock layout, saved per user with the panels that
//               were left open, and switching between them.
// =====================================================================================================================

#pragma once

#include <imgui.h>

#include <cstddef>
#include <filesystem>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace rm::editor
{

struct Workspace
{
    std::string_view id; // names its saved layout file; never shown
    const char* name;
    const char* tooltip;
    std::span<const std::string_view> panels; // ids of the panels open in it
    // Docks the panels' windows into the empty dock node `dockspace` (its default layout).
    void (*buildLayout)(ImGuiID dockspace);
};

// In menu order; the first is used when none was chosen yet.
[[nodiscard]] std::span<const Workspace> workspaces();

// Keeps each workspace's layout in `<directory>/Layouts/<id>.ini` and the chosen workspace in
// `<directory>/Workspace.txt`. ImGui's own ini saving must be off (ImGuiLayer does that).
class WorkspaceManager
{
public:
    // Reads the chosen workspace and loads its saved layout. Call after ImGui is created and before the first frame.
    // With an empty `directory` nothing is loaded or saved.
    void initialize(const std::filesystem::path& directory);

    [[nodiscard]] const Workspace& current() const { return workspaces()[m_current]; }
    [[nodiscard]] std::size_t currentIndex() const { return m_current; }

    // Switches to another workspace at the start of the next frame (layouts can only be loaded between frames).
    void select(std::size_t index) { m_pending = index; }

    // Call before ImGui's frame starts. Carries out a requested switch: saves the current layout and loads the next
    // workspace's (an unsaved one gets its default layout from the Dockspace). Returns the workspace switched to,
    // whose panels the caller opens, or null.
    [[nodiscard]] const Workspace* beforeFrame();

    // Call after ImGui's frame ends: saves the layout when ImGui reports a change.
    void afterFrame();

    // The ids of the panels to open in the current workspace: the ones left open last time, or its defaults for a
    // workspace that was never changed. Call after initialize() and after beforeFrame() switched.
    [[nodiscard]] std::vector<std::string> panelsToOpen();

    // Call after ImGui's frame: saves which panels are open in the current workspace when that changed.
    void rememberPanels(std::span<const std::string_view> open);

    // Saves the current layout and the chosen workspace.
    void save() const;

private:
    [[nodiscard]] std::filesystem::path layoutFile(const Workspace& workspace) const;
    [[nodiscard]] std::filesystem::path panelsFile(const Workspace& workspace) const;
    void saveLayout() const;

    std::filesystem::path m_directory;
    std::size_t m_current = 0;
    std::optional<std::size_t> m_pending;
    std::string m_rememberedPanels; // the panel ids, one per line, as last read or written for the current workspace
};

} // namespace rm::editor
