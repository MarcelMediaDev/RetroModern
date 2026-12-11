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
#include "Engine/Geometry/PolyMesh.h"
#include "Engine/Renderer/Camera.h"
#include "Engine/Renderer/RenderTypes.h"

#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <unordered_set>
#include <vector>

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
    // The surface of a shape that was hit; empty for other objects.
    std::optional<geometry::SurfaceSlot> slot;
};

// The nearest object the ray hits among the active objects the scene renderer draws (including those drawn with a
// stand-in, see drawnResources), at the world transforms of the last Scene::updateWorldTransforms().
[[nodiscard]] std::optional<PickHit> pickObject(Scene& scene, const ResourceRegistry& resources, const Ray& ray);

// Where a ray meets one object's surface.
struct SurfaceHit
{
    glm::vec3 point{0.0f};  // world space
    glm::vec3 normal{0.0f, 1.0f, 0.0f}; // unit length, facing the ray
    float distance = 0.0f;  // metres from the ray origin
};

// The nearest point of the object's drawn triangles the ray hits, ignoring every other object; empty when it misses
// or the object draws nothing.
[[nodiscard]] std::optional<SurfaceHit> raycastObject(Scene& scene, const ResourceRegistry& resources,
                                                      const Guid& object, const Ray& ray);

// Where along the line through `origin` with unit direction `axis` the ray passes closest, in metres from `origin`;
// empty when the ray is nearly parallel to the line. For dragging something along an axis.
[[nodiscard]] std::optional<float> axisParameter(const glm::vec3& origin, const glm::vec3& axis, const Ray& ray);

struct LocalBox
{
    glm::vec3 min{0.0f};
    glm::vec3 max{0.0f};
};

// A box with its sides along the world's axes.
struct WorldBox
{
    glm::vec3 min{0.0f};
    glm::vec3 max{0.0f};
};

// The registered triangles an object draws with: the mesh of its mesh renderer (a stand-in's when its own are
// missing) and the parts of its generated shape.
struct DrawnGeometry
{
    std::vector<const MeshGeometry*> parts;
    std::vector<std::optional<geometry::SurfaceSlot>> slots; // of each part, for the parts of a shape
    std::size_t count = 0; // zero when the object draws nothing

    // The box around all parts in the object's space.
    [[nodiscard]] std::optional<LocalBox> bounds() const;
};
[[nodiscard]] DrawnGeometry drawnGeometry(const GameObject& object, const ResourceRegistry& resources);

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

// The smallest world-aligned box around what the object draws at its current world transform; empty for folders and
// objects that draw nothing.
[[nodiscard]] std::optional<WorldBox> objectWorldBox(const GameObject& object, const ResourceRegistry& resources);

// The nearest surface of any active object the ray hits, except the ignored ones; where objects are dragged to.
struct SurfacePick
{
    Guid object;
    SurfaceHit hit;
};
[[nodiscard]] std::optional<SurfacePick> pickSurface(Scene& scene, const ResourceRegistry& resources, const Ray& ray,
                                                     const std::unordered_set<Guid>& ignored);

struct BoundingSphere
{
    glm::vec3 center{0.0f};
    float radius = 0.0f;
};

// A sphere around what the object draws (its mesh's box at its current world transform), or 0.5 m around its
// position when it draws nothing. Empty for folders, which have no position.
[[nodiscard]] std::optional<BoundingSphere> objectBounds(const GameObject& object, const ResourceRegistry& resources);

} // namespace rm::editor
