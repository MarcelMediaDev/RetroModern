// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Tests/Unit/Renderer/UpscaleLayoutTests.cpp
//  Description: Unit tests for the internal resolution and the window rectangle of the upscaled image.
// =====================================================================================================================

#include "Engine/Renderer/UpscaleLayout.h"

#include <catch2/catch_test_macros.hpp>

namespace
{

constexpr float kFourByThree = 4.0f / 3.0f;

} // namespace

TEST_CASE("By default the scene is drawn at the window's resolution and fills it", "[renderer][upscale]")
{
    const rm::UpscaleLayout layout = rm::computeUpscaleLayout({}, 1920, 1080);
    CHECK(layout.internalWidth == 1920);
    CHECK(layout.internalHeight == 1080);
    CHECK(layout.output == rm::PixelRect{.x = 0, .y = 0, .width = 1920, .height = 1080});
}

TEST_CASE("An internal height takes its width from the window's shape", "[renderer][upscale]")
{
    const rm::UpscaleLayout layout = rm::computeUpscaleLayout({.internalHeight = 240}, 1920, 1080);
    CHECK(layout.internalWidth == 427);
    CHECK(layout.internalHeight == 240);
    CHECK(layout.output == rm::PixelRect{.x = 0, .y = 0, .width = 1920, .height = 1080});
}

TEST_CASE("A narrower aspect ratio adds bars at the sides, a wider one at the top and bottom", "[renderer][upscale]")
{
    const rm::UpscaleLayout pillarbox =
        rm::computeUpscaleLayout({.internalHeight = 240, .aspectRatio = kFourByThree}, 1920, 1080);
    CHECK(pillarbox.internalWidth == 320);
    CHECK(pillarbox.internalHeight == 240);
    CHECK(pillarbox.output == rm::PixelRect{.x = 240, .y = 0, .width = 1440, .height = 1080});

    const rm::UpscaleLayout letterbox = rm::computeUpscaleLayout({.aspectRatio = kFourByThree}, 800, 1000);
    CHECK(letterbox.internalWidth == 800);
    CHECK(letterbox.internalHeight == 600);
    CHECK(letterbox.output == rm::PixelRect{.x = 0, .y = 200, .width = 800, .height = 600});
}

TEST_CASE("Integer scaling uses the largest whole multiple that fits", "[renderer][upscale]")
{
    const rm::UpscaleLayout layout = rm::computeUpscaleLayout(
        {.internalHeight = 240, .aspectRatio = kFourByThree, .integerScaling = true}, 1920, 1080);
    CHECK(layout.internalWidth == 320);
    CHECK(layout.output == rm::PixelRect{.x = 320, .y = 60, .width = 1280, .height = 960});

    const rm::UpscaleLayout widescreen =
        rm::computeUpscaleLayout({.internalHeight = 240, .integerScaling = true}, 1280, 720);
    CHECK(widescreen.internalWidth == 427);
    CHECK(widescreen.output == rm::PixelRect{.x = 213, .y = 120, .width = 854, .height = 480});
}

TEST_CASE("Integer scaling is ignored when the image is larger than the window", "[renderer][upscale]")
{
    const rm::UpscaleLayout layout =
        rm::computeUpscaleLayout({.internalHeight = 1080, .integerScaling = true}, 640, 360);
    CHECK(layout.internalWidth == 1920);
    CHECK(layout.internalHeight == 1080);
    CHECK(layout.output == rm::PixelRect{.x = 0, .y = 0, .width = 640, .height = 360});
}
