// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/RenderPresets.cpp
//  Description: Values of the Authentic PS1, Enhanced Retro and Modern Low-Poly render presets.
// =====================================================================================================================

#include "Engine/Renderer/RenderPresets.h"

namespace rm
{

RenderSettings authenticPs1Preset()
{
    return RenderSettings{
        .internalHeight = 240,
        .aspectRatio = 4.0f / 3.0f,
        .upscaleFilter = UpscaleFilter::Nearest,
        .integerScaling = false,
        .textureFilter = TextureFilter::Nearest,
        .affineTextureMapping = 1.0f,
        .vertexSnapPixels = 1.0f,
        .vertexPrecision = 0.01f,
        .colorBitsPerChannel = 5,
        .dithering = true,
        .depthPrecision = 0.05f,
        .fog = {},
        .lightingMode = LightingMode::PerVertex,
        .shadows = {},
        .debugView = DebugView::None,
    };
}

RenderSettings enhancedRetroPreset()
{
    return RenderSettings{
        .internalHeight = 480,
        .aspectRatio = {},
        .upscaleFilter = UpscaleFilter::Nearest,
        .integerScaling = false,
        .textureFilter = TextureFilter::Bilinear,
        .affineTextureMapping = 0.25f,
        .vertexSnapPixels = 0.0f,
        .vertexPrecision = 0.0f,
        .colorBitsPerChannel = 6,
        .dithering = true,
        .depthPrecision = 0.0f,
        .fog = {},
        .lightingMode = LightingMode::PerPixel,
        .shadows = ShadowSettings{.resolution = 1024, .soft = false},
        .debugView = DebugView::None,
    };
}

RenderSettings modernLowPolyPreset()
{
    return RenderSettings{
        .internalHeight = 0,
        .aspectRatio = {},
        .upscaleFilter = UpscaleFilter::Nearest,
        .integerScaling = false,
        .textureFilter = TextureFilter::Trilinear,
        .affineTextureMapping = 0.0f,
        .vertexSnapPixels = 0.0f,
        .vertexPrecision = 0.0f,
        .colorBitsPerChannel = 0,
        .dithering = false,
        .depthPrecision = 0.0f,
        .fog = {},
        .lightingMode = LightingMode::PerPixel,
        .shadows = ShadowSettings{},
        .debugView = DebugView::None,
    };
}

} // namespace rm
