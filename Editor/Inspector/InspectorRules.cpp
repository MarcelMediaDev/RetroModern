// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Inspector/InspectorRules.cpp
//  Description: Implementation of the inspector rules.
// =====================================================================================================================

#include "Editor/Inspector/InspectorRules.h"

#include "Engine/Scene/ComponentRegistry.h"
#include "Engine/Scene/GameObject.h"

#include <algorithm>

namespace rm::editor
{

std::vector<const ComponentInfo*> sharedComponents(std::span<const GameObject> objects,
                                                   const ComponentRegistry& registry)
{
    std::vector<const ComponentInfo*> shared;
    if (objects.empty())
    {
        return shared;
    }
    for (const ComponentInfo* component : registry.components())
    {
        if (std::ranges::all_of(objects, [component](const GameObject& object) { return component->has(object); }))
        {
            shared.push_back(component);
        }
    }
    return shared;
}

PropertyValue editedValue(const PropertyValue& shown, const PropertyValue& edited, const PropertyValue& current,
                          PropertyType type)
{
    if (type != PropertyType::Vec3)
    {
        return edited;
    }
    const glm::vec3& from = std::get<glm::vec3>(shown);
    const glm::vec3& to = std::get<glm::vec3>(edited);
    glm::vec3 result = std::get<glm::vec3>(current);
    for (glm::length_t axis = 0; axis < 3; ++axis)
    {
        if (from[axis] != to[axis])
        {
            result[axis] = to[axis];
        }
    }
    return result;
}

bool lightPropertyApplies(std::string_view property, LightType type)
{
    if (property == "range")
    {
        return type != LightType::Directional;
    }
    if (property == "innerConeAngle" || property == "outerConeAngle" || property == "castsShadows")
    {
        return type == LightType::Spot;
    }
    return true;
}

} // namespace rm::editor
