// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Scene/PrefabLibrary.h
//  Description: Loaded prefabs by GUID and creating prefab instances in a scene. Until the Phase 6 asset database the
//               application loads prefabs and adds them here itself.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Guid.h"
#include "Engine/Core/Result.h"
#include "Engine/Scene/GameObject.h"

#include <memory>
#include <unordered_map>

namespace rm
{

class ComponentRegistry;
class Scene;

class PrefabLibrary
{
public:
    // `content` holds the prefab's objects under exactly one root object; its environment is ignored. Fails for a
    // nil or already used GUID, for content without exactly one root and for content containing prefab instances.
    [[nodiscard]] Result<void> add(const Guid& prefabId, std::unique_ptr<Scene> content);

    // Null when no prefab has this GUID.
    [[nodiscard]] const Scene* find(const Guid& prefabId) const;

private:
    std::unordered_map<Guid, std::unique_ptr<Scene>> m_prefabs;
};

// Copies every object of the prefab into `scene` with new GUIDs, in the same hierarchy and order, as the last child
// of `parent` (an invalid GameObject makes it a root object). Each copy gets a PrefabInstanceComponent. Returns the
// copy of the prefab's root. Fails when the prefab is not in the library, or when its root is a folder and `parent`
// is not.
[[nodiscard]] Result<GameObject> instantiatePrefab(const PrefabLibrary& prefabs, const Guid& prefabId,
                                                   const ComponentRegistry& types, Scene& scene,
                                                   GameObject parent = {});

// One object of a prefab instance, as used when loading scenes: a root object with the GUID `id` that copies
// `source` (an object of the prefab's content): folder or not, and all its components, plus the
// PrefabInstanceComponent. Fails when `id` is nil or already used in `scene`.
[[nodiscard]] Result<GameObject> createPrefabInstanceObject(Scene& scene, const Guid& id, const Guid& prefabId,
                                                            const GameObject& source, const ComponentRegistry& types);

} // namespace rm
