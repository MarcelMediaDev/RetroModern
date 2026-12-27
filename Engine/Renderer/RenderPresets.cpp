// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/RenderPresets.cpp
//  Description: Shared render presets for the editor and player.
// =====================================================================================================================

#include "Engine/Renderer/RenderPresets.h"

#include <array>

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

namespace
{
RenderSettings ps1WidescreenPreset()
{
    RenderSettings settings = authenticPs1Preset();
    settings.internalHeight = 360;
    settings.aspectRatio = 16.0f / 9.0f;
    settings.affineTextureMapping = 0.0f;
    settings.vertexSnapPixels = 0.0f;
    settings.vertexPrecision = 0.0f;
    settings.depthPrecision = 0.0f;
    return settings;
}
} // namespace

std::span<const RenderPresetInfo> renderPresets()
{
    static constexpr std::array kPresets{
        RenderPresetInfo{.name = "Authentic PS1",
                         .description = "PlayStation-era look: 240p, warping textures, wobbling vertices, dithered "
                                        "colour, per-vertex lighting, no shadows.",
                         .settings = &authenticPs1Preset},
        RenderPresetInfo{.name = "Enhanced Retro",
                         .description = "Retro character with modern comfort: 480p, smoothed textures, dithered "
                                        "colour, per-pixel lighting, pixelated shadows.",
                         .settings = &enhancedRetroPreset},
        RenderPresetInfo{.name = "Modern Low-Poly",
                         .description = "Clean modern rendering: full resolution, smooth textures, no retro effects, "
                                        "soft shadows.",
                         .settings = &modernLowPolyPreset},
        RenderPresetInfo{.name = "PS1 Widescreen",
                         .description = "16:9 at 360p with sharp pixels, 15-bit dithered colour, perspective-correct "
                                        "textures and stable geometry.",
                         .settings = &ps1WidescreenPreset},
    };
    return kPresets;
}

const RenderPresetInfo* findRenderPreset(std::string_view name)
{
    for (const RenderPresetInfo& preset : renderPresets())
    {
        if (preset.name == name)
        {
            return &preset;
        }
    }
    return nullptr;
}

} // namespace rm
