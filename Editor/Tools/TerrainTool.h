// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Editor/Tools/TerrainTool.h
//  Description: The Terrain tool: raise, smooth, flatten, set the height of and paint the selected terrain.
// =====================================================================================================================
#pragma once

#include <string_view>

namespace rm::editor
{

class ToolManager;

inline constexpr std::string_view kTerrainToolId = "terrain";

void registerTerrainTool(ToolManager& tools);

} // namespace rm::editor