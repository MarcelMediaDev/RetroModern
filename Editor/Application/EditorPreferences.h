// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Editor/Application/EditorPreferences.h
//  Description: The editor settings that stay between sessions: snapping and the grid for placing shapes.
// =====================================================================================================================
#pragma once

#include "Editor/Tools/PlaceSettings.h"
#include "Editor/Viewport/Gizmo.h"

#include <filesystem>
#include <string>

namespace rm::editor
{

// Reads and writes `Preferences.txt` in the editor's user data folder: one `name=value` line per setting, unknown lines
// ignored so older and newer editors can share a file.
class EditorPreferences
{
public:
    // Reads the file into the settings; missing or unreadable values keep what the settings already hold. An empty
    // path keeps everything in memory only.
    void load(const std::filesystem::path& file, GizmoSettings& gizmo, PlaceSettings& place);
    // Writes the file when a setting differs from what was last read or written.
    void saveIfChanged(const GizmoSettings& gizmo, const PlaceSettings& place);

private:
    std::filesystem::path m_file;
    std::string m_saved; // the text last read or written
};

} // namespace rm::editor