// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-14
//  File:        Engine/Scripting/ScriptSaveApi.cpp
//  Description: Bounded, project-local save slots for Lua scripts.
// =====================================================================================================================

#include "Engine/Scripting/ScriptApi.h"

#include "Engine/Core/FileSystem.h"

#include <cstdlib>
#include <format>
#include <fstream>

namespace rm
{
namespace
{
constexpr std::size_t kSaveLimit = 65536;

// No script-controlled paths. Different checkouts have independent development saves.
std::filesystem::path saveDirectory(const ScriptApiContext& context)
{
    if (context.saveDirectory.is_absolute())
    {
        return context.saveDirectory;
    }
    if (context.projectRoot.empty())
    {
        return {};
    }
    std::error_code error;
    const auto root = std::filesystem::canonical(context.projectRoot, error);
    if (error)
    {
        return {};
    }
    uint64_t key = 14695981039346656037ULL;
    for (const char c : pathToUtf8(root))
    {
        key = (key ^ static_cast<unsigned char>(c)) * 1099511628211ULL;
    }
#ifdef _WIN32
    wchar_t* directory = nullptr;
    if (_wdupenv_s(&directory, nullptr, L"LOCALAPPDATA") != 0 || !directory)
    {
        return {};
    }
    const std::filesystem::path base(directory);
    std::free(directory);
#else
    const char* home = std::getenv("HOME");
    if (!home)
    {
        return {};
    }
    const auto base = std::filesystem::path(home) / ".local/share";
#endif
    if (!base.is_absolute())
    {
        return {};
    }
    return base / "RetroModern" / "Saves" / std::format("{:016x}", key);
}

std::filesystem::path saveSlot(const ScriptApiContext& context, int slot)
{
    if (slot < 1 || slot > 3 || context.saveDirectory.empty())
    {
        return {};
    }
    return context.saveDirectory / std::format("slot{}.sav", slot);
}
} // namespace

void bindSaveApi(sol::state& lua, ScriptApiContext& context)
{
    context.saveDirectory = saveDirectory(context);
    sol::table rm = lua["rm"];
    sol::table save = lua.create_table();
    const auto readSlot = [&context](int slot) -> sol::optional<std::string>
    {
        const auto file = saveSlot(context, slot);
        std::error_code error;
        if (file.empty())
        {
            return sol::nullopt;
        }
        if (!std::filesystem::exists(file, error) && !error)
        {
            return std::string{};
        }
        const auto size = std::filesystem::file_size(file, error);
        if (error || size == 0 || size > kSaveLimit)
        {
            return sol::nullopt;
        }
        std::string data(static_cast<std::size_t>(size), '\0');
        std::ifstream stream(file, std::ios::binary);
        if (!stream.read(data.data(), static_cast<std::streamsize>(size)) || stream.peek() != EOF)
        {
            return sol::nullopt;
        }
        return data;
    };
    save["read"] = readSlot;
    save["erase"] = [&context, readSlot](int slot, const std::string& expected)
    {
        const auto current = readSlot(slot);
        if (!current || expected.empty() || *current != expected)
        {
            return false;
        }
        std::error_code error;
        return std::filesystem::remove(saveSlot(context, slot), error);
    };
    save["write"] = [&context](int slot, const std::string& data)
    {
        const auto file = saveSlot(context, slot);
        return !file.empty() && !data.empty() && data.size() <= kSaveLimit &&
               writeTextFileAtomically(file, data).has_value();
    };
    rm["save"] = save;
}

} // namespace rm
