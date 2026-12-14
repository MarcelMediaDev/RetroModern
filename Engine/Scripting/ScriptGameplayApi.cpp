// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/Scripting/ScriptGameplayApi.cpp
//  Description: Implementation of rm.input, rm.physics and rm.audio.
// =====================================================================================================================

#include "Engine/Audio/AudioWorld.h"
#include "Engine/Core/Guid.h"
#include "Engine/Gameplay/PlayerControllers.h"
#include "Engine/Input/InputNames.h"
#include "Engine/Input/InputState.h"
#include "Engine/Physics/PhysicsWorld.h"
#include "Engine/Scene/AudioComponents.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/PhysicsComponents.h"
#include "Engine/Scene/PlayerComponents.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scripting/ScriptApi.h"

#include <glm/geometric.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

#include <cctype>
#include <cmath>
#include <format>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>

namespace rm
{

namespace
{

constexpr float kMinDirection = 1e-6f;

const InputState& inputOf(const ScriptApiContext& context)
{
    static const InputState nothing;
    return context.input != nullptr ? *context.input : nothing;
}

Key keyNamed(const std::string& name)
{
    const std::optional<Key> key = keyFromName(name);
    if (!key)
    {
        throw std::runtime_error(
            std::format("'{}' is not a key name (use names like \"W\", \"Space\", \"LeftShift\", \"Num1\", \"F5\", "
                        "\"Escape\", \"Up\")",
                        name));
    }
    return *key;
}

MouseButton buttonNamed(const std::string& name)
{
    const std::optional<MouseButton> button = mouseButtonFromName(name);
    if (!button)
    {
        throw std::runtime_error(
            std::format("'{}' is not a mouse button (use \"Left\", \"Middle\", \"Right\", \"X1\" or \"X2\")", name));
    }
    return *button;
}

void bindInput(sol::table& rm, sol::state& lua, ScriptApiContext& context)
{
    sol::table input = lua.create_table();
    input["pointer"] = [&context, &lua]() -> sol::object
    {
        if (!context.pointer)
        {
            return sol::make_object(lua, sol::nil);
        }
        const ScriptPointer& pointer = *context.pointer;
        return sol::make_object(lua, lua.create_table_with("x", pointer.ndc.x, "y", pointer.ndc.y, "aspect",
                                                            pointer.aspectRatio, "down", pointer.down));
    };
    input["isKeyDown"] = [&context](const std::string& key) { return inputOf(context).isKeyDown(keyNamed(key)); };
    input["wasKeyPressed"] = [&context](const std::string& key)
    { return inputOf(context).wasKeyPressed(keyNamed(key)); };
    input["wasKeyReleased"] = [&context](const std::string& key)
    { return inputOf(context).wasKeyReleased(keyNamed(key)); };
    input["isMouseDown"] = [&context](const std::string& button)
    { return inputOf(context).isMouseButtonDown(buttonNamed(button)); };
    input["wasMousePressed"] = [&context](const std::string& button)
    { return inputOf(context).wasMouseButtonPressed(buttonNamed(button)); };
    input["wasMouseReleased"] = [&context](const std::string& button)
    { return inputOf(context).wasMouseButtonReleased(buttonNamed(button)); };
    input["wasGamepadPressed"] = [&context](const std::string& name)
    {
        const auto button = gamepadButtonFromName(name);
        if (!button)
        {
            throw std::runtime_error(std::format("unknown gamepad button '{}'", name));
        }
        return inputOf(context).wasGamepadButtonPressed(*button);
    };
    input["leftStick"] = [&context]()
    {
        const auto& state = inputOf(context);
        return std::make_tuple(state.gamepadAxis(GamepadAxis::LeftX), state.gamepadAxis(GamepadAxis::LeftY));
    };
    input["rightStick"] = [&context]()
    {
        const auto& state = inputOf(context);
        return std::make_tuple(state.gamepadAxis(GamepadAxis::RightX), state.gamepadAxis(GamepadAxis::RightY));
    };
    input["isGamepadDown"] = [&context](const std::string& name)
    {
        const auto button = gamepadButtonFromName(name);
        if (!button)
        {
            throw std::runtime_error(std::format("unknown gamepad button '{}'", name));
        }
        return inputOf(context).isGamepadButtonDown(*button);
    };
    input["mouseDelta"] = [&context]()
    {
        const glm::vec2 delta = inputOf(context).mouseDelta();
        return std::make_tuple(delta.x, delta.y);
    };
    input["mouseWheel"] = [&context]()
    {
        const glm::vec2 wheel = inputOf(context).mouseWheel();
        return std::make_tuple(wheel.x, wheel.y);
    };
    rm["input"] = input;
}

bool finite(const glm::vec3& value)
{
    return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
}

PhysicsWorld& physicsOf(const ScriptApiContext& context)
{
    if (context.physics == nullptr)
    {
        throw std::runtime_error("physics is not running");
    }
    return *context.physics;
}

// Checks what a cast is given; physics itself assumes it is sensible.
void checkRay(const glm::vec3& origin, const glm::vec3& direction, float maxDistance)
{
    if (!finite(origin) || !finite(direction))
    {
        throw std::runtime_error("a ray needs an origin and a direction that are numbers");
    }
    if (glm::length(direction) < kMinDirection)
    {
        throw std::runtime_error("a ray needs a direction that is not zero");
    }
    if (!std::isfinite(maxDistance) || maxDistance <= 0.0f)
    {
        throw std::runtime_error("a ray needs a maximum distance above zero");
    }
}

sol::object hitToLua(sol::this_state state, ScriptApiContext& context, const std::optional<RayHit>& hit)
{
    sol::state_view lua(state);
    if (!hit)
    {
        return sol::make_object(lua, sol::lua_nil);
    }
    sol::table result = lua.create_table();
    result["object"] = makeScriptObject(context, hit->object);
    result["point"] = hit->point;
    result["normal"] = hit->normal;
    result["distance"] = hit->distance;
    return sol::make_object(lua, result);
}

Guid ignoredGuid(const sol::optional<ScriptObject>& ignore)
{
    return ignore ? ignore->id : Guid{};
}

void bindPhysics(sol::table& rm, sol::state& lua, ScriptApiContext& context)
{
    sol::table physics = lua.create_table();
    physics["raycast"] = [&context](sol::this_state state, const glm::vec3& origin, const glm::vec3& direction,
                                    float maxDistance, const sol::optional<ScriptObject>& ignore)
    {
        checkRay(origin, direction, maxDistance);
        return hitToLua(state, context,
                        physicsOf(context).raycast(origin, direction, maxDistance, ignoredGuid(ignore)));
    };
    physics["sphereCast"] = [&context](sol::this_state state, const glm::vec3& origin, const glm::vec3& direction,
                                       float radius, float maxDistance, const sol::optional<ScriptObject>& ignore)
    {
        checkRay(origin, direction, maxDistance);
        if (!std::isfinite(radius) || radius <= 0.0f)
        {
            throw std::runtime_error("a sphere cast needs a radius above zero");
        }
        return hitToLua(state, context,
                        physicsOf(context).sphereCast(origin, direction, radius, maxDistance, ignoredGuid(ignore)));
    };
    physics["setCharacterInput"] =
        [&context](const ScriptObject& object, const glm::vec3& wishVelocity, const sol::optional<float>& jumpSpeed)
    {
        const GameObject found = resolveScriptObject(object);
        if (!found.hasComponent<CharacterControllerComponent>())
        {
            throw std::runtime_error(std::format("'{}' has no CharacterController component", found.name()));
        }
        if (!finite(wishVelocity) || (jumpSpeed && !std::isfinite(*jumpSpeed)))
        {
            throw std::runtime_error("a character's velocity and jump speed must be numbers");
        }
        physicsOf(context).setCharacterInput(object.id, wishVelocity, jumpSpeed.value_or(0.0f));
    };
    physics["getCharacterState"] = [&context](sol::this_state state, const ScriptObject& object)
    {
        sol::state_view view(state);
        const GameObject found = resolveScriptObject(object);
        if (!found.hasComponent<CharacterControllerComponent>())
        {
            throw std::runtime_error(std::format("'{}' has no CharacterController component", found.name()));
        }
        const std::optional<CharacterState> character = physicsOf(context).characterState(object.id);
        if (!character)
        {
            return sol::make_object(view, sol::lua_nil);
        }
        sol::table result = view.create_table();
        result["onGround"] = character->onGround;
        result["velocity"] = character->velocity;
        return sol::make_object(view, result);
    };
    rm["physics"] = physics;
}

AudioWorld& audioOf(const ScriptApiContext& context)
{
    if (context.audio == nullptr)
    {
        throw std::runtime_error("audio is not running");
    }
    return *context.audio;
}

// The object, which must have an Audio Source.
Guid audioSourceOf(const ScriptObject& object)
{
    const GameObject found = resolveScriptObject(object);
    if (!found.hasComponent<AudioSourceComponent>())
    {
        throw std::runtime_error(std::format("'{}' has no AudioSource component", found.name()));
    }
    return object.id;
}

AudioBus busNamed(const std::string& name)
{
    constexpr std::pair<std::string_view, AudioBus> buses[] = {{"master", AudioBus::Master},
                                                               {"music", AudioBus::Music},
                                                               {"effects", AudioBus::Effects},
                                                               {"voice", AudioBus::Voice}};
    std::string lower;
    for (const char c : name)
    {
        lower.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
    }
    for (const auto& [text, bus] : buses)
    {
        if (lower == text)
        {
            return bus;
        }
    }
    throw std::runtime_error(
        std::format("'{}' is not a bus (use \"Master\", \"Music\", \"Effects\" or \"Voice\")", name));
}

float volumeArg(float volume)
{
    if (!std::isfinite(volume) || volume < 0.0f)
    {
        throw std::runtime_error("a volume is a number from 0 up (1 is the sound's own loudness)");
    }
    return volume;
}

void bindAudio(sol::table& rm, sol::state& lua, ScriptApiContext& context)
{
    sol::table audio = lua.create_table();
    audio["play"] = [&context](const ScriptObject& object) { audioOf(context).play(audioSourceOf(object)); };
    audio["stop"] = [&context](const ScriptObject& object) { audioOf(context).stop(audioSourceOf(object)); };
    audio["isPlaying"] = [&context](const ScriptObject& object)
    { return audioOf(context).isPlaying(audioSourceOf(object)); };
    audio["playOneShot"] = [&context](const std::string& sound, const glm::vec3& position,
                                      const sol::optional<float>& volume, const sol::optional<std::string>& bus)
    {
        const Result<Guid> id = Guid::parse(sound);
        if (!id)
        {
            throw std::runtime_error("a sound is given by its GUID as text, as the Sound property of an Audio Source "
                                     "holds it");
        }
        if (!finite(position))
        {
            throw std::runtime_error("a sound's position must be numbers");
        }
        audioOf(context).playOneShot(*id, position, volumeArg(volume.value_or(1.0f)),
                                     bus ? busNamed(*bus) : AudioBus::Effects);
    };
    audio["setBusVolume"] = [&context](const std::string& bus, float volume)
    { audioOf(context).setBusVolume(busNamed(bus), volumeArg(volume)); };
    audio["getBusVolume"] = [&context](const std::string& bus) { return audioOf(context).busVolume(busNamed(bus)); };
    rm["audio"] = audio;
}

void bindPlayer(sol::table& rm, sol::state& lua, ScriptApiContext& context)
{
    sol::table player = lua.create_table();
    player["get"] = [&context]() -> sol::optional<ScriptObject>
    {
        const GameObject found = findPlayer(*context.scene);
        if (!found.isValid())
        {
            return sol::nullopt;
        }
        return makeScriptObject(context, found.guid());
    };
    player["lookDirection"] = [&context]() -> sol::optional<glm::vec3>
    {
        const GameObject found = findPlayer(*context.scene);
        if (!found.isValid())
        {
            return sol::nullopt;
        }
        return playerLookDirection(found);
    };
    rm["player"] = player;
}

void bindInteraction(sol::table& rm, sol::state& lua, ScriptApiContext& context)
{
    sol::table interaction = lua.create_table();
    interaction["target"] = [&context]() -> sol::optional<ScriptObject>
    {
        if (!context.focus.isValid() || !context.scene->findByGuid(context.focus).isValid())
        {
            return sol::nullopt;
        }
        return makeScriptObject(context, context.focus);
    };
    rm["interaction"] = interaction;
}

} // namespace

void bindGameplayApi(sol::state& lua, ScriptApiContext& context)
{
    sol::table rm = lua["rm"].get_or_create<sol::table>();
    bindInput(rm, lua, context);
    bindPhysics(rm, lua, context);
    bindAudio(rm, lua, context);
    bindPlayer(rm, lua, context);
    bindInteraction(rm, lua, context);
}

} // namespace rm
