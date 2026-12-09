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

    RM_LOG_INFO("Runtime", "Press Space (gamepad A/Cross) to toggle the sky, L (gamepad X/Square) to switch "
                           "per-pixel/per-vertex lighting, K (gamepad Y/Triangle) to toggle shadows, Tab (gamepad "
                           "right shoulder) to cycle debug views, Escape to quit");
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
    frame.lightingMode = m_lightingMode;
    frame.debugView = kDebugViews[m_debugViewIndex];
    if (!m_showSky)
    {
        frame.sky.reset();
    }
    if (!m_showShadows)
    {
        frame.shadows.reset();
    }
}

} // namespace rm
