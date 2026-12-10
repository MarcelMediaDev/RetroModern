// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Application/ShowcaseScene.h
//  Description: Sample scene (floor, cube, sphere, cylinder, two lights, orbiting camera) shown by the runtime and
//               used as the starting scene of new editor projects, with its animation as the only game logic until
//               scripting (Phase 8).
// =====================================================================================================================

#pragma once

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

    // Adds the showcase objects to `scene`, which must not contain them yet. They have fixed GUIDs, so saved copies of
    // the scene still animate.
    void create(Scene& scene);

    // Spins and bobs the primitives and moves the spot light and camera. Objects that no longer exist are skipped.
    void update(Scene& scene, float deltaSeconds);

private:
    double m_time = 0.0;
};

} // namespace rm
