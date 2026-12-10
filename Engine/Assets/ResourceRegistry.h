// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Assets/ResourceRegistry.h
//  Description: Maps the GUIDs that scenes refer to onto the renderer's mesh and material handles.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Guid.h"
#include "Engine/Core/Result.h"
#include "Engine/Renderer/RenderTypes.h"

#include <unordered_map>

namespace rm
{

// Scenes refer to meshes and materials by GUID; this turns them into renderer handles. Built-in resources are added
// by registerBuiltinResources(); until the asset pipeline (Phase 6) the application adds the rest.
class ResourceRegistry
{
public:
    // Fail if the GUID is nil or already registered, or the handle is invalid.
    [[nodiscard]] Result<void> addMesh(const Guid& id, MeshHandle mesh);
    [[nodiscard]] Result<void> addMaterial(const Guid& id, MaterialHandle material);

    // Invalid handles when nothing is registered under the GUID.
    [[nodiscard]] MeshHandle findMesh(const Guid& id) const;
    [[nodiscard]] MaterialHandle findMaterial(const Guid& id) const;

private:
    std::unordered_map<Guid, MeshHandle> m_meshes;
    std::unordered_map<Guid, MaterialHandle> m_materials;
};

} // namespace rm
