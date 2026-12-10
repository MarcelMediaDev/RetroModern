// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Viewport/Picking.h
//  Description: Finding the object under the mouse: rays through the viewport image and ray tests against the
//               triangles of every visible mesh object.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Guid.h"
#include "Engine/Renderer/Camera.h"
#include "Engine/Renderer/RenderTypes.h"

#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

#include <cstdint>
#include <optional>

namespace rm
{
class GameObject;
class ResourceRegistry;
class Scene;
struct MeshGeometry;
} // namespace rm

namespace rm::editor
{

struct Ray
{
    glm::vec3 origin{0.0f};
    glm::vec3 direction{0.0f, 0.0f, -1.0f}; // unit length
};

// The part of a viewport `width` x `height` pixels (origin top-left, y down) the image covers when drawn with
// `settings`, inside any black bars, and the image's aspect ratio. Empty when nothing is drawn.
struct ImageRect
{
    glm::vec2 topLeft{0.0f};
    glm::vec2 size{0.0f};
    float aspectRatio = 1.0f;
};
[[nodiscard]] std::optional<ImageRect> viewportImageRect(const RenderSettings& settings, uint32_t width,
                                                         uint32_t height);

// Where a point of a viewport `width` x `height` pixels (origin top-left, y down) falls in the image the renderer
// draws there with `settings` (which may leave black bars): normalised device coordinates (x right, y up, -1..1) and
// the image's aspect ratio. Empty when the point is on a bar or outside the viewport.
struct ImagePoint
{
    glm::vec2 ndc{0.0f};
    float aspectRatio = 1.0f;
};
[[nodiscard]] std::optional<ImagePoint> viewportToImage(const RenderSettings& settings, uint32_t width, uint32_t height,
                                                        const glm::vec2& point);

// The ray from the camera through a point of the image.
[[nodiscard]] Ray cameraRay(const Camera& camera, const ImagePoint& point);

// Distance along the ray to the triangle (either side), or empty when the ray misses it. `ray.direction` need not be
// unit length; the distance is in multiples of it.
[[nodiscard]] std::optional<float> intersectTriangle(const Ray& ray, const glm::vec3& a, const glm::vec3& b,
                                                     const glm::vec3& c);

struct PickHit
{
    Guid object;
    float distance = 0.0f; // metres from the ray origin
};

// The nearest object the ray hits among the active objects the scene renderer draws (including those drawn with a
// stand-in, see drawnResources), at the world transforms of the last Scene::updateWorldTransforms().
[[nodiscard]] std::optional<PickHit> pickObject(Scene& scene, const ResourceRegistry& resources, const Ray& ray);

// The registered triangles an object draws with (a stand-in's when its own are missing), or null when it draws
// nothing.
[[nodiscard]] const MeshGeometry* drawnGeometry(const GameObject& object, const ResourceRegistry& resources);

// Where a world point appears in a viewport `width` x `height` pixels (origin top-left, y down) showing `camera`
// with `settings`. Empty when the point is behind the camera or the viewport is empty.
[[nodiscard]] std::optional<glm::vec2> projectToViewport(const Camera& camera, const RenderSettings& settings,
                                                         uint32_t width, uint32_t height, const glm::vec3& point);

// Where a world line segment appears in the viewport (as projectToViewport), cut to the part at least the near plane
// in front of the camera. Empty when all of it is closer or behind.
struct ViewportSegment
{
    glm::vec2 start{0.0f};
    glm::vec2 end{0.0f};
};
[[nodiscard]] std::optional<ViewportSegment> projectSegmentToViewport(const Camera& camera,
                                                                      const RenderSettings& settings, uint32_t width,
                                                                      uint32_t height, glm::vec3 start, glm::vec3 end);

// Distance from `point` to the nearest point of the segment.
[[nodiscard]] float distanceToSegment(const glm::vec2& point, const ViewportSegment& segment);

struct BoundingSphere
{
    glm::vec3 center{0.0f};
    float radius = 0.0f;
};

// A sphere around what the object draws (its mesh's box at its current world transform), or 0.5 m around its
// position when it draws nothing. Empty for folders, which have no position.
[[nodiscard]] std::optional<BoundingSphere> objectBounds(const GameObject& object, const ResourceRegistry& resources);

} // namespace rm::editor
