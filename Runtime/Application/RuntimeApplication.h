// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Runtime/Application/RuntimeApplication.h
//  Description: The standalone player application. For now it sets up default input actions and shows the
//               primitive showcase; later it loads and runs a packaged project.
// =====================================================================================================================

#pragma once

#include "Engine/Application/Application.h"
#include "Engine/Application/PrimitiveShowcase.h"

#include <cstddef>

namespace rm
{

class RuntimeApplication final : public Application
{
public:
    RuntimeApplication();

protected:
    Result<void> onInit() override;
    void onUpdate(float deltaSeconds) override;
    void onRender(FrameView& frame) override;

private:
    PrimitiveShowcase m_showcase;
    bool m_showSky = true;
    LightingMode m_lightingMode = LightingMode::PerPixel;
    bool m_showShadows = true;
    std::size_t m_debugViewIndex = 0;
    std::size_t m_internalHeightIndex = 0;
    std::size_t m_upscaleModeIndex = 0;
    std::size_t m_textureFilterIndex = 0;
    bool m_affineTextures = false;
    std::size_t m_vertexSnapIndex = 0;
    bool m_lowVertexPrecision = false;
    std::size_t m_colorBitsIndex = 0;
    bool m_dithering = false;
    bool m_showFog = false;
    std::size_t m_depthPrecisionIndex = 0;
    float m_secondsSinceStats = 0.0f;
};

} // namespace rm
