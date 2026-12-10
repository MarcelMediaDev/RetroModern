// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Editor/Viewport/CameraMarker.h
//  Description: The lines that show a scene camera in the Scene View: a small pyramid with the camera's field of view
//               and an "up" triangle, and for the selected camera its whole view frustum.
// =====================================================================================================================

#pragma once

#include "Engine/Renderer/Camera.h"

#include <glm/vec3.hpp>

#include <vector>

namespace rm::editor
{

struct LineSegment
{
    glm::vec3 start{0.0f};
    glm::vec3 end{0.0f};
};

// Depth of the marker pyramid in metres.
inline constexpr float kCameraMarkerLength = 0.6f;

// World-space lines of the marker: edges from the camera's position to a rectangle kCameraMarkerLength ahead whose
// shape follows the vertical field of view and `aspectRatio`, that rectangle, and a triangle above it pointing up.
[[nodiscard]] std::vector<LineSegment> cameraMarkerLines(const Camera& camera, float aspectRatio);

// World-space lines of the camera's view frustum: its near and far rectangles and the edges joining them.
[[nodiscard]] std::vector<LineSegment> cameraFrustumLines(const Camera& camera, float aspectRatio);

} // namespace rm::editor
