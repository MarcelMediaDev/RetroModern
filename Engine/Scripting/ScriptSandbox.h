// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/Scripting/ScriptSandbox.h
//  Description: A Lua state that scripts run in: only the safe standard libraries, a `require` that stays inside the
//               project's script folder, `print` into the log and a time limit for everything a script runs. Private
//               to the scripting module.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Result.h"
#include "Engine/Scripting/ScriptInfo.h"

#include <sol/sol.hpp>

#include <chrono>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace rm
{

class ScriptSandbox
{
public:
    // Scripts are files of the project in `projectRoot`.
    explicit ScriptSandbox(std::filesystem::path projectRoot);
    ~ScriptSandbox();
    ScriptSandbox(const ScriptSandbox&) = delete;
    ScriptSandbox& operator=(const ScriptSandbox&) = delete;
    ScriptSandbox(ScriptSandbox&&) = delete;
    ScriptSandbox& operator=(ScriptSandbox&&) = delete;

    [[nodiscard]] sol::state& lua() { return m_lua; }

    // Runs the script file and returns the table it returns. The message of the error starts with the file and line.
    [[nodiscard]] Result<sol::table> loadModule(std::string_view script);

#if defined(RM_ENABLE_ASSERTS)
    [[nodiscard]] std::vector<std::string> changes() const;
    [[nodiscard]] bool usesModules() const { return !m_required.empty(); }
    Result<void> reloadDefinitions(const std::vector<std::string>& changed);
    void beginReload();
    void finishReload(bool commit);
#endif
    // Gives what runs next (a callback, a script's top level) the time it is allowed. Scripts that use more are
    // stopped with an error.
    void startBudget();
    // The function that turns an error into its message with a stack traceback, for protected calls.
    [[nodiscard]] const sol::function& traceback() const { return m_traceback; }

    // The settings listed in the `properties` table of a script's module: booleans, numbers and strings, by name.
    [[nodiscard]] static std::vector<ScriptProperty> declaredProperties(const sol::table& module);

private:
    static void budgetHook(lua_State* state, lua_Debug* debug);

    [[nodiscard]] Result<sol::object> run(std::string_view script, const std::filesystem::path& file);
    [[nodiscard]] sol::object require(const std::string& name);

    std::filesystem::path m_root;
    sol::state m_lua;
    sol::function m_traceback;
    sol::function m_toString;
    std::chrono::steady_clock::time_point m_deadline;
    std::unordered_map<std::string, sol::object> m_required;
    std::unordered_set<std::string> m_requiring;
#if defined(RM_ENABLE_ASSERTS)
    std::unordered_map<std::string, size_t> m_sources;
    std::unordered_map<std::string, size_t> m_previousSources;
    std::unordered_map<std::string, sol::object> m_previousRequired;
    std::optional<sol::environment> m_stage;
    sol::function m_prepareStage;
    sol::function m_activateStage;
#endif
};

} // namespace rm
