// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/Scene/ScriptComponents.h
//  Description: The component that gives an object behaviour from a Lua script.
// =====================================================================================================================

#pragma once

#include "Engine/Scene/TypeInfo.h"

#include <string>

namespace rm
{

// Runs a Lua script on the object while the game runs. The script is a file of the project, such as
// "Scripts/Lua/door.lua", that returns a table of callbacks (onStart, onUpdate, ...). The script lists the settings
// it exposes in its `properties` table; `values` holds the ones this object overrides, by name.
struct ScriptComponent
{
    std::string script; // the file's path from the project folder, with forward slashes; empty for none
    ValueTable values;
};

} // namespace rm
