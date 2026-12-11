// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Editor/Tools/BrushTool.h
//  Description: The Brush tool: shapes an editable shape like clay by dragging over it.
// =====================================================================================================================
#pragma once

#include <string_view>

namespace rm::editor
{

class ToolManager;

inline constexpr std::string_view kBrushToolId = "brush";

void registerBrushTool(ToolManager& tools);

} // namespace rm::editor