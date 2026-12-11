// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Geometry/GeometryLibrary.h
//  Description: The editable meshes of the open project, by GUID.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Guid.h"
#include "Engine/Geometry/PolyMesh.h"

#include <cstdint>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace rm::geometry
{

// Owns the polygon meshes that EditableMeshComponents refer to. The editor edits them in place and saves the changed
// ones to .rmgeo files; the library knows nothing about files or the renderer. Every change gives the mesh a new
// revision, which is how the geometry system knows to build it again.
class GeometryLibrary
{
public:
    // Adds the mesh or replaces the one with this GUID. It counts as changed until markSaved.
    void set(const Guid& id, PolyMesh mesh);
    // Like set, for a mesh that was just read from its file, so it counts as saved.
    void setLoaded(const Guid& id, PolyMesh mesh);
    // Copies the mesh `id` under a new GUID, which is returned; the nil GUID when there is no such mesh.
    [[nodiscard]] Guid duplicate(const Guid& id);
    void remove(const Guid& id);
    void clear();

    [[nodiscard]] const PolyMesh* find(const Guid& id) const;
    // Changes whenever the mesh is replaced or edited, and is never used by two states of any mesh; 0 when there is no
    // mesh with this GUID.
    [[nodiscard]] uint64_t revision(const Guid& id) const;
    // For an edit made through `mutate`; changes the revision and marks the mesh as changed.
    [[nodiscard]] PolyMesh* mutate(const Guid& id);

    [[nodiscard]] bool isChanged(const Guid& id) const { return m_changed.contains(id); }
    [[nodiscard]] std::vector<Guid> changed() const;
    void markSaved(const Guid& id) { m_changed.erase(id); }

    [[nodiscard]] std::size_t size() const { return m_meshes.size(); }

private:
    struct Entry
    {
        PolyMesh mesh;
        uint64_t revision = 0;
    };

    std::unordered_map<Guid, Entry> m_meshes;
    std::unordered_set<Guid> m_changed;
    uint64_t m_nextRevision = 1;
};

} // namespace rm::geometry
