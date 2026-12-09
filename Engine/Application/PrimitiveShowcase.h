// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Application/PrimitiveShowcase.h
//  Description: Temporary Phase 2 render check: a white floor with the reference grid, a cube, sphere and cylinder
//               under the procedural sky with a warm point light and a circling spot light, seen by a slowly orbiting
//               camera, drawn through the public renderer API. Used
//               by the editor and runtime until scenes exist (Phase 4), then removed.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Result.h"
#include "Engine/Renderer/RenderTypes.h"

#include <array>

namespace rm
{

class Renderer;

class PrimitiveShowcase
{
public:
    [[nodiscard]] Result<void> create(Renderer& renderer);
    void update(float deltaSeconds);
    // Sets the camera, draw list, grid, sky and lights of `frame`. The draw list refers to this object, which must
    // outlive the frame.
    void buildFrame(FrameView& frame) const;

private:
    std::array<DrawItem, 4> m_draws{};
    std::array<Light, 2> m_lights{};
    Camera m_camera;
    double m_time = 0.0;
};

} // namespace rm
