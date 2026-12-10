// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/UpscaleLayout.h
//  Description: Renderer-internal layout of the upscale pass: the internal resolution the scene is drawn at and the
//               rectangle of the window it is scaled into (aspect-ratio bars, integer scaling).
// =====================================================================================================================

#pragma once

#include "Engine/Renderer/RenderTypes.h"

#include <cstdint>

namespace rm
{

// Window pixels with the origin at the bottom-left corner.
struct PixelRect
{
    uint32_t x = 0;
    uint32_t y = 0;
    uint32_t width = 0;
    uint32_t height = 0;

    bool operator==(const PixelRect&) const = default;
};

struct UpscaleLayout
{
    uint32_t internalWidth = 0;
    uint32_t internalHeight = 0;
    // Where the image is shown; the rest of the window is black.
    PixelRect output;
};

// The window size must be non-zero; `settings.internalHeight` must be at most kMaxInternalHeight and
// `settings.aspectRatio`, when set, positive.
[[nodiscard]] UpscaleLayout computeUpscaleLayout(const RenderSettings& settings, uint32_t windowWidth,
                                                 uint32_t windowHeight);

} // namespace rm
