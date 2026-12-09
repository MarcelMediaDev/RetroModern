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

namespace rm
{

namespace
{

ApplicationDesc runtimeDesc()
{
    ApplicationDesc desc;
    desc.name = "RetroModernRuntime";
    desc.window.title = "RetroModern Runtime";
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

    RM_LOG_INFO("Runtime", "Press Space (gamepad A/Cross) to toggle the sky, L (gamepad X/Square) to switch "
                           "per-pixel/per-vertex lighting, K (gamepad Y/Triangle) to toggle shadows, Escape to quit");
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
}

void RuntimeApplication::onRender(FrameView& frame)
{
    m_showcase.buildFrame(frame);
    frame.lightingMode = m_lightingMode;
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
