// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Scene/SceneEnvironment.h
//  Description: Scene-wide surroundings and optional game render preset.
// =====================================================================================================================

#pragma once

#include "Engine/Renderer/RenderTypes.h"

#include <optional>
#include <string>

namespace rm
{

struct SceneEnvironment
{
    // No sky: a plain background and a neutral light.
    std::optional<SkySettings> sky = SkySettings{};
    std::optional<FogSettings> fog;
    std::string renderPreset; // Empty inherits the host's look. Scene View always uses the editor's choice.
};

} // namespace rm
