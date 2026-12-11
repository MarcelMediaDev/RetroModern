// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Scene/Duplicate.cpp
//  Description: Implementation of duplicating objects.
// =====================================================================================================================

#include "Editor/Scene/Duplicate.h"

#include "Engine/Geometry/GeometryLibrary.h"
#include "Engine/Geometry/TerrainLibrary.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/WorldComponents.h"
#include "Engine/Serialization/SceneSerializer.h"

#include <unordered_map>

namespace rm::editor
{

namespace
{

void collectSubtree(const GameObject& object, std::vector<Guid>& ids)
{
    ids.push_back(object.guid());
    for (const GameObject& child : object.children())
    {
        collectSubtree(child, ids);
    }
}

void replaceAll(std::string& text, const std::string& from, const std::string& to)
{
    for (std::size_t at = text.find(from); at != std::string::npos; at = text.find(from, at + to.size()))
    {
        text.replace(at, from.size(), to);
    }
}

} // namespace

DuplicatedObjects duplicateObjects(Scene& scene, std::span<const Guid> roots, const ComponentRegistry& registry,
                                   geometry::GeometryLibrary& library, geometry::TerrainLibrary& terrains)
{
    DuplicatedObjects result{.text = serializeObjects(scene, roots, registry), .roots = {}};
    std::vector<Guid> originals;
    for (const Guid& root : roots)
    {
        collectSubtree(scene.findByGuid(root), originals);
    }
    // GUIDs are written as fixed-length hex strings, so replacing the text renames every object and every reference
    // to it; parents outside the copied objects keep their GUIDs.
    std::unordered_map<Guid, Guid> copies;
    for (const Guid& original : originals)
    {
        const Guid copy = Guid::generate();
        copies.emplace(original, copy);
        replaceAll(result.text, original.toString(), copy.toString());
    }
    // The same replacement gives every copy its own mesh; copies of one mesh in the same duplicate share the new one.
    std::unordered_map<Guid, Guid> meshes;
    for (const Guid& original : originals)
    {
        const EditableMeshComponent* editable = scene.findByGuid(original).tryGetComponent<EditableMeshComponent>();
        if (editable == nullptr || meshes.contains(editable->geometry))
        {
            continue;
        }
        if (const Guid copy = library.duplicate(editable->geometry); copy.isValid())
        {
            meshes.emplace(editable->geometry, copy);
            replaceAll(result.text, editable->geometry.toString(), copy.toString());
        }
    }
    std::unordered_map<Guid, Guid> fields;
    for (const Guid& original : originals)
    {
        const TerrainComponent* terrain = scene.findByGuid(original).tryGetComponent<TerrainComponent>();
        if (terrain == nullptr || fields.contains(terrain->terrain))
        {
            continue;
        }
        if (const Guid copy = terrains.duplicate(terrain->terrain); copy.isValid())
        {
            fields.emplace(terrain->terrain, copy);
            replaceAll(result.text, terrain->terrain.toString(), copy.toString());
        }
    }
    for (const Guid& root : roots)
    {
        result.roots.push_back(copies.at(root));
    }
    return result;
}

} // namespace rm::editor
