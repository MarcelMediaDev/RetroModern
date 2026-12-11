// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Geometry/TerrainLibrary.cpp
//  Description: Implementation of the terrain library.
// =====================================================================================================================
#include "Engine/Geometry/TerrainLibrary.h"

#include "Engine/Core/Assert.h"

#include <algorithm>
#include <utility>

namespace rm::geometry
{

void TerrainLibrary::insert(const Guid& id, Heightfield field)
{
    RM_ASSERT(id.isValid(), "Storing a terrain under the nil GUID");
    RM_ASSERT(field.cells >= 1 && field.heights.size() == static_cast<std::size_t>(field.points()) * field.points() &&
                  field.layers.size() == static_cast<std::size_t>(field.cells) * field.cells,
              "Storing a terrain whose arrays do not fit its size");
    Entry entry;
    const uint32_t chunks = chunkCount(field);
    entry.field = std::move(field);
    entry.revision = m_nextRevision++;
    entry.chunks.resize(static_cast<std::size_t>(chunks) * chunks);
    for (uint64_t& chunk : entry.chunks)
    {
        chunk = m_nextRevision++;
    }
    m_terrains.insert_or_assign(id, std::move(entry));
}

void TerrainLibrary::set(const Guid& id, Heightfield field)
{
    insert(id, std::move(field));
    m_changed.insert(id);
}

void TerrainLibrary::setLoaded(const Guid& id, Heightfield field)
{
    insert(id, std::move(field));
    m_changed.erase(id);
}

Guid TerrainLibrary::duplicate(const Guid& id)
{
    const Heightfield* source = find(id);
    if (source == nullptr)
    {
        return {};
    }
    const Guid copy = Guid::generate();
    set(copy, *source);
    return copy;
}

void TerrainLibrary::remove(const Guid& id)
{
    m_terrains.erase(id);
    m_changed.erase(id);
}

void TerrainLibrary::clear()
{
    m_terrains.clear();
    m_changed.clear();
}

const Heightfield* TerrainLibrary::find(const Guid& id) const
{
    const auto found = m_terrains.find(id);
    return found != m_terrains.end() ? &found->second.field : nullptr;
}

uint64_t TerrainLibrary::revision(const Guid& id) const
{
    const auto found = m_terrains.find(id);
    return found != m_terrains.end() ? found->second.revision : 0;
}

uint64_t TerrainLibrary::chunkRevision(const Guid& id, uint32_t cx, uint32_t cz) const
{
    const auto found = m_terrains.find(id);
    if (found == m_terrains.end())
    {
        return 0;
    }
    const uint32_t chunks = chunkCount(found->second.field);
    return cx < chunks && cz < chunks ? found->second.chunks[static_cast<std::size_t>(cz) * chunks + cx] : 0;
}

Heightfield* TerrainLibrary::mutate(const Guid& id, const PointRect& touched)
{
    const auto found = m_terrains.find(id);
    if (found == m_terrains.end())
    {
        return nullptr;
    }
    Entry& entry = found->second;
    entry.revision = m_nextRevision++;
    m_changed.insert(id);
    if (!touched.empty())
    {
        // A point changes the cells around it and the shading of the points next to it, which shades their cells.
        const uint32_t chunks = chunkCount(entry.field);
        const auto chunkOf = [&](int64_t cell)
        {
            return static_cast<uint32_t>(std::clamp<int64_t>(cell, 0, static_cast<int64_t>(entry.field.cells) - 1) /
                                         kChunkCells);
        };
        const uint32_t firstX = chunkOf(static_cast<int64_t>(touched.x0) - 2);
        const uint32_t lastX = chunkOf(static_cast<int64_t>(touched.x1) + 1);
        const uint32_t firstZ = chunkOf(static_cast<int64_t>(touched.z0) - 2);
        const uint32_t lastZ = chunkOf(static_cast<int64_t>(touched.z1) + 1);
        for (uint32_t z = firstZ; z <= std::min(lastZ, chunks - 1); ++z)
        {
            for (uint32_t x = firstX; x <= std::min(lastX, chunks - 1); ++x)
            {
                entry.chunks[static_cast<std::size_t>(z) * chunks + x] = m_nextRevision++;
            }
        }
    }
    return &entry.field;
}

std::vector<Guid> TerrainLibrary::changed() const
{
    std::vector<Guid> ids(m_changed.begin(), m_changed.end());
    std::ranges::sort(ids, [](const Guid& a, const Guid& b) { return a.toString() < b.toString(); });
    return ids;
}

} // namespace rm::geometry