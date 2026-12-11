// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Scene/TypeInfo.h
//  Description: Metadata describing a component or settings struct and its properties, used by the serializer and
//               (from Phase 5) the inspector, with type-erased property access and validation.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Guid.h"
#include "Engine/Core/Result.h"

#include <glm/gtc/quaternion.hpp>
#include <glm/vec3.hpp>

#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace rm
{

class GameObject;

enum class PropertyType : uint8_t
{
    Bool,
    Int,
    Float,
    Vec3,
    Color, // linear RGB, stored as a vec3
    Quat,
    String,
    Guid,
    Enum,  // stored as its underlying value in an int32_t
    Table, // named values (a script's settings), stored as a ValueTable
};

// One value of a Table property.
using TableValue = std::variant<bool, double, std::string>;
// The entries of a Table property by name.
using ValueTable = std::map<std::string, TableValue>;

// The alternative a property type uses: Bool -> bool, Int and Enum -> int32_t, Float -> float, Vec3 and Color ->
// glm::vec3, Quat -> glm::quat, String -> std::string, Guid -> Guid, Table -> ValueTable.
using PropertyValue = std::variant<bool, int32_t, float, glm::vec3, glm::quat, std::string, Guid, ValueTable>;

[[nodiscard]] bool holdsType(const PropertyValue& value, PropertyType type);

struct EnumOption
{
    std::string name; // written to files, e.g. "Spot"
    int32_t value = 0;
};

struct PropertyInfo
{
    std::string name; // the key in files, camelCase
    std::string displayName;
    std::string tooltip;
    PropertyType type = PropertyType::Float;
    // Inclusive limits for Int, Float and every component of Vec3 and Color.
    std::optional<float> minimum;
    std::optional<float> maximum;
    std::vector<EnumOption> enumOptions; // Enum only
    bool serialized = true;
    PropertyValue defaultValue; // the value in a default-constructed struct

    // Read and write the property of a struct of the described type.
    std::function<PropertyValue(const void* object)> get;
    // Asserts that `value` holds the alternative of `type`.
    std::function<void(void* object, const PropertyValue& value)> set;

    [[nodiscard]] const EnumOption* findEnumOption(std::string_view optionName) const;
    [[nodiscard]] const EnumOption* findEnumOption(int32_t optionValue) const;
};

struct TypeInfo
{
    std::string name; // the key in files, e.g. "Light"
    std::string displayName;
    std::string description;
    std::string category;
    std::string docLink; // a heading in the documentation, e.g. "Documentation/Developer/Scene.md#drawing-a-scene"
    std::vector<PropertyInfo> properties;
    // Rules that involve more than one property (e.g. near < far). Empty when there are none.
    std::function<Result<void>(const void* object)> validate;

    [[nodiscard]] const PropertyInfo* findProperty(std::string_view propertyName) const;

    // Checks every property against its limits and enum options, that floats are finite, and `validate`.
    [[nodiscard]] Result<void> check(const void* object) const;
};

// A TypeInfo plus the operations on a GameObject's component of that type.
struct ComponentInfo
{
    TypeInfo type;
    // Scene-managed components (e.g. Metadata) exist on every object; `add` and `remove` do nothing for them.
    bool sceneManaged = false;

    std::function<bool(const GameObject& object)> has;
    // Adds the component with its default value.
    std::function<void(GameObject& object)> add;
    std::function<void(GameObject& object)> remove;
    // The component of an object that has it, as the `object` argument of the property accessors.
    std::function<void*(GameObject& object)> get;
    std::function<const void*(const GameObject& object)> getConst;
};

} // namespace rm
