// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Scene/PrefabLibrary.cpp
//  Description: Prefab registration checks and copying prefab objects into scenes.
// =====================================================================================================================

#include "Engine/Scene/PrefabLibrary.h"

#include "Engine/Scene/ComponentRegistry.h"
#include "Engine/Scene/Scene.h"

namespace rm
{

namespace
{

Guid unusedGuid(Scene& scene)
{
    Guid id = Guid::generate();
    while (scene.findByGuid(id).isValid())
    {
        id = Guid::generate();
    }
    return id;
}

GameObject copyObject(Scene& scene, const GameObject& source, GameObject parent, const Guid& prefabId,
                      const ComponentRegistry& types)
{
    GameObject copy = *createPrefabInstanceObject(scene, unusedGuid(scene), prefabId, source, types);
    if (parent.isValid())
    {
        copy.setParent(parent, false);
    }
    for (const GameObject& child : source.children())
    {
        copyObject(scene, child, copy, prefabId, types);
    }
    return copy;
}

} // namespace

Result<void> PrefabLibrary::add(const Guid& prefabId, std::unique_ptr<Scene> content)
{
    if (!prefabId.isValid())
    {
        return makeError(ErrorCode::InvalidArgument, "A prefab needs a GUID");
    }
    if (m_prefabs.contains(prefabId))
    {
        return makeError(ErrorCode::InvalidArgument, "Prefab {} is already in the library", prefabId.toString());
    }
    if (content == nullptr || content->rootObjects().size() != 1)
    {
        return makeError(ErrorCode::InvalidArgument, "Prefab {} must have exactly one root object",
                         prefabId.toString());
    }
    if (!content->registry().view<PrefabInstanceComponent>().empty())
    {
        return makeError(ErrorCode::Unsupported, "Prefab {} contains prefab instances, which is not supported",
                         prefabId.toString());
    }
    m_prefabs.emplace(prefabId, std::move(content));
    return {};
}

const Scene* PrefabLibrary::find(const Guid& prefabId) const
{
    const auto found = m_prefabs.find(prefabId);
    return found == m_prefabs.end() ? nullptr : found->second.get();
}

Result<GameObject> instantiatePrefab(const PrefabLibrary& prefabs, const Guid& prefabId, const ComponentRegistry& types,
                                     Scene& scene, GameObject parent)
{
    const Scene* content = prefabs.find(prefabId);
    if (content == nullptr)
    {
        return makeError(ErrorCode::NotFound, "Prefab {} is not loaded", prefabId.toString());
    }
    // GameObject is a mutable handle; the prefab is only read.
    const GameObject root = const_cast<Scene*>(content)->findByGuid(content->rootObjects()[0]);
    if (root.isFolder() && parent.isValid() && !parent.isFolder())
    {
        return makeError(ErrorCode::InvalidArgument, "Prefab {} is a folder and can only be placed in a folder",
                         prefabId.toString());
    }
    if (parent.isValid() && parent.scene() != &scene)
    {
        return makeError(ErrorCode::InvalidArgument, "The parent of a prefab instance must be in the same scene");
    }
    return copyObject(scene, root, parent, prefabId, types);
}

Result<GameObject> createPrefabInstanceObject(Scene& scene, const Guid& id, const Guid& prefabId,
                                              const GameObject& source, const ComponentRegistry& types)
{
    Result<GameObject> object = source.isFolder() ? scene.createFolderWithId(id, source.name())
                                                  : scene.createGameObjectWithId(id, source.name());
    if (!object)
    {
        return object;
    }
    types.copyComponents(source, *object);
    scene.registry().emplace<PrefabInstanceComponent>(object->entity(), prefabId, source.guid());
    return object;
}

} // namespace rm
