// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/ShadowFitting.h
//  Description: Renderer-internal shadow map projections: the sun's orthographic map fitted around the visible area
//               (snapped to whole texels so edges do not shimmer) and a spot light's perspective map covering its
//               cone. Both use reverse-Z (depth 1 nearest the light, 0 farthest).
// =====================================================================================================================

#pragma once

#include "Engine/Renderer/Camera.h"
#include "Engine/Renderer/RenderTypes.h"

#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>

#include <cstdint>

namespace rm
{

// Matrices map world positions to clip space; x and y in [-1, 1] and depth in [0, 1] are inside the map.
struct SunShadowFit
{
    glm::mat4 matrix{1.0f};
    float texelSize = 0.0f; // metres covered by one texel
};

struct SpotShadowFit
{
    glm::mat4 matrix{1.0f};
    float texelSizePerMetre = 0.0f; // metres covered by one texel at 1 m from the light
};

// Covers everything within `distance` metres of the camera (and closer than its far plane) plus casters up to
// kSunShadowCasterReach metres further towards the sun. `directionToSun` is normalised; `distance` > 0.
[[nodiscard]] SunShadowFit fitSunShadow(const Camera& camera, float aspectRatio, const glm::vec3& directionToSun,
                                        float distance, uint32_t resolution);

// `spot` must be a valid spot light.
[[nodiscard]] SpotShadowFit fitSpotShadow(const Light& spot, uint32_t resolution);

inline constexpr float kSunShadowCasterReach = 50.0f;

} // namespace rm
