// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Editor/Tools/TransformTools.h
//  Description: The built-in tools: Select, Move, Rotate and Scale.
// =====================================================================================================================

#pragma once

namespace rm::editor
{

class ToolManager;

// Adds Select (no gizmo), Move (W), Rotate (E) and Scale (R), in that order.
void registerTransformTools(ToolManager& tools);

} // namespace rm::editor
