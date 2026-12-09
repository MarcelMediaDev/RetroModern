// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Input/InputMap.cpp
//  Description: Implementation of named action and axis evaluation.
// =====================================================================================================================

#include "Engine/Input/InputMap.h"

#include "Engine/Core/Log.h"

#include <algorithm>
#include <cmath>

namespace rm
{

namespace
{

template <typename... Callables>
struct Overloaded : Callables...
{
    using Callables::operator()...;
};

bool isDown(const InputState& state, const ButtonBinding& binding)
{
    return std::visit(Overloaded{[&](Key key) { return state.isKeyDown(key); },
                                 [&](MouseButton button) { return state.isMouseButtonDown(button); },
                                 [&](GamepadButton button) { return state.isGamepadButtonDown(button); }},
                      binding);
}

bool wasPressed(const InputState& state, const ButtonBinding& binding)
{
    return std::visit(Overloaded{[&](Key key) { return state.wasKeyPressed(key); },
                                 [&](MouseButton button) { return state.wasMouseButtonPressed(button); },
                                 [&](GamepadButton button) { return state.wasGamepadButtonPressed(button); }},
                      binding);
}

bool wasReleased(const InputState& state, const ButtonBinding& binding)
{
    return std::visit(Overloaded{[&](Key key) { return state.wasKeyReleased(key); },
                                 [&](MouseButton button) { return state.wasMouseButtonReleased(button); },
                                 [&](GamepadButton button) { return state.wasGamepadButtonReleased(button); }},
                      binding);
}

float applyDeadZone(float value, float deadZone)
{
    const float magnitude = std::abs(value);
    if (magnitude < deadZone || deadZone >= 1.0f)
    {
        return 0.0f;
    }
    return std::copysign((magnitude - deadZone) / (1.0f - deadZone), value);
}

float axisContribution(const InputState& state, const AxisBinding& binding)
{
    return std::visit(Overloaded{[&](const KeyAxisBinding& keys)
                                 {
                                     float value = 0.0f;
                                     if (state.isKeyDown(keys.negative))
                                     {
                                         value -= 1.0f;
                                     }
                                     if (state.isKeyDown(keys.positive))
                                     {
                                         value += 1.0f;
                                     }
                                     return value;
                                 },
                                 [&](const GamepadAxisBinding& gamepad)
                                 {
                                     const float value =
                                         applyDeadZone(state.gamepadAxis(gamepad.axis), gamepad.deadZone);
                                     return gamepad.invert ? -value : value;
                                 }},
                      binding);
}

} // namespace

void InputMap::bindAction(std::string_view action, ButtonBinding binding)
{
    auto it = m_actions.find(action);
    if (it == m_actions.end())
    {
        it = m_actions.emplace(std::string(action), std::vector<ButtonBinding>{}).first;
    }
    it->second.push_back(binding);
}

void InputMap::bindAxis(std::string_view axis, AxisBinding binding)
{
    auto it = m_axes.find(axis);
    if (it == m_axes.end())
    {
        it = m_axes.emplace(std::string(axis), std::vector<AxisBinding>{}).first;
    }
    it->second.push_back(binding);
}

void InputMap::clear()
{
    m_actions.clear();
    m_axes.clear();
    m_reportedUnknown.clear();
}

bool InputMap::hasAction(std::string_view action) const
{
    return m_actions.contains(action);
}

bool InputMap::hasAxis(std::string_view axis) const
{
    return m_axes.contains(axis);
}

bool InputMap::isActionDown(const InputState& state, std::string_view action) const
{
    const std::vector<ButtonBinding>* bindings = findAction(action);
    return bindings != nullptr &&
           std::ranges::any_of(*bindings, [&](const ButtonBinding& binding) { return isDown(state, binding); });
}

bool InputMap::wasActionPressed(const InputState& state, std::string_view action) const
{
    const std::vector<ButtonBinding>* bindings = findAction(action);
    return bindings != nullptr &&
           std::ranges::any_of(*bindings, [&](const ButtonBinding& binding) { return wasPressed(state, binding); });
}

bool InputMap::wasActionReleased(const InputState& state, std::string_view action) const
{
    const std::vector<ButtonBinding>* bindings = findAction(action);
    return bindings != nullptr &&
           std::ranges::any_of(*bindings, [&](const ButtonBinding& binding) { return wasReleased(state, binding); });
}

float InputMap::axisValue(const InputState& state, std::string_view axis) const
{
    const auto it = m_axes.find(axis);
    if (it == m_axes.end())
    {
        warnUnknown("axis", axis);
        return 0.0f;
    }

    float value = 0.0f;
    for (const AxisBinding& binding : it->second)
    {
        value += axisContribution(state, binding);
    }
    return std::clamp(value, -1.0f, 1.0f);
}

const std::vector<ButtonBinding>* InputMap::findAction(std::string_view action) const
{
    const auto it = m_actions.find(action);
    if (it == m_actions.end())
    {
        warnUnknown("action", action);
        return nullptr;
    }
    return &it->second;
}

void InputMap::warnUnknown(std::string_view kind, std::string_view name) const
{
    std::string key = std::string(kind) + ":" + std::string(name);
    if (m_reportedUnknown.insert(std::move(key)).second)
    {
        RM_LOG_WARN("Input", "Unknown input {} '{}' was queried; it has no bindings", kind, name);
    }
}

} // namespace rm
