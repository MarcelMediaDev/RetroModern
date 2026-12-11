// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Scene/GeometrySystem.cpp
//  Description: Generation, caching and recycling of the meshes of parametric shapes.
// =====================================================================================================================

#include "Engine/Scene/GeometrySystem.h"

#include "Engine/Assets/ResourceRegistry.h"
#include "Engine/Core/Log.h"
#include "Engine/Geometry/ContentKey.h"
#include "Engine/Geometry/FaceOps.h"
#include "Engine/Geometry/GeometryLibrary.h"
#include "Engine/Geometry/Heightfield.h"
#include "Engine/Geometry/PolyMesh.h"
#include "Engine/Geometry/TerrainLibrary.h"
#include "Engine/Geometry/Triangulate.h"
#include "Engine/Geometry/Validate.h"
#include "Engine/Renderer/Renderer.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/GeometryConversion.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/WorldComponents.h"

#include <glm/common.hpp>
#include <glm/geometric.hpp>
#include <glm/mat4x4.hpp>
#include <glm/matrix.hpp>

#include <entt/entity/registry.hpp>

#include <algorithm>
#include <cmath>
#include <format>
#include <limits>
#include <optional>
#include <utility>

namespace rm
{

namespace
{

// A shape is ground below a path where its surface is at most this far above the path's own curve, in metres: a path
// lies on the platform or kerb it was drawn on but passes under a bridge.
constexpr float kShapeGroundReach = 1.0f;
// How far a path's curve can swing out between two points, as a share of the distance between them.
constexpr float kCurveSwing = 0.25f;

// The world-space box around `local` placed by `world`.
geometry::Bounds worldBox(const glm::mat4& world, const geometry::Bounds& local)
{
    const glm::vec3 centre(world * glm::vec4((local.min + local.max) * 0.5f, 1.0f));
    const glm::vec3 half = (local.max - local.min) * 0.5f;
    const glm::vec3 extent = glm::abs(glm::vec3(world[0])) * half.x + glm::abs(glm::vec3(world[1])) * half.y +
                             glm::abs(glm::vec3(world[2])) * half.z;
    return {centre - extent, centre + extent};
}

// What a recycled renderer mesh holds while it waits: one triangle, so its old geometry's GPU memory is given back.
MeshData placeholderMesh()
{
    MeshData data;
    data.vertices.resize(3);
    data.vertices[1].position = {1.0f, 0.0f, 0.0f};
    data.vertices[2].position = {0.0f, 1.0f, 0.0f};
    data.indices = {0, 1, 2};
    return data;
}

} // namespace

void GeometrySystem::update(Scene& scene, Renderer& renderer, ResourceRegistry& resources,
                            const geometry::GeometryLibrary& library, const geometry::TerrainLibrary& terrains)
{
    Scene* const scenes[] = {&scene};
    update(scenes, renderer, resources, library, terrains);
}

void GeometrySystem::update(std::span<Scene* const> scenes, Renderer& renderer, ResourceRegistry& resources,
                            const geometry::GeometryLibrary& library, const geometry::TerrainLibrary& terrains)
{
    ++m_updateCount;
    m_chunkBudget = kChunksPerUpdate;
    for (Scene* scene : scenes)
    {
        entt::registry& registry = scene->registry();

        // Objects that lost their shape stop drawing it.
        std::vector<entt::entity> orphans;
        for (const entt::entity entity : registry.view<GeneratedMeshComponent>(
                 entt::exclude<ShapeComponent, EditableMeshComponent, TerrainComponent, PathComponent>))
        {
            orphans.push_back(entity);
        }
        for (const entt::entity entity : orphans)
        {
            registry.remove<GeneratedMeshComponent>(entity);
        }

        for (const entt::entity entity : registry.view<TerrainComponent>())
        {
            updateTerrain(registry, entity, registry.get<TerrainComponent>(entity), terrains, renderer, resources);
        }
        for (const entt::entity entity : registry.view<ShapeComponent>())
        {
            if (!registry.all_of<EditableMeshComponent>(entity) && !registry.all_of<TerrainComponent>(entity) &&
                !registry.all_of<PathComponent>(entity))
            {
                updateObject(registry, entity, nullptr, renderer, resources, nullptr);
            }
        }
        for (const entt::entity entity : registry.view<EditableMeshComponent>())
        {
            const EditableMeshComponent& editable = registry.get<EditableMeshComponent>(entity);
            const geometry::PolyMesh* mesh = library.find(editable.geometry);
            if (mesh == nullptr)
            {
                reportMissing(editable.geometry, registry.all_of<ShapeComponent>(entity));
            }
            else
            {
                m_missing.erase(editable.geometry);
            }
            if (mesh != nullptr || registry.all_of<ShapeComponent>(entity))
            {
                updateObject(registry, entity, mesh != nullptr ? &editable : nullptr, renderer, resources, &library);
            }
            else
            {
                registry.remove<GeneratedMeshComponent>(entity);
            }
        }

        // After the shapes, so paths lie on them as they are drawn in this update.
        const auto paths = registry.view<PathComponent>();
        const bool anyFollows = std::ranges::any_of(paths, [&](entt::entity entity)
                                                    { return registry.get<PathComponent>(entity).followGround; });
        std::vector<GroundShape> shapes = anyFollows ? groundShapes(*scene) : std::vector<GroundShape>{};
        for (const entt::entity entity : paths)
        {
            updatePath(*scene, entity, registry.get<PathComponent>(entity), shapes, library, terrains, renderer,
                       resources);
        }
    }

    for (auto it = m_entries.begin(); it != m_entries.end();)
    {
        if (m_updateCount - it->second.lastUsed > kReleaseDelay)
        {
            releaseEntry(it->second, renderer, resources);
            m_pathMeshes.erase(it->first);
            it = m_entries.erase(it);
        }
        else
        {
            ++it;
        }
    }
}

void GeometrySystem::updateObject(entt::registry& registry, entt::entity entity, const EditableMeshComponent* editable,
                                  Renderer& renderer, ResourceRegistry& resources,
                                  const geometry::GeometryLibrary* library)
{
    const SurfaceMaterialsComponent* materials = registry.try_get<SurfaceMaterialsComponent>(entity);
    const float repeat = materials != nullptr ? materials->metresPerTextureRepeat : 1.0f;

    Guid key;
    const Entry* entry = nullptr;
    if (editable != nullptr)
    {
        key = geometry::editableKey(editable->geometry, library->revision(editable->geometry), repeat);
        entry = findEntry(key);
        if (entry == nullptr)
        {
            entry =
                &buildEntry(key, *library->find(editable->geometry), repeat, "An editable mesh", renderer, resources);
        }
    }
    else
    {
        const ShapeComponent& shape = registry.get<ShapeComponent>(entity);
        key = geometry::contentKey(shape, repeat);
        entry = findEntry(key);
        if (entry == nullptr)
        {
            entry = &buildEntry(key, geometry::generateShape(shape), repeat,
                                std::format("A '{}' shape", geometry::shapeInfo(shape.kind).name), renderer, resources);
        }
    }

    GeneratedMeshComponent& generated = registry.get_or_emplace<GeneratedMeshComponent>(entity);
    generated.key = key;
    generated.parts.clear();
    appendParts(generated, *entry, materials);
}

void GeometrySystem::appendParts(GeneratedMeshComponent& generated, const Entry& entry,
                                 const SurfaceMaterialsComponent* materials)
{
    for (const Part& part : entry.parts)
    {
        const auto slot = static_cast<geometry::SurfaceSlot>(part.slot);
        generated.parts.push_back(
            GeneratedPart{part.meshId, materials != nullptr ? materials->material(slot) : Guid(), slot});
    }
}

std::vector<GeometrySystem::GroundShape> GeometrySystem::groundShapes(Scene& scene) const
{
    entt::registry& registry = scene.registry();
    std::vector<GroundShape> result;
    for (const entt::entity entity :
         registry.view<GeneratedMeshComponent>(entt::exclude<TerrainComponent, PathComponent>))
    {
        const Guid& key = registry.get<GeneratedMeshComponent>(entity).key;
        const auto found = m_entries.find(key);
        if (found == m_entries.end() || found->second.parts.empty())
        {
            continue;
        }
        result.push_back(
            {.entity = entity,
             .key = key,
             .worldBounds = worldBox(registry.get<WorldTransformComponent>(entity).matrix, found->second.bounds)});
    }
    return result;
}

void GeometrySystem::updatePath(Scene& scene, entt::entity entity, const geometry::PathParams& path,
                                std::span<GroundShape> shapes, const geometry::GeometryLibrary& library,
                                const geometry::TerrainLibrary& terrains, Renderer& renderer,
                                ResourceRegistry& resources)
{
    entt::registry& registry = scene.registry();
    const GameObject object(&scene, entity);
    std::vector<glm::vec3> points;
    for (const GameObject& child : object.children())
    {
        if (!child.isFolder())
        {
            points.push_back(child.getTransform().position);
        }
    }
    if (points.size() < 2)
    {
        registry.remove<GeneratedMeshComponent>(entity); // nothing to draw until there are two points
        return;
    }

    // What a path that follows the ground is placed on: every terrain, as it is now and where it stands.
    struct GroundTerrain
    {
        glm::mat4 world{1.0f};
        glm::mat4 inverse{1.0f};
        const geometry::Heightfield* field = nullptr;
    };
    std::vector<GroundTerrain> ground;
    std::vector<const GroundShape*> underPath;
    const glm::mat4 pathWorld = object.worldMatrix();
    const glm::mat4 pathInverse = glm::inverse(pathWorld);
    geometry::ContentHasher signature;
    if (path.followGround)
    {
        for (const glm::vec4& column : {pathWorld[0], pathWorld[1], pathWorld[2], pathWorld[3]})
        {
            signature.add(glm::vec3(column));
        }
        for (const entt::entity terrainEntity : registry.view<TerrainComponent>())
        {
            const GameObject terrainObject(&scene, terrainEntity);
            const Guid& id = registry.get<TerrainComponent>(terrainEntity).terrain;
            const geometry::Heightfield* field = terrains.find(id);
            if (field == nullptr || !terrainObject.isActiveInHierarchy())
            {
                continue;
            }
            const glm::mat4 world = terrainObject.worldMatrix();
            ground.push_back({.world = world, .inverse = glm::inverse(world), .field = field});
            signature.add(id.high());
            signature.add(id.low());
            signature.add(terrains.revision(id));
            for (const glm::vec4& column : {world[0], world[1], world[2], world[3]})
            {
                signature.add(glm::vec3(column));
            }
        }

        // The shapes the path can lie on: those under its points, widened by how far the curve can swing out
        // between them and, upwards, by how far above the curve a shape can still be ground.
        glm::vec3 low(std::numeric_limits<float>::max());
        glm::vec3 high(std::numeric_limits<float>::lowest());
        float longest = 0.0f;
        for (std::size_t i = 0; i < points.size(); ++i)
        {
            const glm::vec3 world(pathWorld * glm::vec4(points[i], 1.0f));
            low = glm::min(low, world);
            high = glm::max(high, world);
            if (i > 0)
            {
                longest = std::max(longest, glm::distance(points[i], points[i - 1]));
            }
        }
        const float margin = longest * kCurveSwing;
        low -= glm::vec3(margin);
        high += glm::vec3(margin, margin + kShapeGroundReach, margin);
        const auto reaches = [&](const geometry::Bounds& box)
        {
            return box.max.x >= low.x && box.min.x <= high.x && box.max.z >= low.z && box.min.z <= high.z &&
                   box.min.y <= high.y;
        };
        for (GroundShape& shape : shapes)
        {
            if (!reaches(shape.worldBounds))
            {
                continue;
            }
            if (!shape.prepared)
            {
                const GameObject shapeObject(&scene, shape.entity);
                shape.prepared = true;
                shape.active = shapeObject.isActiveInHierarchy();
                shape.world = shapeObject.worldMatrix();
                shape.worldBounds = worldBox(shape.world, m_entries.at(shape.key).bounds);
                geometry::ContentHasher placed;
                placed.add(shape.key.high());
                placed.add(shape.key.low());
                for (const glm::vec4& column : {shape.world[0], shape.world[1], shape.world[2], shape.world[3]})
                {
                    placed.add(glm::vec3(column));
                }
                shape.placed = placed.finish();
            }
            if (!shape.active || !reaches(shape.worldBounds))
            {
                continue;
            }
            underPath.push_back(&shape);
            signature.add(shape.placed.high());
            signature.add(shape.placed.low());
        }
    }

    const SurfaceMaterialsComponent* materials = registry.try_get<SurfaceMaterialsComponent>(entity);
    const float repeat = materials != nullptr ? materials->metresPerTextureRepeat : 1.0f;
    const Guid key = geometry::pathKey(path, points, signature.finish(), repeat);
    const Entry* entry = findEntry(key);
    if (entry == nullptr)
    {
        struct GroundSolid
        {
            const geometry::PolyMesh* mesh = nullptr;
            const GroundShape* shape = nullptr;
            glm::mat4 inverse{1.0f};
        };
        std::vector<geometry::PolyMesh> generatedMeshes;
        generatedMeshes.reserve(underPath.size()); // keeps the solids' pointers valid
        std::vector<GroundSolid> solids;
        for (const GroundShape* shape : underPath)
        {
            const geometry::PolyMesh* mesh = nullptr;
            if (const auto* editable = registry.try_get<EditableMeshComponent>(shape->entity))
            {
                mesh = library.find(editable->geometry);
            }
            if (mesh == nullptr)
            {
                if (const auto* params = registry.try_get<ShapeComponent>(shape->entity))
                {
                    mesh = &generatedMeshes.emplace_back(geometry::generateShape(*params));
                }
            }
            if (mesh != nullptr)
            {
                solids.push_back({.mesh = mesh, .shape = shape, .inverse = glm::inverse(shape->world)});
            }
        }

        const geometry::GroundHeight height = [&](const glm::vec3& local) -> std::optional<float>
        {
            const glm::vec3 world(pathWorld * glm::vec4(local, 1.0f));
            std::optional<float> best;
            const glm::vec3 above(world.x, world.y + kShapeGroundReach, world.z);
            for (const GroundSolid& solid : solids)
            {
                const geometry::Bounds& box = solid.shape->worldBounds;
                if (above.x < box.min.x || above.x > box.max.x || above.z < box.min.z || above.z > box.max.z)
                {
                    continue;
                }
                const glm::vec3 origin(solid.inverse * glm::vec4(above, 1.0f));
                const glm::vec3 down(solid.inverse * glm::vec4(0.0f, -1.0f, 0.0f, 0.0f));
                if (const std::optional<geometry::FaceHit> hit = geometry::raycastFaces(*solid.mesh, origin, down))
                {
                    const float hitHeight = (solid.shape->world * glm::vec4(origin + down * hit->distance, 1.0f)).y;
                    best = best ? std::max(*best, hitHeight) : hitHeight;
                }
            }
            for (const GroundTerrain& terrain : ground)
            {
                const glm::vec3 inTerrain(terrain.inverse * glm::vec4(world, 1.0f));
                const float half = terrain.field->sizeMetres() * 0.5f;
                if (std::abs(inTerrain.x) > half || std::abs(inTerrain.z) > half)
                {
                    continue;
                }
                const float worldHeight =
                    (terrain.world * glm::vec4(inTerrain.x,
                                               geometry::sampleHeight(*terrain.field, inTerrain.x, inTerrain.z),
                                               inTerrain.z, 1.0f))
                        .y;
                best = best ? std::max(*best, worldHeight) : worldHeight;
            }
            if (!best)
            {
                return std::nullopt;
            }
            return (pathInverse * glm::vec4(world.x, *best, world.z, 1.0f)).y;
        };
        geometry::PolyMesh mesh = geometry::buildPath(path, points, height);
        if (mesh.faces.empty())
        {
            registry.remove<GeneratedMeshComponent>(entity);
            return;
        }
        entry = &buildEntry(key, mesh, repeat, std::format("A '{}' path", geometry::pathProfileInfo(path.profile).name),
                            renderer, resources);
        m_pathMeshes.insert_or_assign(key, std::move(mesh));
    }
    GeneratedMeshComponent& generated = registry.get_or_emplace<GeneratedMeshComponent>(entity);
    generated.key = key;
    generated.parts.clear();
    appendParts(generated, *entry, materials);
}

void GeometrySystem::updateTerrain(entt::registry& registry, entt::entity entity, const TerrainComponent& terrain,
                                   const geometry::TerrainLibrary& terrains, Renderer& renderer,
                                   ResourceRegistry& resources)
{
    const geometry::Heightfield* field = terrains.find(terrain.terrain);
    if (field == nullptr)
    {
        if (m_missing.insert(terrain.terrain).second)
        {
            RM_LOG_WARN("Geometry", "The terrain {} was not found in the project; the object is not drawn",
                        terrain.terrain.toString());
        }
        registry.remove<GeneratedMeshComponent>(entity);
        return;
    }
    m_missing.erase(terrain.terrain);

    const SurfaceMaterialsComponent* materials = registry.try_get<SurfaceMaterialsComponent>(entity);
    const float repeat = materials != nullptr ? materials->metresPerTextureRepeat : 1.0f;
    const uint32_t chunks = geometry::chunkCount(*field);
    std::vector<Guid>& shown = m_shownChunks[terrain.terrain];
    shown.resize(static_cast<std::size_t>(chunks) * chunks);

    GeneratedMeshComponent& generated = registry.get_or_emplace<GeneratedMeshComponent>(entity);
    generated.key =
        geometry::terrainChunkKey(terrain.terrain, terrains.revision(terrain.terrain), chunks, chunks, repeat);
    generated.parts.clear();
    for (uint32_t cz = 0; cz < chunks; ++cz)
    {
        for (uint32_t cx = 0; cx < chunks; ++cx)
        {
            Guid& last = shown[static_cast<std::size_t>(cz) * chunks + cx];
            const Guid key = geometry::terrainChunkKey(terrain.terrain, terrains.chunkRevision(terrain.terrain, cx, cz),
                                                       cx, cz, repeat);
            const Entry* entry = findEntry(key);
            if (entry == nullptr && m_chunkBudget > 0)
            {
                --m_chunkBudget;
                entry = &buildSurfaces(key, geometry::buildChunkMeshes(*field, cx, cz, repeat), "A terrain chunk",
                                       renderer, resources);
            }
            if (entry != nullptr)
            {
                last = key;
            }
            else if (last.isValid())
            {
                entry = findEntry(last); // not built yet: keeps showing the chunk as it was
            }
            if (entry == nullptr)
            {
                continue;
            }
            appendParts(generated, *entry, materials);
        }
    }
}

void GeometrySystem::reportMissing(const Guid& geometryId, bool hasShape)
{
    if (m_missing.insert(geometryId).second)
    {
        RM_LOG_WARN("Geometry", "The editable mesh {} was not found in the project{}", geometryId.toString(),
                    hasShape ? "; the object shows its original shape" : "; the object is not drawn");
    }
}

const GeometrySystem::Entry* GeometrySystem::findEntry(const Guid& key)
{
    const auto found = m_entries.find(key);
    if (found == m_entries.end())
    {
        return nullptr;
    }
    found->second.lastUsed = m_updateCount;
    return &found->second;
}

const GeometrySystem::Entry& GeometrySystem::buildEntry(const Guid& key, const geometry::PolyMesh& poly,
                                                        float metresPerTextureRepeat, const std::string& label,
                                                        Renderer& renderer, ResourceRegistry& resources)
{
    if (const Result<void> valid = geometry::validate(poly); !valid)
    {
        RM_LOG_ERROR("Geometry", "{} is not drawn: {}", label, valid.error().message);
        Entry& entry = m_entries[key];
        entry.lastUsed = m_updateCount;
        return entry;
    }
    const Entry& entry =
        buildSurfaces(key, geometry::triangulate(poly, {.metresPerTextureRepeat = metresPerTextureRepeat}), label,
                      renderer, resources);
    m_entries.at(key).bounds = geometry::boundsOf(poly);
    return entry;
}

const GeometrySystem::Entry& GeometrySystem::buildSurfaces(const Guid& key,
                                                           const std::vector<geometry::SurfaceMesh>& surfaces,
                                                           const std::string& label, Renderer& renderer,
                                                           ResourceRegistry& resources)
{
    Entry& entry = m_entries[key];
    entry.lastUsed = m_updateCount;
    for (const geometry::SurfaceMesh& surface : surfaces)
    {
        const MeshData data = toMeshData(surface.mesh);
        const MeshHandle handle = acquireSlot(renderer, data);
        if (!handle.isValid())
        {
            RM_LOG_ERROR("Geometry", "{} is not drawn: its mesh could not be uploaded", label);
            releaseEntry(entry, renderer, resources);
            return entry;
        }
        const Guid meshId = geometry::derivedKey(key, surface.slot);
        if (const Result<void> added = resources.addMesh(meshId, handle, data); !added)
        {
            RM_LOG_ERROR("Geometry", "A shape mesh could not be registered: {}", added.error().message);
            m_freeSlots.push_back(handle);
            releaseEntry(entry, renderer, resources);
            return entry;
        }
        entry.parts.push_back(Part{surface.slot, meshId, handle});
    }
    return entry;
}

MeshHandle GeometrySystem::acquireSlot(Renderer& renderer, const MeshData& data)
{
    if (!m_freeSlots.empty())
    {
        const MeshHandle handle = m_freeSlots.back();
        m_freeSlots.pop_back();
        if (renderer.updateMesh(handle, data))
        {
            return handle;
        }
        m_freeSlots.push_back(handle);
        return {};
    }
    const Result<MeshHandle> created = renderer.createMesh(data);
    if (!created)
    {
        RM_LOG_ERROR("Geometry", "Mesh upload failed: {}", created.error().message);
        return {};
    }
    ++m_slotsCreated;
    return *created;
}

void GeometrySystem::releaseEntry(Entry& entry, Renderer& renderer, ResourceRegistry& resources)
{
    static const MeshData placeholder = placeholderMesh();
    for (const Part& part : entry.parts)
    {
        resources.remove(part.meshId);
        // The renderer cannot free a mesh, so its storage is shrunk and the slot is reused by the next shape.
        if (!renderer.updateMesh(part.handle, placeholder))
        {
            RM_LOG_WARN("Geometry", "A released shape mesh could not be shrunk; its GPU memory stays in use");
        }
        m_freeSlots.push_back(part.handle);
    }
    entry.parts.clear();
}

GeometryStats GeometrySystem::stats() const
{
    GeometryStats stats;
    stats.shapes = m_entries.size();
    for (const auto& pair : m_entries)
    {
        stats.meshes += pair.second.parts.size();
    }
    stats.pooledSlots = m_freeSlots.size();
    stats.slotsCreated = m_slotsCreated;
    return stats;
}

const geometry::PolyMesh* GeometrySystem::pathMesh(const Guid& key) const
{
    const auto found = m_pathMeshes.find(key);
    return found != m_pathMeshes.end() ? &found->second : nullptr;
}

} // namespace rm
