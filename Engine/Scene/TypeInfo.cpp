// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Scene/TypeInfo.cpp
//  Description: Property value type checks, lookups and validation of described structs.
// =====================================================================================================================

#include "Engine/Scene/TypeInfo.h"

#include <algorithm>
#include <cmath>

namespace rm
{

namespace
{

Result<void> checkNumber(const TypeInfo& type, const PropertyInfo& property, float value)
{
    if (!std::isfinite(value))
    {
        return makeError(ErrorCode::InvalidArgument, "{}.{} is not a finite number", type.name, property.name);
    }
    if (property.minimum && value < *property.minimum)
    {
        return makeError(ErrorCode::InvalidArgument, "{}.{} is {}, below the minimum {}", type.name, property.name,
                         value, *property.minimum);
    }
    if (property.maximum && value > *property.maximum)
    {
        return makeError(ErrorCode::InvalidArgument, "{}.{} is {}, above the maximum {}", type.name, property.name,
                         value, *property.maximum);
    }
    return {};
}

Result<void> checkProperty(const TypeInfo& type, const PropertyInfo& property, const PropertyValue& value)
{
    switch (property.type)
    {
    case PropertyType::Bool:
    case PropertyType::String:
    case PropertyType::Guid:
        return {};
    case PropertyType::Int:
        return checkNumber(type, property, static_cast<float>(std::get<int32_t>(value)));
    case PropertyType::Float:
        return checkNumber(type, property, std::get<float>(value));
    case PropertyType::Vec3:
    case PropertyType::Color:
        for (int axis = 0; axis < 3; ++axis)
        {
            if (Result<void> checked = checkNumber(type, property, std::get<glm::vec3>(value)[axis]); !checked)
            {
                return checked;
            }
        }
        return {};
    case PropertyType::Quat:
    {
        const glm::quat& rotation = std::get<glm::quat>(value);
        if (!std::isfinite(rotation.x) || !std::isfinite(rotation.y) || !std::isfinite(rotation.z) ||
            !std::isfinite(rotation.w) || glm::length(rotation) < 1e-6f)
        {
            return makeError(ErrorCode::InvalidArgument, "{}.{} is not a valid rotation", type.name, property.name);
        }
        return {};
    }
    case PropertyType::Table:
        for (const auto& [name, entry] : std::get<ValueTable>(value))
        {
            if (const double* number = std::get_if<double>(&entry); number != nullptr && !std::isfinite(*number))
            {
                return makeError(ErrorCode::InvalidArgument, "{}.{}[{}] is not a finite number", type.name,
                                 property.name, name);
            }
        }
        return {};
    case PropertyType::Enum:
        if (property.findEnumOption(std::get<int32_t>(value)) == nullptr)
        {
            return makeError(ErrorCode::InvalidArgument, "{}.{} has no option with the value {}", type.name,
                             property.name, std::get<int32_t>(value));
        }
        return {};
    }
    return {};
}

} // namespace

bool holdsType(const PropertyValue& value, PropertyType type)
{
    switch (type)
    {
    case PropertyType::Bool:
        return std::holds_alternative<bool>(value);
    case PropertyType::Int:
    case PropertyType::Enum:
        return std::holds_alternative<int32_t>(value);
    case PropertyType::Float:
        return std::holds_alternative<float>(value);
    case PropertyType::Vec3:
    case PropertyType::Color:
        return std::holds_alternative<glm::vec3>(value);
    case PropertyType::Quat:
        return std::holds_alternative<glm::quat>(value);
    case PropertyType::String:
        return std::holds_alternative<std::string>(value);
    case PropertyType::Guid:
        return std::holds_alternative<Guid>(value);
    case PropertyType::Table:
        return std::holds_alternative<ValueTable>(value);
    }
    return false;
}

const EnumOption* PropertyInfo::findEnumOption(std::string_view optionName) const
{
    const auto found = std::ranges::find(enumOptions, optionName, &EnumOption::name);
    return found == enumOptions.end() ? nullptr : &*found;
}

const EnumOption* PropertyInfo::findEnumOption(int32_t optionValue) const
{
    const auto found = std::ranges::find(enumOptions, optionValue, &EnumOption::value);
    return found == enumOptions.end() ? nullptr : &*found;
}

const PropertyInfo* TypeInfo::findProperty(std::string_view propertyName) const
{
    const auto found = std::ranges::find(properties, propertyName, &PropertyInfo::name);
    return found == properties.end() ? nullptr : &*found;
}

Result<void> TypeInfo::check(const void* object) const
{
    for (const PropertyInfo& property : properties)
    {
        if (Result<void> checked = checkProperty(*this, property, property.get(object)); !checked)
        {
            return checked;
        }
    }
    return validate ? validate(object) : Result<void>{};
}

} // namespace rm
