// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/Scripting/ScriptApi.h
//  Description: The `rm` table and the types scripts work with (Vec3, Quat, GameObject, Transform). Private to the
//               scripting module.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Guid.h"

#include <sol/sol.hpp>

namespace rm
{

class ComponentRegistry;
class Scene;

// What the bound functions work on; owned by the ScriptWorld and valid as long as the Lua state it binds.
struct ScriptApiContext
{
    Scene* scene = nullptr;
    const ComponentRegistry* registry = nullptr;
    float delta = 0.0f;      // seconds of the frame being updated
    float fixedDelta = 0.0f; // seconds of the fixed step being run
    double elapsed = 0.0;    // seconds since the game started
};

// What a script holds for an object: its GUID, so it never refers to an object that has been destroyed; using it then
// is an error that says so.
struct ScriptObject
{
    ScriptApiContext* context = nullptr;
    Guid id;
};

// Adds `rm` and the types to `lua`. `context` must outlive it.
void bindScriptApi(sol::state& lua, ScriptApiContext& context);

// An object's wrapper for a script.
[[nodiscard]] ScriptObject makeScriptObject(ScriptApiContext& context, const Guid& id);

} // namespace rm
