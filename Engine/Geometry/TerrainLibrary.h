// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Geometry/TerrainLibrary.h
//  Description: Owns the terrains that TerrainComponents refer to, with a revision for every chunk.
// =====================================================================================================================
#pragma once

#include "Engine/Core/Guid.h"
#include "Engine/Geometry/Heightfield.h"

#include <cstdint>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace rm::geometry
{

// Owns the heightfields that TerrainComponents refer to. The editor edits them in place and saves the changed ones to
// .rmterrain files; the library knows nothing about files or the renderer. Every change gives the chunks it touches a
// new revision, which is how the geometry system knows which chunks to build again.
class TerrainLibrary
{
public:
    // Adds the terrain or replaces the one with this GUID; every chunk is new. It counts as changed until markSaved.
    void set(const Guid& id, Heightfield field);
    // Like set, for a terrain that was just read from its file, so it counts as saved.
    void setLoaded(const Guid& id, Heightfield field);
    // Copies the terrain `id` under a new GUID, which is returned; the nil GUID when there is no such terrain.
    [[nodiscard]] Guid duplicate(const Guid& id);
    void remove(const Guid& id);
    void clear();

    [[nodiscard]] const Heightfield* find(const Guid& id) const;
    // Changes whenever anything in the terrain does; 0 when there is no terrain with this GUID.
    [[nodiscard]] uint64_t revision(const Guid& id) const;
    // Changes whenever chunk (cx, cz) must be built again, and is never used by two states of any chunk; 0 when there
    // is no such chunk.
    [[nodiscard]] uint64_t chunkRevision(const Guid& id, uint32_t cx, uint32_t cz) const;
    // For an edit of the points in `touched` made through the returned field: the chunks that show them (and their
    // neighbours' shading) get new revisions and the terrain is marked as changed. Null when there is no terrain.
    [[nodiscard]] Heightfield* mutate(const Guid& id, const PointRect& touched);

    [[nodiscard]] bool isChanged(const Guid& id) const { return m_changed.contains(id); }
    [[nodiscard]] std::vector<Guid> changed() const;
    void markSaved(const Guid& id) { m_changed.erase(id); }

    [[nodiscard]] std::size_t size() const { return m_terrains.size(); }

private:
    struct Entry
    {
        Heightfield field;
        uint64_t revision = 0;
        std::vector<uint64_t> chunks; // chunkCount^2, row after row along X
    };

    void insert(const Guid& id, Heightfield field);

    std::unordered_map<Guid, Entry> m_terrains;
    std::unordered_set<Guid> m_changed;
    uint64_t m_nextRevision = 1;
};

} // namespace rm::geometry