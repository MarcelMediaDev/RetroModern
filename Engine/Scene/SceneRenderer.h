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

#include <span>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace rm
{

class ResourceRegistry;
class Scene;

class SceneRenderer
{
public:
    // Updates the scene's world transforms and fills the scene's part of `frame`: the draws of active objects whose
    // mesh and material are registered, the lights, the sky and frame.settings.fog. The camera comes from the first
    // active primary camera in hierarchy order; returns false, leaving frame.camera unchanged, when there is none.
    // The draw and light lists live in this object until the next call.
    bool buildFrame(Scene& scene, const ResourceRegistry& resources, FrameView& frame);

    // The same for several scenes shown together (at least one): the draws and lights of all of them in order, the
    // camera from the first scene that has an active primary one, and the sky and fog of the first scene.
    bool buildFrame(std::span<Scene* const> scenes, const ResourceRegistry& resources, FrameView& frame);

private:
    void collect(Scene& scene, const ResourceRegistry& resources, FrameView& frame, bool& foundCamera);

    std::vector<DrawItem> m_draws;
    std::vector<Light> m_lights;
    // Objects whose missing mesh or material was already reported, so the warning is logged once.
    std::unordered_map<const Scene*, std::unordered_set<Guid>> m_reportedMissing;
};

} // namespace rm
