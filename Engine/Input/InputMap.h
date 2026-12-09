// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Input/InputMap.h
//  Description: Maps named actions ("Jump", "Interact") and axes ("MoveX") to physical controls. Gameplay code asks
//               about actions instead of specific keys, so players can rebind controls.
// =====================================================================================================================

#pragma once

#include "Engine/Input/InputState.h"
#include "Engine/Input/InputTypes.h"

#include <functional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <variant>
#include <vector>

namespace rm
{

using ButtonBinding = std::variant<Key, MouseButton, GamepadButton>;

// Two keys forming an axis: negative gives -1, positive gives +1, both or neither give 0.
struct KeyAxisBinding
{
    Key negative = Key::Unknown;
    Key positive = Key::Unknown;
};

struct GamepadAxisBinding
{
    GamepadAxis axis = GamepadAxis::LeftX;
    // Values with magnitude below the dead zone read as 0; the remaining range is rescaled to reach +/-1.
    float deadZone = 0.2f;
    bool invert = false;
};

using AxisBinding = std::variant<KeyAxisBinding, GamepadAxisBinding>;

class InputMap
{
public:
    void bindAction(std::string_view action, ButtonBinding binding);
    void bindAxis(std::string_view axis, AxisBinding binding);
    void clear();

    [[nodiscard]] bool hasAction(std::string_view action) const;
    [[nodiscard]] bool hasAxis(std::string_view axis) const;

    // True while any binding of the action is held.
    [[nodiscard]] bool isActionDown(const InputState& state, std::string_view action) const;
    // True on the frame any binding of the action went down.
    [[nodiscard]] bool wasActionPressed(const InputState& state, std::string_view action) const;
    // True on the frame any binding of the action went up.
    [[nodiscard]] bool wasActionReleased(const InputState& state, std::string_view action) const;
    // Sum of all axis bindings, clamped to [-1, 1].
    [[nodiscard]] float axisValue(const InputState& state, std::string_view axis) const;

private:
    struct StringHash
    {
        using is_transparent = void;
        [[nodiscard]] std::size_t operator()(std::string_view text) const
        {
            return std::hash<std::string_view>{}(text);
        }
    };

    template <typename Value>
    using NameMap = std::unordered_map<std::string, Value, StringHash, std::equal_to<>>;

    const std::vector<ButtonBinding>* findAction(std::string_view action) const;
    void warnUnknown(std::string_view kind, std::string_view name) const;

    NameMap<std::vector<ButtonBinding>> m_actions;
    NameMap<std::vector<AxisBinding>> m_axes;
    mutable std::unordered_set<std::string, StringHash, std::equal_to<>> m_reportedUnknown;
};

} // namespace rm
