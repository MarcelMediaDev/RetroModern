// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Assets/BuiltinResources.h
//  Description: Fixed GUIDs of the engine's built-in meshes, materials and texture, and their creation.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Guid.h"
#include "Engine/Core/Result.h"

namespace rm
{

class Renderer;
class ResourceRegistry;

namespace builtin
{

// These GUIDs never change, so scenes saved with them keep working.
inline constexpr Guid kCubeMesh{0x726d'6275'696c'7400ULL, 1};          // 1 m cube
inline constexpr Guid kPlaneMesh{0x726d'6275'696c'7400ULL, 2};         // 10 m square on Y = 0, one vertex per metre
inline constexpr Guid kSphereMesh{0x726d'6275'696c'7400ULL, 3};        // 0.5 m radius
inline constexpr Guid kCylinderMesh{0x726d'6275'696c'7400ULL, 4};      // 0.5 m radius, 1 m tall
inline constexpr Guid kDefaultMaterial{0x726d'6275'696c'7400ULL, 101}; // white, Lit/Standard

// Stand-ins for missing resources, drawn so a broken reference is visible rather than silently skipped.
inline constexpr Guid kErrorMesh{0x726d'6275'696c'7400ULL, 5};        // 1 m cube
inline constexpr Guid kErrorMaterial{0x726d'6275'696c'7400ULL, 102};  // Lit/Standard with the missing texture
inline constexpr Guid kMissingTexture{0x726d'6275'696c'7400ULL, 201}; // 8 x 8 magenta and black checker

} // namespace builtin

// Creates the built-in meshes, materials (including the starter materials) and texture and adds them to `resources` under the GUIDs above.
[[nodiscard]] Result<void> registerBuiltinResources(Renderer& renderer, ResourceRegistry& resources);

} // namespace rm
