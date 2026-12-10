// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Tests/Unit/Renderer/RenderPresetsTests.cpp
//  Description: Unit tests for the render presets: their defining values, that they stay within the settings'
//               valid ranges, that they leave fog and the debug view to the caller, and the list of presets.
// =====================================================================================================================

#include "Engine/Renderer/RenderPresets.h"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <span>

namespace
{

bool withinValidRanges(const rm::RenderSettings& settings)
{
    return settings.internalHeight <= rm::kMaxInternalHeight &&
           (!settings.aspectRatio || *settings.aspectRatio > 0.0f) && settings.affineTextureMapping >= 0.0f &&
           settings.affineTextureMapping <= 1.0f && settings.vertexSnapPixels >= 0.0f &&
           settings.vertexPrecision >= 0.0f && settings.colorBitsPerChannel <= rm::kMaxColorBitsPerChannel &&
           settings.depthPrecision >= 0.0f;
}

} // namespace

TEST_CASE("Every preset is valid and leaves fog and the debug view unset", "[renderer][presets]")
{
    for (const rm::RenderSettings& preset :
         std::array{rm::authenticPs1Preset(), rm::enhancedRetroPreset(), rm::modernLowPolyPreset()})
    {
        CHECK(withinValidRanges(preset));
        CHECK_FALSE(preset.fog.has_value());
        CHECK(preset.debugView == rm::DebugView::None);
    }
}

TEST_CASE("Authentic PS1 uses the console's resolution, colour depth and vertex behaviour", "[renderer][presets]")
{
    const rm::RenderSettings ps1 = rm::authenticPs1Preset();
    CHECK(ps1.internalHeight == 240);
    CHECK(ps1.aspectRatio == 4.0f / 3.0f);
    CHECK(ps1.upscaleFilter == rm::UpscaleFilter::Nearest);
    CHECK(ps1.textureFilter == rm::TextureFilter::Nearest);
    CHECK(ps1.affineTextureMapping == 1.0f);
    CHECK(ps1.vertexSnapPixels == 1.0f);
    CHECK(ps1.colorBitsPerChannel == 5);
    CHECK(ps1.dithering);
    CHECK(ps1.depthPrecision > 0.0f);
    CHECK(ps1.lightingMode == rm::LightingMode::PerVertex);
    CHECK_FALSE(ps1.shadows.has_value());
}

TEST_CASE("Enhanced Retro keeps retro colour but adds hard shadows", "[renderer][presets]")
{
    const rm::RenderSettings enhanced = rm::enhancedRetroPreset();
    CHECK(enhanced.internalHeight == 480);
    CHECK(enhanced.colorBitsPerChannel == 6);
    CHECK(enhanced.dithering);
    CHECK(enhanced.lightingMode == rm::LightingMode::PerPixel);
    REQUIRE(enhanced.shadows.has_value());
    CHECK_FALSE(enhanced.shadows->soft);
}

TEST_CASE("Modern Low-Poly switches every retro effect off", "[renderer][presets]")
{
    const rm::RenderSettings modern = rm::modernLowPolyPreset();
    CHECK(modern.internalHeight == 0);
    CHECK(modern.textureFilter == rm::TextureFilter::Trilinear);
    CHECK(modern.affineTextureMapping == 0.0f);
    CHECK(modern.vertexSnapPixels == 0.0f);
    CHECK(modern.vertexPrecision == 0.0f);
    CHECK(modern.colorBitsPerChannel == 0);
    CHECK_FALSE(modern.dithering);
    CHECK(modern.depthPrecision == 0.0f);
    REQUIRE(modern.shadows.has_value());
    CHECK(modern.shadows->soft);
}

TEST_CASE("The preset list offers the three presets from retro to modern", "[renderer][presets]")
{
    const std::span<const rm::RenderPresetInfo> presets = rm::renderPresets();
    REQUIRE(presets.size() == 3);
    CHECK(presets[0].name == "Authentic PS1");
    CHECK(presets[0].settings == &rm::authenticPs1Preset);
    CHECK(presets[1].name == "Enhanced Retro");
    CHECK(presets[1].settings == &rm::enhancedRetroPreset);
    CHECK(presets[2].name == "Modern Low-Poly");
    CHECK(presets[2].settings == &rm::modernLowPolyPreset);
    for (const rm::RenderPresetInfo& preset : presets)
    {
        CHECK_FALSE(preset.description.empty());
    }
}
