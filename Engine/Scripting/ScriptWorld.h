// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/Scripting/ScriptWorld.h
//  Description: Runs the Lua scripts of one scene: makes an instance of each ScriptComponent's script and calls its
//               callbacks while the game runs. The header has no Lua types.
// =====================================================================================================================

#pragma once

#include <filesystem>
#include <memory>

namespace rm
{

class ComponentRegistry;
class Scene;

// A script is a Lua file in the project's Scripts/Lua folder that returns a table (the module). For every active
// object with a ScriptComponent there is one instance of it, a table that looks things up in the module. Its callbacks
// are the module's functions, called with the instance as `self`, in this order:
//   onCreate(self)          when the instance is made
//   onStart(self)           once, before its first update
//   onUpdate(self, dt)      every frame; dt in seconds
//   onFixedUpdate(self, dt) every fixed step
//   onDestroy(self)         when the object is destroyed, its script is changed or removed, or the world ends
// `self.gameObject` is the object and `self.properties` the module's `properties` with the values of the component
// where it overrides them. A callback that raises an error is reported with the file and line, and its instance gets
// no more callbacks; everything else goes on. A callback that runs longer than a quarter of a second is stopped with
// an error. Inactive objects get no callbacks and keep their instance.
//
// All scripts of a world share one Lua state in a sandbox (see ScriptSandbox): no os or io library, `require` only
// reads the project's script folder, and `print` writes to the log. Scripts are read once per world, so editing a
// file takes effect in the next world.
class ScriptWorld
{
public:
    // Runs the scripts of `scene` (which must outlive the world) from the project in `projectRoot`; scripts cannot be
    // found when it is empty. Component and property names in scripts are those of `registry`.
    ScriptWorld(Scene& scene, const ComponentRegistry& registry, std::filesystem::path projectRoot);
    // Calls onDestroy for the instances that are left.
    ~ScriptWorld();
    ScriptWorld(const ScriptWorld&) = delete;
    ScriptWorld& operator=(const ScriptWorld&) = delete;
    ScriptWorld(ScriptWorld&&) = delete;
    ScriptWorld& operator=(ScriptWorld&&) = delete;

    // Makes and starts the instances that are new, calls onUpdate and ends the ones whose object or script is gone.
    void update(float seconds);
    // Calls onFixedUpdate.
    void fixedUpdate(float seconds);

private:
    struct State;
    std::unique_ptr<State> m_state;
};

} // namespace rm
