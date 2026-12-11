// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Editor/Tools/PathTool.h
//  Description: The Path tool: add, move, insert and delete the points of roads, walls, fences and boundaries.
// =====================================================================================================================
#pragma once

#include <string_view>

namespace rm::editor
{

class ToolManager;

inline constexpr std::string_view kPathToolId = "path";

void registerPathTool(ToolManager& tools);

} // namespace rm::editor