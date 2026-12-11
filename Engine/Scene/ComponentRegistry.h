// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Scene/ComponentRegistry.h
//  Description: Registry of component and settings metadata, filled with a typed builder from member pointers.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Assert.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/TypeInfo.h"

#include <memory>
#include <string>
#include <string_view>
#include <type_traits>
#include <typeindex>
#include <unordered_map>
#include <utility>
#include <vector>

namespace rm
{

struct TypeDescription
{
    std::string name; // the key in files, unique among components and among settings types
    std::string displayName;
    std::string description;
    std::string category;
    std::string docLink;
};

struct PropertyOptions
{
    std::string tooltip;
    std::optional<float> minimum;
    std::optional<float> maximum;
    bool color = false; // a glm::vec3 member is a linear colour
    bool serialized = true;
};

// Adds properties to one TypeInfo. Returned by ComponentRegistry::addComponent() and addType().
template <typename T>
class TypeBuilder
{
public:
    explicit TypeBuilder(TypeInfo& info)
        : m_info(info)
    {
    }

    // For bool, int32_t, float, glm::vec3, glm::quat, std::string and Guid members.
    template <typename Member>
        requires(!std::is_enum_v<Member>)
    TypeBuilder& property(std::string name, std::string displayName, Member T::* member, PropertyOptions options = {})
    {
        PropertyInfo& property = addProperty(std::move(name), std::move(displayName), std::move(options));
        property.type = propertyTypeOf<Member>(property.type == PropertyType::Color);
        property.get = [member](const void* object) { return PropertyValue(static_cast<const T*>(object)->*member); };
        property.set = [member, type = property.type](void* object, const PropertyValue& value)
        {
            RM_ASSERT(holdsType(value, type), "Property value has the wrong type");
            static_cast<T*>(object)->*member = std::get<Member>(value);
        };
        property.defaultValue = property.get(&m_default);
        return *this;
    }

    // For enum members; `options` names every value.
    template <typename Enum>
        requires std::is_enum_v<Enum>
    TypeBuilder& enumProperty(std::string name, std::string displayName, Enum T::* member,
                              std::vector<EnumOption> enumOptions, PropertyOptions options = {})
    {
        PropertyInfo& property = addProperty(std::move(name), std::move(displayName), std::move(options));
        property.type = PropertyType::Enum;
        property.enumOptions = std::move(enumOptions);
        property.get = [member](const void* object)
        { return PropertyValue(static_cast<int32_t>(static_cast<const T*>(object)->*member)); };
        property.set = [member](void* object, const PropertyValue& value)
        {
            RM_ASSERT(holdsType(value, PropertyType::Enum), "Property value has the wrong type");
            static_cast<T*>(object)->*member = static_cast<Enum>(std::get<int32_t>(value));
        };
        property.defaultValue = property.get(&m_default);
        return *this;
    }

    // A rule involving several properties, checked after the per-property limits.
    TypeBuilder& validate(std::function<Result<void>(const T&)> rule)
    {
        m_info.validate = [rule = std::move(rule)](const void* object) { return rule(*static_cast<const T*>(object)); };
        return *this;
    }

private:
    PropertyInfo& addProperty(std::string name, std::string displayName, PropertyOptions options)
    {
        RM_ASSERT(m_info.findProperty(name) == nullptr, "Property registered twice");
        PropertyInfo& property = m_info.properties.emplace_back();
        property.name = std::move(name);
        property.displayName = std::move(displayName);
        property.tooltip = std::move(options.tooltip);
        property.minimum = options.minimum;
        property.maximum = options.maximum;
        property.serialized = options.serialized;
        property.type = options.color ? PropertyType::Color : PropertyType::Float;
        return property;
    }

