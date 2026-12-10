// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Viewport/EditorCamera.cpp
//  Description: Implementation of the editor viewport camera.
// =====================================================================================================================

#include "Editor/Viewport/EditorCamera.h"

#include <glm/geometric.hpp>
#include <glm/gtc/quaternion.hpp>

#include <algorithm>
#include <cmath>

namespace rm::editor
{

EditorCamera::EditorCamera()
{
    lookAt({0.0f, 4.0f, 9.0f}, {0.0f, 0.5f, 0.0f});
}

void EditorCamera::lookAt(const glm::vec3& position, const glm::vec3& target)
{
    const glm::vec3 offset = target - position;
    const float length = glm::length(offset);
    if (length <= 0.0f)
    {
        return;
    }
    const glm::vec3 direction = offset / length;
    m_yaw = std::atan2(-direction.x, -direction.z);
    m_pitch = std::clamp(std::asin(std::clamp(direction.y, -1.0f, 1.0f)), kMinPitch, kMaxPitch);
    m_distance = std::clamp(length, kMinDistance, kMaxDistance);
    m_camera.position = position;
    applyAngles();
}

void EditorCamera::fly(const glm::vec2& mouseDelta, const glm::vec3& move, float deltaSeconds, bool fast)
{
    m_yaw -= mouseDelta.x * kRadiansPerPixel;
    m_pitch = std::clamp(m_pitch - mouseDelta.y * kRadiansPerPixel, kMinPitch, kMaxPitch);
    applyAngles();

    const glm::vec3 forward = m_camera.forward();
    const glm::vec3 right = m_camera.rotation * glm::vec3(1.0f, 0.0f, 0.0f);
    const glm::vec3 up(0.0f, 1.0f, 0.0f);
    const float speed = kFlySpeed * (fast ? kFastFlyFactor : 1.0f) * deltaSeconds;
    m_camera.position += (right * move.x + up * move.y + forward * move.z) * speed;
}

void EditorCamera::orbit(const glm::vec2& mouseDelta)
{
    const glm::vec3 center = pivot();
    m_yaw -= mouseDelta.x * kRadiansPerPixel;
    m_pitch = std::clamp(m_pitch - mouseDelta.y * kRadiansPerPixel, kMinPitch, kMaxPitch);
    applyAngles();
    m_camera.position = center - m_camera.forward() * m_distance;
}

void EditorCamera::pan(const glm::vec2& mouseDelta, float viewportHeight)
{
    if (viewportHeight <= 0.0f)
    {
        return;
    }
    // Metres per pixel at the pivot's distance.
    const float scale = 2.0f * m_distance * std::tan(m_camera.verticalFov * 0.5f) / viewportHeight;
    const glm::vec3 right = m_camera.rotation * glm::vec3(1.0f, 0.0f, 0.0f);
    const glm::vec3 up = m_camera.rotation * glm::vec3(0.0f, 1.0f, 0.0f);
    m_camera.position += (-right * mouseDelta.x + up * mouseDelta.y) * scale;
}

void EditorCamera::dolly(float steps)
{
    const glm::vec3 center = pivot();
    m_distance = std::clamp(m_distance * std::pow(kDollyStep, steps), kMinDistance, kMaxDistance);
    m_camera.position = center - m_camera.forward() * m_distance;
}

void EditorCamera::focus(const glm::vec3& center, float radius)
{
    const float sine = std::sin(m_camera.verticalFov * 0.5f);
    m_distance = std::clamp(sine > 0.0f ? radius / sine : radius, kMinDistance, kMaxDistance);
    m_camera.position = center - m_camera.forward() * m_distance;
}

glm::vec3 EditorCamera::pivot() const
{
    return m_camera.position + m_camera.forward() * m_distance;
}

void EditorCamera::applyAngles()
{
    m_camera.rotation =
        glm::angleAxis(m_yaw, glm::vec3(0.0f, 1.0f, 0.0f)) * glm::angleAxis(m_pitch, glm::vec3(1.0f, 0.0f, 0.0f));
}

} // namespace rm::editor
