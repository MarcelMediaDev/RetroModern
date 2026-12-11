// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Editor/Application/EditorPreferences.h
//  Description: The editor settings that stay between sessions: snapping, the grid for placing shapes, the render look
//  and what the guidance remembers.
// =====================================================================================================================
#pragma once

#include "Editor/Tools/PlaceSettings.h"
#include "Editor/UI/Widgets.h"
#include "Editor/Viewport/Gizmo.h"

#include <cstddef>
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
    void load(const std::filesystem::path& file, GizmoSettings& gizmo, PlaceSettings& place, ui::Guidance& guidance,
              std::size_t& renderPreset);
    // Writes the file when a setting differs from what was last read or written.
    void saveIfChanged(const GizmoSettings& gizmo, const PlaceSettings& place, const ui::Guidance& guidance,
                       std::size_t renderPreset);

private:
    std::filesystem::path m_file;
    std::string m_saved; // the text last read or written
};

} // namespace rm::editor