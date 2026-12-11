// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Assets/StarterMaterials.cpp
//  Description: Implementation of the starter materials: their textures are generated, so no image files ship with the engine.
// =====================================================================================================================
#include "Engine/Assets/StarterMaterials.h"

#include "Engine/Assets/ResourceRegistry.h"
#include "Engine/Renderer/Renderer.h"

#include <glm/common.hpp>
#include <glm/vec3.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>

namespace rm
{

namespace
{

constexpr uint32_t kSize = 64; // pixels; every pattern repeats every kSize pixels in both directions

// A well mixed value in [0, 1) for a cell; the same inputs always give the same value.
float hashed(uint32_t x, uint32_t y, uint32_t seed)
{
    uint32_t value = x * 0x9e3779b1U ^ (y + 0x7f4a7c15U) * 0x85ebca6bU ^ (seed + 1U) * 0xc2b2ae35U;
    value ^= value >> 15;
    value *= 0x2c1b3c6dU;
    value ^= value >> 12;
    value *= 0x297a2d39U;
    value ^= value >> 15;
    return static_cast<float>(value >> 8) / static_cast<float>(1U << 24);
}

// Smooth noise that repeats every kSize pixels: random values on a grid of `cells` x `cells`, blended.
float smoothNoise(uint32_t x, uint32_t y, uint32_t cells, uint32_t seed)
{
    const float cellSize = static_cast<float>(kSize) / static_cast<float>(cells);
    const float u = static_cast<float>(x) / cellSize;
    const float v = static_cast<float>(y) / cellSize;
    const uint32_t x0 = static_cast<uint32_t>(u) % cells;
    const uint32_t y0 = static_cast<uint32_t>(v) % cells;
    const uint32_t x1 = (x0 + 1) % cells;
    const uint32_t y1 = (y0 + 1) % cells;
    const float fx = u - std::floor(u);
    const float fy = v - std::floor(v);
    const float sx = fx * fx * (3.0f - 2.0f * fx);
    const float sy = fy * fy * (3.0f - 2.0f * fy);
    const float top = glm::mix(hashed(x0, y0, seed), hashed(x1, y0, seed), sx);
    const float bottom = glm::mix(hashed(x0, y1, seed), hashed(x1, y1, seed), sx);
    return glm::mix(top, bottom, sy);
}

// Colours are written as sRGB, 0 to 1.
using Color = glm::vec3;

Color grass(uint32_t x, uint32_t y)
{
    const float blotch = smoothNoise(x, y, 8, 1);
    const float fine = hashed(x, y, 2);
    Color color = Color(0.22f, 0.42f, 0.12f) * (0.7f + 0.6f * blotch) * (0.9f + 0.2f * fine);
    if (hashed(x, y, 3) > 0.94f)
    {
        color = Color(0.42f, 0.62f, 0.2f);
    }
    return color;
}

Color dirt(uint32_t x, uint32_t y)
{
    Color color = Color(0.42f, 0.29f, 0.17f) * (0.65f + 0.7f * smoothNoise(x, y, 8, 4)) * (0.88f + 0.24f * hashed(x, y, 5));
    if (hashed(x, y, 6) > 0.95f)
    {
        color *= 0.6f;
    }
    return color;
}

Color sand(uint32_t x, uint32_t y)
{
    return Color(0.8f, 0.71f, 0.48f) * (0.88f + 0.12f * smoothNoise(x, y, 8, 7)) * (0.93f + 0.14f * hashed(x, y, 8));
}

Color rock(uint32_t x, uint32_t y)
{
    const float big = smoothNoise(x, y, 4, 9);
    const float medium = smoothNoise(x, y, 16, 10);
    return Color(0.42f, 0.41f, 0.4f) * (0.55f + 0.5f * big + 0.35f * medium) * (0.92f + 0.16f * hashed(x, y, 11));
}

Color concrete(uint32_t x, uint32_t y)
{
    return Color(0.58f) * (0.9f + 0.1f * smoothNoise(x, y, 4, 12)) * (0.94f + 0.12f * hashed(x, y, 13));
}

Color brick(uint32_t x, uint32_t y)
{
    constexpr uint32_t kRow = 16;
    constexpr uint32_t kBrick = 32;
    const uint32_t row = y / kRow;
    const uint32_t shifted = (x + (row % 2) * (kBrick / 2)) % kSize;
    const uint32_t column = shifted / kBrick;
    if (y % kRow < 2 || shifted % kBrick < 2)
    {
        return Color(0.66f, 0.64f, 0.6f) * (0.92f + 0.12f * hashed(x, y, 14));
    }
    const float tint = 0.8f + 0.4f * hashed(row, column, 15);
    return Color(0.55f, 0.21f, 0.15f) * tint * (0.9f + 0.2f * hashed(x, y, 16));
}

Color woodPlanks(uint32_t x, uint32_t y)
{
    constexpr uint32_t kPlank = 16;
    const uint32_t row = y / kPlank;
    const uint32_t joint = static_cast<uint32_t>(hashed(row, 0, 17) * static_cast<float>(kSize));
    if (y % kPlank == 0 || x == joint)
    {
        return Color(0.13f, 0.08f, 0.04f);
    }
    const float plankTint = 0.8f + 0.4f * hashed(row, 1, 18);
    const float grain = 0.88f + 0.12f * std::sin(std::numbers::pi_v<float> * 2.0f *
                                                 (static_cast<float>(y) * 2.0f / static_cast<float>(kSize) +
                                                  smoothNoise(x, y, 4, 19) * 2.0f));
    return Color(0.55f, 0.37f, 0.2f) * plankTint * grain * (0.94f + 0.12f * hashed(x, y, 20));
}

Color roofTiles(uint32_t x, uint32_t y)
{
    constexpr uint32_t kRow = 16;
    constexpr uint32_t kTile = 16;
    const uint32_t row = y / kRow;
    const uint32_t shifted = (x + (row % 2) * (kTile / 2)) % kSize;
    if (y % kRow == 0 || shifted % kTile == 0)
    {
        return Color(0.2f, 0.09f, 0.06f);
    }
    // Each tile is lighter at its top edge, which gives the overlapping look.
    const float shade = 0.65f + 0.45f * (1.0f - static_cast<float>(y % kRow) / static_cast<float>(kRow));
    const float tint = 0.85f + 0.3f * hashed(row, shifted / kTile, 21);
    return Color(0.6f, 0.28f, 0.17f) * shade * tint * (0.94f + 0.12f * hashed(x, y, 22));
}

Color metal(uint32_t x, uint32_t y)
{
    return Color(0.6f, 0.62f, 0.66f) * (0.82f + 0.2f * hashed(0, y, 23)) * (0.95f + 0.1f * hashed(x, y, 24));
}

Color water(uint32_t x, uint32_t y)
{
    const float u = static_cast<float>(x) / static_cast<float>(kSize);
    const float v = static_cast<float>(y) / static_cast<float>(kSize);
    const float wave = 0.5f + 0.5f * std::sin(std::numbers::pi_v<float> * 2.0f * (2.0f * u + v + smoothNoise(x, y, 4, 25) * 0.6f));
    return Color(0.12f, 0.34f, 0.62f) * (0.85f + 0.3f * wave) * (0.96f + 0.08f * hashed(x, y, 26));
}

struct StarterDefinition
{
    StarterMaterial info;
    Color (*pixel)(uint32_t, uint32_t);
};

constexpr std::array kStarters{
    StarterDefinition{{builtin::kGrassMaterial, "Grass", "Short grass for ground and hills."}, grass},
    StarterDefinition{{builtin::kDirtMaterial, "Dirt", "Packed earth."}, dirt},
    StarterDefinition{{builtin::kSandMaterial, "Sand", "Pale sand for beaches and deserts."}, sand},
    StarterDefinition{{builtin::kRockMaterial, "Rock", "Grey stone for cliffs and boulders."}, rock},
    StarterDefinition{{builtin::kConcreteMaterial, "Concrete", "Plain grey concrete. New shapes start with it."},
                      concrete},
    StarterDefinition{{builtin::kBrickMaterial, "Brick", "Red bricks laid in rows."}, brick},
    StarterDefinition{{builtin::kWoodPlanksMaterial, "Wood Planks", "Wooden boards for floors and fences."},
                      woodPlanks},
    StarterDefinition{{builtin::kRoofTilesMaterial, "Roof Tiles", "Overlapping clay tiles."}, roofTiles},
    StarterDefinition{{builtin::kMetalMaterial, "Metal", "Brushed grey metal."}, metal},
    StarterDefinition{{builtin::kWaterMaterial, "Water", "Blue water with soft waves."}, water},
};

TextureData textureOf(const StarterDefinition& starter)
{
    TextureData data{.width = kSize, .height = kSize};
    data.pixels.reserve(std::size_t{kSize} * kSize * 4);
    for (uint32_t y = 0; y < kSize; ++y)
    {
        for (uint32_t x = 0; x < kSize; ++x)
        {
            const Color color = glm::clamp(starter.pixel(x, y), Color(0.0f), Color(1.0f));
            data.pixels.insert(data.pixels.end(), {static_cast<uint8_t>(std::lround(color.r * 255.0f)),
                                                   static_cast<uint8_t>(std::lround(color.g * 255.0f)),
                                                   static_cast<uint8_t>(std::lround(color.b * 255.0f)), 255});
        }
    }
    return data;
}

} // namespace

std::span<const StarterMaterial> starterMaterials()
{
    static const std::array<StarterMaterial, kStarters.size()> infos = []
    {
        std::array<StarterMaterial, kStarters.size()> result{};
        std::ranges::transform(kStarters, result.begin(), &StarterDefinition::info);
        return result;
    }();
    return infos;
}

Result<void> registerStarterMaterials(Renderer& renderer, ResourceRegistry& resources, ShaderHandle shader)
{
    for (const StarterDefinition& starter : kStarters)
    {
        const Result<TextureHandle> texture = renderer.createTexture(textureOf(starter));
        if (!texture)
        {
            return std::unexpected(texture.error());
        }
        const Result<MaterialHandle> material = renderer.createMaterial({.shader = shader, .baseColorTexture = *texture});
        if (!material)
        {
            return std::unexpected(material.error());
        }
        if (Result<void> added = resources.addMaterial(starter.info.id, *material); !added)
        {
            return added;
        }
    }
    return {};
}

} // namespace rm