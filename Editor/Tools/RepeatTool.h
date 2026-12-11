// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Editor/Tools/RepeatTool.h
//  Description: The Repeat tool: copies the selection along a line or around a circle, with a live preview.
// =====================================================================================================================
#pragma once

#include <string_view>

namespace rm::editor
{

class ToolManager;

inline constexpr std::string_view kRepeatToolId = "repeat";

void registerRepeatTool(ToolManager& tools);

} // namespace rm::editor