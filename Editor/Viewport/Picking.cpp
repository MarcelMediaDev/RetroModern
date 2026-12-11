// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Viewport/Picking.cpp
//  Description: Implementation of viewport picking.
// =====================================================================================================================

#include "Editor/Viewport/Picking.h"

#include "Engine/Assets/ResourceRegistry.h"
#include "Engine/Renderer/UpscaleLayout.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/RenderComponents.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/SceneRenderer.h"
#include "Engine/Scene/WorldComponents.h"

#include <glm/common.hpp>
#include <glm/geometric.hpp>
#include <glm/mat4x4.hpp>
#include <glm/matrix.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>
#include <vector>

namespace rm::editor
{

namespace
{

// Whether the ray passes through the box, ignoring hits further than `maxDistance`.
bool hitsBox(const Ray& ray, const glm::vec3& boxMin, const glm::vec3& boxMax, float maxDistance)
{
    float nearest = 0.0f;
    float farthest = maxDistance;
    for (int axis = 0; axis < 3; ++axis)
    {
        if (std::abs(ray.direction[axis]) < 1e-12f)
        {
            if (ray.origin[axis] < boxMin[axis] || ray.origin[axis] > boxMax[axis])
            {
                return false;
            }
            continue;
        }
        float entry = (boxMin[axis] - ray.origin[axis]) / ray.direction[axis];
        float exit = (boxMax[axis] - ray.origin[axis]) / ray.direction[axis];
        if (entry > exit)
        {
            std::swap(entry, exit);
        }
        nearest = std::max(nearest, entry);
        farthest = std::min(farthest, exit);
        if (nearest > farthest)
        {
            return false;
        }
    }
    return true;
}

} // namespace

std::optional<ImageRect> viewportImageRect(const RenderSettings& settings, uint32_t width, uint32_t height)
{
    if (width == 0 || height == 0)
    {
        return std::nullopt;
    }
    const UpscaleLayout layout = computeUpscaleLayout(settings, width, height);
    const PixelRect& image = layout.output;
    if (image.width == 0 || image.height == 0)
    {
        return std::nullopt;
    }
    // The layout's rectangle starts at the bottom-left.
    return ImageRect{
        .topLeft = {static_cast<float>(image.x),
                    static_cast<float>(height) - static_cast<float>(image.y + image.height)},
        .size = {static_cast<float>(image.width), static_cast<float>(image.height)},
        .aspectRatio = static_cast<float>(layout.internalWidth) / static_cast<float>(layout.internalHeight),
    };
}

std::optional<ImagePoint> viewportToImage(const RenderSettings& settings, uint32_t width, uint32_t height,
                                          const glm::vec2& point)
{
    const std::optional<ImageRect> image = viewportImageRect(settings, width, height);
    if (!image)
    {
        return std::nullopt;
    }
    const float x = point.x - image->topLeft.x;
    const float y = image->topLeft.y + image->size.y - point.y; // up from the image's bottom
    if (x < 0.0f || y < 0.0f || x > image->size.x || y > image->size.y)
    {
        return std::nullopt;
    }
    return ImagePoint{
        .ndc = {x / image->size.x * 2.0f - 1.0f, y / image->size.y * 2.0f - 1.0f},
        .aspectRatio = image->aspectRatio,
    };
}

Ray cameraRay(const Camera& camera, const ImagePoint& point)
{
    const float halfHeight = std::tan(camera.verticalFov * 0.5f);
    const glm::vec3 viewDirection(point.ndc.x * halfHeight * point.aspectRatio, point.ndc.y * halfHeight, -1.0f);
    return Ray{.origin = camera.position, .direction = glm::normalize(camera.rotation * viewDirection)};
}

std::optional<float> intersectTriangle(const Ray& ray, const glm::vec3& a, const glm::vec3& b, const glm::vec3& c)
{
    // Moller-Trumbore.
    const glm::vec3 edge1 = b - a;
    const glm::vec3 edge2 = c - a;
    const glm::vec3 p = glm::cross(ray.direction, edge2);
    const float determinant = glm::dot(edge1, p);
    if (std::abs(determinant) < 1e-12f)
    {
        return std::nullopt; // parallel to the triangle
    }
    const float inverse = 1.0f / determinant;
    const glm::vec3 toOrigin = ray.origin - a;
    const float u = glm::dot(toOrigin, p) * inverse;
    if (u < 0.0f || u > 1.0f)
    {
        return std::nullopt;
    }
    const glm::vec3 q = glm::cross(toOrigin, edge1);
    const float v = glm::dot(ray.direction, q) * inverse;
    if (v < 0.0f || u + v > 1.0f)
    {
        return std::nullopt;
    }
    const float distance = glm::dot(edge2, q) * inverse;
    if (distance < 0.0f)
    {
        return std::nullopt;
    }
    return distance;
}

DrawnGeometry drawnGeometry(const GameObject& object, const ResourceRegistry& resources)
{
    DrawnGeometry result;
    const auto add = [&](const std::optional<DrawnResources>& drawn, std::optional<geometry::SurfaceSlot> slot)
    {
        const MeshGeometry* geometry = drawn ? resources.findMeshGeometry(drawn->meshId) : nullptr;
        if (geometry != nullptr)
        {
            result.slots.push_back(slot);
            result.parts.push_back(geometry);
            ++result.count;
        }
    };
    if (const auto* renderer = object.tryGetComponent<MeshRendererComponent>())
    {
        add(drawnResources(*renderer, resources), std::nullopt);
    }
    if (const auto* generated = object.tryGetComponent<GeneratedMeshComponent>())
    {
        for (const GeneratedPart& part : generated->parts)
        {
            add(drawnResources(part.mesh, part.material, resources), part.slot);
        }
    }
    return result;
}

std::optional<LocalBox> DrawnGeometry::bounds() const
{
    if (count == 0)
    {
        return std::nullopt;
    }
    LocalBox box{.min = parts[0]->boundsMin, .max = parts[0]->boundsMax};
    for (std::size_t i = 1; i < count; ++i)
    {
        box.min = glm::min(box.min, parts[i]->boundsMin);
        box.max = glm::max(box.max, parts[i]->boundsMax);
    }
    return box;
}

std::optional<glm::vec2> projectToViewport(const Camera& camera, const RenderSettings& settings, uint32_t width,
                                           uint32_t height, const glm::vec3& point)
{
    if (width == 0 || height == 0)
    {
        return std::nullopt;
    }
    const UpscaleLayout layout = computeUpscaleLayout(settings, width, height);
    const float aspectRatio = static_cast<float>(layout.internalWidth) / static_cast<float>(layout.internalHeight);
    const glm::vec4 clip = camera.projectionMatrix(aspectRatio) * camera.viewMatrix() * glm::vec4(point, 1.0f);
    if (clip.w <= camera.nearPlane * 0.5f)
    {
        return std::nullopt;
    }
    const glm::vec2 ndc = glm::vec2(clip) / clip.w;
    const PixelRect& image = layout.output;
    const float x = static_cast<float>(image.x) + (ndc.x * 0.5f + 0.5f) * static_cast<float>(image.width);
    const float yFromBottom = static_cast<float>(image.y) + (ndc.y * 0.5f + 0.5f) * static_cast<float>(image.height);
    return glm::vec2(x, static_cast<float>(height) - yFromBottom);
}

std::optional<ViewportSegment> projectSegmentToViewport(const Camera& camera, const RenderSettings& settings,
                                                        uint32_t width, uint32_t height, glm::vec3 start, glm::vec3 end)
{
    const glm::mat4 view = camera.viewMatrix();
    const float startDepth = -(view * glm::vec4(start, 1.0f)).z;
    const float endDepth = -(view * glm::vec4(end, 1.0f)).z;
    const float minDepth = camera.nearPlane;
    if (startDepth < minDepth && endDepth < minDepth)
    {
        return std::nullopt;
    }
    if (startDepth < minDepth)
    {
        start = glm::mix(start, end, (minDepth - startDepth) / (endDepth - startDepth));
    }
    else if (endDepth < minDepth)
    {
        end = glm::mix(end, start, (minDepth - endDepth) / (startDepth - endDepth));
    }
    const std::optional<glm::vec2> projectedStart = projectToViewport(camera, settings, width, height, start);
    const std::optional<glm::vec2> projectedEnd = projectToViewport(camera, settings, width, height, end);
    if (!projectedStart || !projectedEnd)
    {
        return std::nullopt;
    }
    return ViewportSegment{.start = *projectedStart, .end = *projectedEnd};
}

float distanceToSegment(const glm::vec2& point, const ViewportSegment& segment)
{
    const glm::vec2 along = segment.end - segment.start;
    const float lengthSquared = glm::dot(along, along);
    const float t =
        lengthSquared > 0.0f ? std::clamp(glm::dot(point - segment.start, along) / lengthSquared, 0.0f, 1.0f) : 0.0f;
    return glm::length(point - (segment.start + along * t));
}

std::optional<BoundingSphere> objectBounds(const GameObject& object, const ResourceRegistry& resources)
{
    if (object.isFolder())
    {
        return std::nullopt;
    }
    const glm::mat4 world = object.worldMatrix();
    const std::optional<LocalBox> box = drawnGeometry(object, resources).bounds();
    if (!box)
    {
        constexpr float kMarkerRadius = 0.5f;
        return BoundingSphere{.center = glm::vec3(world[3]), .radius = kMarkerRadius};
    }
    glm::vec3 worldMin(std::numeric_limits<float>::max());
    glm::vec3 worldMax(std::numeric_limits<float>::lowest());
    for (int corner = 0; corner < 8; ++corner)
    {
        const glm::vec3 local((corner & 1) != 0 ? box->max.x : box->min.x, (corner & 2) != 0 ? box->max.y : box->min.y,
                              (corner & 4) != 0 ? box->max.z : box->min.z);
        const glm::vec3 point(world * glm::vec4(local, 1.0f));
        worldMin = glm::min(worldMin, point);
        worldMax = glm::max(worldMax, point);
    }
    return BoundingSphere{.center = (worldMin + worldMax) * 0.5f, .radius = glm::length(worldMax - worldMin) * 0.5f};
}

std::optional<PickHit> pickObject(Scene& scene, const ResourceRegistry& resources, const Ray& ray)
{
    std::optional<PickHit> nearest;
    float nearestDistance = std::numeric_limits<float>::max();
    const auto view = scene.registry().view<WorldTransformComponent>();
    for (const entt::entity entity : view)
    {
        const GameObject object(&scene, entity);
        if (!object.hasComponent<MeshRendererComponent>() && !object.hasComponent<GeneratedMeshComponent>())
        {
            continue;
        }
        const DrawnGeometry drawn = drawnGeometry(object, resources);
        if (drawn.count == 0 || !object.isActiveInHierarchy())
        {
            continue;
        }
        // In the object's space the direction keeps its length relative to the world ray, so distances along it
        // stay world distances.
        const glm::mat4 toLocal = glm::inverse(view.get<WorldTransformComponent>(entity).matrix);
        const Ray local{
            .origin = glm::vec3(toLocal * glm::vec4(ray.origin, 1.0f)),
            .direction = glm::vec3(toLocal * glm::vec4(ray.direction, 0.0f)),
        };
        for (std::size_t part = 0; part < drawn.count; ++part)
        {
            const MeshGeometry& geometry = *drawn.parts[part];
            if (!hitsBox(local, geometry.boundsMin, geometry.boundsMax, nearestDistance))
            {
                continue;
            }
            const std::vector<glm::vec3>& positions = geometry.positions;
            const std::vector<uint32_t>& indices = geometry.indices;
            for (std::size_t index = 0; index + 2 < indices.size(); index += 3)
            {
                const std::optional<float> distance = intersectTriangle(
                    local, positions[indices[index]], positions[indices[index + 1]], positions[indices[index + 2]]);
                if (distance && *distance < nearestDistance)
                {
                    nearestDistance = *distance;
                    nearest = PickHit{.object = object.guid(), .distance = *distance, .slot = drawn.slots[part]};
                }
            }
        }
    }
    return nearest;
}

std::optional<SurfaceHit> raycastObject(Scene& scene, const ResourceRegistry& resources, const Guid& id, const Ray& ray)
{
    const GameObject object = scene.findByGuid(id);
    if (!object.isValid() || !object.hasComponent<WorldTransformComponent>())
    {
        return std::nullopt;
    }
    const DrawnGeometry drawn = drawnGeometry(object, resources);
    const glm::mat4 world = object.getComponent<WorldTransformComponent>().matrix;
    const glm::mat4 toLocal = glm::inverse(world);
    const Ray local{
        .origin = glm::vec3(toLocal * glm::vec4(ray.origin, 1.0f)),
        .direction = glm::vec3(toLocal * glm::vec4(ray.direction, 0.0f)),
    };
    float nearestDistance = std::numeric_limits<float>::max();
    glm::vec3 localNormal(0.0f, 1.0f, 0.0f);
    for (std::size_t part = 0; part < drawn.count; ++part)
    {
        const MeshGeometry& geometry = *drawn.parts[part];
        if (!hitsBox(local, geometry.boundsMin, geometry.boundsMax, nearestDistance))
        {
            continue;
        }
        const std::vector<glm::vec3>& positions = geometry.positions;
        const std::vector<uint32_t>& indices = geometry.indices;
        for (std::size_t index = 0; index + 2 < indices.size(); index += 3)
        {
            const glm::vec3& a = positions[indices[index]];
            const glm::vec3& b = positions[indices[index + 1]];
            const glm::vec3& c = positions[indices[index + 2]];
            const std::optional<float> distance = intersectTriangle(local, a, b, c);
            if (distance && *distance < nearestDistance)
            {
                nearestDistance = *distance;
                localNormal = glm::cross(b - a, c - a);
            }
        }
    }
    if (nearestDistance == std::numeric_limits<float>::max())
    {
        return std::nullopt;
    }
    glm::vec3 normal = glm::normalize(glm::transpose(glm::inverse(glm::mat3(world))) * localNormal);
    if (glm::dot(normal, ray.direction) > 0.0f)
    {
        normal = -normal;
    }
    return SurfaceHit{.point = ray.origin + ray.direction * nearestDistance, .normal = normal, .distance = nearestDistance};
}

std::optional<WorldBox> objectWorldBox(const GameObject& object, const ResourceRegistry& resources)
{
    if (object.isFolder())
    {
        return std::nullopt;
    }
    const std::optional<LocalBox> box = drawnGeometry(object, resources).bounds();
    if (!box)
    {
        return std::nullopt;
    }
    const glm::mat4 world = object.worldMatrix();
    WorldBox result{.min = glm::vec3(std::numeric_limits<float>::max()),
                    .max = glm::vec3(std::numeric_limits<float>::lowest())};
    for (int corner = 0; corner < 8; ++corner)
    {
        const glm::vec3 local((corner & 1) != 0 ? box->max.x : box->min.x, (corner & 2) != 0 ? box->max.y : box->min.y,
                              (corner & 4) != 0 ? box->max.z : box->min.z);
        const glm::vec3 point(world * glm::vec4(local, 1.0f));
        result.min = glm::min(result.min, point);
        result.max = glm::max(result.max, point);
    }
    return result;
}

std::optional<SurfacePick> pickSurface(Scene& scene, const ResourceRegistry& resources, const Ray& ray,
                                       const std::unordered_set<Guid>& ignored)
{
    std::optional<SurfacePick> nearest;
    std::vector<Guid> candidates;
    for (const entt::entity entity : scene.registry().view<WorldTransformComponent>())
    {
        const GameObject object(&scene, entity);
        if ((object.hasComponent<MeshRendererComponent>() || object.hasComponent<GeneratedMeshComponent>()) &&
            !ignored.contains(object.guid()) && object.isActiveInHierarchy())
        {
            candidates.push_back(object.guid());
        }
    }
    for (const Guid& id : candidates)
    {
        const std::optional<SurfaceHit> hit = raycastObject(scene, resources, id, ray);
        if (hit && (!nearest || hit->distance < nearest->hit.distance))
        {
            nearest = SurfacePick{.object = id, .hit = *hit};
        }
    }
    return nearest;
}
std::optional<float> axisParameter(const glm::vec3& origin, const glm::vec3& axis, const Ray& ray)
{
    constexpr float kParallelLimit = 1.0e-4f;
    const glm::vec3 offset = origin - ray.origin;
    const float b = glm::dot(axis, ray.direction);
    const float c = glm::dot(ray.direction, ray.direction);
    const float denominator = c - b * b;
    if (denominator < kParallelLimit * c)
    {
        return std::nullopt;
    }
    return (b * glm::dot(ray.direction, offset) - c * glm::dot(axis, offset)) / denominator;
}

} // namespace rm::editor