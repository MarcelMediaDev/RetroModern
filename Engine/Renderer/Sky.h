// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Sky.h
//  Description: CPU evaluation of the procedural sky: the sunlight that reaches the ground and the sky light falling
//               on the ground, computed with the same atmosphere model as Shaders/Common/Atmosphere.glsl.
// =====================================================================================================================

#pragma once

#include "Engine/Renderer/RenderTypes.h"

#include <glm/vec3.hpp>

namespace rm
{

// Linear colours before exposure.
struct SkyLighting
{
    glm::vec3 sunDirection{0.0f, 1.0f, 0.0f}; // normalised, towards the sun
    // Sunlight after passing through the air (reddened near the horizon); zero when the sun is below the horizon.
    glm::vec3 sunColor{0.0f};
    // Light from the whole sky falling on an upward-facing surface.
    glm::vec3 ambientColor{0.0f};
};

// True when the sun direction is not zero, the intensity and haze are not negative and the exposure is positive.
[[nodiscard]] bool isValid(const SkySettings& sky);

// `sky` must be valid. Integrates the sky over the upper hemisphere, so cache the result while the settings are
// unchanged.
[[nodiscard]] SkyLighting evaluateSkyLighting(const SkySettings& sky);

} // namespace rm
