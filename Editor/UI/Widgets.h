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

#include <string_view>

namespace rm::editor::ui
{

// The tooltip of the item drawn last: `text`, and when `docLink` is not empty a muted line telling where to read
// more (a document path, optionally with a heading, such as "Documentation/User/Shapes.md#ramps").
void helpTooltip(const char* text, std::string_view docLink = {});

// A button that looks pressed while `active`; returns true when it was clicked. Has a help tooltip.
[[nodiscard]] bool toolButton(const char* label, bool active, const char* tooltip, std::string_view docLink = {});

// A fold for settings most users never need, closed by default. Returns whether it is open; draw the settings only
// then.
[[nodiscard]] bool moreSettings(const char* tooltip = "Settings for when you want more control.");

} // namespace rm::editor::ui
