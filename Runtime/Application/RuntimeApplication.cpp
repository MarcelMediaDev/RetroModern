// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Runtime/Application/RuntimeApplication.cpp
//  Description: Implementation of the standalone player application.
// =====================================================================================================================

#include "Runtime/Application/RuntimeApplication.h"

#include "Engine/Core/Log.h"
#include "Engine/Platform/Window.h"
#include "Engine/Renderer/Renderer.h"

#include <array>
#include <format>
#include <string>
#include <string_view>

namespace rm
{

namespace
{

constexpr std::string_view kWindowTitle = "RetroModern Runtime";
// Until the editor's diagnostics panel exists, renderer stats are shown in the window title.
constexpr float kStatsRefreshSeconds = 0.5f;

constexpr std::array kDebugViews{DebugView::None,  DebugView::Wireframe,    DebugView::Normals, DebugView::Uvs,
                                 DebugView::Depth, DebugView::LightingOnly, DebugView::Shadows};

// 0 = the window's resolution.
constexpr std::array<uint32_t, 3> kInternalHeights{0, 480, 240};

struct UpscaleMode
{
    UpscaleFilter filter = UpscaleFilter::Nearest;
    bool integerScaling = false;
    std::string_view name;
};
constexpr std::array kUpscaleModes{
    UpscaleMode{.filter = UpscaleFilter::Nearest, .integerScaling = false, .name = "nearest"},
    UpscaleMode{.filter = UpscaleFilter::Bilinear, .integerScaling = false, .name = "bilinear"},
    UpscaleMode{.filter = UpscaleFilter::Nearest, .integerScaling = true, .name = "integer (nearest)"},
};

constexpr std::array<float, 3> kVertexSnapSteps{0.0f, 1.0f, 2.0f};   // internal pixels; 0 = off
constexpr float kVertexPrecision = 0.01f;                            // metres
constexpr std::array<uint32_t, 3> kColorBits{0, 5, 3};               // per channel; 0 = full colour
constexpr std::array<float, 3> kDepthPrecisions{0.0f, 0.05f, 0.25f}; // metres; 0 = off
constexpr FogSettings kShowcaseFog{.start = 6.0f, .end = 30.0f};

constexpr std::array kTextureFilters{TextureFilter::Trilinear, TextureFilter::Bilinear, TextureFilter::Nearest};

std::string_view textureFilterName(TextureFilter filter)
{
    switch (filter)
    {
    case TextureFilter::Nearest:
        return "nearest";
    case TextureFilter::Bilinear:
        return "bilinear";
    case TextureFilter::Trilinear:
        return "trilinear";
    }
    return "unknown";
}

std::string_view debugViewName(DebugView view)
{
    switch (view)
    {
    case DebugView::None:
        return "normal";
    case DebugView::Wireframe:
        return "wireframe";
    case DebugView::Normals:
        return "normals";
    case DebugView::Uvs:
        return "texture coordinates";
    case DebugView::Depth:
        return "depth";
    case DebugView::LightingOnly:
        return "lighting only";
    case DebugView::Shadows:
        return "shadows";
    }
    return "unknown";
}

ApplicationDesc runtimeDesc()
{
    ApplicationDesc desc;
    desc.name = "RetroModernRuntime";
    desc.window.title = std::string(kWindowTitle);
    return desc;
}

} // namespace

RuntimeApplication::RuntimeApplication()
    : Application(runtimeDesc())
{
}

Result<void> RuntimeApplication::onInit()
{
    InputMap& map = input().map();
    map.bindAction("Quit", Key::Escape);
    map.bindAction("Quit", GamepadButton::Back);
    map.bindAction("ToggleSky", Key::Space);
    map.bindAction("ToggleSky", GamepadButton::South);
    map.bindAction("ToggleLightingMode", Key::L);
    map.bindAction("ToggleLightingMode", GamepadButton::West);
    map.bindAction("ToggleShadows", Key::K);
    map.bindAction("ToggleShadows", GamepadButton::North);
    map.bindAction("CycleDebugView", Key::Tab);
    map.bindAction("CycleDebugView", GamepadButton::RightShoulder);
    map.bindAction("CycleResolution", Key::R);
    map.bindAction("CycleResolution", GamepadButton::LeftShoulder);
    map.bindAction("CycleUpscale", Key::U);
    map.bindAction("CycleTextureFilter", Key::T);
    map.bindAction("ToggleAffine", Key::A);
    map.bindAction("CycleVertexSnap", Key::V);
    map.bindAction("ToggleVertexPrecision", Key::P);
    map.bindAction("CycleColorDepth", Key::C);
    map.bindAction("ToggleDithering", Key::D);
    map.bindAction("ToggleFog", Key::F);
    map.bindAction("CycleDepthPrecision", Key::Z);

    RM_LOG_INFO("Runtime", "Press Space (gamepad A/Cross) to toggle the sky, L (gamepad X/Square) to switch "
                           "per-pixel/per-vertex lighting, K (gamepad Y/Triangle) to toggle shadows, Tab (gamepad "
                           "right shoulder) to cycle debug views, R (gamepad left shoulder) to cycle the internal "
                           "resolution, U to cycle upscaling, T to cycle texture filtering, A to toggle affine "
                           "texture mapping, V to cycle vertex snapping, P to toggle vertex precision, C to cycle "
                           "the colour depth, D to toggle dithering, F to toggle fog, Z to cycle depth precision, "
                           "Escape to quit");
    return m_showcase.create(renderer());
}

void RuntimeApplication::onUpdate(float deltaSeconds)
{
    m_showcase.update(deltaSeconds);
    if (input().wasActionPressed("Quit"))
    {
        requestQuit();
    }
    if (input().wasActionPressed("ToggleSky"))
    {
        m_showSky = !m_showSky;
        RM_LOG_INFO("Runtime", "Sky {}", m_showSky ? "shown" : "hidden (plain background, neutral light)");
    }
    if (input().wasActionPressed("ToggleLightingMode"))
    {
        m_lightingMode = m_lightingMode == LightingMode::PerPixel ? LightingMode::PerVertex : LightingMode::PerPixel;
        RM_LOG_INFO("Runtime", "Lighting: {}", m_lightingMode == LightingMode::PerPixel ? "per pixel" : "per vertex");
    }
    if (input().wasActionPressed("ToggleShadows"))
    {
        m_showShadows = !m_showShadows;
        RM_LOG_INFO("Runtime", "Shadows {}", m_showShadows ? "on" : "off");
    }
    if (input().wasActionPressed("CycleDebugView"))
    {
        m_debugViewIndex = (m_debugViewIndex + 1) % kDebugViews.size();
        RM_LOG_INFO("Runtime", "View: {}", debugViewName(kDebugViews[m_debugViewIndex]));
    }
    if (input().wasActionPressed("CycleResolution"))
    {
        m_internalHeightIndex = (m_internalHeightIndex + 1) % kInternalHeights.size();
        const uint32_t height = kInternalHeights[m_internalHeightIndex];
        RM_LOG_INFO("Runtime", "Internal resolution: {}",
                    height == 0 ? std::string("window") : std::format("{} pixels tall", height));
    }
    if (input().wasActionPressed("CycleUpscale"))
    {
        m_upscaleModeIndex = (m_upscaleModeIndex + 1) % kUpscaleModes.size();
        RM_LOG_INFO("Runtime", "Upscaling: {}", kUpscaleModes[m_upscaleModeIndex].name);
    }
    if (input().wasActionPressed("CycleTextureFilter"))
    {
        m_textureFilterIndex = (m_textureFilterIndex + 1) % kTextureFilters.size();
        RM_LOG_INFO("Runtime", "Texture filtering: {}", textureFilterName(kTextureFilters[m_textureFilterIndex]));
    }
    if (input().wasActionPressed("ToggleAffine"))
    {
        m_affineTextures = !m_affineTextures;
        RM_LOG_INFO("Runtime", "Texture mapping: {}", m_affineTextures ? "affine" : "perspective-correct");
    }
    if (input().wasActionPressed("CycleVertexSnap"))
    {
        m_vertexSnapIndex = (m_vertexSnapIndex + 1) % kVertexSnapSteps.size();
        const float step = kVertexSnapSteps[m_vertexSnapIndex];
        RM_LOG_INFO("Runtime", "Vertex snapping: {}",
                    step == 0.0f ? std::string("off") : std::format("{} internal pixels", step));
    }
    if (input().wasActionPressed("ToggleVertexPrecision"))
    {
        m_lowVertexPrecision = !m_lowVertexPrecision;
        RM_LOG_INFO("Runtime", "Vertex precision: {}",
                    m_lowVertexPrecision ? std::format("{} m", kVertexPrecision) : std::string("full"));
    }
    if (input().wasActionPressed("CycleColorDepth"))
    {
        m_colorBitsIndex = (m_colorBitsIndex + 1) % kColorBits.size();
        const uint32_t bits = kColorBits[m_colorBitsIndex];
        RM_LOG_INFO("Runtime", "Colour depth: {}",
                    bits == 0 ? std::string("full") : std::format("{} bits per channel", bits));
    }
    if (input().wasActionPressed("ToggleDithering"))
    {
        m_dithering = !m_dithering;
        RM_LOG_INFO("Runtime", "Dithering {}", m_dithering ? "on" : "off");
    }
    if (input().wasActionPressed("ToggleFog"))
    {
        m_showFog = !m_showFog;
        RM_LOG_INFO("Runtime", "Fog {}", m_showFog ? "on" : "off");
    }
    if (input().wasActionPressed("CycleDepthPrecision"))
    {
        m_depthPrecisionIndex = (m_depthPrecisionIndex + 1) % kDepthPrecisions.size();
        const float step = kDepthPrecisions[m_depthPrecisionIndex];
        RM_LOG_INFO("Runtime", "Depth precision: {}", step == 0.0f ? std::string("full") : std::format("{} m", step));
    }

    m_secondsSinceStats += deltaSeconds;
    if (m_secondsSinceStats >= kStatsRefreshSeconds)
    {
        m_secondsSinceStats = 0.0f;
        const RendererStats& stats = renderer().stats();
        constexpr double kBytesPerMegabyte = 1024.0 * 1024.0;
        window().setTitle(std::format("{} | {:.2f} ms CPU | {:.2f} ms GPU | {} draws | {:.1f}k triangles | {:.0f} MB",
                                      kWindowTitle, stats.cpuMilliseconds, stats.gpuMilliseconds, stats.drawCalls,
                                      static_cast<double>(stats.triangles) / 1000.0,
                                      static_cast<double>(stats.textureBytes + stats.bufferBytes) / kBytesPerMegabyte));
    }
}

void RuntimeApplication::onRender(FrameView& frame)
{
    m_showcase.buildFrame(frame);
    RenderSettings& settings = frame.settings;
    settings.lightingMode = m_lightingMode;
    settings.debugView = kDebugViews[m_debugViewIndex];
    settings.internalHeight = kInternalHeights[m_internalHeightIndex];
    settings.upscaleFilter = kUpscaleModes[m_upscaleModeIndex].filter;
    settings.integerScaling = kUpscaleModes[m_upscaleModeIndex].integerScaling;
    settings.textureFilter = kTextureFilters[m_textureFilterIndex];
    settings.affineTextureMapping = m_affineTextures ? 1.0f : 0.0f;
    settings.vertexSnapPixels = kVertexSnapSteps[m_vertexSnapIndex];
    settings.vertexPrecision = m_lowVertexPrecision ? kVertexPrecision : 0.0f;
    settings.colorBitsPerChannel = kColorBits[m_colorBitsIndex];
    settings.dithering = m_dithering;
    settings.depthPrecision = kDepthPrecisions[m_depthPrecisionIndex];
    if (m_showFog)
    {
        settings.fog = kShowcaseFog;
    }
    if (!m_showSky)
    {
        frame.sky.reset();
    }
    if (!m_showShadows)
    {
        settings.shadows.reset();
    }
}

} // namespace rm