    template <typename Member>
    static constexpr PropertyType propertyTypeOf(bool color)
    {
        if constexpr (std::is_same_v<Member, bool>)
        {
            return PropertyType::Bool;
        }
        else if constexpr (std::is_same_v<Member, int32_t>)
        {
            return PropertyType::Int;
        }
        else if constexpr (std::is_same_v<Member, float>)
        {
            return PropertyType::Float;
        }
        else if constexpr (std::is_same_v<Member, glm::vec3>)
        {
            return color ? PropertyType::Color : PropertyType::Vec3;
        }
        else if constexpr (std::is_same_v<Member, glm::quat>)
        {
            return PropertyType::Quat;
        }
        else if constexpr (std::is_same_v<Member, std::string>)
        {
            return PropertyType::String;
        }
        else if constexpr (std::is_same_v<Member, ValueTable>)
        {
            return PropertyType::Table;
        }
        else
        {
            static_assert(std::is_same_v<Member, Guid>, "Unsupported property type");
            return PropertyType::Guid;
        }
    }

    TypeInfo& m_info;
    T m_default{};
};

class ComponentRegistry
{
public:
    // Registers component T under description.name (asserts that the name and type are new).
    template <typename T>
    TypeBuilder<T> addComponent(TypeDescription description)
    {
        RM_ASSERT(findComponent(description.name) == nullptr && findComponent<T>() == nullptr,
                  "Component registered twice");
        auto& info = *m_components.emplace_back(std::make_unique<ComponentInfo>());
        info.type = makeTypeInfo(std::move(description));
        info.sceneManaged = SceneManagedComponent<T>;
        info.has = [](const GameObject& object) { return object.hasComponent<T>(); };
        info.add = [](GameObject& object [[maybe_unused]])
        {
            if constexpr (!SceneManagedComponent<T>)
            {
                object.addComponent<T>();
            }
        };
        info.remove = [](GameObject& object [[maybe_unused]])
        {
            if constexpr (!SceneManagedComponent<T>)
            {
                object.removeComponent<T>();
            }
        };
        info.get = [](GameObject& object) -> void* { return &object.getComponent<T>(); };
        info.getConst = [](const GameObject& object) -> const void* { return &object.getComponent<T>(); };
        m_componentsByType.emplace(std::type_index(typeid(T)), &info);
        return TypeBuilder<T>(info.type);
    }

    // Registers a settings struct that is not a component (e.g. SkySettings in the scene environment).
    template <typename T>
    TypeBuilder<T> addType(TypeDescription description)
    {
        RM_ASSERT(findType<T>() == nullptr, "Type registered twice");
        auto& info = *m_types.emplace_back(std::make_unique<TypeInfo>(makeTypeInfo(std::move(description))));
        m_typesByType.emplace(std::type_index(typeid(T)), &info);
        return TypeBuilder<T>(info);
    }

    [[nodiscard]] const ComponentInfo* findComponent(std::string_view name) const;

    template <typename T>
    [[nodiscard]] const ComponentInfo* findComponent() const
    {
        const auto found = m_componentsByType.find(std::type_index(typeid(T)));
        return found == m_componentsByType.end() ? nullptr : found->second;
    }

    template <typename T>
    [[nodiscard]] const TypeInfo* findType() const
    {
        const auto found = m_typesByType.find(std::type_index(typeid(T)));
        return found == m_typesByType.end() ? nullptr : found->second;
    }

    // In registration order.
    [[nodiscard]] std::vector<const ComponentInfo*> components() const;

    // Gives `target` every registered component of `source` (adding missing ones) with all property values copied,
    // and the unknown components kept from a file. Components `target` has beyond those are left alone.
    void copyComponents(const GameObject& source, GameObject& target) const;

private:
    [[nodiscard]] static TypeInfo makeTypeInfo(TypeDescription description);

    std::vector<std::unique_ptr<ComponentInfo>> m_components;
    std::unordered_map<std::type_index, const ComponentInfo*> m_componentsByType;
    std::vector<std::unique_ptr<TypeInfo>> m_types;
    std::unordered_map<std::type_index, const TypeInfo*> m_typesByType;
};

// Registers Metadata, Transform, MeshRenderer, Camera and Light, and the Sky and Fog settings types.
void registerSceneTypes(ComponentRegistry& registry);

} // namespace rm
