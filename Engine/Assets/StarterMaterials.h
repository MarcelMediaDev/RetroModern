// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Assets/StarterMaterials.h
//  Description: The built-in starter materials for shapes: ten surfaces with textures generated in code.
// =====================================================================================================================
#pragma once

#include "Engine/Core/Guid.h"
#include "Engine/Core/Result.h"
#include "Engine/Renderer/RenderTypes.h"

#include <span>

namespace rm
{

class Renderer;
class ResourceRegistry;

namespace builtin
{

// These GUIDs never change, so scenes saved with them keep working.
inline constexpr Guid kGrassMaterial{0x726d'6275'696c'7400ULL, 110};
inline constexpr Guid kDirtMaterial{0x726d'6275'696c'7400ULL, 111};
inline constexpr Guid kSandMaterial{0x726d'6275'696c'7400ULL, 112};
inline constexpr Guid kRockMaterial{0x726d'6275'696c'7400ULL, 113};
inline constexpr Guid kConcreteMaterial{0x726d'6275'696c'7400ULL, 114};
inline constexpr Guid kBrickMaterial{0x726d'6275'696c'7400ULL, 115};
inline constexpr Guid kWoodPlanksMaterial{0x726d'6275'696c'7400ULL, 116};
inline constexpr Guid kRoofTilesMaterial{0x726d'6275'696c'7400ULL, 117};
inline constexpr Guid kMetalMaterial{0x726d'6275'696c'7400ULL, 118};
inline constexpr Guid kWaterMaterial{0x726d'6275'696c'7400ULL, 119};

} // namespace builtin

struct StarterMaterial
{
    Guid id;
    const char* name;
    const char* tooltip;
};

// The starter materials in the order they are listed.
[[nodiscard]] std::span<const StarterMaterial> starterMaterials();

// Creates their 64 x 64 textures and materials (Lit/Standard) and adds the materials to `resources`. The textures
// tile, so a shape's texture size decides how many metres one repeat covers.
[[nodiscard]] Result<void> registerStarterMaterials(Renderer& renderer, ResourceRegistry& resources,
                                                    ShaderHandle shader);

} // namespace rm