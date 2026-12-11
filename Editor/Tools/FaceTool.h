// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Editor/Tools/FaceTool.h
//  Description: The Face tool: push, pull and extrude the faces of a shape, or split them into smaller ones.
// =====================================================================================================================
#pragma once

#include <string_view>

namespace rm::editor
{

class ToolManager;

inline constexpr std::string_view kFaceToolId = "face";

void registerFaceTool(ToolManager& tools);

} // namespace rm::editor
