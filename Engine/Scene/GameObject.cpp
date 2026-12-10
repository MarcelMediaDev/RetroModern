// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Scene/GameObject.cpp
//  Description: Hierarchy, world matrix and destruction of a GameObject.
// =====================================================================================================================

#include "Engine/Scene/GameObject.h"

#include <glm/geometric.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/matrix.hpp>

#include <algorithm>
#include <cstddef>
namespace rm
{

bool GameObject::isActiveInHierarchy() const
{
    for (GameObject object = *this; object.isValid(); object = object.parent())
    {
        if (!object.isActive())
        {
            return false;
        }
    }
    return true;
}

GameObject GameObject::parent() const
{
    const Guid& parentId = getComponent<HierarchyComponent>().parent;
    return parentId.isValid() ? m_scene->findByGuid(parentId) : GameObject();
}

std::vector<GameObject> GameObject::children() const
{
    std::vector<GameObject> result;
    for (const Guid& child : getComponent<HierarchyComponent>().children)
    {
        result.push_back(m_scene->findByGuid(child));
    }
    return result;
}

bool GameObject::setParent(GameObject newParent, bool keepWorldTransform)
{
    RM_ASSERT(isValid(), "Using an invalid GameObject");
    if (newParent.isValid())
    {
        if (newParent.m_scene != m_scene || (isFolder() && !newParent.isFolder()))
        {
            return false;
        }
        for (GameObject ancestor = newParent; ancestor.isValid(); ancestor = ancestor.parent())
        {
            if (ancestor == *this)
            {
                return false;
            }
        }
    }
    if (newParent == parent())
    {
        return true;
    }

    const glm::mat4 world = worldMatrix();
    m_scene->detach(m_entity);
    const Guid id = guid();
    if (newParent.isValid())
    {
        newParent.getComponent<HierarchyComponent>().children.push_back(id);
        getComponent<HierarchyComponent>().parent = newParent.guid();
    }
    else
    {
        m_scene->m_roots.push_back(id);
    }

    if (keepWorldTransform)
    {
        if (TransformComponent* transform = tryGetComponent<TransformComponent>())
        {
            const glm::mat4 parentWorld = newParent.isValid() ? newParent.worldMatrix() : glm::mat4(1.0f);
            transform->setLocalMatrix(glm::inverse(parentWorld) * world);
        }
    }
    return true;
}

std::size_t GameObject::siblingIndex() const
{
    const GameObject parentObject = parent();
    const std::vector<Guid>& siblings =
        parentObject.isValid() ? parentObject.getComponent<HierarchyComponent>().children : m_scene->m_roots;
    const auto found = std::ranges::find(siblings, guid());
    RM_ASSERT(found != siblings.end(), "An object is missing from its parent's children");
    return static_cast<std::size_t>(found - siblings.begin());
}

void GameObject::setSiblingIndex(std::size_t index)
{
    GameObject parentObject = parent();
    std::vector<Guid>& siblings =
        parentObject.isValid() ? parentObject.getComponent<HierarchyComponent>().children : m_scene->m_roots;
    const Guid id = guid();
    std::erase(siblings, id);
    const std::size_t clamped = std::min(index, siblings.size());
    siblings.insert(siblings.begin() + static_cast<std::ptrdiff_t>(clamped), id);
}

glm::mat4 GameObject::worldMatrix() const
{
    glm::mat4 world(1.0f);
    for (GameObject object = *this; object.isValid(); object = object.parent())
    {
        if (const auto* transform = object.tryGetComponent<TransformComponent>())
        {
            world = transform->localMatrix() * world;
        }
    }
    return world;
}

void GameObject::destroy()
{
    RM_ASSERT(isValid(), "Using an invalid GameObject");
    m_scene->destroyObject(m_entity);
}

} // namespace rm
