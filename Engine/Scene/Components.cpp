// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Scene/Components.cpp
//  Description: Helpers of the core scene components.
// =====================================================================================================================

#include "Engine/Scene/Components.h"

#include <glm/geometric.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

namespace rm
{

glm::mat4 TransformComponent::localMatrix() const
{
    return glm::scale(glm::translate(glm::mat4(1.0f), position) * glm::mat4_cast(rotation), scale);
}

void TransformComponent::setLocalMatrix(const glm::mat4& matrix)
{
    glm::vec3 axes[3] = {glm::vec3(matrix[0]), glm::vec3(matrix[1]), glm::vec3(matrix[2])};
    // A mirrored matrix needs an odd number of negative scale axes to leave a proper rotation. The current signs are
    // kept when they fit, otherwise only x is flipped.
    glm::vec3 signs(scale.x < 0.0f ? -1.0f : 1.0f, scale.y < 0.0f ? -1.0f : 1.0f, scale.z < 0.0f ? -1.0f : 1.0f);
    const bool mirrored = glm::dot(glm::cross(axes[0], axes[1]), axes[2]) < 0.0f;
    if (mirrored != (signs.x * signs.y * signs.z < 0.0f))
    {
        signs = mirrored ? glm::vec3(-1.0f, 1.0f, 1.0f) : glm::vec3(1.0f);
    }
    const glm::vec3 axisScale = glm::vec3(glm::length(axes[0]), glm::length(axes[1]), glm::length(axes[2])) * signs;
    for (int axis = 0; axis < 3; ++axis)
    {
        if (axisScale[axis] != 0.0f)
        {
            axes[axis] /= axisScale[axis];
        }
    }
    position = glm::vec3(matrix[3]);
    rotation = glm::normalize(glm::quat_cast(glm::mat3(axes[0], axes[1], axes[2])));
    scale = axisScale;
}

} // namespace rm
