// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Inspector/InspectorRules.h
//  Description: What the inspector shows and changes when several objects are selected, and which Light properties
//               apply to a light type. No UI, so it is unit tested.
// =====================================================================================================================

#pragma once

#include "Engine/Geometry/Shapes.h"
#include "Engine/Renderer/RenderTypes.h"
#include "Engine/Scene/TypeInfo.h"

#include <span>
#include <string_view>
#include <vector>

namespace rm
{
class ComponentRegistry;
class GameObject;
} // namespace rm

namespace rm::editor
{

// The registered components every one of `objects` has, in registration order.
[[nodiscard]] std::vector<const ComponentInfo*> sharedComponents(std::span<const GameObject> objects,
                                                                 const ComponentRegistry& registry);

// The value one object gets when the inspector changed the shown value from `shown` to `edited`. For a vector only
// the edited components are taken over, so editing X of several positions keeps each object's own Y and Z; other
// types take `edited` as a whole.
[[nodiscard]] PropertyValue editedValue(const PropertyValue& shown, const PropertyValue& edited,
                                        const PropertyValue& current, PropertyType type);

// Whether a property of the Light component (by PropertyInfo::name) does anything for lights of `type`.
[[nodiscard]] bool lightPropertyApplies(std::string_view property, LightType type);

// Whether a property of the Shape component (by PropertyInfo::name) does anything for a shape of `kind` whose wall
// opening is `opening`. The kind, size, texture size and materials always do.
[[nodiscard]] bool shapePropertyApplies(std::string_view property, geometry::ShapeKind kind, geometry::OpeningKind opening);

} // namespace rm::editor
