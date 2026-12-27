// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-16
//  File:        Engine/Application/SurfaceScale.h
//  Description: Keeps low-resolution window transfers small while preserving nearest sampling and frame bars.
// =====================================================================================================================

#pragma once

#include "Engine/Renderer/UpscaleLayout.h"

#include <algorithm>
#include <cstdint>
#include <span>

namespace rm::detail
{

// Only use the compact path when rendering at the smaller size gives an identical internal target.
// UI needs the original window pixel grid. Editor views own their output textures.
inline UpscaleLayout compactSurfaceLayout(const FrameView& frame)
{
    const auto& settings = frame.settings;
    if (frame.output != FrameOutput::Window || !frame.ui.empty() || !frame.width || !frame.height ||
        settings.upscaleFilter != UpscaleFilter::Nearest || !settings.internalHeight ||
        settings.internalHeight > 480 || !settings.aspectRatio || !(*settings.aspectRatio > 0.0f) ||
        !(*settings.aspectRatio <= 4.0f) || (settings.maximumHeight && settings.maximumHeight < settings.internalHeight))
        return {};

    auto layout = computeUpscaleLayout(settings, frame.width, frame.height);
    if (layout.output.width < layout.internalWidth * 2 || layout.output.height < layout.internalHeight * 2)
        return {};
    if (frame.hasDocumentSurface)
    {
        // A 1:1 transfer skips the renderer's document resolve. Preserve a finer grid for the glass
        // without changing the scene resolution. An odd ratio preserves the source pixel centres
        // through the second nearest-neighbour expansion, even for non-integer window scales.
        constexpr uint32_t scale = 4;
        if (layout.output.width <= layout.internalWidth * scale || layout.output.height <= layout.internalHeight * scale)
            return {};
        layout.internalWidth *= scale;
        layout.internalHeight *= scale;
    }
    return layout;
}

// Source and destination both start at the bottom left. Sample at pixel centres and reuse each expanded
// row until the source row changes. Scratch space is owned by the application and reused across frames.
inline void expandSurface(const UpscaleLayout& layout, std::span<const uint32_t> source,
                          std::span<uint32_t> destination, uint32_t stride, std::span<uint32_t> columns)
{
    const auto& rect = layout.output;
    constexpr uint32_t black = 0xff000000;
    // At exact half-texel ties prefer the lower neighbour, matching the window blit at 900p.
    const auto sample = [](uint32_t pixel, uint32_t input, uint32_t output)
    { return static_cast<uint32_t>(((2ULL * pixel + 1) * input - 1) / (2ULL * output)); };
    for (uint32_t x = 0; x < rect.width; ++x)
        columns[x] = sample(x, layout.internalWidth, rect.width);

    auto* row = destination.data() + size_t{rect.y} * stride;
    std::fill(destination.data(), row, black);
    uint32_t previous = layout.internalHeight;
    for (uint32_t y = 0; y < rect.height; ++y, row += stride)
    {
        const uint32_t index = sample(y, layout.internalHeight, rect.height);
        if (index == previous)
        {
            std::copy_n(row - stride, stride, row);
            continue;
        }
        previous = index;
        const auto* pixels = source.data() + size_t{index} * layout.internalWidth;
        std::fill_n(row, rect.x, black);
        for (uint32_t x = 0; x < rect.width; ++x)
            row[rect.x + x] = pixels[columns[x]];
        std::fill(row + rect.x + rect.width, row + stride, black);
    }
    std::fill(row, destination.data() + destination.size(), black);
}

} // namespace rm::detail
