// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Viewport/Gizmo.cpp
//  Description: Implementation of the gizmo helpers.
// =====================================================================================================================

#include "Editor/Viewport/Gizmo.h"

#include <glm/matrix.hpp>

namespace rm::editor
{

float snapStep(const GizmoSettings& settings)
{
    switch (settings.operation)
    {
    case GizmoOperation::Move:
        return settings.moveStep;
    case GizmoOperation::Rotate:
        return settings.rotateStepDegrees;
    case GizmoOperation::Scale:
        return settings.scaleStep;
    }
    return 0.0f;
}

TransformComponent applyGizmo(const TransformComponent& current, const glm::mat4& parentWorld, const glm::mat4& world,
                              GizmoOperation operation)
{
    TransformComponent moved = current;
    moved.setLocalMatrix(glm::inverse(parentWorld) * world);
    TransformComponent result = current;
    switch (operation)
    {
    case GizmoOperation::Move:
        result.position = moved.position;
        break;
    case GizmoOperation::Rotate:
        result.rotation = moved.rotation;
        break;
    case GizmoOperation::Scale:
        result.scale = moved.scale;
        break;
    }
    return result;
}

} // namespace rm::editor
