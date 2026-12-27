// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/RenderPresets.h
//  Description: Ready-made RenderSettings for the engine's looks. Presets are plain values: callers may change
//               any field afterwards, and the renderer only ever sees the individual settings.
// =====================================================================================================================

#pragma once

#include "Engine/Renderer/RenderTypes.h"

#include <span>
#include <string_view>

namespace rm
{

// The presets leave `fog` and `debugView` unset: fog belongs to the scene and debug views to the tools, so apply
// them after choosing a preset.

// PlayStation-era look: 240p at 4:3 with sharp pixels, pixel-sharp warping textures, snapping and wobbling
// vertices, 15-bit dithered colour, low depth precision, per-vertex lighting and no shadows.
[[nodiscard]] RenderSettings authenticPs1Preset();

// Retro character with modern comfort: 480p, smoothed textures with slight warping, 18-bit dithered colour,
// per-pixel lighting and hard pixelated shadows.
[[nodiscard]] RenderSettings enhancedRetroPreset();

// Clean modern rendering of low-poly art: window resolution, trilinear textures, no retro effects, per-pixel
// lighting and soft shadows.
[[nodiscard]] RenderSettings modernLowPolyPreset();

struct RenderPresetInfo
{
    std::string_view name;
    std::string_view description;
    RenderSettings (*settings)();
};

// The order also determines the number keys in the runtime showcase.
[[nodiscard]] std::span<const RenderPresetInfo> renderPresets();

// Scene files and editor preferences refer to presets by name. Empty or unavailable names inherit the host look.
[[nodiscard]] const RenderPresetInfo* findRenderPreset(std::string_view name);

} // namespace rm
