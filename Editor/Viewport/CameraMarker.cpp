// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Editor/Viewport/CameraMarker.cpp
//  Description: Implementation of the Scene View's camera marker lines.
// =====================================================================================================================

#include "Editor/Viewport/CameraMarker.h"

#include <glm/common.hpp>
#include <glm/geometric.hpp>

#include <array>
#include <cmath>

namespace rm::editor
{

namespace
{

// The corners of the view's cross-section `depth` metres ahead, in world space: bottom-left, bottom-right, top-right,
// top-left as seen through the camera.
std::array<glm::vec3, 4> crossSection(const Camera& camera, float aspectRatio, float depth)
{
    const float halfHeight = std::tan(camera.verticalFov * 0.5f) * depth;
    const float halfWidth = halfHeight * aspectRatio;
    const std::array<glm::vec3, 4> local{
        glm::vec3(-halfWidth, -halfHeight, -depth),
        glm::vec3(halfWidth, -halfHeight, -depth),
        glm::vec3(halfWidth, halfHeight, -depth),
        glm::vec3(-halfWidth, halfHeight, -depth),
    };
    std::array<glm::vec3, 4> world{};
    for (std::size_t corner = 0; corner < local.size(); ++corner)
    {
        world[corner] = camera.position + camera.rotation * local[corner];
    }
    return world;
}

void addRectangle(std::vector<LineSegment>& lines, const std::array<glm::vec3, 4>& corners)
{
    for (std::size_t corner = 0; corner < corners.size(); ++corner)
    {
        lines.push_back({corners[corner], corners[(corner + 1) % corners.size()]});
    }
}

} // namespace

std::vector<LineSegment> cameraMarkerLines(const Camera& camera, float aspectRatio)
{
    const std::array<glm::vec3, 4> corners = crossSection(camera, aspectRatio, kCameraMarkerLength);
    std::vector<LineSegment> lines;
    for (const glm::vec3& corner : corners)
    {
        lines.push_back({camera.position, corner});
    }
    addRectangle(lines, corners);

    const glm::vec3 topLeft = corners[3];
    const glm::vec3 topRight = corners[2];
    const glm::vec3 up = camera.rotation * glm::vec3(0.0f, 1.0f, 0.0f);
    const float width = glm::length(topRight - topLeft);
    const glm::vec3 base = up * (width * 0.08f);
    const glm::vec3 left = glm::mix(topLeft, topRight, 0.25f) + base;
    const glm::vec3 right = glm::mix(topLeft, topRight, 0.75f) + base;
    const glm::vec3 tip = (topLeft + topRight) * 0.5f + base + up * (width * 0.3f);
    lines.push_back({left, right});
    lines.push_back({right, tip});
    lines.push_back({tip, left});
    return lines;
}

std::vector<LineSegment> cameraFrustumLines(const Camera& camera, float aspectRatio)
{
    const std::array<glm::vec3, 4> nearCorners = crossSection(camera, aspectRatio, camera.nearPlane);
    const std::array<glm::vec3, 4> farCorners = crossSection(camera, aspectRatio, camera.farPlane);
    std::vector<LineSegment> lines;
    addRectangle(lines, nearCorners);
    addRectangle(lines, farCorners);
    for (std::size_t corner = 0; corner < nearCorners.size(); ++corner)
    {
        lines.push_back({nearCorners[corner], farCorners[corner]});
    }
    return lines;
}

} // namespace rm::editor
