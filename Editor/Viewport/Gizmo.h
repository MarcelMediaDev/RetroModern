// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Viewport/Gizmo.h
//  Description: Settings of the viewport's move/rotate/scale gizmo and turning a gizmo result into an object's
//               transform. The drawing itself (ImGuizmo) is in the viewport panel.
// =====================================================================================================================

#pragma once

#include "Engine/Scene/Components.h"

#include <glm/mat4x4.hpp>

#include <cstdint>

namespace rm::editor
{

enum class GizmoOperation : uint8_t
{
    Move,
    Rotate,
    Scale,
};

enum class GizmoSpace : uint8_t
{
    World, // axes along the world's X, Y and Z
    Local, // axes along the object's own rotation
};

struct GizmoSettings
{
    GizmoOperation operation = GizmoOperation::Move;
    GizmoSpace space = GizmoSpace::World;
    bool snap = false;               // holding Ctrl snaps as well
    float moveStep = 0.5f;           // metres
    float rotateStepDegrees = 15.0f; // degrees
    float scaleStep = 0.1f;          // added to or taken from the scale
    // Moving by dragging an object (Move tool): follow the surface under the pointer, optionally turning the object to
    // stand on it.
    bool surfaceSnap = false;
    bool alignToSurface = false;
    // Moving with the gizmo: the faces of the selection's box snap to faces of nearby objects' boxes.
    bool objectSnap = false;
};

// The snapping step of the current operation, in its unit.
[[nodiscard]] float snapStep(const GizmoSettings& settings);

// The transform an object gets when the gizmo moved its world matrix to `world`, under a parent with world matrix
// `parentWorld`. Only what `operation` changes is taken over (position, rotation or scale), so the other values do not
// pick up rounding errors during a drag.
[[nodiscard]] TransformComponent applyGizmo(const TransformComponent& current, const glm::mat4& parentWorld,
                                            const glm::mat4& world, GizmoOperation operation);

} // namespace rm::editor
