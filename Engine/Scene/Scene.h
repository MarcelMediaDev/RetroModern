// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Scene/Scene.h
//  Description: A scene: an EnTT registry of objects with GUID lookup, root order and world transform updates.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Guid.h"
#include "Engine/Core/Result.h"
#include "Engine/Scene/SceneEnvironment.h"

#include <entt/entity/registry.hpp>

#include <cstddef>
#include <span>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace rm
{

class GameObject;

class Scene
{
public:
    Scene() = default;
    ~Scene() = default;

    // GameObjects point at their scene, so a scene never moves.
    Scene(const Scene&) = delete;
    Scene& operator=(const Scene&) = delete;
    Scene(Scene&&) = delete;
    Scene& operator=(Scene&&) = delete;

    // Creates a root object with a new GUID, an identity transform and the given name.
    GameObject createGameObject(std::string_view name = "GameObject");
    // Same with a given GUID (used when loading). Fails if the GUID is nil or already used in this scene.
    [[nodiscard]] Result<GameObject> createGameObjectWithId(const Guid& id, std::string_view name);
    // Creates a root folder: no transform, no components, only children.
    GameObject createFolder(std::string_view name = "Folder");
    [[nodiscard]] Result<GameObject> createFolderWithId(const Guid& id, std::string_view name);

    // Destroys every object (all GameObjects become invalid) and resets the environment.
    void clear();

    // Returns an invalid GameObject if no object has this GUID.
    [[nodiscard]] GameObject findByGuid(const Guid& id);

    // Root objects in order.
    [[nodiscard]] std::span<const Guid> rootObjects() const { return m_roots; }
    [[nodiscard]] std::size_t objectCount() const { return m_entities.size(); }

    [[nodiscard]] SceneEnvironment& environment() { return m_environment; }
    [[nodiscard]] const SceneEnvironment& environment() const { return m_environment; }

    // Recomputes WorldTransformComponent for every object from the local transforms, parents first.
    void updateWorldTransforms();

    // For engine systems that iterate component views. Gameplay and editor code use GameObject instead.
    [[nodiscard]] entt::registry& registry() { return m_registry; }
    [[nodiscard]] const entt::registry& registry() const { return m_registry; }

private:
    friend class GameObject;

    [[nodiscard]] Guid unusedGuid() const;
    [[nodiscard]] Result<GameObject> createObject(const Guid& id, std::string_view name, bool folder);
    [[nodiscard]] entt::entity entityOf(const Guid& id) const;
    void destroyObject(entt::entity entity);
    void detach(entt::entity entity);

    entt::registry m_registry;
    std::unordered_map<Guid, entt::entity> m_entities;
    std::vector<Guid> m_roots;
    SceneEnvironment m_environment;
};

} // namespace rm
