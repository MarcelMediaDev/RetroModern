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

constexpr glm::vec4 kBackground{0.08f, 0.08f, 0.1f, 1.0f};
constexpr glm::vec4 kAlternateBackground{0.18f, 0.12f, 0.24f, 1.0f};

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
    map.bindAction("ToggleBackground", Key::Space);
    map.bindAction("ToggleBackground", GamepadButton::South);

    RM_LOG_INFO("Runtime", "Press Space (or gamepad A/Cross) to toggle the background, Escape to quit");
    return m_showcase.create(renderer());
}

void RuntimeApplication::onUpdate(float deltaSeconds)
{
    m_showcase.update(deltaSeconds);
    if (input().wasActionPressed("Quit"))
    {
        requestQuit();
    }
    if (input().wasActionPressed("ToggleBackground"))
    {
        m_alternateBackground = !m_alternateBackground;
        setClearColor(m_alternateBackground ? kAlternateBackground : kBackground);
        RM_LOG_INFO("Runtime", "Background toggled");
    }
}

void RuntimeApplication::onRender(FrameView& frame)
{
    m_showcase.buildFrame(frame);
}

} // namespace rm
