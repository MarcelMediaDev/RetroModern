// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Application/ShowcaseScene.h
//  Description: Temporary sample scene (floor, cube, sphere, cylinder, two lights, orbiting camera) shown by the
//               editor and runtime until projects and scene files can be opened from the editor (Phase 5).
// =====================================================================================================================

#pragma once

#include "Engine/Core/Guid.h"
#include "Engine/Core/Result.h"

namespace rm
{

class Renderer;
class ResourceRegistry;
class Scene;

class ShowcaseScene
{
public:
    // Registers the showcase's floor mesh, texture and materials in `resources` under fixed GUIDs, so saved copies
    // of the scene keep working. `resources` must already hold the built-in resources.
    [[nodiscard]] static Result<void> registerResources(Renderer& renderer, ResourceRegistry& resources);

    // Adds the showcase objects to `scene`.
    void create(Scene& scene);

    // Spins and bobs the primitives and moves the spot light and camera. Objects that no longer exist are skipped.
    void update(Scene& scene, float deltaSeconds);

private:
    Guid m_cube;
    Guid m_sphere;
    Guid m_cylinder;
    Guid m_spotLight;
    Guid m_camera;
    double m_time = 0.0;
};

} // namespace rm
