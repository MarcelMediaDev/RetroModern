// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Geometry/GeometryLibrary.cpp
//  Description: GeometryLibrary implementation.
// =====================================================================================================================

#include "Engine/Geometry/GeometryLibrary.h"

#include "Engine/Core/Assert.h"

#include <algorithm>
#include <utility>

namespace rm::geometry
{

void GeometryLibrary::set(const Guid& id, PolyMesh mesh)
{
    RM_ASSERT(id.isValid(), "Storing a mesh under the nil GUID");
    m_meshes.insert_or_assign(id, Entry{.mesh = std::move(mesh), .revision = m_nextRevision++});
    m_changed.insert(id);
}

void GeometryLibrary::setLoaded(const Guid& id, PolyMesh mesh)
{
    RM_ASSERT(id.isValid(), "Storing a mesh under the nil GUID");
    m_meshes.insert_or_assign(id, Entry{.mesh = std::move(mesh), .revision = m_nextRevision++});
    m_changed.erase(id);
}

Guid GeometryLibrary::duplicate(const Guid& id)
{
    const PolyMesh* source = find(id);
    if (source == nullptr)
    {
        return {};
    }
    const Guid copy = Guid::generate();
    set(copy, *source);
    return copy;
}

void GeometryLibrary::remove(const Guid& id)
{
    m_meshes.erase(id);
    m_changed.erase(id);
}

void GeometryLibrary::clear()
{
    m_meshes.clear();
    m_changed.clear();
}

const PolyMesh* GeometryLibrary::find(const Guid& id) const
{
    const auto found = m_meshes.find(id);
    return found != m_meshes.end() ? &found->second.mesh : nullptr;
}

uint64_t GeometryLibrary::revision(const Guid& id) const
{
    const auto found = m_meshes.find(id);
    return found != m_meshes.end() ? found->second.revision : 0;
}

PolyMesh* GeometryLibrary::mutate(const Guid& id)
{
    const auto found = m_meshes.find(id);
    if (found == m_meshes.end())
    {
        return nullptr;
    }
    found->second.revision = m_nextRevision++;
    m_changed.insert(id);
    return &found->second.mesh;
}

std::vector<Guid> GeometryLibrary::changed() const
{
    std::vector<Guid> ids(m_changed.begin(), m_changed.end());
    std::ranges::sort(ids, [](const Guid& a, const Guid& b) { return a.toString() < b.toString(); });
    return ids;
}

} // namespace rm::geometry
