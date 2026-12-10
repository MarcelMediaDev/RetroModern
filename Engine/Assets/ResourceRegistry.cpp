// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Assets/ResourceRegistry.cpp
//  Description: GUID to renderer handle lookup for meshes and materials.
// =====================================================================================================================

#include "Engine/Assets/ResourceRegistry.h"

#include <string_view>

namespace rm
{

namespace
{

template <typename Handle>
Result<void> addResource(std::unordered_map<Guid, Handle>& resources, const Guid& id, Handle handle,
                         std::string_view kind)
{
    if (!id.isValid())
    {
        return makeError(ErrorCode::InvalidArgument, "A {} cannot be registered under the nil GUID", kind);
    }
    if (!handle.isValid())
    {
        return makeError(ErrorCode::InvalidArgument, "Invalid {} handle for GUID {}", kind, id.toString());
    }
    if (!resources.emplace(id, handle).second)
    {
        return makeError(ErrorCode::InvalidArgument, "A {} is already registered under GUID {}", kind, id.toString());
    }
    return {};
}

template <typename Handle>
Handle findResource(const std::unordered_map<Guid, Handle>& resources, const Guid& id)
{
    const auto found = resources.find(id);
    return found == resources.end() ? Handle{} : found->second;
}

} // namespace

Result<void> ResourceRegistry::addMesh(const Guid& id, MeshHandle mesh)
{
    return addResource(m_meshes, id, mesh, "mesh");
}

Result<void> ResourceRegistry::addMaterial(const Guid& id, MaterialHandle material)
{
    return addResource(m_materials, id, material, "material");
}

MeshHandle ResourceRegistry::findMesh(const Guid& id) const
{
    return findResource(m_meshes, id);
}

MaterialHandle ResourceRegistry::findMaterial(const Guid& id) const
{
    return findResource(m_materials, id);
}

} // namespace rm
