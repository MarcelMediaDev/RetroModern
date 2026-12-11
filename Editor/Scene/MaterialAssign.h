// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Editor/Scene/MaterialAssign.h
//  Description: Giving the surface under the pointer a material: which surface a ray hits and the command that sets it.
// =====================================================================================================================
#pragma once

#include "Editor/Commands/Command.h"
#include "Editor/Viewport/Picking.h"
#include "Engine/Core/Guid.h"
#include "Engine/Geometry/PolyMesh.h"

#include <memory>
#include <optional>
#include <string>

namespace rm
{
class ComponentRegistry;
class ResourceRegistry;
class Scene;
} // namespace rm

namespace rm::editor
{

// What a material dropped along a ray changes: the object hit and, for a shape, the surface of it.
struct MaterialTarget
{
    Guid object;
    std::optional<geometry::SurfaceSlot> slot; // empty for an object with a Mesh Renderer
};

// The nearest object the ray hits that can take a material: a shape with Surface Materials, or an object with a Mesh
// Renderer. Empty when the ray hits nothing like that.
[[nodiscard]] std::optional<MaterialTarget> materialTarget(Scene& scene, const ResourceRegistry& resources,
                                                           const Ray& ray);

// "Top of Wall", using the names the shape's kind gives its surfaces, or the object's name.
[[nodiscard]] std::string describeTarget(Scene& scene, const MaterialTarget& target);

// The command that gives the target `material`; null when the object no longer takes one.
[[nodiscard]] std::unique_ptr<ICommand> assignMaterialCommand(Scene& scene, const ComponentRegistry& components,
                                                              const MaterialTarget& target, const Guid& material);

} // namespace rm::editor