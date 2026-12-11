// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Geometry/Heightfield.cpp
//  Description: Implementation of the terrain heightfield.
// =====================================================================================================================
#include "Engine/Geometry/Heightfield.h"

#include "Engine/Geometry/Brush.h"

#include <glm/common.hpp>
#include <glm/geometric.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>

namespace rm::geometry
{

namespace
{

constexpr float kHalf = 0.5f;

// The terrain point index (fractional) of a distance in metres from the centre.
float toIndex(const Heightfield& field, float metres)
{
    return metres / field.spacing + static_cast<float>(field.cells) * kHalf;
}

float heightClamped(const Heightfield& field, int x, int z)
{
    const int last = static_cast<int>(field.cells);
    return field.height(static_cast<uint32_t>(std::clamp(x, 0, last)), static_cast<uint32_t>(std::clamp(z, 0, last)));
}

glm::vec3 normalAt(const Heightfield& field, uint32_t x, uint32_t z)
{
    const int ix = static_cast<int>(x);
    const int iz = static_cast<int>(z);
    const int last = static_cast<int>(field.cells);
    const int left = std::max(ix - 1, 0);
    const int right = std::min(ix + 1, last);
    const int back = std::max(iz - 1, 0);
    const int front = std::min(iz + 1, last);
    const float dx = (heightClamped(field, right, iz) - heightClamped(field, left, iz)) /
                     (static_cast<float>(right - left) * field.spacing);
    const float dz = (heightClamped(field, ix, front) - heightClamped(field, ix, back)) /
                     (static_cast<float>(front - back) * field.spacing);
    return glm::normalize(glm::vec3(-dx, 1.0f, -dz));
}

} // namespace

glm::vec3 Heightfield::position(uint32_t x, uint32_t z) const
{
    const float half = static_cast<float>(cells) * kHalf;
    return {(static_cast<float>(x) - half) * spacing, height(x, z), (static_cast<float>(z) - half) * spacing};
}

Heightfield makeFlatHeightfield(uint32_t cells, float spacing, float height)
{
    Heightfield field;
    field.cells = cells;
    field.spacing = spacing;
    field.heights.assign(static_cast<std::size_t>(cells + 1) * (cells + 1), height);
    field.layers.assign(static_cast<std::size_t>(cells) * cells, 0);
    return field;
}

Result<void> validateHeightfield(const Heightfield& field)
{
    if (field.cells < 1 || field.cells > kMaxTerrainCells)
    {
        return makeError(ErrorCode::InvalidArgument, "A terrain has between 1 and {} cells along a side, not {}",
                         kMaxTerrainCells, field.cells);
    }
    if (!(field.spacing > 0.0f && field.spacing <= kMaxTerrainSpacing))
    {
        return makeError(ErrorCode::InvalidArgument,
                         "The distance between terrain points must be above 0 and at most {} m", kMaxTerrainSpacing);
    }
    const std::size_t points = field.points();
    if (field.heights.size() != points * points ||
        field.layers.size() != static_cast<std::size_t>(field.cells) * field.cells)
    {
        return makeError(ErrorCode::InvalidArgument, "The terrain's heights or layers do not fit {} cells",
                         field.cells);
    }
    for (const float height : field.heights)
    {
        if (!std::isfinite(height) || std::abs(height) > kMaxTerrainHeight)
        {
            return makeError(ErrorCode::InvalidArgument, "A terrain height is not a number or beyond {} m",
                             kMaxTerrainHeight);
        }
    }
    if (std::ranges::any_of(field.layers, [](uint8_t layer) { return layer >= kTerrainLayers; }))
    {
        return makeError(ErrorCode::InvalidArgument, "A terrain cell uses a layer above {}", kTerrainLayers - 1);
    }
    return {};
}

float sampleHeight(const Heightfield& field, float x, float z)
{
    const float fx = std::clamp(toIndex(field, x), 0.0f, static_cast<float>(field.cells));
    const float fz = std::clamp(toIndex(field, z), 0.0f, static_cast<float>(field.cells));
    const auto x0 = static_cast<uint32_t>(std::min(std::floor(fx), static_cast<float>(field.cells - 1)));
    const auto z0 = static_cast<uint32_t>(std::min(std::floor(fz), static_cast<float>(field.cells - 1)));
    const float tx = fx - static_cast<float>(x0);
    const float tz = fz - static_cast<float>(z0);
    const float near = glm::mix(field.height(x0, z0), field.height(x0 + 1, z0), tx);
    const float far = glm::mix(field.height(x0, z0 + 1), field.height(x0 + 1, z0 + 1), tx);
    return glm::mix(near, far, tz);
}

Heightfield resampleHeightfield(const Heightfield& field, uint32_t cells)
{
    Heightfield result = makeFlatHeightfield(cells, field.sizeMetres() / static_cast<float>(cells));
    for (uint32_t z = 0; z <= cells; ++z)
    {
        for (uint32_t x = 0; x <= cells; ++x)
        {
            const glm::vec3 at = result.position(x, z);
            result.height(x, z) = sampleHeight(field, at.x, at.z);
        }
    }
    copyLayers(result, field);
    return result;
}

uint32_t chunkCount(const Heightfield& field)
{
    return (field.cells + kChunkCells - 1) / kChunkCells;
}

std::vector<SurfaceMesh> buildChunkMeshes(const Heightfield& field, uint32_t cx, uint32_t cz,
                                          float metresPerTextureRepeat)
{
    const uint32_t firstX = cx * kChunkCells;
    const uint32_t firstZ = cz * kChunkCells;
    const uint32_t lastX = std::min(firstX + kChunkCells, field.cells);
    const uint32_t lastZ = std::min(firstZ + kChunkCells, field.cells);
    const float uvScale = 1.0f / metresPerTextureRepeat;

    std::array<TriangleMesh, kTerrainLayers> perLayer;
    for (uint32_t z = firstZ; z < lastZ; ++z)
    {
        for (uint32_t x = firstX; x < lastX; ++x)
        {
            TriangleMesh& mesh = perLayer[std::min<uint8_t>(field.layer(x, z), kTerrainLayers - 1)];
            const std::array<std::pair<uint32_t, uint32_t>, 4> corners{
                {{x, z}, {x, z + 1}, {x + 1, z + 1}, {x + 1, z}}};
            const auto first = static_cast<uint32_t>(mesh.positions.size());
            for (const auto& [px, pz] : corners)
            {
                const glm::vec3 position = field.position(px, pz);
                mesh.positions.push_back(position);
                mesh.normals.push_back(normalAt(field, px, pz));
                mesh.uvs.emplace_back(position.x * uvScale, position.z * uvScale);
            }
            // Split along the diagonal that bends the least, so ridges and valleys keep their line.
            const float rise = std::abs(field.height(x, z) - field.height(x + 1, z + 1));
            const float fall = std::abs(field.height(x, z + 1) - field.height(x + 1, z));
            if (rise <= fall)
            {
                mesh.indices.insert(mesh.indices.end(), {first, first + 1, first + 2, first, first + 2, first + 3});
            }
            else
            {
                mesh.indices.insert(mesh.indices.end(), {first, first + 1, first + 3, first + 1, first + 2, first + 3});
            }
        }
    }
    std::vector<SurfaceMesh> result;
    for (uint8_t layer = 0; layer < kTerrainLayers; ++layer)
    {
        if (!perLayer[layer].indices.empty())
        {
            result.push_back({.slot = layer, .mesh = std::move(perLayer[layer])});
        }
    }
    return result;
}

PointRect brushRect(const Heightfield& field, const TerrainBrush& brush, const glm::vec2& centre)
{
    const float radiusPoints = brush.radius / field.spacing;
    const float last = static_cast<float>(field.cells);
    const auto lowest = [&](float metres)
    { return static_cast<uint32_t>(std::clamp(std::floor(toIndex(field, metres) - radiusPoints), 0.0f, last + 1.0f)); };
    const auto highest = [&](float metres)
    {
        return static_cast<uint32_t>(
            std::clamp(std::ceil(toIndex(field, metres) + radiusPoints) + 1.0f, 0.0f, last + 1.0f));
    };
    const PointRect rect{
        .x0 = lowest(centre.x), .z0 = lowest(centre.y), .x1 = highest(centre.x), .z1 = highest(centre.y)};
    return rect.empty() ? PointRect{} : rect;
}

PointRect applyTerrainBrush(Heightfield& field, const TerrainBrush& brush, const glm::vec2& centre, float seconds)
{
    const float cx = toIndex(field, centre.x);
    const float cz = toIndex(field, centre.y);
    const PointRect rect = brushRect(field, brush, centre);
    if (rect.empty())
    {
        return {};
    }
    const auto distanceTo = [&](uint32_t x, uint32_t z)
    { return std::hypot(static_cast<float>(x) - cx, static_cast<float>(z) - cz) * field.spacing; };

    if (brush.kind == TerrainBrushKind::Paint)
    {
        bool painted = false;
        for (uint32_t z = rect.z0; z < std::min(rect.z1, field.cells); ++z)
        {
            for (uint32_t x = rect.x0; x < std::min(rect.x1, field.cells); ++x)
            {
                const float distance =
                    std::hypot(static_cast<float>(x) + kHalf - cx, static_cast<float>(z) + kHalf - cz) * field.spacing;
                uint8_t& layer = field.layers[static_cast<std::size_t>(z) * field.cells + x];
                if (distance <= brush.radius && layer != brush.layer)
                {
                    layer = brush.layer;
                    painted = true;
                }
            }
        }
        return painted ? rect : PointRect{};
    }

    // Smoothing reads the heights from before the step, so it does not drift along the rows.
    std::vector<float> before;
    const uint32_t width = rect.x1 - rect.x0;
    if (brush.kind == TerrainBrushKind::Smooth)
    {
        before.reserve(static_cast<std::size_t>(width) * (rect.z1 - rect.z0));
        for (uint32_t z = rect.z0; z < rect.z1; ++z)
        {
            for (uint32_t x = rect.x0; x < rect.x1; ++x)
            {
                before.push_back(field.height(x, z));
            }
        }
    }
    const auto previous = [&](int x, int z)
    {
        const int cx0 = std::clamp(x, static_cast<int>(rect.x0), static_cast<int>(rect.x1) - 1);
        const int cz0 = std::clamp(z, static_cast<int>(rect.z0), static_cast<int>(rect.z1) - 1);
        return before[static_cast<std::size_t>(cz0 - static_cast<int>(rect.z0)) * width +
                      static_cast<std::size_t>(cx0 - static_cast<int>(rect.x0))];
    };

    bool changed = false;
    for (uint32_t z = rect.z0; z < rect.z1; ++z)
    {
        for (uint32_t x = rect.x0; x < rect.x1; ++x)
        {
            const float weight = brushWeight(distanceTo(x, z), brush.radius, brush.softness);
            if (weight <= 0.0f)
            {
                continue;
            }
            float& height = field.height(x, z);
            float target = height;
            switch (brush.kind)
            {
            case TerrainBrushKind::Raise:
                target = height + (brush.invert ? -1.0f : 1.0f) * brush.strength * seconds * weight;
                break;
            case TerrainBrushKind::Smooth:
            {
                const int ix = static_cast<int>(x);
                const int iz = static_cast<int>(z);
                const float average = (previous(ix - 1, iz) + previous(ix + 1, iz) + previous(ix, iz - 1) +
                                       previous(ix, iz + 1) + previous(ix, iz) * 2.0f) /
                                      6.0f;
                target = glm::mix(height, average, std::clamp(brush.strength * seconds * weight * 2.0f, 0.0f, 1.0f));
                break;
            }
            case TerrainBrushKind::Flatten:
                target =
                    glm::mix(height, brush.height, std::clamp(brush.strength * seconds * weight * 4.0f, 0.0f, 1.0f));
                break;
            case TerrainBrushKind::SetHeight:
                target = glm::mix(height, brush.height, std::clamp(weight * 4.0f, 0.0f, 1.0f));
                break;
            case TerrainBrushKind::Paint:
                break;
            }
            target = std::clamp(target, -kMaxTerrainHeight, kMaxTerrainHeight);
            if (target != height)
            {
                height = target;
                changed = true;
            }
        }
    }
    return changed ? rect : PointRect{};
}

std::optional<float> raycastHeightfield(const Heightfield& field, const glm::vec3& origin, const glm::vec3& direction)
{
    const float length = glm::length(direction);
    if (field.cells == 0 || length < 1.0e-9f)
    {
        return std::nullopt;
    }
    // The part of the ray inside the terrain's box. Its height range keeps a vertical ray finite.
    const float half = field.sizeMetres() * kHalf;
    const auto [lowest, highest] = std::ranges::minmax(field.heights);
    constexpr float kHeightMargin = 1.0f;
    const glm::vec3 boxMin{-half, lowest - kHeightMargin, -half};
    const glm::vec3 boxMax{half, highest + kHeightMargin, half};
    float enter = 0.0f;
    float leave = std::numeric_limits<float>::max();
    for (const int axis : {0, 1, 2})
    {
        if (std::abs(direction[axis]) < 1.0e-9f)
        {
            if (origin[axis] < boxMin[axis] || origin[axis] > boxMax[axis])
            {
                return std::nullopt;
            }
            continue;
        }
        const float a = (boxMin[axis] - origin[axis]) / direction[axis];
        const float b = (boxMax[axis] - origin[axis]) / direction[axis];
        enter = std::max(enter, std::min(a, b));
        leave = std::min(leave, std::max(a, b));
    }
    if (enter > leave)
    {
        return std::nullopt;
    }
    const auto above = [&](float t)
    {
        const glm::vec3 point = origin + direction * t;
        return point.y - sampleHeight(field, point.x, point.z);
    };
    if (above(enter) < 0.0f)
    {
        return std::nullopt;
    }
    const float step = field.spacing * kHalf / length;
    float previous = enter;
    for (float t = enter + step; previous < leave; t += step)
    {
        const float current = std::min(t, leave);
        if (above(current) < 0.0f)
        {
            float low = previous;
            float high = current;
            constexpr int kRefinements = 14;
            for (int iteration = 0; iteration < kRefinements; ++iteration)
            {
                const float middle = (low + high) * kHalf;
                (above(middle) < 0.0f ? high : low) = middle;
            }
            return (low + high) * kHalf;
        }
        previous = current;
    }
    return std::nullopt;
}

Heightfield heightfieldFromSamples(std::span<const uint16_t> samples, uint32_t side, float spacing, float minHeight,
                                   float maxHeight)
{
    Heightfield field = makeFlatHeightfield(side - 1, spacing);
    const float range = maxHeight - minHeight;
    for (std::size_t index = 0; index < field.heights.size() && index < samples.size(); ++index)
    {
        field.heights[index] = minHeight + range * (static_cast<float>(samples[index]) / 65535.0f);
    }
    return field;
}

std::vector<uint16_t> samplesFromHeightfield(const Heightfield& field, float minHeight, float maxHeight)
{
    std::vector<uint16_t> samples(field.heights.size());
    const float range = maxHeight - minHeight;
    for (std::size_t index = 0; index < samples.size(); ++index)
    {
        const float unit = range > 0.0f ? (field.heights[index] - minHeight) / range : 0.0f;
        samples[index] = static_cast<uint16_t>(std::lround(std::clamp(unit, 0.0f, 1.0f) * 65535.0f));
    }
    return samples;
}

void copyLayers(Heightfield& target, const Heightfield& source)
{
    for (uint32_t z = 0; z < target.cells; ++z)
    {
        for (uint32_t x = 0; x < target.cells; ++x)
        {
            const auto sourceX =
                std::min(static_cast<uint32_t>(((static_cast<float>(x) + kHalf) / static_cast<float>(target.cells)) *
                                               static_cast<float>(source.cells)),
                         source.cells - 1);
            const auto sourceZ =
                std::min(static_cast<uint32_t>(((static_cast<float>(z) + kHalf) / static_cast<float>(target.cells)) *
                                               static_cast<float>(source.cells)),
                         source.cells - 1);
            target.layers[static_cast<std::size_t>(z) * target.cells + x] = source.layer(sourceX, sourceZ);
        }
    }
}

} // namespace rm::geometry