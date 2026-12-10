// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Scene/Duplicate.cpp
//  Description: Implementation of duplicating objects.
// =====================================================================================================================

#include "Editor/Scene/Duplicate.h"

#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/Scene.h"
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

DuplicatedObjects duplicateObjects(Scene& scene, std::span<const Guid> roots, const ComponentRegistry& registry)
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
    for (const Guid& root : roots)
    {
        result.roots.push_back(copies.at(root));
    }
    return result;
}

} // namespace rm::editor
