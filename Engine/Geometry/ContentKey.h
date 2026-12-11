// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Geometry/ContentKey.h
//  Description: 128-bit keys that identify generated geometry by its content: two shapes with the same parameters have
//               the same key, so they can share one renderer mesh, and a changed parameter gives a new key.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Guid.h"
#include "Engine/Geometry/Path.h"
#include "Engine/Geometry/Shapes.h"

#include <cstdint>
#include <span>

namespace rm::geometry
{

// Builds a 128-bit hash of a sequence of numbers (not for security; for telling geometry apart). The same sequence
// always gives the same key, on every run and machine.
class ContentHasher
{
public:
    void add(uint32_t value);
    void add(uint64_t value);
    // By exact bits, except that -0 counts as 0.
    void add(float value);
    void add(const glm::vec3& value);

    // Never nil.
    [[nodiscard]] Guid finish() const;

private:
    uint64_t m_first = 0x243f6a8885a308d3ULL;
    uint64_t m_second = 0x13198a2e03707344ULL;
};

// The key of the mesh a shape generates when its texture coordinates are scaled to `metresPerTextureRepeat`.
[[nodiscard]] Guid contentKey(const ShapeParams& params, float metresPerTextureRepeat);

// The key of the mesh made from revision `revision` of the library mesh `geometry` (see GeometryLibrary::revision).
[[nodiscard]] Guid editableKey(const Guid& geometry, uint64_t revision, float metresPerTextureRepeat);

// The key of the mesh of chunk (cx, cz) of the terrain `terrain` in the state `chunkRevision` (see
// TerrainLibrary::chunkRevision).
[[nodiscard]] Guid terrainChunkKey(const Guid& terrain, uint64_t chunkRevision, uint32_t cx, uint32_t cz,
                                  float metresPerTextureRepeat);

// The key of the mesh of a path through `points` (see buildPath). `ground` stands for everything else the mesh depends
// on when it follows the ground: where the path is and what is below it; it is ignored otherwise.
[[nodiscard]] Guid pathKey(const PathParams& params, std::span<const glm::vec3> points, const Guid& ground,
                          float metresPerTextureRepeat);

// A key for the `part`-th piece (for example one surface slot) of the geometry with key `key`.
[[nodiscard]] Guid derivedKey(const Guid& key, uint32_t part);

} // namespace rm::geometry
