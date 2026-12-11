// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Assets/BuiltinResources.cpp
//  Description: Creates the built-in primitive meshes, the default material and the stand-ins for missing resources.
// =====================================================================================================================

#include "Engine/Assets/BuiltinResources.h"

#include "Engine/Assets/ResourceRegistry.h"
#include "Engine/Assets/StarterMaterials.h"
#include "Engine/Renderer/Primitives.h"
#include "Engine/Renderer/Renderer.h"

#include <array>

namespace rm
{

namespace
{

constexpr float kPlaneSize = 10.0f; // metres
constexpr uint32_t kPlaneSubdivisions = 10;

struct BuiltinMesh
{
    Guid id;
    MeshData (*create)();
};

constexpr std::array kBuiltinMeshes{
    BuiltinMesh{builtin::kCubeMesh, [] { return primitives::cube(); }},
    BuiltinMesh{builtin::kPlaneMesh, [] { return primitives::plane(kPlaneSize, kPlaneSubdivisions); }},
    BuiltinMesh{builtin::kSphereMesh, [] { return primitives::sphere(); }},
    BuiltinMesh{builtin::kCylinderMesh, [] { return primitives::cylinder(); }},
    BuiltinMesh{builtin::kErrorMesh, [] { return primitives::cube(); }},
};

TextureData missingTextureData()
{
    constexpr uint32_t kSize = 8;
    TextureData data{.width = kSize, .height = kSize};
    data.pixels.reserve(std::size_t{kSize} * kSize * 4);
    for (uint32_t y = 0; y < kSize; ++y)
    {
        for (uint32_t x = 0; x < kSize; ++x)
        {
            const uint8_t level = (x + y) % 2 == 0 ? 255 : 0;
            data.pixels.insert(data.pixels.end(), {level, 0, level, 255});
        }
    }
    return data;
}

} // namespace

Result<void> registerBuiltinResources(Renderer& renderer, ResourceRegistry& resources)
{
    for (const BuiltinMesh& builtinMesh : kBuiltinMeshes)
    {
        const MeshData data = builtinMesh.create();
        const Result<MeshHandle> mesh = renderer.createMesh(data);
        if (!mesh)
        {
            return std::unexpected(mesh.error());
        }
        if (Result<void> added = resources.addMesh(builtinMesh.id, *mesh, data); !added)
        {
            return added;
        }
    }

    const Result<ShaderHandle> shader = renderer.loadShader("Lit/Standard");
    if (!shader)
    {
        return std::unexpected(shader.error());
    }
    const Result<MaterialHandle> material = renderer.createMaterial({.shader = *shader});
    if (!material)
    {
        return std::unexpected(material.error());
    }
    if (Result<void> added = resources.addMaterial(builtin::kDefaultMaterial, *material); !added)
    {
        return added;
    }

    if (Result<void> starters = registerStarterMaterials(renderer, resources, *shader); !starters)
    {
        return starters;
    }

    const Result<TextureHandle> missingTexture = renderer.createTexture(missingTextureData());
    if (!missingTexture)
    {
        return std::unexpected(missingTexture.error());
    }
    if (Result<void> added = resources.addTexture(builtin::kMissingTexture, *missingTexture); !added)
    {
        return added;
    }
    const Result<MaterialHandle> errorMaterial =
        renderer.createMaterial({.shader = *shader, .baseColorTexture = *missingTexture});
    if (!errorMaterial)
    {
        return std::unexpected(errorMaterial.error());
    }
    return resources.addMaterial(builtin::kErrorMaterial, *errorMaterial);
}

} // namespace rm
