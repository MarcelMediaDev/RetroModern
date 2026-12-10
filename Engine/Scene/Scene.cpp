// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Scene/Scene.cpp
//  Description: Object and folder creation and destruction, GUID lookup and the world transform update.
// =====================================================================================================================

#include "Engine/Scene/Scene.h"

#include "Engine/Scene/GameObject.h"

#include <algorithm>
#include <string>

namespace rm
{

GameObject Scene::createGameObject(std::string_view name)
{
    return *createObject(unusedGuid(), name, false);
}

Result<GameObject> Scene::createGameObjectWithId(const Guid& id, std::string_view name)
{
    return createObject(id, name, false);
}

GameObject Scene::createFolder(std::string_view name)
{
    return *createObject(unusedGuid(), name, true);
}

Result<GameObject> Scene::createFolderWithId(const Guid& id, std::string_view name)
{
    return createObject(id, name, true);
}

Guid Scene::unusedGuid() const
{
    Guid id = Guid::generate();
    while (m_entities.contains(id))
    {
        id = Guid::generate();
    }
    return id;
}

Result<GameObject> Scene::createObject(const Guid& id, std::string_view name, bool folder)
{
    if (!id.isValid())
    {
        return makeError(ErrorCode::InvalidArgument, "Object '{}' has a nil GUID", name);
    }
    if (m_entities.contains(id))
    {
        return makeError(ErrorCode::InvalidArgument, "GUID {} of object '{}' is already used in this scene",
                         id.toString(), name);
    }
    const entt::entity entity = m_registry.create();
    m_registry.emplace<IdComponent>(entity, id);
    m_registry.emplace<MetadataComponent>(entity, std::string(name), true);
    m_registry.emplace<HierarchyComponent>(entity);
    if (folder)
    {
        m_registry.emplace<FolderComponent>(entity);
    }
    else
    {
        m_registry.emplace<TransformComponent>(entity);
    }
    m_registry.emplace<WorldTransformComponent>(entity);
    m_entities.emplace(id, entity);
    m_roots.push_back(id);
    return GameObject(this, entity);
}

void Scene::clear()
{
    while (!m_roots.empty())
    {
        destroyObject(entityOf(m_roots.back()));
    }
    m_environment = SceneEnvironment{};
}

GameObject Scene::findByGuid(const Guid& id)
{
    const entt::entity entity = entityOf(id);
    return entity == entt::null ? GameObject() : GameObject(this, entity);
}

void Scene::updateWorldTransforms()
{
    struct Pending
    {
        entt::entity entity;
        glm::mat4 parentWorld;
    };
    std::vector<Pending> pending;
    for (const Guid& root : m_roots)
    {
        pending.push_back({entityOf(root), glm::mat4(1.0f)});
    }
    while (!pending.empty())
    {
        const Pending current = pending.back();
        pending.pop_back();
        glm::mat4 world = current.parentWorld;
        if (const auto* transform = m_registry.try_get<TransformComponent>(current.entity))
        {
            world *= transform->localMatrix();
        }
        m_registry.emplace_or_replace<WorldTransformComponent>(current.entity, world);
        for (const Guid& child : m_registry.get<HierarchyComponent>(current.entity).children)
        {
            pending.push_back({entityOf(child), world});
        }
    }
}

entt::entity Scene::entityOf(const Guid& id) const
{
    const auto found = m_entities.find(id);
    return found == m_entities.end() ? entt::null : found->second;
}

void Scene::destroyObject(entt::entity entity)
{
    const std::vector<Guid> children = m_registry.get<HierarchyComponent>(entity).children;
    for (const Guid& child : children)
    {
        destroyObject(entityOf(child));
    }
    detach(entity);
    m_entities.erase(m_registry.get<IdComponent>(entity).id);
    m_registry.destroy(entity);
}

void Scene::detach(entt::entity entity)
{
    auto& hierarchy = m_registry.get<HierarchyComponent>(entity);
    const Guid id = m_registry.get<IdComponent>(entity).id;
    std::vector<Guid>& siblings =
        hierarchy.parent.isValid() ? m_registry.get<HierarchyComponent>(entityOf(hierarchy.parent)).children : m_roots;
    std::erase(siblings, id);
    hierarchy.parent = Guid();
}

} // namespace rm
