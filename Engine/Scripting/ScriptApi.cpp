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
#include "Engine/Renderer/RenderTypes.h"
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
#include <bit>
#include <cctype>
#include <cmath>
#include <format>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <variant>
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

// send(name, ...) and receive() of rm.guest or rm.host. Messages are queued only while `peer` is set.
void bindChannel(sol::state& lua, sol::table& table, ScriptApiContext& context, std::string_view api,
                 bool ScriptApiContext::*peer)
{
    table["send"] = [&context, api, peer](const std::string& name, sol::variadic_args arguments)
    {
        if (name.empty() || name.size() > 64)
            throw std::runtime_error(std::format("{}.send expects a name of 1 to 64 characters", api));
        if (arguments.size() > 16)
            throw std::runtime_error(std::format("{}.send passes at most 16 values", api));
        ScriptMessage message{.name = name};
        lua_State* state = arguments.lua_state();
        for (const auto argument : arguments)
        {
            const int index = argument.stack_index();
            switch (lua_type(state, index))
            {
            case LUA_TNIL:
                message.values.emplace_back(std::monostate{});
                break;
            case LUA_TBOOLEAN:
                message.values.emplace_back(lua_toboolean(state, index) != 0);
                break;
            case LUA_TNUMBER:
                if (lua_isinteger(state, index))
                    message.values.emplace_back(static_cast<int64_t>(lua_tointeger(state, index)));
                else
                    message.values.emplace_back(static_cast<double>(lua_tonumber(state, index)));
                break;
            case LUA_TSTRING:
            {
                size_t length = 0;
                const char* text = lua_tolstring(state, index, &length);
                if (length > 65536)
                    throw std::runtime_error(std::format("{}.send passes strings of at most 65536 bytes", api));
                message.values.emplace_back(std::string(text, length));
                break;
            }
            default:
                throw std::runtime_error(std::format("{}.send passes only nil, booleans, numbers and strings", api));
            }
        }
        if (!(context.*peer) || context.outbox.size() >= kMaxQueuedMessages)
            return false;
        context.outbox.push_back(std::move(message));
        return true;
    };
    table["receive"] = [&context, &lua]()
    {
        std::vector<sol::object> results;
        if (!context.inbox.empty())
        {
            ScriptMessage message = std::move(context.inbox.front());
            context.inbox.pop_front();
            results.push_back(sol::make_object(lua, message.name));
            for (auto& value : message.values)
                results.push_back(std::visit(
                    [&lua]<typename T>(T& v)
                    {
                        if constexpr (std::is_same_v<T, std::monostate>)
                            return sol::make_object(lua, sol::lua_nil);
                        else
                            return sol::make_object(lua, std::move(v));
                    },
                    value));
        }
        return sol::as_returns(std::move(results));
    };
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
    scene["clearGroundMask"] = [&context]() { context.groundMask.reset(); };
    scene["setGroundMask"] = [&context](std::string_view first, std::string_view second, int x, int z,
                                        std::string_view bytes)
    {
        constexpr int side = GroundMask::kSize;
        const auto a = Guid::parse(first);
        const auto b = Guid::parse(second);
        if (!a || !b || !a->isValid() || !b->isValid() || bytes.size() != side * side ||
            x < -1000000 || x > 1000000 || z < -1000000 || z > 1000000)
        {
            throw std::runtime_error("setGroundMask expects two material GUIDs, a metre origin and 4096 bytes");
        }
        const std::array<Guid, 2> materials{*a, *b};
        const float now = static_cast<float>(context.elapsed);
        if (!context.groundMask)
            context.groundMask = std::make_shared<GroundMask>();
        auto& mask = *context.groundMask;
        const bool history = mask.materials == materials;
        const float mix = std::clamp((now - mask.updated) / GroundMask::kBlendSeconds, 0.0f, 1.0f);
        const auto old = mask.samples;
        for (int j = 0; j < side; ++j)
        {
            for (int i = 0; i < side; ++i)
            {
                const int u = x + i - mask.x;
                const int v = z + j - mask.z;
                const int index = j * side + i;
                const auto value = static_cast<uint8_t>(bytes[index]);
                auto previous = value;
                if (history && u >= 0 && u < side && v >= 0 && v < side)
                {
                    const int k = 2 * (v * side + u);
                    previous = static_cast<uint8_t>(std::lround(std::lerp(float(old[k]), float(old[k + 1]), mix)));
                }
                mask.samples[2 * index] = previous;
                mask.samples[2 * index + 1] = value;
            }
        }
        mask.x = x;
        mask.z = z;
        mask.materials = materials;
        mask.updated = now;
    };
    scene["setCinematicLighting"] = [&context](float strength)
    {
        if (!std::isfinite(strength) || strength < 0.0f || strength > 1.0f)
        {
            throw std::runtime_error("setCinematicLighting expects a strength between 0 and 1");
        }
        context.cinematicStrength = strength;
    };
    scene["setLensDefocus"] = [&context](float amount)
    {
        if (!std::isfinite(amount) || amount < 0.0f || amount > 1.0f)
        {
            throw std::runtime_error("setLensDefocus expects an amount between 0 and 1");
        }
        context.lensDefocus = amount;
    };
    scene["setDesaturation"] = [&context](float amount)
    {
        if (!std::isfinite(amount) || amount < 0.0f || amount > 1.0f)
        {
            throw std::runtime_error("setDesaturation expects an amount between 0 and 1");
        }
        context.desaturation = amount;
    };
    scene["setRenderBudget"] = [&context](int height, sol::optional<int> shadowResolution)
    {
        if (height != 0 && (height < 240 || height > 4320))
        {
            throw std::runtime_error("setRenderBudget expects zero or a height from 240 to 4320");
        }
        const auto resolution = static_cast<uint32_t>(shadowResolution.value_or(0));
        if (resolution != 0 && (resolution < 256 || resolution > 4096 || !std::has_single_bit(resolution)))
        {
            throw std::runtime_error("Shadow resolution must be zero or a power of two from 256 to 4096");
        }
        context.renderBudget = static_cast<uint32_t>(height);
        context.shadowResolution = resolution;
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

    sol::table guest = lua.create_table();
    guest["start"] = [&context](const std::string& name)
    {
        if (name.empty() || name.size() > 64 ||
            !std::ranges::all_of(name, [](unsigned char c) { return std::isalnum(c) || c == '_' || c == '-'; }))
        {
            throw std::runtime_error("rm.guest.start expects a project folder name of letters, digits, _ or -");
        }
        if (context.guestRoot.empty())
        {
            RM_LOG_WARN("Script", "This world cannot run guest projects");
            return false;
        }
        std::error_code error;
        const auto root = std::filesystem::canonical(context.guestRoot, error);
        const auto descriptor =
            error ? std::filesystem::path{} : std::filesystem::canonical(root / name / (name + ".rmproject"), error);
        if (error || !std::filesystem::is_regular_file(descriptor, error) ||
            std::ranges::mismatch(root, descriptor).in1 != root.end())
        {
            RM_LOG_WARN("Script", "No guest project '{}' in the Games folder", name);
            return false;
        }
        context.guestRequest = descriptor;
        return true;
    };
    guest["stop"] = [&context]()
    {
        if (!context.guestRoot.empty())
            context.guestRequest = std::filesystem::path{};
    };
    guest["running"] = [&context]() { return context.guestRunning; };
    guest["focus"] = [&context](bool focused) { context.guestFocused = focused; };
    bindChannel(lua, guest, context, "rm.guest", &ScriptApiContext::guestRunning);
    rm["guest"] = guest;

    sol::table host = lua.create_table();
    host["present"] = [&context]() { return context.hosted; };
    bindChannel(lua, host, context, "rm.host", &ScriptApiContext::hosted);
    rm["host"] = host;

    bindSaveApi(lua, context);
    bindScreenApi(lua, context);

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
