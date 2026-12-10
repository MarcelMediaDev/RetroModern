// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Scene/ObjectFactory.h
//  Description: The objects the editor's Create menu makes: empty objects, folders, the built-in primitives, lights
//               and cameras, with their menu labels and tooltips.
// =====================================================================================================================

#pragma once

#include "Engine/Scene/GameObject.h"

#include <glm/vec3.hpp>

#include <cstdint>
#include <span>

namespace rm
{
class Scene;
}

namespace rm::editor
{

enum class ObjectKind : uint8_t
{
    Empty,
    Folder,
    Cube,
    Sphere,
    Cylinder,
    Plane,
    PointLight,
    SpotLight,
    DirectionalLight,
    Camera,
};

struct ObjectKindInfo
{
    ObjectKind kind;
    const char* label;   // menu label and the new object's name
    const char* tooltip; // plain-language explanation for the menu
    bool startsGroup;    // a separator goes before it in menus
};

// Every kind, in menu order.
[[nodiscard]] std::span<const ObjectKindInfo> objectKinds();

// Creates a root object of `kind` named after its label, at `position` (folders have no position). Primitives use
// the built-in mesh and default material; lights and cameras use their component defaults, spot and directional
// lights pointing down.
GameObject createObject(Scene& scene, ObjectKind kind, const glm::vec3& position);

} // namespace rm::editor
