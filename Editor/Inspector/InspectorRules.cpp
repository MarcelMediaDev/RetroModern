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

bool shapePropertyApplies(std::string_view property, geometry::ShapeKind kind, geometry::OpeningKind opening)
{
    using geometry::ShapeParameter;
    using geometry::usesParameter;
    if (property == "steps")
    {
        return usesParameter(kind, ShapeParameter::Steps);
    }
    if (property == "thickness")
    {
        return usesParameter(kind, ShapeParameter::Thickness);
    }
    if (property == "opening")
    {
        return usesParameter(kind, ShapeParameter::Opening);
    }
    if (property == "openingWidth" || property == "openingHeight")
    {
        // A wall with no opening has nothing to size; an arch always has one.
        return usesParameter(kind, ShapeParameter::OpeningSize) &&
               (kind != geometry::ShapeKind::Wall || opening != geometry::OpeningKind::None);
    }
    if (property == "openingSill")
    {
        return kind == geometry::ShapeKind::Wall && opening == geometry::OpeningKind::Window;
    }
    if (property == "angleDegrees")
    {
        return usesParameter(kind, ShapeParameter::CurveAngle);
    }
    if (property == "innerRadius")
    {
        return usesParameter(kind, ShapeParameter::InnerRadius);
    }
    if (property == "segments")
    {
        return usesParameter(kind, ShapeParameter::Segments);
    }
    if (property == "detail")
    {
        return usesParameter(kind, ShapeParameter::Detail);
    }
    if (property == "square")
    {
        return usesParameter(kind, ShapeParameter::Square);
    }
    if (property == "baseAndCap")
    {
        return usesParameter(kind, ShapeParameter::BaseAndCap);
    }
    return true;
}

} // namespace rm::editor
