// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Editor/UI/Widgets.h
//  Description: Small controls shared by the editor's panels: help tooltips, toolbar buttons and the "More settings"
//               fold.
// =====================================================================================================================

#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace rm::editor::ui
{

// The tooltip of the item drawn last: `text`, and when `docLink` is not empty a muted line telling where to read
// more (a document path, optionally with a heading, such as "Documentation/User/Shapes.md#ramps").
void helpTooltip(const char* text, std::string_view docLink = {});

// A button that looks pressed while `active`; returns true when it was clicked. Has a help tooltip.
[[nodiscard]] bool toolButton(const char* label, bool active, const char* tooltip, std::string_view docLink = {});

// What the editor's guidance remembers for the user between sessions (saved with the editor preferences).
struct Guidance
{
    // Every "More settings" fold opens and closes together.
    bool moreSettingsOpen = false;
    // The tools whose first-use hint the user has dismissed, by tool id.
    std::vector<std::string> dismissedHints;
};

// A fold for settings most users never need. `open` is its state, kept in Guidance. Returns whether it is open; draw
// the settings only then. Inside a property table, start a row first: the fold spans the table's columns.
[[nodiscard]] bool moreSettings(bool& open, const char* tooltip = "Settings for when you want more control.");

} // namespace rm::editor::ui
