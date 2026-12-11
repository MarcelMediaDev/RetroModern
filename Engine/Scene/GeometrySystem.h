// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Scene/GeometrySystem.h
//  Description: Turns the parametric shapes of scenes into registered renderer meshes and keeps them up to date.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Guid.h"
#include "Engine/Geometry/Path.h"
#include "Engine/Geometry/PolyMesh.h"
#include "Engine/Geometry/Shapes.h"
#include "Engine/Geometry/Triangulate.h"
#include "Engine/Renderer/RenderTypes.h"

#include <entt/entity/fwd.hpp>
#include <glm/mat4x4.hpp>

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace rm
{

class Renderer;
class ResourceRegistry;
class Scene;
struct EditableMeshComponent;
struct TerrainComponent;
struct SurfaceMaterialsComponent;
struct GeneratedMeshComponent;

namespace geometry
{
class GeometryLibrary;
class TerrainLibrary;
} // namespace geometry

// What the system currently holds; for tests and diagnostics.
struct GeometryStats
{
    std::size_t shapes = 0;       // distinct shapes (content keys) kept
    std::size_t meshes = 0;       // renderer meshes in use by those shapes
    std::size_t pooledSlots = 0;  // renderer meshes waiting to be reused
    std::size_t slotsCreated = 0; // renderer meshes ever created: the GPU cost, since meshes cannot be freed
};

// Run once per frame, before SceneRenderer::buildFrame, for every scene that is drawn.
//
// Every object with a ShapeComponent, EditableMeshComponent, TerrainComponent or PathComponent gets a
// GeneratedMeshComponent listing one mesh per surface slot in use, each with the slot's material from the object's
// SurfaceMaterialsComponent. Meshes are shared by content: objects with the same shape, size and texture size draw the
// same registered meshes, and a changed parameter simply selects other ones. The mesh of a shape that no scene has used
// for a few updates is released, and its renderer mesh is recycled for the next shape, so editing a shape continuously
// does not keep growing GPU memory.
//
// A path that follows the ground lies, at each point of its curve, on the higher of the highest terrain there and the
// first shape or editable mesh below a point 1 m above the curve; where there is neither it keeps its own height.
//
// A terrain is drawn in chunks, each its own shape keyed by the chunk's revision, so editing it builds only the chunks
// the edit touched. At most kChunksPerUpdate are built per update; a chunk that is not built yet shows its previous
// state (or nothing, for a terrain that was just made).
class GeometrySystem
{
public:
    // Updates that a shape may go unused before its meshes are released. Covers a scene that is briefly not passed.
    static constexpr uint64_t kReleaseDelay = 8;
    // Terrain chunks built in one update.
    static constexpr std::size_t kChunksPerUpdate = 24;

    // Objects with an EditableMeshComponent are built from library; one whose mesh is missing there shows its shape.
    // Objects with a TerrainComponent are built from terrains; one whose terrain is missing is not drawn.
    void update(std::span<Scene* const> scenes, Renderer& renderer, ResourceRegistry& resources,
                const geometry::GeometryLibrary& library, const geometry::TerrainLibrary& terrains);
    void update(Scene& scene, Renderer& renderer, ResourceRegistry& resources, const geometry::GeometryLibrary& library,
                const geometry::TerrainLibrary& terrains);

    [[nodiscard]] GeometryStats stats() const;

    // The polygons of the path drawn with this GeneratedMeshComponent key, while the system keeps it; null otherwise.
    [[nodiscard]] const geometry::PolyMesh* pathMesh(const Guid& key) const;

private:
    struct Part
    {
        uint8_t slot = 0;
        Guid meshId;
        MeshHandle handle;
    };

    struct Entry
    {
        std::vector<Part> parts; // empty when generation failed
        geometry::Bounds bounds; // of the geometry, in the object's space
        uint64_t lastUsed = 0;
    };

    // A drawn shape or editable mesh, which paths that follow the ground lie on. worldBounds come from the world matrix
    // of the last drawn frame, so they only choose the shapes near a path; those are then prepared from their current
    // placement.
    struct GroundShape
    {
        entt::entity entity{};
        Guid key; // what it looks like: its GeneratedMeshComponent key
        geometry::Bounds worldBounds;
        bool prepared = false;
        bool active = false;   // prepared: active in the hierarchy
        glm::mat4 world{1.0f}; // prepared: the world matrix now
        Guid placed;           // prepared: the key and world matrix hashed together
    };

    // Draws the object from the library mesh editable names, or from its shape when editable is null.
    void updateObject(entt::registry& registry, entt::entity entity, const EditableMeshComponent* editable,
                      Renderer& renderer, ResourceRegistry& resources, const geometry::GeometryLibrary* library);
    [[nodiscard]] std::vector<GroundShape> groundShapes(Scene& scene) const;
    void updatePath(Scene& scene, entt::entity entity, const geometry::PathParams& path, std::span<GroundShape> shapes,
                    const geometry::GeometryLibrary& library, const geometry::TerrainLibrary& terrains,
                    Renderer& renderer, ResourceRegistry& resources);
    void updateTerrain(entt::registry& registry, entt::entity entity, const TerrainComponent& terrain,
                       const geometry::TerrainLibrary& terrains, Renderer& renderer, ResourceRegistry& resources);
    // The entry for key when it exists (and is kept alive), otherwise null.
    const Entry* findEntry(const Guid& key);
    const Entry& buildEntry(const Guid& key, const geometry::PolyMesh& poly, float metresPerTextureRepeat,
                            const std::string& label, Renderer& renderer, ResourceRegistry& resources);
    // Uploads the triangles and registers them as the parts of the entry for key.
    const Entry& buildSurfaces(const Guid& key, const std::vector<geometry::SurfaceMesh>& surfaces,
                               const std::string& label, Renderer& renderer, ResourceRegistry& resources);
    void reportMissing(const Guid& geometryId, bool hasShape);
    void releaseEntry(Entry& entry, Renderer& renderer, ResourceRegistry& resources);
    // Adds the parts of entry to generated, each with the material of its slot.
    static void appendParts(GeneratedMeshComponent& generated, const Entry& entry,
                            const SurfaceMaterialsComponent* materials);
    [[nodiscard]] MeshHandle acquireSlot(Renderer& renderer, const MeshData& data);

    std::unordered_map<Guid, Entry> m_entries;
    std::unordered_map<Guid, geometry::PolyMesh> m_pathMeshes; // by entry key, for collision
    std::unordered_set<Guid> m_missing;                        // library meshes already reported as missing
    std::unordered_map<Guid, std::vector<Guid>> m_shownChunks; // per terrain: the key each chunk was last drawn with
    std::size_t m_chunkBudget = 0;
    std::vector<MeshHandle> m_freeSlots;
    uint64_t m_updateCount = 0;
    std::size_t m_slotsCreated = 0;
};

} // namespace rm
