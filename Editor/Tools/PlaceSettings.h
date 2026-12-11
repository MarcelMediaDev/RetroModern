// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Editor/Tools/PlaceSettings.h
//  Description: The shape and options the Place tool uses; shared with the Shapes panel.
// =====================================================================================================================
#pragma once

#include "Engine/Geometry/Shapes.h"

namespace rm::editor
{

struct PlaceSettings
{
    geometry::ShapeKind kind = geometry::ShapeKind::Box;
    // New shapes snap their position along the ground to multiples of `gridSize` metres.
    bool snapToGrid = true;
    float gridSize = 1.0f;
    // Turn of new shapes around the vertical axis, changed with [ and ].
    float yawDegrees = 0.0f;
};

} // namespace rm::editor