// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Scene/RenderComponents.h
//  Description: Components that make an object visible or affect how a scene is drawn: mesh renderer, camera and
//               light.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Guid.h"
#include "Engine/Renderer/RenderTypes.h"

#include <glm/trigonometric.hpp>
#include <glm/vec3.hpp>

namespace rm
{

// Draws a mesh with a material at the object's world transform. Both are resource GUIDs (see ResourceRegistry);
// unregistered ones are drawn with stand-ins (see drawnResources).
struct MeshRendererComponent
{
    Guid mesh;
    Guid material;
};

// A view into the scene from the object's position, looking along its -Z axis. The object's scale is ignored.
struct CameraComponent
{
    float verticalFov = glm::radians(60.0f); // radians
    float nearPlane = 0.1f;                  // metres, 0 < near < far
    float farPlane = 1000.0f;
    // The scene is shown through the first active primary camera in hierarchy order.
    bool primary = true;
};

// A light at the object's position, shining along its -Z axis (directional and spot). See rm::Light.
struct LightComponent
{
    LightType type = LightType::Point;
    glm::vec3 color{1.0f}; // linear
    float intensity = 1.0f;
    float range = 10.0f;          // metres (point and spot)
    float innerConeAngle = 0.35f; // radians, spot only
    float outerConeAngle = 0.5f;
    bool castsShadows = false; // spot only
};

} // namespace rm
