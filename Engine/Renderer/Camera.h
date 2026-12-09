// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Camera.h
//  Description: Perspective camera as plain data, with view and reverse-Z projection matrices. With the identity
//               rotation the camera looks down -Z with +Y up (engine convention).
// =====================================================================================================================

#pragma once

#include <glm/gtc/quaternion.hpp>
#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>

namespace rm
{

struct Camera
{
    glm::vec3 position{0.0f};
    glm::quat rotation{1.0f, 0.0f, 0.0f, 0.0f};
    // Vertical field of view in radians.
    float verticalFov = glm::radians(60.0f);
    // Distances in metres; 0 < nearPlane < farPlane.
    float nearPlane = 0.1f;
    float farPlane = 1000.0f;

    [[nodiscard]] glm::vec3 forward() const;

    // Turns the camera to face `target`. Does nothing if the target is at the camera position.
    void lookAt(const glm::vec3& target, const glm::vec3& up = {0.0f, 1.0f, 0.0f});

    [[nodiscard]] glm::mat4 viewMatrix() const;

    // Maps view depth to [0, 1] reversed: the near plane becomes depth 1 and the far plane depth 0, which spreads
    // floating-point depth precision evenly over distance.
    [[nodiscard]] glm::mat4 projectionMatrix(float aspectRatio) const;
};

} // namespace rm
