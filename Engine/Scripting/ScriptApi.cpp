// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/Scripting/ScriptApi.cpp
//  Description: Implementation of the script API: rm.scene, rm.time and the Vec3, Quat, GameObject and Transform
//               types.
// =====================================================================================================================

#include "Engine/Scripting/ScriptApi.h"

#include "Engine/Core/FileSystem.h"
#include "Engine/Core/Log.h"
#include "Engine/Scene/ComponentRegistry.h"
#include "Engine/Scene/Components.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Serialization/ProjectSerializer.h"

#include <glm/common.hpp>
#include <glm/geometric.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/trigonometric.hpp>

#include <algorithm>
#include <cmath>
#include <format>
#include <stdexcept>
#include <string>
#include <vector>

namespace rm
{

namespace
{
// What a script holds for the transform of an object.
struct ScriptTransform
{
    ScriptObject object;
};

GameObject resolve(const ScriptObject& object)
{
    GameObject found = object.context->scene->findByGuid(object.id);
    if (!found.isValid())
    {
        throw std::runtime_error("the object was destroyed");
    }
    return found;
}

TransformComponent& transformOf(const ScriptObject& object)
{
    GameObject found = resolve(object);
    if (found.isFolder())
    {
        throw std::runtime_error(std::format("'{}' is a folder and has no transform", found.name()));
    }
    return found.getTransform();
}

const ComponentInfo& findComponent(const ScriptApiContext& context, const std::string& name)
{
    const ComponentInfo* component = context.registry->findComponent(name);
    if (component == nullptr)
    {
        throw std::runtime_error(std::format("there is no component named '{}'", name));
    }
    return *component;
}

const PropertyInfo& findProperty(const ComponentInfo& component, const std::string& name)
{
    const PropertyInfo* property = component.type.findProperty(name);
    if (property == nullptr)
    {
        throw std::runtime_error(std::format("the {} component has no property named '{}'", component.type.name, name));
    }
    return *property;
}

sol::object toLua(sol::this_state state, const PropertyInfo& property, const PropertyValue& value)
{
    sol::state_view lua(state);
    switch (property.type)
    {
    case PropertyType::Bool:
        return sol::make_object(lua, std::get<bool>(value));
    case PropertyType::Int:
        return sol::make_object(lua, std::get<int32_t>(value));
    case PropertyType::Float:
        return sol::make_object(lua, std::get<float>(value));
    case PropertyType::Vec3:
    case PropertyType::Color:
        return sol::make_object(lua, std::get<glm::vec3>(value));
    case PropertyType::Quat:
        return sol::make_object(lua, std::get<glm::quat>(value));
    case PropertyType::String:
        return sol::make_object(lua, std::get<std::string>(value));
    case PropertyType::Guid:
        return sol::make_object(lua,
                                std::get<Guid>(value).isValid() ? std::get<Guid>(value).toString() : std::string());
    case PropertyType::Enum:
    {
        const EnumOption* option = property.findEnumOption(std::get<int32_t>(value));
        return sol::make_object(lua, option != nullptr ? option->name : std::string());
    }
    case PropertyType::Table:
        throw std::runtime_error(
            std::format("'{}' holds named values, which scripts cannot read as a property", property.name));
    }
    throw std::runtime_error("unknown property type");
}

PropertyValue fromLua(const PropertyInfo& property, const sol::object& value)
{
    const auto wrong = [&property](const char* wanted)
    { return std::runtime_error(std::format("'{}' needs {}", property.name, wanted)); };
    switch (property.type)
    {
    case PropertyType::Bool:
        if (value.get_type() != sol::type::boolean)
        {
            throw wrong("true or false");
        }
        return PropertyValue(value.as<bool>());
    case PropertyType::Int:
    {
        if (value.get_type() != sol::type::number || !std::isfinite(value.as<double>()))
        {
            throw wrong("a number");
        }
        return PropertyValue(static_cast<int32_t>(std::lround(std::clamp(value.as<double>(), -2.0e9, 2.0e9))));
    }
    case PropertyType::Float:
        if (value.get_type() != sol::type::number)
        {
            throw wrong("a number");
        }
        return PropertyValue(value.as<float>());
    case PropertyType::Vec3:
    case PropertyType::Color:
        if (!value.is<glm::vec3>())
        {
            throw wrong("a Vec3");
        }
        return PropertyValue(value.as<glm::vec3>());
    case PropertyType::Quat:
        if (!value.is<glm::quat>())
        {
            throw wrong("a Quat");
        }
        return PropertyValue(value.as<glm::quat>());
    case PropertyType::String:
        if (value.get_type() != sol::type::string)
        {
            throw wrong("text");
        }
        return PropertyValue(value.as<std::string>());
    case PropertyType::Guid:
    {
        if (value.get_type() != sol::type::string)
        {
            throw wrong("a GUID as text (or \"\" for none)");
        }
        const std::string text = value.as<std::string>();
        if (text.empty())
        {
            return PropertyValue(Guid{});
        }
        const Result<Guid> id = Guid::parse(text);
        if (!id)
        {
            throw wrong("a GUID of 32 hex digits (or \"\" for none)");
        }
        return PropertyValue(*id);
    }
    case PropertyType::Enum:
    {
        const EnumOption* option =
            value.get_type() == sol::type::string ? property.findEnumOption(value.as<std::string>()) : nullptr;
        if (option == nullptr)
        {
            std::string names;
            for (const EnumOption& candidate : property.enumOptions)
            {
                names += (names.empty() ? "" : ", ") + candidate.name;
            }
            throw std::runtime_error(std::format("'{}' is one of: {}", property.name, names));
        }
        return PropertyValue(option->value);
    }
    case PropertyType::Table:
        throw std::runtime_error(
            std::format("'{}' holds named values, which scripts cannot set as a property", property.name));
    }
    throw std::runtime_error("unknown property type");
}

sol::object getProperty(const ScriptObject& object, const std::string& component, const std::string& property,
                        sol::this_state state)
{
    const ComponentInfo& info = findComponent(*object.context, component);
    const GameObject found = resolve(object);
    if (!info.has(found))
    {
        throw std::runtime_error(std::format("'{}' has no {} component", found.name(), info.type.name));
    }
    const PropertyInfo& info2 = findProperty(info, property);
    return toLua(state, info2, info2.get(info.getConst(found)));
}

void setProperty(const ScriptObject& object, const std::string& component, const std::string& property,
                 const sol::object& value)
{
    const ComponentInfo& info = findComponent(*object.context, component);
    GameObject found = resolve(object);
    if (!info.has(found))
    {
        throw std::runtime_error(std::format("'{}' has no {} component", found.name(), info.type.name));
    }
    const PropertyInfo& target = findProperty(info, property);
    void* data = info.get(found);
    const PropertyValue before = target.get(data);
    target.set(data, fromLua(target, value));
    if (const Result<void> checked = info.type.check(data); !checked)
    {
        target.set(data, before);
        throw std::runtime_error(checked.error().message);
    }
}

// The arguments as text, separated by tabs, as print writes them.
std::string joined(const sol::function& toString, const sol::variadic_args& arguments)
{
    std::string line;
    for (const auto argument : arguments)
    {
        const sol::object value = argument;
        line += (line.empty() ? "" : "\t") + toString(value).get<std::string>();
    }
    return line;
}

sol::optional<ScriptObject> findByName(ScriptApiContext& context, const std::string& name)
{
    Scene& scene = *context.scene;
    std::vector<Guid> pending(scene.rootObjects().rbegin(), scene.rootObjects().rend());
    while (!pending.empty())
    {
        const Guid id = pending.back();
        pending.pop_back();
        const GameObject object = scene.findByGuid(id);
        if (object.name() == name)
        {
            return makeScriptObject(context, id);
        }
        const auto& children = object.getComponent<HierarchyComponent>().children;
        pending.insert(pending.end(), children.rbegin(), children.rend());
    }
    return sol::nullopt;
}

void bindVectors(sol::state& lua)
{
    lua.new_usertype<glm::vec3>(
        "Vec3", sol::call_constructor,
        sol::factories([]() { return glm::vec3(0.0f); }, [](float x, float y, float z) { return glm::vec3(x, y, z); }),
        "x", sol::property([](const glm::vec3& v) { return v.x; }, [](glm::vec3& v, float x) { v.x = x; }), "y",
        sol::property([](const glm::vec3& v) { return v.y; }, [](glm::vec3& v, float y) { v.y = y; }), "z",
        sol::property([](const glm::vec3& v) { return v.z; }, [](glm::vec3& v, float z) { v.z = z; }), "length",
        [](const glm::vec3& v) { return glm::length(v); }, "normalized",
        [](const glm::vec3& v) { return glm::length(v) > 0.0f ? glm::normalize(v) : glm::vec3(0.0f); }, "dot",
        [](const glm::vec3& a, const glm::vec3& b) { return glm::dot(a, b); }, "cross",
        [](const glm::vec3& a, const glm::vec3& b) { return glm::cross(a, b); }, "distanceTo",
        [](const glm::vec3& a, const glm::vec3& b) { return glm::distance(a, b); }, sol::meta_function::addition,
        [](const glm::vec3& a, const glm::vec3& b) { return a + b; }, sol::meta_function::subtraction,
        [](const glm::vec3& a, const glm::vec3& b) { return a - b; }, sol::meta_function::multiplication,
        sol::overload([](const glm::vec3& a, float b) { return a * b; }, [](float a, const glm::vec3& b)
                      { return a * b; }, [](const glm::vec3& a, const glm::vec3& b) { return a * b; }),
        sol::meta_function::division, [](const glm::vec3& a, float b) { return a / b; },
        sol::meta_function::unary_minus, [](const glm::vec3& a) { return -a; }, sol::meta_function::equal_to,
        [](const glm::vec3& a, const glm::vec3& b) { return a == b; }, sol::meta_function::to_string,
        [](const glm::vec3& v) { return std::format("Vec3({}, {}, {})", v.x, v.y, v.z); });

    lua.new_usertype<glm::quat>(
        "Quat", sol::call_constructor, sol::factories([]() { return glm::quat(1.0f, 0.0f, 0.0f, 0.0f); }), "x",
        sol::readonly_property([](const glm::quat& q) { return q.x; }), "y",
        sol::readonly_property([](const glm::quat& q) { return q.y; }), "z",
        sol::readonly_property([](const glm::quat& q) { return q.z; }), "w",
        sol::readonly_property([](const glm::quat& q) { return q.w; }), "fromEuler",
        [](float x, float y, float z) { return glm::quat(glm::radians(glm::vec3(x, y, z))); }, "toEuler",
        [](const glm::quat& q) { return glm::degrees(glm::eulerAngles(q)); }, "inverse",
        [](const glm::quat& q) { return glm::inverse(q); }, sol::meta_function::multiplication,
        sol::overload([](const glm::quat& a, const glm::quat& b) { return a * b; },
                      [](const glm::quat& a, const glm::vec3& b) { return a * b; }),
        sol::meta_function::to_string,
        [](const glm::quat& q) { return std::format("Quat({}, {}, {}, {})", q.x, q.y, q.z, q.w); });
}

sol::usertype<ScriptObject> bindObjects(sol::state& lua)
{
    lua.new_usertype<ScriptTransform>(
        "Transform", "position",
        sol::property([](const ScriptTransform& t) { return transformOf(t.object).position; },
                      [](const ScriptTransform& t, const glm::vec3& value) { transformOf(t.object).position = value; }),
        "rotation",
        sol::property([](const ScriptTransform& t) { return transformOf(t.object).rotation; },
                      [](const ScriptTransform& t, const glm::quat& value)
                      {
                          if (glm::length(value) < 1e-6f)
                          {
                              throw std::runtime_error("a rotation cannot be all zeros");
                          }
                          transformOf(t.object).rotation = glm::normalize(value);
                      }),
        "scale",
        sol::property([](const ScriptTransform& t) { return transformOf(t.object).scale; },
                      [](const ScriptTransform& t, const glm::vec3& value) { transformOf(t.object).scale = value; }),
        "worldPosition",
        [](const ScriptTransform& t)
        {
            transformOf(t.object);
            return glm::vec3(resolve(t.object).worldMatrix()[3]);
        },
        "forward",
        [](const ScriptTransform& t)
        {
            transformOf(t.object);
            return -glm::normalize(glm::vec3(resolve(t.object).worldMatrix()[2]));
        });

    return lua.new_usertype<ScriptObject>(
        "GameObject", "name",
        sol::property([](const ScriptObject& o) { return resolve(o).name(); },
                      [](const ScriptObject& o, const std::string& name) { resolve(o).setName(name); }),
        "guid", sol::readonly_property([](const ScriptObject& o) { return o.id.toString(); }), "active",
        sol::property([](const ScriptObject& o) { return resolve(o).isActive(); },
                      [](const ScriptObject& o, bool active) { resolve(o).setActive(active); }),
        "isValid", [](const ScriptObject& o) { return o.context->scene->findByGuid(o.id).isValid(); }, "getTransform",
        [](const ScriptObject& o)
        {
            transformOf(o);
            return ScriptTransform{o};
        },
        "getParent",
        [](const ScriptObject& o) -> sol::optional<ScriptObject>
        {
            const GameObject parent = resolve(o).parent();
            if (!parent.isValid())
            {
                return sol::nullopt;
            }
            return ScriptObject{o.context, parent.guid()};
        },
        "getChildren",
        [](const ScriptObject& o)
        {
            std::vector<ScriptObject> children;
            for (const GameObject& child : resolve(o).children())
            {
                children.push_back(ScriptObject{o.context, child.guid()});
            }
            return sol::as_table(std::move(children));
        },
        "destroy", [](const ScriptObject& o) { resolve(o).destroy(); }, "hasComponent",
        [](const ScriptObject& o, const std::string& component)
        { return findComponent(*o.context, component).has(resolve(o)); }, "getProperty", &getProperty, "setProperty",
        &setProperty, sol::meta_function::equal_to,
        [](const ScriptObject& a, const ScriptObject& b) { return a.id == b.id; }, sol::meta_function::to_string,
        [](const ScriptObject& o)
        {
            const GameObject found = o.context->scene->findByGuid(o.id);
            return found.isValid() ? std::format("GameObject({})", found.name()) : std::string("GameObject(destroyed)");
        });
}

} // namespace

ScriptObject makeScriptObject(ScriptApiContext& context, const Guid& id)
{
    return ScriptObject{&context, id};
}

GameObject resolveScriptObject(const ScriptObject& object)
{
    return resolve(object);
}

void bindScriptApi(sol::state& lua, ScriptApiContext& context)
{
    bindVectors(lua);
    sol::usertype<ScriptObject> gameObject = bindObjects(lua);

    sol::table rm = lua["rm"].get_or_create<sol::table>();
    sol::table scene = lua.create_table();
    scene["find"] = [&context](const std::string& name) { return findByName(context, name); };
    scene["findByGuid"] = [&context](const std::string& text) -> sol::optional<ScriptObject>
    {
        const Result<Guid> id = Guid::parse(text);
        if (!id || !context.scene->findByGuid(*id).isValid())
        {
            return sol::nullopt;
        }
        return makeScriptObject(context, *id);
    };
    bindSpawning(gameObject, scene, context);
    scene["setSmoothRendering"] = [&context](bool enabled) { context.smoothRendering = enabled; };
    scene["setRenderBudget"] = [&context](int height)
    {
        if (height != 0 && (height < 240 || height > 4320))
        {
            throw std::runtime_error("setRenderBudget expects zero or a height from 240 to 4320");
        }
        context.renderBudget = static_cast<uint32_t>(height);
    };
    scene["setFog"] = [&context](glm::vec3 color, float start, float end)
    {
        if (!std::isfinite(start) || !std::isfinite(end) || start < 0 || end <= start || !std::isfinite(color.x) ||
            !std::isfinite(color.y) || !std::isfinite(color.z) || glm::any(glm::lessThan(color, glm::vec3(0.0f))))
        {
            throw std::runtime_error("setFog expects a non-negative colour and distances with 0 <= start < end");
        }
        context.scene->environment().fog = FogSettings{.color = color, .start = start, .end = end};
    };
    scene["clearFog"] = [&context]() { context.scene->environment().fog.reset(); };
    scene["arrival"] = [&context]() { return context.arrival; };
    scene["captureMouse"] = [&context](bool capture) { context.captureMouse = capture; };
    scene["requestLoad"] = [&context](const std::string& path, sol::optional<int> arrival)
    {
        if (context.projectRoot.empty() || !context.sceneRequest.empty())
        {
            return false;
        }
        if (!path.starts_with("Scenes/") || path.find_first_of("<>\"|?*") != std::string::npos ||
            std::ranges::any_of(path, [](unsigned char c) { return c < 0x20; }) ||
            !startupScenePathProblem(path).empty())
        {
            throw std::runtime_error("requestLoad expects a project-relative Scenes/*.rmscene path");
        }
        std::error_code error;
        const auto root = std::filesystem::canonical(context.projectRoot, error);
        if (error)
        {
            RM_LOG_WARN("Script", "Could not resolve the project root: {}", error.message());
            return false;
        }
        auto destination = std::filesystem::canonical(root / pathFromUtf8(path), error);
        if (error || !std::filesystem::is_regular_file(destination, error) ||
            std::ranges::mismatch(root, destination).in1 != root.end())
        {
            RM_LOG_WARN("Script", "Cannot load scene '{}' inside the project", path);
            return false;
        }
        context.destination = arrival.value_or(0);
        context.sceneRequest = std::move(destination);
        return true;
    };
    rm["scene"] = scene;

    bindSaveApi(lua, context);

    sol::function toString = lua["tostring"];
    sol::table log = lua.create_table();
    log["info"] = [toString](sol::variadic_args arguments)
    { RM_LOG_INFO("Script", "{}", joined(toString, arguments)); };
    log["warn"] = [toString](sol::variadic_args arguments)
    { RM_LOG_WARN("Script", "{}", joined(toString, arguments)); };
    log["error"] = [toString](sol::variadic_args arguments)
    { RM_LOG_ERROR("Script", "{}", joined(toString, arguments)); };
    rm["log"] = log;
    sol::table time = lua.create_table();
    time["delta"] = [&context]() { return context.delta; };
    time["fixedDelta"] = [&context]() { return context.fixedDelta; };
    time["elapsed"] = [&context]() { return context.elapsed; };
    rm["time"] = time;
}

} // namespace rm
