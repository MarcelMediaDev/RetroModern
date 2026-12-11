// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Geometry/ContentKey.cpp
//  Description: Content hashing of shape parameters.
// =====================================================================================================================

#include "Engine/Geometry/ContentKey.h"

#include <bit>

namespace rm::geometry
{

namespace
{

constexpr uint64_t kFirstPrime = 0x100000001b3ULL;
constexpr uint64_t kSecondPrime = 0x9e3779b97f4a7c15ULL;

uint64_t mix(uint64_t value)
{
    value += 0x9e3779b97f4a7c15ULL;
    value = (value ^ (value >> 30U)) * 0xbf58476d1ce4e5b9ULL;
    value = (value ^ (value >> 27U)) * 0x94d049bb133111ebULL;
    return value ^ (value >> 31U);
}

// Tells the kinds of key apart even if their numbers happen to match.
constexpr uint32_t kShapeTag = 1;
constexpr uint32_t kDerivedTag = 2;
constexpr uint32_t kEditableTag = 3;
constexpr uint32_t kTerrainTag = 4;
constexpr uint32_t kPathTag = 5;

} // namespace

void ContentHasher::add(uint64_t value)
{
    m_first = (m_first ^ value) * kFirstPrime;
    m_first ^= m_first >> 29U;
    m_second = (m_second + value) * kSecondPrime;
    m_second ^= m_second >> 32U;
}

void ContentHasher::add(uint32_t value)
{
    add(static_cast<uint64_t>(value));
}

void ContentHasher::add(float value)
{
    add(static_cast<uint32_t>(value == 0.0f ? 0U : std::bit_cast<uint32_t>(value)));
}

void ContentHasher::add(const glm::vec3& value)
{
    add(value.x);
    add(value.y);
    add(value.z);
}

Guid ContentHasher::finish() const
{
    const uint64_t high = mix(m_first ^ mix(m_second));
    uint64_t low = mix(m_second + mix(m_first));
    if (high == 0 && low == 0)
    {
        low = 1;
    }
    return Guid(high, low);
}

Guid contentKey(const ShapeParams& params, float metresPerTextureRepeat)
{
    ContentHasher hasher;
    hasher.add(kShapeTag);
    hasher.add(static_cast<uint32_t>(params.kind));
    hasher.add(params.size);
    hasher.add(static_cast<uint32_t>(params.steps));
    hasher.add(params.thickness);
    hasher.add(static_cast<uint32_t>(params.opening));
    hasher.add(params.openingWidth);
    hasher.add(params.openingHeight);
    hasher.add(params.openingSill);
    hasher.add(params.angleDegrees);
    hasher.add(params.innerRadius);
    hasher.add(static_cast<uint32_t>(params.segments));
    hasher.add(params.detail);
    hasher.add(static_cast<uint32_t>(params.square));
    hasher.add(static_cast<uint32_t>(params.baseAndCap));
    hasher.add(metresPerTextureRepeat);
    return hasher.finish();
}

Guid editableKey(const Guid& geometry, uint64_t revision, float metresPerTextureRepeat)
{
    ContentHasher hasher;
    hasher.add(kEditableTag);
    hasher.add(geometry.high());
    hasher.add(geometry.low());
    hasher.add(revision);
    hasher.add(metresPerTextureRepeat);
    return hasher.finish();
}

Guid terrainChunkKey(const Guid& terrain, uint64_t chunkRevision, uint32_t cx, uint32_t cz, float metresPerTextureRepeat)
{
    ContentHasher hasher;
    hasher.add(kTerrainTag);
    hasher.add(terrain.high());
    hasher.add(terrain.low());
    hasher.add(chunkRevision);
    hasher.add(cx);
    hasher.add(cz);
    hasher.add(metresPerTextureRepeat);
    return hasher.finish();
}

Guid pathKey(const PathParams& params, std::span<const glm::vec3> points, const Guid& ground, float metresPerTextureRepeat)
{
    ContentHasher hasher;
    hasher.add(kPathTag);
    hasher.add(static_cast<uint32_t>(params.profile));
    hasher.add(params.width);
    hasher.add(params.height);
    hasher.add(params.postSpacing);
    hasher.add(static_cast<uint32_t>(params.closed));
    hasher.add(static_cast<uint32_t>(params.followGround));
    if (params.followGround)
    {
        hasher.add(ground.high());
        hasher.add(ground.low());
    }
    hasher.add(static_cast<uint64_t>(points.size()));
    for (const glm::vec3& point : points)
    {
        hasher.add(point);
    }
    hasher.add(metresPerTextureRepeat);
    return hasher.finish();
}

Guid derivedKey(const Guid& key, uint32_t part)
{
    ContentHasher hasher;
    hasher.add(kDerivedTag);
    hasher.add(key.high());
    hasher.add(key.low());
    hasher.add(part);
    return hasher.finish();
}

} // namespace rm::geometry
