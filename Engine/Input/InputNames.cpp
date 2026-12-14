// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/Input/InputNames.cpp
//  Description: Implementation of the key and mouse button names.
// =====================================================================================================================

#include "Engine/Input/InputNames.h"

#include <algorithm>
#include <cctype>
#include <iterator>
#include <span>

namespace rm
{

namespace
{

template <typename Value>
struct Named
{
    std::string_view name;
    Value value;
};

constexpr Named<Key> kKeys[] = {
    {"A", Key::A},
    {"B", Key::B},
    {"C", Key::C},
    {"D", Key::D},
    {"E", Key::E},
    {"F", Key::F},
    {"G", Key::G},
    {"H", Key::H},
    {"I", Key::I},
    {"J", Key::J},
    {"K", Key::K},
    {"L", Key::L},
    {"M", Key::M},
    {"N", Key::N},
    {"O", Key::O},
    {"P", Key::P},
    {"Q", Key::Q},
    {"R", Key::R},
    {"S", Key::S},
    {"T", Key::T},
    {"U", Key::U},
    {"V", Key::V},
    {"W", Key::W},
    {"X", Key::X},
    {"Y", Key::Y},
    {"Z", Key::Z},
    {"Num0", Key::Num0},
    {"Num1", Key::Num1},
    {"Num2", Key::Num2},
    {"Num3", Key::Num3},
    {"Num4", Key::Num4},
    {"Num5", Key::Num5},
    {"Num6", Key::Num6},
    {"Num7", Key::Num7},
    {"Num8", Key::Num8},
    {"Num9", Key::Num9},
    {"F1", Key::F1},
    {"F2", Key::F2},
    {"F3", Key::F3},
    {"F4", Key::F4},
    {"F5", Key::F5},
    {"F6", Key::F6},
    {"F7", Key::F7},
    {"F8", Key::F8},
    {"F9", Key::F9},
    {"F10", Key::F10},
    {"F11", Key::F11},
    {"F12", Key::F12},
    {"Escape", Key::Escape},
    {"Enter", Key::Enter},
    {"Tab", Key::Tab},
    {"Backspace", Key::Backspace},
    {"Space", Key::Space},
    {"Minus", Key::Minus},
    {"Equals", Key::Equals},
    {"LeftBracket", Key::LeftBracket},
    {"RightBracket", Key::RightBracket},
    {"Backslash", Key::Backslash},
    {"Semicolon", Key::Semicolon},
    {"Apostrophe", Key::Apostrophe},
    {"Grave", Key::Grave},
    {"Comma", Key::Comma},
    {"Period", Key::Period},
    {"Slash", Key::Slash},
    {"CapsLock", Key::CapsLock},
    {"Insert", Key::Insert},
    {"Delete", Key::Delete},
    {"Home", Key::Home},
    {"End", Key::End},
    {"PageUp", Key::PageUp},
    {"PageDown", Key::PageDown},
    {"Right", Key::Right},
    {"Left", Key::Left},
    {"Down", Key::Down},
    {"Up", Key::Up},
    {"LeftShift", Key::LeftShift},
    {"RightShift", Key::RightShift},
    {"LeftCtrl", Key::LeftCtrl},
    {"RightCtrl", Key::RightCtrl},
    {"LeftAlt", Key::LeftAlt},
    {"RightAlt", Key::RightAlt},
};

// Every key but Unknown has a name.
static_assert(std::size(kKeys) == enumCount<Key>() - 1);

constexpr Named<MouseButton> kMouseButtons[] = {
    {"Left", MouseButton::Left}, {"Middle", MouseButton::Middle}, {"Right", MouseButton::Right},
    {"X1", MouseButton::X1},     {"X2", MouseButton::X2},
};

static_assert(std::size(kMouseButtons) == enumCount<MouseButton>());

constexpr Named<GamepadButton> kGamepadButtons[] = {
    {"South", GamepadButton::South}, {"East", GamepadButton::East}, {"West", GamepadButton::West},
    {"North", GamepadButton::North}, {"Back", GamepadButton::Back}, {"Guide", GamepadButton::Guide},
    {"Start", GamepadButton::Start}, {"LeftStick", GamepadButton::LeftStick},
    {"RightStick", GamepadButton::RightStick}, {"LeftShoulder", GamepadButton::LeftShoulder},
    {"RightShoulder", GamepadButton::RightShoulder}, {"DpadUp", GamepadButton::DpadUp},
    {"DpadDown", GamepadButton::DpadDown}, {"DpadLeft", GamepadButton::DpadLeft},
    {"DpadRight", GamepadButton::DpadRight},
};

static_assert(std::size(kGamepadButtons) == enumCount<GamepadButton>());

bool sameIgnoringCase(std::string_view a, std::string_view b)
{
    return std::ranges::equal(a, b, [](unsigned char left, unsigned char right)
                              { return std::tolower(left) == std::tolower(right); });
}

template <typename Value>
std::optional<Value> find(std::span<const Named<Value>> table, std::string_view name)
{
    const auto found =
        std::ranges::find_if(table, [name](const Named<Value>& entry) { return sameIgnoringCase(entry.name, name); });
    return found != table.end() ? std::optional<Value>(found->value) : std::nullopt;
}

} // namespace

std::optional<Key> keyFromName(std::string_view name)
{
    return find<Key>(kKeys, name);
}

std::optional<MouseButton> mouseButtonFromName(std::string_view name)
{
    return find<MouseButton>(kMouseButtons, name);
}

std::optional<GamepadButton> gamepadButtonFromName(std::string_view name)
{
    return find<GamepadButton>(kGamepadButtons, name);
}

} // namespace rm
