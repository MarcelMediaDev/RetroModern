// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Scene/ModelObjects.h
//  Description: Turning an imported model into plain scene objects (as when it is dropped into the Scene View), and
//               where a dropped asset lands.
// =====================================================================================================================

#pragma once

#include "Engine/Scene/GameObject.h"

#include <glm/vec3.hpp>

#include <string_view>

namespace rm
{
class ResourceRegistry;
class Scene;
struct ModelDescription;
} // namespace rm

namespace rm::editor
{

struct Ray;

// Creates a root object named `name` at `position` with an object per node of `model` below it, keeping the model's
// hierarchy, names and transforms. Nodes with a mesh get a Mesh Renderer (the default material when the node has
// none). The objects do not refer back to the model; returns the root.
GameObject createModelObjects(Scene& scene, const ModelDescription& model, std::string_view name,
                              const glm::vec3& position);

// Where an asset dropped along `ray` goes: the nearest surface it hits, otherwise the ground (Y = 0) when the ray
// points down at it from above, otherwise `fallback`.
[[nodiscard]] glm::vec3 dropPoint(Scene& scene, const ResourceRegistry& resources, const Ray& ray,
                                  const glm::vec3& fallback);

} // namespace rm::editor
