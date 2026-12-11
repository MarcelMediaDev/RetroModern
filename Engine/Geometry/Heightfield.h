// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Geometry/Heightfield.h
//  Description: Terrain data: a square grid of heights with a surface layer per cell, its chunk meshes and its brushes. CPU only.
// =====================================================================================================================
#pragma once

#include "Engine/Core/Result.h"
#include "Engine/Geometry/Triangulate.h"

#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace rm::geometry
{

inline constexpr uint32_t kChunkCells = 32;          // cells along one side of a chunk
inline constexpr uint32_t kMaxTerrainCells = 512;    // cells along one side of a terrain
inline constexpr uint32_t kTerrainLayers = 4;        // surface layers, one per SurfaceSlot
inline constexpr float kMaxTerrainHeight = 2000.0f;  // metres, up or down
inline constexpr float kMaxTerrainSpacing = 16.0f;   // metres between points

// A square terrain centred on the object's origin: `cells` x `cells` cells of `spacing` metres, so (cells + 1)^2
// points. Heights are in metres above the object's origin. Each cell belongs to one of four surface layers.
struct Heightfield
{
    uint32_t cells = 0;
    float spacing = 1.0f;
    std::vector<float> heights; // (cells + 1)^2, row after row along X, rows along Z
    std::vector<uint8_t> layers; // cells^2, 0..3

    bool operator==(const Heightfield&) const = default;

    [[nodiscard]] uint32_t points() const { return cells + 1; }
    [[nodiscard]] float sizeMetres() const { return static_cast<float>(cells) * spacing; }
    [[nodiscard]] float height(uint32_t x, uint32_t z) const { return heights[static_cast<std::size_t>(z) * points() + x]; }
    [[nodiscard]] float& height(uint32_t x, uint32_t z) { return heights[static_cast<std::size_t>(z) * points() + x]; }
    // The layer of the cell whose lowest corner is point (x, z).
    [[nodiscard]] uint8_t layer(uint32_t x, uint32_t z) const { return layers[static_cast<std::size_t>(z) * cells + x]; }
    // Where point (x, z) is, in metres from the terrain's centre (the height is the point's height).
    [[nodiscard]] glm::vec3 position(uint32_t x, uint32_t z) const;
};

// A flat terrain at `height` with every cell on layer 0.
[[nodiscard]] Heightfield makeFlatHeightfield(uint32_t cells, float spacing, float height = 0.0f);

// Fails, with a message a user can act on, when the size or spacing is out of range, the arrays do not match it, a
// height is not finite or too large, or a layer does not exist.
[[nodiscard]] Result<void> validateHeightfield(const Heightfield& field);

// The height at `x`, `z` metres from the centre, interpolated between points; the nearest edge's height outside.
[[nodiscard]] float sampleHeight(const Heightfield& field, float x, float z);

// A copy with `cells` cells along each side covering the same area, heights interpolated and layers copied from the
// nearest old cell.
[[nodiscard]] Heightfield resampleHeightfield(const Heightfield& field, uint32_t cells);

// Chunks along one side.
[[nodiscard]] uint32_t chunkCount(const Heightfield& field);

// The triangles of chunk (cx, cz), one mesh per layer in use (SurfaceMesh::slot is the layer). Normals come from the
// whole terrain, so chunks join without a seam; texture coordinates are metres divided by `metresPerTextureRepeat`.
[[nodiscard]] std::vector<SurfaceMesh> buildChunkMeshes(const Heightfield& field, uint32_t cx, uint32_t cz,
                                                        float metresPerTextureRepeat);

// A rectangle of points: x in [x0, x1) and z in [z0, z1).
struct PointRect
{
    uint32_t x0 = 0;
    uint32_t z0 = 0;
    uint32_t x1 = 0;
    uint32_t z1 = 0;

    [[nodiscard]] bool empty() const { return x1 <= x0 || z1 <= z0; }
};

enum class TerrainBrushKind : uint8_t
{
    Raise,     // up (down when inverted)
    Smooth,    // towards the average of the neighbours
    Flatten,   // towards `height`
    SetHeight, // onto `height`
    Paint,     // gives the cells under the brush `layer`
};

struct TerrainBrush
{
    TerrainBrushKind kind = TerrainBrushKind::Raise;
    float radius = 6.0f;   // metres
    float strength = 3.0f; // Raise: metres per second at the centre; Smooth and Flatten: how fast
    float softness = 0.5f; // 0 affects everything inside the circle equally, 1 fades from the centre
    bool invert = false;
    float height = 0.0f;   // Flatten and SetHeight
    uint8_t layer = 0;     // Paint
};

// The points a brush step at `centre` may change (see applyTerrainBrush); empty when the brush is outside the terrain.
[[nodiscard]] PointRect brushRect(const Heightfield& field, const TerrainBrush& brush, const glm::vec2& centre);

// One step of a stroke lasting `seconds`, with the brush at `centre` (metres from the terrain's centre). Returns the
// points that may have changed (for Paint, the corners of the cells that did); empty when nothing was touched.
PointRect applyTerrainBrush(Heightfield& field, const TerrainBrush& brush, const glm::vec2& centre, float seconds);

// Where the ray first reaches the terrain from above, as a distance along it in multiples of `direction` (which need
// not be unit length); empty when it misses or starts below the surface. Both are in the terrain's own space.
[[nodiscard]] std::optional<float> raycastHeightfield(const Heightfield& field, const glm::vec3& origin,
                                                      const glm::vec3& direction);

// A terrain from a square grid of `side` x `side` height samples (2 or more; 0 is `minHeight`, 65535 is
// `maxHeight`) with `spacing` metres between them; every cell is on layer 0.
[[nodiscard]] Heightfield heightfieldFromSamples(std::span<const uint16_t> samples, uint32_t side, float spacing,
                                                 float minHeight, float maxHeight);

// The terrain's points as samples of `minHeight`..`maxHeight` (clamped), (cells + 1)^2 of them.
[[nodiscard]] std::vector<uint16_t> samplesFromHeightfield(const Heightfield& field, float minHeight, float maxHeight);

// Gives `target` the layers of `source` where they cover the same place, whatever their cell counts.
void copyLayers(Heightfield& target, const Heightfield& source);

} // namespace rm::geometry