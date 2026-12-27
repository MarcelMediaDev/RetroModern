// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/Scripting/ScriptEvents.h
//  Description: rm.events: named events between the scripts of one world. Private to the scripting module.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Guid.h"

#include <sol/sol.hpp>

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace rm
{

class ScriptSandbox;

// A listener belongs to the instance that was running when it was added, and goes when that instance ends or fails. An
// emit calls the listeners of the name one after the other, in the order they were added, before it returns. A
// listener that raises an error is reported and its owner gets no more callbacks; the emitter goes on.
class ScriptEvents
{
public:
    // Whether the instance of `owner` may be called now (it exists, works and its object is active).
    using Receives = std::function<bool(const Guid& owner)>;
    // A listener of `owner` raised `message` while handling `event`.
    using Failed = std::function<void(const Guid& owner, const std::string& event, const std::string& message)>;

    ScriptEvents(ScriptSandbox& sandbox, Receives receives, Failed failed);

    // While alive, the callback of `owner` is running, so listeners added meanwhile are its.
    class Scope
    {
    public:
        Scope(ScriptEvents& events, const Guid& owner);
        ~Scope();
        Scope(const Scope&) = delete;
        Scope& operator=(const Scope&) = delete;

    private:
        ScriptEvents& m_events;
        Guid m_previous;
    };

    // Raises an error (std::runtime_error) unless called while a callback runs.
    uint32_t on(const std::string& name, sol::protected_function function);
    // Removes a listener of the running callback's instance; false if there is none with this id.
    bool off(uint32_t id);
    // Calls the listeners; raises an error when listeners emit to each other too deeply.
    void emit(const std::string& name, sol::variadic_args arguments);
#if defined(RM_ENABLE_ASSERTS)
    [[nodiscard]] bool hasListeners(const Guid& owner) const;
    [[nodiscard]] uint32_t nextListenerId() const { return m_nextId; }
    void commitListeners(ScriptEvents& staged);
#endif
    void removeOwner(const Guid& owner);

    // Adds rm.events to `lua`.
    void bind(sol::state& lua);

private:
    struct Listener
    {
        uint32_t id = 0;
        Guid owner;
        std::string name;
        sol::protected_function function;
    };

    ScriptSandbox& m_sandbox;
    Receives m_receives;
    Failed m_failed;
    std::vector<Listener> m_listeners; // in the order they were added
    Guid m_current;                    // the instance whose callback is running
    uint32_t m_nextId = 1;
    int m_depth = 0;
};

} // namespace rm
