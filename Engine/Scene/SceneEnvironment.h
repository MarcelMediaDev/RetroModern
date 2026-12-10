// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Scene/SceneEnvironment.h
//  Description: Scene-wide surroundings: the sky and distance fog.
// =====================================================================================================================

#pragma once

#include "Engine/Renderer/RenderTypes.h"

#include <optional>

namespace rm
{

struct SceneEnvironment
{
    // No sky: a plain background and a neutral light.
    std::optional<SkySettings> sky = SkySettings{};
    std::optional<FogSettings> fog;
};

} // namespace rm
