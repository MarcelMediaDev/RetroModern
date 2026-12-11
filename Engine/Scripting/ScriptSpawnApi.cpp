// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/Scripting/ScriptSpawnApi.cpp
//  Description: Implementation of what lets scripts change which objects and components exist: rm.scene.create,
//               GameObject:clone, addComponent and removeComponent.
// =====================================================================================================================

#include "Engine/Core/Guid.h"
#include "Engine/Scene/ComponentRegistry.h"
#include "Engine/Scene/Components.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scripting/ScriptApi.h"

#include <glm/geometric.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/vec3.hpp>

#include <cmath>
#include <format>
#include <stdexcept>
#include <string>

namespace rm
{

namespace
{

// Takes `count` objects from what the scripts may make in this frame.
void spendSpawns(ScriptApiContext& context, int count)
{
    if (context.spawned + count > kMaxSpawnsPerFrame)
    {
        throw std::runtime_error(std::format("scripts can make at most {} objects in one frame (this call would make "
                                             "{} more after {} already made)",
                                             kMaxSpawnsPerFrame, count, context.spawned));
    }
    context.spawned += count;
}

int subtreeSize(const GameObject& object)
{
    int size = 1;
    for (const GameObject& child : object.children())
    {
        size += subtreeSize(child);
    }
    return size;
}

// Copies the object, its components and its children below `parent` (a root object when `parent` is invalid).
GameObject copyTree(Scene& scene, const ComponentRegistry& registry, const GameObject& source, const GameObject& parent)
{
    GameObject copy = source.isFolder() ? scene.createFolder(source.name()) : scene.createGameObject(source.name());
    registry.copyComponents(source, copy);
    if (parent.isValid() && !copy.setParent(parent, false))
    {
        throw std::runtime_error(std::format("'{}' could not be placed below '{}'", copy.name(), parent.name()));
    }
    for (const GameObject& child : source.children())
    {
        copyTree(scene, registry, child, copy);
    }
    return copy;
}

bool finite(const glm::vec3& value)
{
    return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
}

const ComponentInfo& componentNamed(const ScriptApiContext& context, const std::string& name)
{
    const ComponentInfo* component = context.registry->findComponent(name);
    if (component == nullptr)
    {
        throw std::runtime_error(std::format("there is no component named '{}'", name));
    }
    return *component;
}

// The component, checked to be one that scripts may add or remove by hand.
const ComponentInfo& changeableComponent(const ScriptApiContext& context, const GameObject& object,
                                         const std::string& name)
{
    const ComponentInfo& component = componentNamed(context, name);
    if (component.sceneManaged || &component == context.registry->findComponent<TransformComponent>())
    {
        throw std::runtime_error(std::format("the {} component belongs to every object and cannot be added or removed",
                                             component.type.name));
    }
    if (object.isFolder())
    {
        throw std::runtime_error(std::format("'{}' is a folder and has no components", object.name()));
    }
    return component;
}

} // namespace

void bindSpawning(sol::usertype<ScriptObject>& gameObject, sol::table& scene, ScriptApiContext& context)
{
    scene["create"] = [&context](const std::string& name)
    {
        spendSpawns(context, 1);
        return makeScriptObject(context, context.scene->createGameObject(name).guid());
    };
    gameObject["clone"] = [&context](const ScriptObject& source, const sol::optional<glm::vec3>& position,
                                     const sol::optional<glm::quat>& rotation)
    {
        const GameObject original = resolveScriptObject(source);
        if ((position || rotation) && original.isFolder())
        {
            throw std::runtime_error(std::format("'{}' is a folder and has no position", original.name()));
        }
        if ((position && !finite(*position)) || (rotation && glm::length(*rotation) < 1e-6f))
        {
            throw std::runtime_error("a clone needs a position of numbers and a rotation that is not all zeros");
        }
        spendSpawns(context, subtreeSize(original));
        GameObject copy = copyTree(*context.scene, *context.registry, original, GameObject{});
        copy.setActive(true);
        if (position)
        {
            copy.getTransform().position = *position;
        }
        if (rotation)
        {
            copy.getTransform().rotation = glm::normalize(*rotation);
        }
        return makeScriptObject(context, copy.guid());
    };
    gameObject["addComponent"] = [&context](const ScriptObject& object, const std::string& name)
    {
        GameObject found = resolveScriptObject(object);
        const ComponentInfo& component = changeableComponent(context, found, name);
        if (component.has(found))
        {
            throw std::runtime_error(std::format("'{}' already has a {} component", found.name(), component.type.name));
        }
        component.add(found);
    };
    gameObject["removeComponent"] = [&context](const ScriptObject& object, const std::string& name)
    {
        GameObject found = resolveScriptObject(object);
        const ComponentInfo& component = changeableComponent(context, found, name);
        if (!component.has(found))
        {
            throw std::runtime_error(std::format("'{}' has no {} component", found.name(), component.type.name));
        }
        component.remove(found);
    };
}

} // namespace rm
