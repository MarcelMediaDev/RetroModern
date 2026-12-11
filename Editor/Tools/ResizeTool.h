// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Editor/Tools/ResizeTool.h
//  Description: The Resize tool: drag handles on the faces of a shape to change its size.
// =====================================================================================================================
#pragma once

#include <string_view>

namespace rm::editor
{

class ToolManager;

inline constexpr std::string_view kResizeToolId = "resize";

void registerResizeTool(ToolManager& tools);

} // namespace rm::editor