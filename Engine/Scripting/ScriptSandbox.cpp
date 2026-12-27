// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/Scripting/ScriptSandbox.cpp
//  Description: Implementation of the script sandbox and of the script path rules.
// =====================================================================================================================

#include "Engine/Scripting/ScriptSandbox.h"

#include "Engine/Core/FileSystem.h"
#include "Engine/Core/Log.h"
#include "Engine/Scripting/VisualGraphCompiler.h"
#include "Engine/Serialization/VisualGraphSerializer.h"

#include <algorithm>
#include <cmath>
#include <format>
#include <stdexcept>
#include <utility>

namespace rm
{

namespace
{

constexpr std::chrono::milliseconds kBudget{250};
// How many Lua instructions pass between looks at the clock.
constexpr int kBudgetCheckInstructions = 10000;

// The Lua a .rmgraph file stands for. The message of the error lists what is wrong with the graph.
Result<std::string> luaOfGraph(std::string_view script, const std::string& text)
{
    const Result<VisualGraph> graph = deserializeGraph(text, script);
    if (!graph)
    {
        return std::unexpected(graph.error());
    }
    GraphCompilation compiled = compileGraph(*graph);
    if (!compiled.ok())
    {
        return makeError(ErrorCode::InvalidArgument, "{}: the visual script has problems:\n{}", script,
                         describeProblems(*graph, compiled.problems));
    }
    return std::move(compiled.lua);
}

bool isModuleNameCharacter(char character)
{
    return std::isalnum(static_cast<unsigned char>(character)) != 0 || character == '_' || character == '.' ||
           character == '-';
}

} // namespace

Result<std::filesystem::path> resolveScriptPath(const std::filesystem::path& projectRoot, std::string_view script)
{
    if (projectRoot.empty())
    {
        return makeError(ErrorCode::NotFound, "no project is open, so there are no scripts");
    }
    const std::filesystem::path relative = pathFromUtf8(script).lexically_normal();
    const std::filesystem::path folder = pathFromUtf8(kScriptFolder);
    const bool inFolder =
        !script.empty() && relative.is_relative() && !relative.has_root_name() &&
        std::ranges::mismatch(folder, relative).in1 == folder.end() &&
        std::ranges::none_of(relative, [](const std::filesystem::path& part) { return part == ".."; });
    if (!inFolder || relative.extension() != ".lua" && relative.extension() != kGraphExtension)
    {
        return makeError(ErrorCode::InvalidArgument, "'{}' is not a .lua or .rmgraph file in the project's {} folder",
                         script, kScriptFolder);
    }
    return projectRoot / relative;
}

void ScriptSandbox::budgetHook(lua_State* state, lua_Debug* /*debug*/)
{
    const auto* sandbox = *static_cast<ScriptSandbox**>(lua_getextraspace(state));
    if (std::chrono::steady_clock::now() > sandbox->m_deadline)
    {
        // Check at every instruction from now on, so the error comes again right after a pcall caught it.
        lua_sethook(state, &ScriptSandbox::budgetHook, LUA_MASKCOUNT, 1);
        luaL_error(state, "the script ran for more than %d ms without finishing", static_cast<int>(kBudget.count()));
    }
}

ScriptSandbox::ScriptSandbox(std::filesystem::path projectRoot)
    : m_root(std::move(projectRoot))
{
    // Most animation values die within one frame. Collect short-lived values separately from live instances.
    lua_gc(m_lua.lua_state(), LUA_GCGEN, 0, 0);
    m_lua.open_libraries(sol::lib::base, sol::lib::coroutine, sol::lib::string, sol::lib::table, sol::lib::math,
                         sol::lib::utf8, sol::lib::debug);
    // Neither the os nor the io library is opened, and the base functions that read files are removed.
    m_traceback = m_lua["debug"]["traceback"];
    m_toString = m_lua["tostring"];
    m_lua["debug"] = sol::lua_nil;
    m_lua["dofile"] = sol::lua_nil;
    m_lua["loadfile"] = sol::lua_nil;
    // `load` reads text only: compiled chunks are not checked by Lua and can crash it.
    m_lua.script("local rawLoad = load\nload = function(chunk, chunkname, mode, ...) return rawLoad(chunk, chunkname, "
                 "\"t\", ...) end");

    m_lua.set_function("print",
                       [this](sol::variadic_args arguments)
                       {
                           std::string line;
                           for (const auto argument : arguments)
                           {
                               const sol::object value = argument;
                               line += (line.empty() ? "" : "\t") + m_toString(value).get<std::string>();
                           }
                           RM_LOG_INFO("Script", "{}", line);
                       });
    m_lua.set_function("require", [this](const std::string& name) { return require(name); });

#if defined(RM_ENABLE_ASSERTS)
    // Keep trusted functions independent of any globals changed by a running script. Library tables
    // are copied per attempt. Aliases to input queries can be captured, but not called before commit.
    m_prepareStage = m_lua.script(R"lua(
        local nextKey,kind,read,write,fail = next,type,rawget,rawset,error
        local function clone(src)
            local out={}
            for key,value in nextKey,src do out[key]=value end
            return out
        end
        local base={assert=assert,error=error,type=type,pairs=pairs,ipairs=ipairs,next=next,
                    tonumber=tonumber,tostring=tostring,select=select}
        local libs={math=clone(math),string=clone(string),table=clone(table),utf8=clone(utf8)}
        local random,seed=libs.math.random,libs.math.randomseed
        libs.math.random,libs.math.randomseed=nil,nil
        return function(env,api)
            for key,value in nextKey,base do env[key]=value end
            for key,value in nextKey,libs do env[key]=clone(value) end
            local mathCopy=env.math
            local ready=false
            local input=api and read(api,"input")
            if kind(input)=="table" then
                local queries={}
                for name,fn in nextKey,input do
                    if kind(fn)=="function" then
                        queries[name]=function(...)
                            if not ready then fail("input is unavailable during reload staging") end
                            return fn(...)
                        end
                    end
                end
                env.rm={input=queries}
            end
            return function()
                ready=true
                write(mathCopy,"random",random)
                write(mathCopy,"randomseed",seed)
                write(env,"rm",nil)
                for name in nextKey,libs do write(env,name,nil) end
            end
        end
    )lua");
#endif
    *static_cast<ScriptSandbox**>(lua_getextraspace(m_lua.lua_state())) = this;
    lua_sethook(m_lua.lua_state(), &ScriptSandbox::budgetHook, LUA_MASKCOUNT, kBudgetCheckInstructions);
    startBudget();
}

ScriptSandbox::~ScriptSandbox() = default;

#if defined(RM_ENABLE_ASSERTS)
std::vector<std::string> ScriptSandbox::changes() const
{
    std::vector<std::string> paths;
    for (const auto& [path, hash] : m_sources)
    {
        auto text = readTextFile(m_root / pathFromUtf8(path));
        if (!text || std::hash<std::string>{}(*text) != hash)
        {
            paths.push_back(path);
        }
    }
    std::ranges::sort(paths);
    return paths;
}

Result<void> ScriptSandbox::reloadDefinitions(const std::vector<std::string>& changed)
{
    // These modules are flat, immutable-schema tuning tables. Keep their Lua identity and
    // validate the whole batch before writing any field that live closures can see.
    struct Field
    {
        sol::table target;
        std::string key;
        sol::object value;
    };
    std::vector<Field> fields;
    beginReload();
    (*m_stage)["require"] = sol::nil;
    auto validate = [&]() -> Result<void>
    {
        for (const auto& path : changed)
        {
            auto name = path.substr(std::string(kScriptFolder).size() + 1);
            name.resize(name.size() - 4);
            std::ranges::replace(name, '/', '.');
            const auto found = m_previousRequired.find(name);
            if (found == m_previousRequired.end() || found->second.get_type() != sol::type::table)
            {
                return makeError(ErrorCode::InvalidArgument, "{} is not a loaded definition table", path);
            }
            auto candidate = loadModule(path);
            if (!candidate)
            {
                return std::unexpected(candidate.error());
            }
            const auto live = found->second.as<sol::table>();
            size_t count = 0;
            for (const auto& pair : live)
            {
                (void)pair;
                ++count;
            }
            for (const auto& [key, value] : *candidate)
            {
                const auto type = value.get_type();
                if (count == 0 || key.get_type() != sol::type::string ||
                    (type != sol::type::number && type != sol::type::string && type != sol::type::boolean) ||
                    (type == sol::type::number && !std::isfinite(value.as<double>())) ||
                    live.raw_get<sol::object>(key).get_type() != type)
                {
                    return makeError(ErrorCode::InvalidArgument, "{} changed definition schema or has an invalid value",
                                     path);
                }
                --count;
                fields.push_back({live, key.as<std::string>(), value});
            }
            if (count != 0)
            {
                return makeError(ErrorCode::InvalidArgument, "{} removed definition keys", path);
            }
        }
        return {};
    };
    const auto result = validate();
    auto hashes = std::move(m_sources);
    finishReload(false);
    if (result)
    {
        for (auto& field : fields)
        {
            field.target.raw_set(field.key, field.value);
        }
        for (const auto& [path, hash] : hashes)
        {
            m_sources[path] = hash;
        }
    }
    return result;
}

void ScriptSandbox::beginReload()
{
    m_previousRequired.swap(m_required);
    m_previousSources = m_sources;
    if (!m_previousRequired.empty())
    {
        m_sources.clear();
    }
    m_stage.emplace(m_lua, sol::create);
    startBudget();
    m_activateStage = m_prepareStage(*m_stage, m_lua.globals().raw_get<sol::object>("rm")).get<sol::function>();
    m_stage->set_function("require", [this](const std::string& name) { return require(name); });
}

void ScriptSandbox::finishReload(bool commit)
{
    if (commit)
    {
        startBudget();
        m_activateStage();
        auto meta = m_lua.create_table();
        meta[sol::meta_function::index] = m_lua.globals();
        (*m_stage)[sol::metatable_key] = meta;
    }
    else
    {
        m_previousRequired.swap(m_required);
        m_previousSources.swap(m_sources);
    }
    m_previousRequired.clear();
    m_previousSources.clear();
    m_activateStage = sol::nil;
    m_stage.reset();
}
#endif

void ScriptSandbox::startBudget()
{
    m_deadline = std::chrono::steady_clock::now() + kBudget;
    lua_sethook(m_lua.lua_state(), &ScriptSandbox::budgetHook, LUA_MASKCOUNT, kBudgetCheckInstructions);
}

Result<sol::object> ScriptSandbox::run(std::string_view script, const std::filesystem::path& file)
{
    Result<std::string> text = readTextFile(file);
    if (!text)
    {
        return makeError(text.error().code, "{}: {}", script, text.error().message);
    }
#if defined(RM_ENABLE_ASSERTS)
    m_sources[std::string(script)] = std::hash<std::string>{}(*text);
#endif
    if (file.extension() == kGraphExtension)
    {
        text = luaOfGraph(script, *text);
        if (!text)
        {
            return std::unexpected(text.error());
        }
    }
    sol::load_result chunk = m_lua.load(*text, "@" + std::string(script), sol::load_mode::text);
    if (!chunk.valid())
    {
        const sol::error error = chunk;
        return makeError(ErrorCode::ParseError, "{}", error.what());
    }
    sol::protected_function entry = chunk;
#if defined(RM_ENABLE_ASSERTS)
    if (m_stage)
    {
        sol::set_environment(*m_stage, entry);
    }
#endif
    entry.set_error_handler(m_traceback);
    startBudget();
    sol::protected_function_result result = entry();
    if (!result.valid())
    {
        const sol::error error = result;
        return makeError(ErrorCode::Internal, "{}", error.what());
    }
    return sol::object(result.get<sol::object>());
}

Result<sol::table> ScriptSandbox::loadModule(std::string_view script)
{
    const Result<std::filesystem::path> file = resolveScriptPath(m_root, script);
    if (!file)
    {
        return std::unexpected(file.error());
    }
    Result<sol::object> value = run(script, *file);
    if (!value)
    {
        return std::unexpected(value.error());
    }
    if (value->get_type() != sol::type::table)
    {
        return makeError(ErrorCode::InvalidArgument,
                         "{}: a script must return a table of callbacks (end it with `return Script`)", script);
    }
    return value->as<sol::table>();
}

sol::object ScriptSandbox::require(const std::string& name)
{
    if (name.empty() || !std::ranges::all_of(name, isModuleNameCharacter) || name.find("..") != std::string::npos)
    {
        throw std::runtime_error(
            std::format("require('{}'): module names are letters, digits, '_', '-' and '.'", name));
    }
    if (const auto found = m_required.find(name); found != m_required.end())
    {
        return found->second;
    }
    if (!m_requiring.insert(name).second)
    {
        throw std::runtime_error(std::format("require('{}'): the module requires itself", name));
    }
    std::string path = std::string(kScriptFolder) + "/" + name;
    std::ranges::replace(path.begin() + static_cast<std::ptrdiff_t>(kScriptFolder.size()) + 1, path.end(), '.', '/');
    path += ".lua";
    const Result<std::filesystem::path> file = resolveScriptPath(m_root, path);
    Result<sol::object> value = file ? run(path, *file) : std::unexpected(file.error());
    m_requiring.erase(name);
    if (!value)
    {
        throw std::runtime_error(value.error().message);
    }
    return m_required.emplace(name, std::move(*value)).first->second;
}

std::vector<ScriptProperty> ScriptSandbox::declaredProperties(const sol::table& module)
{
    std::vector<ScriptProperty> properties;
    const sol::object declared = module["properties"];
    if (declared.get_type() != sol::type::table)
    {
        return properties;
    }
    for (const auto& [key, value] : declared.as<sol::table>())
    {
        if (key.get_type() != sol::type::string)
        {
            continue;
        }
        std::string name = key.as<std::string>();
        switch (value.get_type())
        {
        case sol::type::boolean:
            properties.push_back({std::move(name), TableValue(value.as<bool>())});
            break;
        case sol::type::number:
            properties.push_back({std::move(name), TableValue(value.as<double>())});
            break;
        case sol::type::string:
            properties.push_back({std::move(name), TableValue(value.as<std::string>())});
            break;
        default:
            break;
        }
    }
    std::ranges::sort(properties, {}, &ScriptProperty::name);
    return properties;
}

Result<ScriptInfo> readScriptInfo(const std::filesystem::path& projectRoot, std::string_view script)
{
    ScriptSandbox sandbox(projectRoot);
    sandbox.lua().create_named_table("rm");
    const Result<sol::table> module = sandbox.loadModule(script);
    if (!module)
    {
        return std::unexpected(module.error());
    }
    return ScriptInfo{.properties = ScriptSandbox::declaredProperties(*module)};
}

} // namespace rm
