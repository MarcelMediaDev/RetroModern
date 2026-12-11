// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Editor/Tools/PlaceTool.h
//  Description: The Place tool: puts a chosen shape on the surface under the pointer.
// =====================================================================================================================
#pragma once

#include <string_view>

namespace rm::editor
{

class ToolManager;

inline constexpr std::string_view kPlaceToolId = "place";

// Adds the Place tool. Which shape it places is EditorContext::place.
void registerPlaceTool(ToolManager& tools);

} // namespace rm::editor