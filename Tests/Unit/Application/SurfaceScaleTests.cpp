// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-16
//  File:        Tests/Unit/Application/SurfaceScaleTests.cpp
//  Description: Checks low-resolution surface transfers and fallback to full-resolution presentation.
// =====================================================================================================================

#include "Engine/Application/SurfaceScale.h"

#include <catch2/catch_test_macros.hpp>

#include <array>

TEST_CASE("Only large nearest window outputs without UI use compact transfers", "[application]")
{
    rm::FrameView frame{.width = 1600, .height = 900};
    frame.settings.internalHeight = 240;
    frame.settings.aspectRatio = 16.0f / 9.0f;
    frame.settings.upscaleFilter = rm::UpscaleFilter::Nearest;
    const auto layout = rm::detail::compactSurfaceLayout(frame);
    CHECK(layout.internalWidth == 427);
    CHECK(layout.internalHeight == 240);
    CHECK(layout.output == rm::PixelRect{0, 0, 1600, 900});
    std::array<rm::UiQuad, 1> overlay{};
    frame.ui = overlay;
    CHECK_FALSE(rm::detail::compactSurfaceLayout(frame).internalWidth);
    frame.ui = {};
    frame.output = rm::FrameOutput::Texture;
    CHECK_FALSE(rm::detail::compactSurfaceLayout(frame).internalWidth);
    frame.output = rm::FrameOutput::Window;
    frame.settings.upscaleFilter = rm::UpscaleFilter::Bilinear;
    CHECK_FALSE(rm::detail::compactSurfaceLayout(frame).internalWidth);
    frame.settings.upscaleFilter = rm::UpscaleFilter::Nearest;
    frame.height = 360;
    CHECK_FALSE(rm::detail::compactSurfaceLayout(frame).internalWidth);
}

TEST_CASE("Collected screens preserve the document pass without changing the scene grid", "[application]")
{
    rm::FrameView frame{.width = 1920, .height = 1080};
    frame.settings.internalHeight = 240;
    frame.settings.aspectRatio = 16.f / 9.f;
    frame.settings.upscaleFilter = rm::UpscaleFilter::Nearest;
    const auto world = rm::detail::compactSurfaceLayout(frame);
    frame.hasDocumentSurface = true;
    const auto transfer = rm::detail::compactSurfaceLayout(frame);
    CHECK(transfer.output == world.output);
    CHECK(transfer.internalWidth == 1708);
    CHECK(transfer.internalHeight == 960);
    auto settings = frame.settings;
    settings.aspectRatio = static_cast<float>(transfer.internalWidth) / static_cast<float>(transfer.internalHeight);
    const auto drawn = rm::computeUpscaleLayout(settings, transfer.internalWidth, transfer.internalHeight);
    CHECK(drawn.internalWidth == world.internalWidth);
    CHECK(drawn.internalHeight == world.internalHeight);
    CHECK(drawn.output == rm::PixelRect{0, 0, 1708, 960});

    // Smaller windows go straight to the existing window-size document pass.
    frame.width = 1600;
    frame.height = 900;
    CHECK_FALSE(rm::detail::compactSurfaceLayout(frame).internalWidth);
    frame.hasDocumentSurface = false;
    CHECK(rm::detail::compactSurfaceLayout(frame).internalHeight == 240);
}

TEST_CASE("Surface expansion samples pixel centres and clears uneven borders", "[application]")
{
    const rm::UpscaleLayout layout{2, 2, {1, 1, 5, 5}};
    const std::array<uint32_t, 4> pixels{1, 2, 3, 4};
    std::array<uint32_t, 64> surface{};
    std::array<uint32_t, 5> columns{};
    rm::detail::expandSurface(layout, pixels, surface, 8, columns);
    for (uint32_t y = 0; y < 8; ++y)
    {
        for (uint32_t x = 0; x < 8; ++x)
        {
            const bool outside = x < 1 || x > 5 || y < 1 || y > 5;
            const uint32_t expected = outside ? 0xff000000u : 1u + (x >= 4) + 2u * (y >= 4);
            CHECK(surface[y * 8 + x] == expected);
        }
    }
}
