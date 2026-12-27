// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Scene/SceneRenderer.h
//  Description: Turns one or several scenes into the renderer's per-frame view: draws, lights, camera, sky and fog.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Guid.h"
#include "Engine/Renderer/RenderTypes.h"

#include <optional>
#include <span>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace rm
{

class ResourceRegistry;
class Scene;
class WorldScreens;
struct CameraComponent;
struct MeshRendererComponent;

struct DrawnResources
{
    Guid meshId; // the GUID drawn, which is the error mesh when the component's mesh is missing
    MeshHandle mesh;
    MaterialHandle material;
    bool substituted = false; // a missing mesh or material was replaced by the error stand-in
};

// What a mesh renderer draws with. A nil material draws the default material. An unregistered mesh draws the error
// mesh with the error material, an unregistered material the error material. Empty when it draws nothing: the mesh is
// nil, or a resource it needs (including a stand-in) is not registered.
[[nodiscard]] std::optional<DrawnResources> drawnResources(const MeshRendererComponent& meshRenderer,
                                                           const ResourceRegistry& resources);
// The same for a mesh and material GUID, such as one part of a GeneratedMeshComponent.
[[nodiscard]] std::optional<DrawnResources> drawnResources(const Guid& mesh, const Guid& material,
                                                           const ResourceRegistry& resources);

// The view through a camera object whose world matrix is `world` (its scale is ignored), as the scene is rendered
// through it.
[[nodiscard]] Camera sceneCamera(const CameraComponent& camera, const glm::mat4& world);

class SceneRenderer
{
public:
    // Updates the scene's world transforms and fills the scene's part of `frame`: the draws of active mesh renderers
    // and of the generated parts of shapes (see GeometrySystem; no warning for those) (see
    // drawnResources; one warning per object that draws a stand-in or nothing because of a missing resource),
    // the lights, the sky and frame.settings.fog. The camera comes from the first
    // active primary camera in hierarchy order; returns false, leaving frame.camera unchanged, when there is none.
    // The draw and light lists live in this object until the next call.
    bool buildFrame(Scene& scene, const ResourceRegistry& resources, FrameView& frame, WorldScreens* screens = nullptr);

    // The same for several scenes shown together (at least one): the draws and lights of all of them in order, the
    // camera from the first scene that has an active primary one, and the sky and fog of the first scene.
    bool buildFrame(std::span<Scene* const> scenes, const ResourceRegistry& resources, FrameView& frame, WorldScreens* screens = nullptr);

private:
    void collect(Scene& scene, const ResourceRegistry& resources, FrameView& frame, bool& foundCamera, WorldScreens* screens);

    std::vector<DrawItem> m_draws;
    std::vector<Light> m_lights;
    // Objects whose missing mesh or material was already reported, so the warning is logged once per object.
    std::unordered_map<const Scene*, std::unordered_set<Guid>> m_reportedMissing;
};

} // namespace rm
