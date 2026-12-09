// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Input/InputState.h
//  Description: Per-frame snapshot of keyboard, mouse and gamepad state. Keeps the previous frame so code can ask
//               whether a control was pressed or released this frame. Independent of SDL and fully unit-testable.
// =====================================================================================================================

#pragma once

#include "Engine/Input/InputTypes.h"

#include <glm/vec2.hpp>

#include <array>
#include <bitset>

namespace rm
{

class InputState
{
public:
    // Call once at the start of each frame, before new events are applied.
    void beginFrame();

    // Releases everything, e.g. when the window loses focus, so no control stays stuck down.
    void releaseAll();

    void setKey(Key key, bool down);
    void setMouseButton(MouseButton button, bool down);
    void setMousePosition(glm::vec2 position);
    void addMouseDelta(glm::vec2 delta);
    void addMouseWheel(glm::vec2 delta);

    void setGamepadConnected(bool connected);
    void setGamepadButton(GamepadButton button, bool down);
    // Sticks are in [-1, 1] (+Y is down, as reported by the device); triggers are in [0, 1].
    void setGamepadAxis(GamepadAxis axis, float value);

    [[nodiscard]] bool isKeyDown(Key key) const;
    [[nodiscard]] bool wasKeyPressed(Key key) const;
    [[nodiscard]] bool wasKeyReleased(Key key) const;

    [[nodiscard]] bool isMouseButtonDown(MouseButton button) const;
    [[nodiscard]] bool wasMouseButtonPressed(MouseButton button) const;
    [[nodiscard]] bool wasMouseButtonReleased(MouseButton button) const;
    [[nodiscard]] glm::vec2 mousePosition() const { return m_mousePosition; }
    [[nodiscard]] glm::vec2 mouseDelta() const { return m_mouseDelta; }
    [[nodiscard]] glm::vec2 mouseWheel() const { return m_mouseWheel; }

    [[nodiscard]] bool isGamepadConnected() const { return m_gamepadConnected; }
    [[nodiscard]] bool isGamepadButtonDown(GamepadButton button) const;
    [[nodiscard]] bool wasGamepadButtonPressed(GamepadButton button) const;
    [[nodiscard]] bool wasGamepadButtonReleased(GamepadButton button) const;
    [[nodiscard]] float gamepadAxis(GamepadAxis axis) const;

private:
    std::bitset<enumCount<Key>()> m_keys;
    std::bitset<enumCount<Key>()> m_previousKeys;
    std::bitset<enumCount<MouseButton>()> m_mouseButtons;
    std::bitset<enumCount<MouseButton>()> m_previousMouseButtons;
    std::bitset<enumCount<GamepadButton>()> m_gamepadButtons;
    std::bitset<enumCount<GamepadButton>()> m_previousGamepadButtons;
    std::array<float, enumCount<GamepadAxis>()> m_gamepadAxes{};
    glm::vec2 m_mousePosition{0.0f};
    glm::vec2 m_mouseDelta{0.0f};
    glm::vec2 m_mouseWheel{0.0f};
    bool m_gamepadConnected = false;
};

} // namespace rm
