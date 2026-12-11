// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/Scripting/ScriptInfo.h
//  Description: Finding a script file of a project and reading what it exposes, without running a game.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Result.h"
#include "Engine/Scene/TypeInfo.h"

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace rm
{

// The folder of a project that holds its Lua scripts, from the project folder.
inline constexpr std::string_view kScriptFolder = "Scripts/Lua";

// The file a script path of a ScriptComponent names, for a project in `projectRoot`. Fails for paths that are empty,
// absolute, leave the scripts folder, or do not end in ".lua" or ".rmgraph" (a visual script); the file itself may not
// exist.
[[nodiscard]] Result<std::filesystem::path> resolveScriptPath(const std::filesystem::path& projectRoot,
                                                              std::string_view script);

// One setting a script exposes in its `properties` table, with the value it has unless an object overrides it.
struct ScriptProperty
{
    std::string name;
    TableValue defaultValue;
};

struct ScriptInfo
{
    std::vector<ScriptProperty> properties; // by name
};

// Runs the script file's top level in a sandbox that has no game (the `rm` table is empty) and reads its `properties`.
// Fails with the message the script gives (`Scripts/Lua/door.lua:3: ...`) when it cannot be read, loaded or run to the
// end, or does not return a table.
[[nodiscard]] Result<ScriptInfo> readScriptInfo(const std::filesystem::path& projectRoot, std::string_view script);

} // namespace rm
