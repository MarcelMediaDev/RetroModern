// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Editor/Inspector/ScriptDrawer.h
//  Description: The inspector drawer of the Script component: picks the script among the project's Lua files, makes
//               new ones from a template, and edits the settings the script exposes.
// =====================================================================================================================

#pragma once

#include "Editor/Inspector/InspectorDrawers.h"

namespace rm::editor
{

// Rows of the Script component. The script is chosen for every inspected object; the settings are shown for one object,
// as each object keeps its own values. A script that fails to load shows its error.
void drawScript(const ComponentDrawContext& context);

} // namespace rm::editor
