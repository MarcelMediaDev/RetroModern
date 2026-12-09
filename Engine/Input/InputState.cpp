// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Input/InputState.cpp
//  Description: Implementation of the per-frame input snapshot.
// =====================================================================================================================

#include "Engine/Input/InputState.h"

#include <algorithm>

namespace rm
{

void InputState::beginFrame()
{
    m_previousKeys = m_keys;
    m_previousMouseButtons = m_mouseButtons;
    m_previousGamepadButtons = m_gamepadButtons;
    m_mouseDelta = glm::vec2(0.0f);
    m_mouseWheel = glm::vec2(0.0f);
}

void InputState::releaseAll()
{
    m_keys.reset();
    m_mouseButtons.reset();
    m_gamepadButtons.reset();
    m_gamepadAxes.fill(0.0f);
}

void InputState::setKey(Key key, bool down)
{
    if (key != Key::Unknown && key != Key::Count)
    {
        m_keys.set(enumIndex(key), down);
    }
}

void InputState::setMouseButton(MouseButton button, bool down)
{
    if (button != MouseButton::Count)
    {
        m_mouseButtons.set(enumIndex(button), down);
    }
}

void InputState::setMousePosition(glm::vec2 position)
{
    m_mousePosition = position;
}

void InputState::addMouseDelta(glm::vec2 delta)
{
    m_mouseDelta += delta;
}

void InputState::addMouseWheel(glm::vec2 delta)
{
    m_mouseWheel += delta;
}

void InputState::setGamepadConnected(bool connected)
{
    m_gamepadConnected = connected;
    if (!connected)
    {
        m_gamepadButtons.reset();
        m_gamepadAxes.fill(0.0f);
    }
}

void InputState::setGamepadButton(GamepadButton button, bool down)
{
    if (button != GamepadButton::Count)
    {
        m_gamepadButtons.set(enumIndex(button), down);
    }
}

void InputState::setGamepadAxis(GamepadAxis axis, float value)
{
    if (axis != GamepadAxis::Count)
    {
        m_gamepadAxes[enumIndex(axis)] = std::clamp(value, -1.0f, 1.0f);
    }
}

bool InputState::isKeyDown(Key key) const
{
    return key != Key::Count && m_keys.test(enumIndex(key));
}

bool InputState::wasKeyPressed(Key key) const
{
    return key != Key::Count && m_keys.test(enumIndex(key)) && !m_previousKeys.test(enumIndex(key));
}

bool InputState::wasKeyReleased(Key key) const
{
    return key != Key::Count && !m_keys.test(enumIndex(key)) && m_previousKeys.test(enumIndex(key));
}

bool InputState::isMouseButtonDown(MouseButton button) const
{
    return button != MouseButton::Count && m_mouseButtons.test(enumIndex(button));
}

bool InputState::wasMouseButtonPressed(MouseButton button) const
{
    return button != MouseButton::Count && m_mouseButtons.test(enumIndex(button)) &&
           !m_previousMouseButtons.test(enumIndex(button));
}

bool InputState::wasMouseButtonReleased(MouseButton button) const
{
    return button != MouseButton::Count && !m_mouseButtons.test(enumIndex(button)) &&
           m_previousMouseButtons.test(enumIndex(button));
}

bool InputState::isGamepadButtonDown(GamepadButton button) const
{
    return button != GamepadButton::Count && m_gamepadButtons.test(enumIndex(button));
}

bool InputState::wasGamepadButtonPressed(GamepadButton button) const
{
    return button != GamepadButton::Count && m_gamepadButtons.test(enumIndex(button)) &&
           !m_previousGamepadButtons.test(enumIndex(button));
}

bool InputState::wasGamepadButtonReleased(GamepadButton button) const
{
    return button != GamepadButton::Count && !m_gamepadButtons.test(enumIndex(button)) &&
           m_previousGamepadButtons.test(enumIndex(button));
}

float InputState::gamepadAxis(GamepadAxis axis) const
{
    return axis == GamepadAxis::Count ? 0.0f : m_gamepadAxes[enumIndex(axis)];
}

} // namespace rm
