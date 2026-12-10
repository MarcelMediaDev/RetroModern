// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/UpscaleLayout.cpp
//  Description: Computes the internal resolution and the window rectangle of the upscaled image.
// =====================================================================================================================

#include "Engine/Renderer/UpscaleLayout.h"

#include <algorithm>
#include <cmath>

namespace rm
{

namespace
{

uint32_t roundedAtLeastOne(float value)
{
    return std::max(1u, static_cast<uint32_t>(std::lround(value)));
}

} // namespace

UpscaleLayout computeUpscaleLayout(const RenderSettings& settings, uint32_t windowWidth, uint32_t windowHeight)
{
    const float windowAspect = static_cast<float>(windowWidth) / static_cast<float>(windowHeight);
    const float aspect = settings.aspectRatio.value_or(windowAspect);

    // The largest rectangle of the image's shape that fits into the window.
    uint32_t areaWidth = windowWidth;
    uint32_t areaHeight = windowHeight;
    if (settings.aspectRatio)
    {
        if (aspect > windowAspect)
        {
            areaHeight = std::min(windowHeight, roundedAtLeastOne(static_cast<float>(windowWidth) / aspect));
        }
        else
        {
            areaWidth = std::min(windowWidth, roundedAtLeastOne(static_cast<float>(windowHeight) * aspect));
        }
    }

    UpscaleLayout layout;
    if (settings.internalHeight == 0)
    {
        layout.internalWidth = areaWidth;
        layout.internalHeight = areaHeight;
    }
    else
    {
        layout.internalHeight = settings.internalHeight;
        layout.internalWidth = roundedAtLeastOne(static_cast<float>(settings.internalHeight) * aspect);
    }

    uint32_t outputWidth = areaWidth;
    uint32_t outputHeight = areaHeight;
    if (settings.integerScaling)
    {
        const uint32_t scale = std::min(areaWidth / layout.internalWidth, areaHeight / layout.internalHeight);
        if (scale >= 1)
        {
            outputWidth = layout.internalWidth * scale;
            outputHeight = layout.internalHeight * scale;
        }
    }
    layout.output = PixelRect{.x = (windowWidth - outputWidth) / 2,
                              .y = (windowHeight - outputHeight) / 2,
                              .width = outputWidth,
                              .height = outputHeight};
    return layout;
}

} // namespace rm
