// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Scene/GameObject.h
//  Description: Non-owning handle to one scene object, with a beginner-friendly component and hierarchy API.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Assert.h"
#include "Engine/Scene/Components.h"
#include "Engine/Scene/Scene.h"

#include <entt/entity/registry.hpp>
#include <glm/mat4x4.hpp>

#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace rm
{

// Components managed by the scene itself: every object has them and they cannot be added or removed by hand.
template <typename T>
concept SceneManagedComponent =
    std::is_same_v<T, IdComponent> || std::is_same_v<T, MetadataComponent> || std::is_same_v<T, HierarchyComponent> ||
    std::is_same_v<T, FolderComponent> || std::is_same_v<T, PrefabInstanceComponent>;

// A copyable handle (scene + entity) that owns nothing. It becomes invalid when the object is destroyed; store
// GUIDs, not GameObjects, across frames.
class GameObject
{
public:
    GameObject() = default;
    GameObject(Scene* scene, entt::entity entity)
        : m_scene(scene)
        , m_entity(entity)
    {
    }

    [[nodiscard]] bool isValid() const { return m_scene != nullptr && m_scene->m_registry.valid(m_entity); }
    [[nodiscard]] Scene* scene() const { return m_scene; }
    [[nodiscard]] entt::entity entity() const { return m_entity; }

    [[nodiscard]] const Guid& guid() const { return getComponent<IdComponent>().id; }
    [[nodiscard]] const std::string& name() const { return getComponent<MetadataComponent>().name; }
    void setName(std::string_view name) { getComponent<MetadataComponent>().name = name; }
    // The object's own flag.
    [[nodiscard]] bool isActive() const { return getComponent<MetadataComponent>().active; }
    void setActive(bool active) { getComponent<MetadataComponent>().active = active; }
    // True when this object and all its parents are active.
    [[nodiscard]] bool isActiveInHierarchy() const;
    // Folders (Scene::createFolder()) have no transform and no components of their own.
    [[nodiscard]] bool isFolder() const { return hasComponent<FolderComponent>(); }

    template <typename T, typename... Args>
        requires(!SceneManagedComponent<T>)
    T& addComponent(Args&&... args)
    {
        RM_ASSERT(!isFolder(), "Folders cannot have components");
        RM_ASSERT(!hasComponent<T>(), "The object already has this component");
        return registry().template emplace_or_replace<T>(m_entity, std::forward<Args>(args)...);
    }

    template <typename T>
    [[nodiscard]] T& getComponent()
    {
        RM_ASSERT(hasComponent<T>(), "The object does not have this component");
        return registry().template get<T>(m_entity);
    }

    template <typename T>
    [[nodiscard]] const T& getComponent() const
    {
        RM_ASSERT(hasComponent<T>(), "The object does not have this component");
        return registry().template get<T>(m_entity);
    }

    template <typename T>
    [[nodiscard]] T* tryGetComponent()
    {
        return registry().template try_get<T>(m_entity);
    }

    template <typename T>
    [[nodiscard]] const T* tryGetComponent() const
    {
        return registry().template try_get<T>(m_entity);
    }

    template <typename T>
    [[nodiscard]] bool hasComponent() const
    {
        return registry().template all_of<T>(m_entity);
    }

    template <typename T>
        requires(!SceneManagedComponent<T>)
    void removeComponent()
    {
        registry().template remove<T>(m_entity);
    }

    [[nodiscard]] TransformComponent& getTransform() { return getComponent<TransformComponent>(); }
    [[nodiscard]] const TransformComponent& getTransform() const { return getComponent<TransformComponent>(); }

    // Invalid for root objects.
    [[nodiscard]] GameObject parent() const;
    [[nodiscard]] std::vector<GameObject> children() const;

    // Moves the object under `newParent` (an invalid GameObject makes it a root), as its last child. With
    // keepWorldTransform the local transform is recalculated so the object stays where it is in the world (shear
    // from non-uniformly scaled parents cannot be kept). Returns false, changing nothing, if the new parent is in
    // another scene, is the object itself or one of its descendants, or when this is a folder and the new parent is
    // not.
    bool setParent(GameObject newParent, bool keepWorldTransform = true);

    // Position among the parent's children, or among the scene's root objects for a root.
    [[nodiscard]] std::size_t siblingIndex() const;
    // Moves the object to `index` among its siblings (past the end: the last position).
    void setSiblingIndex(std::size_t index);

    // Calculated from the local transforms now, unlike WorldTransformComponent.
    [[nodiscard]] glm::mat4 worldMatrix() const;

    // Destroys the object and all its children. Every GameObject referring to them becomes invalid.
    void destroy();

    bool operator==(const GameObject&) const = default;

private:
    [[nodiscard]] entt::registry& registry() const
    {
        RM_ASSERT(isValid(), "Using an invalid GameObject");
        return m_scene->m_registry;
    }

    Scene* m_scene = nullptr;
    entt::entity m_entity = entt::null;
};

} // namespace rm
