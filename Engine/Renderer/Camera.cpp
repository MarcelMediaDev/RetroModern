// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Camera.cpp
//  Description: Camera orientation helpers and matrix construction.
// =====================================================================================================================

#include "Engine/Renderer/Camera.h"

#include <glm/geometric.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <cmath>

namespace rm
{

glm::vec3 Camera::forward() const
{
    return rotation * glm::vec3(0.0f, 0.0f, -1.0f);
}

void Camera::lookAt(const glm::vec3& target, const glm::vec3& up)
{
    const glm::vec3 offset = target - position;
    if (glm::dot(offset, offset) < 1e-12f)
    {
        return;
    }
    const glm::vec3 direction = glm::normalize(offset);
    // Looking straight along `up` leaves the roll undefined; fall back to a perpendicular up vector.
    const glm::vec3 safeUp =
        std::abs(glm::dot(direction, glm::normalize(up))) > 0.9999f ? glm::vec3(0.0f, 0.0f, -1.0f) : up;
    rotation = glm::quatLookAtRH(direction, safeUp);
}

glm::mat4 Camera::viewMatrix() const
{
    return glm::mat4_cast(glm::conjugate(rotation)) * glm::translate(glm::mat4(1.0f), -position);
}

glm::mat4 Camera::projectionMatrix(float aspectRatio) const
{
    // GLM's zero-to-one projection maps its near argument to depth 0; swapping the planes reverses the range.
    return glm::perspectiveRH_ZO(verticalFov, aspectRatio, farPlane, nearPlane);
}

} // namespace rm
