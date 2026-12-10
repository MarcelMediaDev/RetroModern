// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Scene/Components.h
//  Description: Components every scene object has: identity, metadata, local transform and hierarchy, plus the
//               runtime-only world transform.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Guid.h"

#include <glm/gtc/quaternion.hpp>
#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>

#include <string>
#include <vector>

namespace rm
{

// Persistent identity. Assigned when the object is created and never changed.
struct IdComponent
{
    Guid id;
};

struct MetadataComponent
{
    std::string name;
    // Inactive objects (and everything below them) are skipped by scene systems such as rendering.
    bool active = true;
};

// Position, rotation and scale relative to the parent (or the world for root objects).
struct TransformComponent
{
    glm::vec3 position{0.0f};
    glm::quat rotation{1.0f, 0.0f, 0.0f, 0.0f};
    glm::vec3 scale{1.0f};

    [[nodiscard]] glm::mat4 localMatrix() const;
    // Sets the values so localMatrix() gives `matrix` (which must have no shear). Scale axes that are negative now stay
    // negative when the matrix allows it; otherwise a mirrored matrix gives a negative scale.x.
    void setLocalMatrix(const glm::mat4& matrix);
};

// Managed by Scene and GameObject; change it through GameObject::setParent(), not directly.
struct HierarchyComponent
{
    Guid parent; // nil for root objects
    std::vector<Guid> children;
};

// Marks a folder: an object that only groups other objects. Folders have no transform and no other components, and
// sit at the root or inside other folders. Created with Scene::createFolder(); cannot be added or removed.
struct FolderComponent
{
};

// Marks an object created from a prefab (instantiatePrefab()): the prefab's GUID and the GUID of the object in the
// prefab that this one copies. Scene files store only the properties that differ from that object. Scene-managed.
struct PrefabInstanceComponent
{
    Guid prefab;
    Guid source;
};

// Runtime only, never serialized: the world matrix as of the last Scene::updateWorldTransforms().
struct WorldTransformComponent
{
    glm::mat4 matrix{1.0f};
};

// Components found in a scene file that no registered component matches (for example from a newer engine version
// or a removed plugin), kept as JSON text so saving the scene writes them back unchanged.
struct UnknownComponentsComponent
{
    struct Entry
    {
        std::string name;
        std::string json;
    };
    std::vector<Entry> components;
};

} // namespace rm
