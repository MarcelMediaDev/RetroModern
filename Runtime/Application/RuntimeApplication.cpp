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

    RM_LOG_INFO("Runtime", "Press Space (or gamepad A/Cross) to toggle the sky, Escape to quit");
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
}

void RuntimeApplication::onRender(FrameView& frame)
{
    m_showcase.buildFrame(frame);
    if (!m_showSky)
    {
        frame.sky.reset();
    }
}

} // namespace rm
