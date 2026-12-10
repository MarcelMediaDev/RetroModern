// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Viewport/EditorCamera.h
//  Description: The editor viewport's camera: flies (look around and move) and orbits, pans and dollies around a
//               pivot point in front of it. Independent of the scene's cameras and of any UI library.
// =====================================================================================================================

#pragma once

#include "Engine/Renderer/Camera.h"

#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

namespace rm::editor
{

class EditorCamera
{
public:
    static constexpr float kMinPitch = -1.55f; // radians, just short of straight down
    static constexpr float kMaxPitch = 1.55f;
    static constexpr float kMinDistance = 0.1f; // metres between the camera and its pivot
    static constexpr float kMaxDistance = 10000.0f;
    static constexpr float kRadiansPerPixel = 0.004f;
    static constexpr float kFlySpeed = 5.0f; // metres per second
    static constexpr float kFastFlyFactor = 4.0f;
    static constexpr float kDollyStep = 0.85f; // distance factor per wheel step towards the pivot

    EditorCamera();

    // Places the camera at `position` looking at `target` (which becomes the pivot). Does nothing when they are the
    // same point.
    void lookAt(const glm::vec3& position, const glm::vec3& target);

    // Turns the camera by a mouse movement in pixels (right and down are positive) and moves it by `move` (x right,
    // y up, z forward; each -1..1) for `deltaSeconds`. The pivot stays at the same distance in front.
    void fly(const glm::vec2& mouseDelta, const glm::vec3& move, float deltaSeconds, bool fast);

    // Circles the camera around the pivot by a mouse movement in pixels.
    void orbit(const glm::vec2& mouseDelta);

    // Slides the camera and pivot sideways and up so that the pivot follows the mouse in a viewport
    // `viewportHeight` pixels tall.
    void pan(const glm::vec2& mouseDelta, float viewportHeight);

    // Moves towards the pivot (positive steps) or away from it (negative), by kDollyStep per step.
    void dolly(float steps);

    // Keeps the view direction and moves so that a sphere at `center` with `radius` fills the view's height, with
    // `center` as the new pivot.
    void focus(const glm::vec3& center, float radius);

    [[nodiscard]] const Camera& camera() const { return m_camera; }
    [[nodiscard]] glm::vec3 pivot() const;
    [[nodiscard]] float distance() const { return m_distance; }
    [[nodiscard]] float yaw() const { return m_yaw; }
    [[nodiscard]] float pitch() const { return m_pitch; }

private:
    void applyAngles();

    Camera m_camera;
    float m_yaw = 0.0f;   // radians around +Y; 0 looks down -Z
    float m_pitch = 0.0f; // radians; positive looks up
    float m_distance = 10.0f;
};

} // namespace rm::editor
