// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Assets/BuiltinResources.cpp
//  Description: Creates the built-in primitive meshes and the default material.
// =====================================================================================================================

#include "Engine/Assets/BuiltinResources.h"

#include "Engine/Assets/ResourceRegistry.h"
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
};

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
    return resources.addMaterial(builtin::kDefaultMaterial, *material);
}

} // namespace rm
