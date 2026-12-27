// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/Scripting/ScriptEvents.cpp
//  Description: Implementation of rm.events.
// =====================================================================================================================

#include "Engine/Scripting/ScriptEvents.h"

#include "Engine/Scripting/ScriptSandbox.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace rm
{

namespace
{

// Listeners that emit to listeners that emit ... stop here, so a loop of events ends with an error, not a crash.
constexpr int kMaxDepth = 8;

} // namespace

ScriptEvents::ScriptEvents(ScriptSandbox& sandbox, Receives receives, Failed failed)
    : m_sandbox(sandbox)
    , m_receives(std::move(receives))
    , m_failed(std::move(failed))
{
}

ScriptEvents::Scope::Scope(ScriptEvents& events, const Guid& owner)
    : m_events(events)
    , m_previous(events.m_current)
{
    events.m_current = owner;
}

ScriptEvents::Scope::~Scope()
{
    m_events.m_current = m_previous;
}

uint32_t ScriptEvents::on(const std::string& name, sol::protected_function function)
{
    if (!m_current.isValid())
    {
        throw std::runtime_error("rm.events.on can only be called while a callback of a script runs (for example in "
                                 "onCreate or onStart)");
    }
    if (name.empty())
    {
        throw std::runtime_error("an event needs a name");
    }
    const uint32_t id = m_nextId++;
    m_listeners.push_back(Listener{id, m_current, name, std::move(function)});
    return id;
}

bool ScriptEvents::off(uint32_t id)
{
    const auto found = std::ranges::find_if(m_listeners, [&](const Listener& listener)
                                            { return listener.id == id && listener.owner == m_current; });
    if (found == m_listeners.end())
    {
        return false;
    }
    m_listeners.erase(found);
    return true;
}

void ScriptEvents::emit(const std::string& name, sol::variadic_args arguments)
{
    if (m_depth >= kMaxDepth)
    {
        throw std::runtime_error("events are nested too deeply: listeners keep emitting events to each other");
    }
    std::vector<sol::object> values;
    for (const auto argument : arguments)
    {
        values.emplace_back(argument);
    }
    std::vector<uint32_t> ids;
    for (const Listener& listener : m_listeners)
    {
        if (listener.name == name)
        {
            ids.push_back(listener.id);
        }
    }

    ++m_depth;
    for (const uint32_t id : ids)
    {
        // A listener may have been removed by the ones before it.
        const auto found =
            std::ranges::find_if(m_listeners, [id](const Listener& listener) { return listener.id == id; });
        if (found == m_listeners.end() || !m_receives(found->owner))
        {
            continue;
        }
        const Guid owner = found->owner;
        sol::protected_function function = found->function;
        function.set_error_handler(m_sandbox.traceback());
        const Scope scope(*this, owner);
        const sol::protected_function_result result = function(sol::as_args(values));
        if (!result.valid())
        {
            const sol::error error = result;
            m_failed(owner, name, error.what());
        }
    }
    --m_depth;
}

#if defined(RM_ENABLE_ASSERTS)
void ScriptEvents::commitListeners(ScriptEvents& staged)
{
    m_listeners.swap(staged.m_listeners);
    m_nextId = staged.m_nextId;
}

bool ScriptEvents::hasListeners(const Guid& owner) const
{
    for (const auto& listener : m_listeners)
    {
        if (listener.owner == owner)
        {
            return true;
        }
    }
    return false;
}
#endif

void ScriptEvents::removeOwner(const Guid& owner)
{
    std::erase_if(m_listeners, [&](const Listener& listener) { return listener.owner == owner; });
}

void ScriptEvents::bind(sol::state& lua)
{
    sol::table rm = lua["rm"].get_or_create<sol::table>();
    sol::table events = lua.create_table();
    events["on"] = [this](const std::string& name, sol::protected_function function)
    { return on(name, std::move(function)); };
    events["off"] = [this](uint32_t id) { return off(id); };
    events["emit"] = [this](const std::string& name, sol::variadic_args arguments) { emit(name, arguments); };
    rm["events"] = events;
}

} // namespace rm
