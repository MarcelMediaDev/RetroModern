// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Commands/SceneCommands.cpp
//  Description: Implementation of the scene edit commands.
// =====================================================================================================================

#include "Editor/Commands/SceneCommands.h"

#include "Engine/Core/Assert.h"
#include "Engine/Core/Log.h"
#include "Engine/Scene/ComponentRegistry.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Serialization/SceneSerializer.h"

#include <algorithm>
#include <format>
#include <span>

namespace rm::editor
{

SetPropertiesCommand::SetPropertiesCommand(Scene& scene, const ComponentRegistry& registry, Guid object,
                                           std::string component, std::vector<PropertyChange> changes)
    : m_scene(scene)
    , m_registry(registry)
    , m_object(object)
    , m_component(std::move(component))
    , m_changes(std::move(changes))
{
}

std::string SetPropertiesCommand::name() const
{
    const ComponentInfo* info = m_registry.findComponent(m_component);
    if (info == nullptr)
    {
        return "Change " + m_component;
    }
    if (m_changes.size() == 1)
    {
        if (const PropertyInfo* property = info->type.findProperty(m_changes[0].property))
        {
            return "Change " + property->displayName;
        }
    }
    return "Change " + info->type.displayName;
}

void SetPropertiesCommand::execute()
{
    apply(true);
}

void SetPropertiesCommand::undo()
{
    apply(false);
}

bool SetPropertiesCommand::canMergeWith(const ICommand& next) const
{
    const auto* other = dynamic_cast<const SetPropertiesCommand*>(&next);
    if (other == nullptr || other->m_object != m_object || other->m_component != m_component ||
        other->m_changes.size() != m_changes.size())
    {
        return false;
    }
    for (std::size_t i = 0; i < m_changes.size(); ++i)
    {
        if (other->m_changes[i].property != m_changes[i].property)
        {
            return false;
        }
    }
    return true;
}

bool SetPropertiesCommand::mergeWith(const ICommand& next)
{
    if (!canMergeWith(next))
    {
        return false;
    }
    const auto& other = static_cast<const SetPropertiesCommand&>(next);
    for (std::size_t i = 0; i < m_changes.size(); ++i)
    {
        m_changes[i].after = other.m_changes[i].after;
    }
    return true;
}

void SetPropertiesCommand::apply(bool after) const
{
    GameObject object = m_scene.findByGuid(m_object);
    const ComponentInfo* info = m_registry.findComponent(m_component);
    if (!object.isValid() || info == nullptr || !info->has(object))
    {
        RM_LOG_WARN("Editor", "Cannot change {} of object {}: it is gone", m_component, m_object.toString());
        return;
    }
    void* data = info->get(object);
    for (const PropertyChange& change : m_changes)
    {
        const PropertyInfo* property = info->type.findProperty(change.property);
        RM_ASSERT(property != nullptr, "Unknown property in a property command");
        property->set(data, after ? change.after : change.before);
    }
}

CreateObjectsCommand::CreateObjectsCommand(Scene& scene, const ComponentRegistry& registry, std::string objectsText,
                                           std::string name, Guid parent)
    : m_scene(scene)
    , m_registry(registry)
    , m_text(std::move(objectsText))
    , m_name(std::move(name))
    , m_parent(parent)
{
}

void CreateObjectsCommand::execute()
{
    Result<std::vector<Guid>> roots = deserializeObjects(m_text, m_name, m_registry, m_scene);
    if (!roots)
    {
        RM_LOG_ERROR("Editor", "{} failed: {}", m_name, roots.error().message);
        m_roots.clear();
        return;
    }
    m_roots = std::move(*roots);
    if (const GameObject parent = m_scene.findByGuid(m_parent); parent.isValid())
    {
        for (const Guid& id : m_roots)
        {
            m_scene.findByGuid(id).setParent(parent, false);
        }
    }
}

void CreateObjectsCommand::undo()
{
    for (const Guid& id : m_roots)
    {
        if (GameObject object = m_scene.findByGuid(id); object.isValid())
        {
            object.destroy();
        }
    }
}

SetSiblingIndexCommand::SetSiblingIndexCommand(Scene& scene, Guid object, std::size_t before, std::size_t after,
                                               std::string name)
    : m_scene(scene)
    , m_object(object)
    , m_before(before)
    , m_after(after)
    , m_name(std::move(name))
{
}

void SetSiblingIndexCommand::execute()
{
    if (GameObject object = m_scene.findByGuid(m_object); object.isValid())
    {
        object.setSiblingIndex(m_after);
    }
}

void SetSiblingIndexCommand::undo()
{
    if (GameObject object = m_scene.findByGuid(m_object); object.isValid())
    {
        object.setSiblingIndex(m_before);
    }
}

DeleteObjectsCommand::DeleteObjectsCommand(Scene& scene, const ComponentRegistry& registry, std::vector<Guid> objects)
    : m_scene(scene)
    , m_registry(registry)
{
    RM_ASSERT(!objects.empty(), "Deleting no objects");
    for (const Guid& id : objects)
    {
        const GameObject found = m_scene.findByGuid(id);
        RM_ASSERT(found.isValid(), "Deleting an object that does not exist");
        m_objects.push_back({.id = id, .siblingIndex = found.siblingIndex()});
    }
    m_name = objects.size() == 1 ? "Delete " + m_scene.findByGuid(objects[0]).name()
                                 : std::format("Delete {} Objects", objects.size());
    m_text = serializeObjects(m_scene, objects, m_registry);
    // Restored in ascending order, each one finds the siblings before it already back in place.
    std::ranges::sort(m_objects, {}, &Deleted::siblingIndex);
}

void DeleteObjectsCommand::execute()
{
    for (const Deleted& deleted : m_objects)
    {
        if (GameObject object = m_scene.findByGuid(deleted.id); object.isValid())
        {
            object.destroy();
        }
    }
}

void DeleteObjectsCommand::undo()
{
    Result<std::vector<Guid>> roots = deserializeObjects(m_text, m_name, m_registry, m_scene);
    if (!roots)
    {
        RM_LOG_ERROR("Editor", "Undo of {} failed: {}", m_name, roots.error().message);
        return;
    }
    for (const Deleted& deleted : m_objects)
    {
        m_scene.findByGuid(deleted.id).setSiblingIndex(deleted.siblingIndex);
    }
}

SetEnvironmentCommand::SetEnvironmentCommand(Scene& scene, SceneEnvironment before, SceneEnvironment after,
                                             std::string name)
    : m_scene(scene)
    , m_before(std::move(before))
    , m_after(std::move(after))
    , m_name(std::move(name))
{
}

void SetEnvironmentCommand::execute()
{
    m_scene.environment() = m_after;
}

void SetEnvironmentCommand::undo()
{
    m_scene.environment() = m_before;
}

bool SetEnvironmentCommand::canMergeWith(const ICommand& next) const
{
    const auto* other = dynamic_cast<const SetEnvironmentCommand*>(&next);
    return other != nullptr && &other->m_scene == &m_scene && other->m_name == m_name;
}

bool SetEnvironmentCommand::mergeWith(const ICommand& next)
{
    if (!canMergeWith(next))
    {
        return false;
    }
    m_after = static_cast<const SetEnvironmentCommand&>(next).m_after;
    return true;
}

ComponentCommand::ComponentCommand(Scene& scene, const ComponentRegistry& registry, Guid object, std::string component,
                                   Action action)
    : m_scene(scene)
    , m_registry(registry)
    , m_object(object)
    , m_component(std::move(component))
    , m_action(action)
{
    GameObject found = m_scene.findByGuid(m_object);
    const ComponentInfo* info = m_registry.findComponent(m_component);
    RM_ASSERT(found.isValid() && info != nullptr && !info->sceneManaged, "Invalid component command");
    if (m_action == Action::Remove && info->has(found))
    {
        const void* data = info->getConst(found);
        for (const PropertyInfo& property : info->type.properties)
        {
            m_values.emplace_back(property.name, property.get(data));
        }
    }
}

std::string ComponentCommand::name() const
{
    const ComponentInfo* info = m_registry.findComponent(m_component);
    const std::string& displayName = info != nullptr ? info->type.displayName : m_component;
    switch (m_action)
    {
    case Action::Add:
        return "Add " + displayName;
    case Action::Remove:
        return "Remove " + displayName;
    }
    return displayName;
}

void ComponentCommand::execute()
{
    switch (m_action)
    {
    case Action::Add:
        add();
        return;
    case Action::Remove:
        remove();
        return;
    }
}

void ComponentCommand::undo()
{
    switch (m_action)
    {
    case Action::Add:
        remove();
        return;
    case Action::Remove:
        add();
        return;
    }
}

void ComponentCommand::add() const
{
    GameObject object = m_scene.findByGuid(m_object);
    const ComponentInfo* info = m_registry.findComponent(m_component);
    if (!object.isValid() || info == nullptr || info->has(object))
    {
        return;
    }
    info->add(object);
    void* data = info->get(object);
    for (const auto& [propertyName, value] : m_values)
    {
        if (const PropertyInfo* property = info->type.findProperty(propertyName))
        {
            property->set(data, value);
        }
    }
}

void ComponentCommand::remove() const
{
    GameObject object = m_scene.findByGuid(m_object);
    const ComponentInfo* info = m_registry.findComponent(m_component);
    if (object.isValid() && info != nullptr && info->has(object))
    {
        info->remove(object);
    }
}

} // namespace rm::editor
