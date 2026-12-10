// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Tests/Unit/Renderer/RetroColorTests.cpp
//  Description: Unit tests for the reference maths of the retro colour pass (quantisation levels, Bayer
//               thresholds, quantising with and without dithering).
// =====================================================================================================================

#include "Engine/Renderer/RetroColor.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <set>

TEST_CASE("Colour bits give 2^bits - 1 steps, dithering alone keeps 8-bit steps", "[renderer][retro-color]")
{
    CHECK(rm::retroColorLevels(0, false) == 0);
    CHECK(rm::retroColorLevels(0, true) == 255);
    CHECK(rm::retroColorLevels(1, false) == 1);
    CHECK(rm::retroColorLevels(5, false) == 31);
    CHECK(rm::retroColorLevels(5, true) == 31);
    CHECK(rm::retroColorLevels(8, false) == 255);
}

TEST_CASE("The Bayer pattern uses 16 distinct thresholds and repeats every 4 pixels", "[renderer][retro-color]")
{
    std::set<float> thresholds;
    for (uint32_t y = 0; y < 4; ++y)
    {
        for (uint32_t x = 0; x < 4; ++x)
        {
            const float threshold = rm::bayerThreshold(x, y);
            CHECK(threshold > 0.0f);
            CHECK(threshold < 1.0f);
            CHECK(rm::bayerThreshold(x + 4, y + 8) == threshold);
            thresholds.insert(threshold);
        }
    }
    CHECK(thresholds.size() == 16);
}

TEST_CASE("Quantising without dithering rounds to the nearest step", "[renderer][retro-color]")
{
    constexpr uint32_t kFiveBits = 31;
    CHECK(rm::quantizeChannel(0.0f, kFiveBits, 0.5f) == 0.0f);
    CHECK(rm::quantizeChannel(1.0f, kFiveBits, 0.5f) == 1.0f);
    CHECK(rm::quantizeChannel(10.4f / 31.0f, kFiveBits, 0.5f) == Catch::Approx(10.0f / 31.0f));
    CHECK(rm::quantizeChannel(10.6f / 31.0f, kFiveBits, 0.5f) == Catch::Approx(11.0f / 31.0f));
    CHECK(rm::quantizeChannel(0.3f, 1, 0.5f) == 0.0f);
    CHECK(rm::quantizeChannel(0.7f, 1, 0.5f) == 1.0f);
}

TEST_CASE("Dithered pixels average to the input value over the 4x4 pattern", "[renderer][retro-color]")
{
    constexpr uint32_t kThreeBits = 7;
    for (const float value : {0.0f, 0.1f, 0.33f, 0.5f, 0.77f, 1.0f})
    {
        float sum = 0.0f;
        for (uint32_t y = 0; y < 4; ++y)
        {
            for (uint32_t x = 0; x < 4; ++x)
            {
                const float quantized = rm::quantizeChannel(value, kThreeBits, rm::bayerThreshold(x, y));
                // Every pixel lands on one of the two steps around the value.
                CHECK(std::abs(quantized - value) <= 1.0f / kThreeBits + 1e-6f);
                sum += quantized;
            }
        }
        // 16 thresholds resolve the step into sixteenths.
        CHECK(std::abs(sum / 16.0f - value) <= 0.5f / (16.0f * kThreeBits) + 1e-6f);
    }
}
