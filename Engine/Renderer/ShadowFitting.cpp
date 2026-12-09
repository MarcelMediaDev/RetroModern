// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/ShadowFitting.cpp
//  Description: Sun and spot shadow map projections.
// =====================================================================================================================

#include "Engine/Renderer/ShadowFitting.h"

#include <glm/geometric.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <array>
#include <cmath>

namespace rm
{

namespace
{

// The fitted radius is rounded up to this step so that rounding noise from camera rotation cannot change the
// texel size from frame to frame.
constexpr float kRadiusStep = 1.0f / 16.0f;

// Extra field of view around a spot cone, so filtering near the cone edge stays inside the map.
constexpr float kSpotFovMargin = 0.05f;
constexpr float kMaxSpotFov = 3.1f;
constexpr float kSpotNearPlane = 0.05f;

} // namespace

SunShadowFit fitSunShadow(const Camera& camera, float aspectRatio, const glm::vec3& directionToSun, float distance,
                          uint32_t resolution)
{
    // Bounding sphere of the camera frustum between the near plane and the shadow distance. Its radius does not
    // depend on the camera's rotation, so the map's texel size stays fixed while the camera turns.
    const float tanHalfFov = std::tan(camera.verticalFov * 0.5f);
    const float farDistance = std::min(distance, camera.farPlane);
    std::array<glm::vec3, 8> corners{};
    glm::vec3 center{0.0f};
    for (std::size_t index = 0; index < corners.size(); ++index)
    {
        const float depth = index < 4 ? camera.nearPlane : farDistance;
        const float halfHeight = depth * tanHalfFov;
        const float halfWidth = halfHeight * aspectRatio;
        const glm::vec3 viewCorner{(index & 1) != 0 ? halfWidth : -halfWidth,
                                   (index & 2) != 0 ? halfHeight : -halfHeight, -depth};
        corners[index] = camera.position + camera.rotation * viewCorner;
        center += corners[index];
    }
    center /= static_cast<float>(corners.size());
    float radius = 0.0f;
    for (const glm::vec3& corner : corners)
    {
        radius = std::max(radius, glm::length(corner - center));
    }
    radius = std::ceil(radius / kRadiusStep) * kRadiusStep;

    const glm::vec3 up =
        std::abs(directionToSun.y) > 0.9999f ? glm::vec3(0.0f, 0.0f, -1.0f) : glm::vec3(0.0f, 1.0f, 0.0f);
    const glm::mat4 lightView = glm::lookAtRH(glm::vec3(0.0f), -directionToSun, up);

    // Moving the map only in whole texels keeps every world position on the same texel grid.
    const float texelSize = 2.0f * radius / static_cast<float>(resolution);
    glm::vec3 lightCenter = glm::vec3(lightView * glm::vec4(center, 1.0f));
    lightCenter.x = std::floor(lightCenter.x / texelSize) * texelSize;
    lightCenter.y = std::floor(lightCenter.y / texelSize) * texelSize;

    // The light looks down -Z: the plane nearest the light is at the largest z. GLM's zero-to-one projection maps
    // its near argument to depth 0, so passing the far plane first gives reverse-Z.
    const float nearPlane = -(lightCenter.z + radius + kSunShadowCasterReach);
    const float farPlane = -(lightCenter.z - radius);
    const glm::mat4 projection = glm::orthoRH_ZO(lightCenter.x - radius, lightCenter.x + radius, lightCenter.y - radius,
                                                 lightCenter.y + radius, farPlane, nearPlane);
    return SunShadowFit{.matrix = projection * lightView, .texelSize = texelSize};
}

SpotShadowFit fitSpotShadow(const Light& spot, uint32_t resolution)
{
    Camera camera;
    camera.position = spot.position;
    camera.verticalFov = std::min(2.0f * spot.outerConeAngle + kSpotFovMargin, kMaxSpotFov);
    camera.nearPlane = std::min(kSpotNearPlane, spot.range * 0.5f);
    camera.farPlane = spot.range;
    camera.lookAt(spot.position + glm::normalize(spot.direction));
    return SpotShadowFit{
        .matrix = camera.projectionMatrix(1.0f) * camera.viewMatrix(),
        .texelSizePerMetre = 2.0f * std::tan(camera.verticalFov * 0.5f) / static_cast<float>(resolution),
    };
}

} // namespace rm
