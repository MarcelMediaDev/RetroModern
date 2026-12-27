// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/Scripting/ScriptApi.h
//  Description: The `rm` table and the types scripts work with (Vec3, Quat, GameObject, Transform), and the gameplay
//               functions (input, physics, audio). Private to the scripting module.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Guid.h"
#include "Engine/Scripting/ScriptWorld.h"

#include <sol/sol.hpp>

#include <deque>
#include <filesystem>
#include <memory>

namespace rm
{

class AudioWorld;
class ComponentRegistry;
class GameObject;
struct GroundMask;
class InputState;
class PhysicsWorld;
class Scene;
class WorldScreens;

// What the bound functions work on; owned by the ScriptWorld and valid as long as the Lua state it binds.
struct ScriptApiContext
{
    WorldScreens* screens = nullptr;
    Scene* scene = nullptr;
    const ComponentRegistry* registry = nullptr;
    PhysicsWorld* physics = nullptr;   // null: rm.physics raises an error
    AudioWorld* audio = nullptr;       // null: rm.audio raises an error
    const InputState* input = nullptr; // null: nothing is pressed
    std::optional<ScriptPointer> pointer;
    float delta = 0.0f;                // seconds of the frame being updated
    float fixedDelta = 0.0f;           // seconds of the fixed step being run
    double elapsed = 0.0;              // seconds since the game started
    int spawned = 0;                   // objects made by scripts since the frame or fixed step began
    Guid focus;                        // the object the player can use now (see ScriptWorld::setFocus); nil: none
    std::filesystem::path projectRoot;  // empty when scene requests are disabled
    std::filesystem::path sceneRequest;
    std::filesystem::path saveDirectory;
    int arrival = 0;
    int destination = 0;
    std::filesystem::path guestRoot; // empty when the world cannot run guest projects
    std::optional<std::filesystem::path> guestRequest;
    bool guestRunning = false;
    bool guestFocused = false;
    bool hosted = false;
    std::vector<ScriptMessage> outbox; // rm.guest.send or rm.host.send
    std::deque<ScriptMessage> inbox;   // rm.guest.receive or rm.host.receive
    bool droppingMessages = false;     // warned once per world
    bool captureMouse = false;
    bool smoothRendering = false;
    std::shared_ptr<GroundMask> groundMask;
    uint32_t renderBudget = 0;
    uint32_t shadowResolution = 0;
    float cinematicStrength = 0.0f;
    float lensDefocus = 0.0f;
    float desaturation = 0.0f;
};

// What a script holds for an object: its GUID, so it never refers to an object that has been destroyed; using it then
// is an error that says so.
struct ScriptObject
{
    ScriptApiContext* context = nullptr;
    Guid id;
};

// Adds `rm` (scene and time) and the types to `lua`. `context` must outlive it.
void bindScriptApi(sol::state& lua, ScriptApiContext& context);

// Adds interactive documents on world meshes.
void bindScreenApi(sol::state& lua, ScriptApiContext& context);

// Adds the three per-user save slots.
void bindSaveApi(sol::state& lua, ScriptApiContext& context);

// Adds rm.input, rm.physics, rm.audio, rm.player and rm.interaction.
void bindGameplayApi(sol::state& lua, ScriptApiContext& context);

// The most objects scripts can make in one frame or fixed step (clones count each object they copy).
inline constexpr int kMaxSpawnsPerFrame = 1000;

// Adds what changes the scene's makeup: rm.scene.create, GameObject:clone, addComponent and removeComponent.
void bindSpawning(sol::usertype<ScriptObject>& gameObject, sol::table& scene, ScriptApiContext& context);

// An object's wrapper for a script.
[[nodiscard]] ScriptObject makeScriptObject(ScriptApiContext& context, const Guid& id);

// The object a wrapper holds. Throws std::runtime_error("the object was destroyed") when it is gone, which Lua sees as
// an error.
[[nodiscard]] GameObject resolveScriptObject(const ScriptObject& object);

} // namespace rm
