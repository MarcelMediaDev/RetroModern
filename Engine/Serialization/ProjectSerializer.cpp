// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Serialization/ProjectSerializer.cpp
//  Description: rm.project JSON writing, reading and validation.
// =====================================================================================================================

#include "Engine/Serialization/ProjectSerializer.h"

#include "Engine/Core/Assert.h"
#include "Engine/Core/FileSystem.h"
#include "Engine/Core/Log.h"
#include "Engine/Serialization/JsonDocument.h"

#include <algorithm>
#include <array>
#include <format>

namespace rm
{

namespace
{

using detail::Json;

constexpr std::size_t kMaxProjectNameLength = 64;
constexpr std::string_view kForbiddenNameCharacters = "<>:\"/\\|?*";
constexpr std::string_view kSceneExtension = ".rmscene";

void migrateProjectVersion1To2(Json& /*data*/)
{
    // Missing defaultRenderPreset already means inherit from the host.
}

constexpr std::array<detail::Migration, kProjectFormatVersion - 1> kProjectMigrations{&migrateProjectVersion1To2};
constexpr detail::FileFormat kProjectFile{kProjectFormat, kProjectFormatVersion, kProjectMigrations};

Result<std::string> readString(const Json& data, std::string_view field, std::string_view sourceName)
{
    const auto value = data.find(field);
    if (value == data.end() || !value->is_string())
    {
        return makeError(ErrorCode::ParseError, "{}: /data/{}: must be text", sourceName, field);
    }
    return value->get<std::string>();
}

} // namespace

std::string projectNameProblem(std::string_view name)
{
    if (name.empty())
    {
        return "The name is empty.";
    }
    if (name.size() > kMaxProjectNameLength)
    {
        return std::format("The name is longer than {} characters.", kMaxProjectNameLength);
    }
    if (name.front() == ' ' || name.back() == ' ' || name.front() == '.' || name.back() == '.')
    {
        return "The name cannot start or end with a space or a dot.";
    }
    for (const char character : name)
    {
        if (kForbiddenNameCharacters.find(character) != std::string_view::npos ||
            static_cast<unsigned char>(character) < 0x20)
        {
            return R"(The name cannot contain < > : " / \ | ? * or control characters.)";
        }
    }
    return {};
}

std::string startupScenePathProblem(std::string_view path)
{
    if (path.empty())
    {
        return "The startup scene is empty.";
    }
    if (path.find('\\') != std::string_view::npos || path.find(':') != std::string_view::npos || path.front() == '/')
    {
        return "The startup scene must be a path inside the project, with '/' between folders.";
    }
    std::size_t start = 0;
    while (start <= path.size())
    {
        const std::size_t end = std::min(path.find('/', start), path.size());
        const std::string_view part = path.substr(start, end - start);
        if (part.empty() || part == "." || part == "..")
        {
            return "The startup scene must be a path inside the project, without empty, '.' or '..' parts.";
        }
        start = end + 1;
    }
    if (!path.ends_with(kSceneExtension) || path.size() == kSceneExtension.size() || path.ends_with("/.rmscene"))
    {
        return "The startup scene must be a .rmscene file.";
    }
    return {};
}

std::string serializeProject(const ProjectDescriptor& project)
{
    RM_ASSERT(projectNameProblem(project.name).empty(), "Saving a project with an invalid name");
    Json data = Json::object();
    data["name"] = project.name;
    data["startupScene"] = project.startupScene;
    if (!project.defaultRenderPreset.empty())
    {
        data["defaultRenderPreset"] = project.defaultRenderPreset;
    }
    return detail::documentToText(kProjectFile, std::move(data));
}

Result<ProjectDescriptor> deserializeProject(std::string_view text, std::string_view sourceName)
{
    const Result<Json> document = detail::parseDocument(text, sourceName, kProjectFile);
    if (!document)
    {
        return std::unexpected(document.error());
    }
    const Json& data = (*document)["data"];
    if (!data.is_object())
    {
        return makeError(ErrorCode::ParseError, "{}: /data: must be an object", sourceName);
    }
    Result<std::string> name = readString(data, "name", sourceName);
    if (!name)
    {
        return std::unexpected(name.error());
    }
    if (const std::string problem = projectNameProblem(*name); !problem.empty())
    {
        return makeError(ErrorCode::ParseError, "{}: /data/name: {}", sourceName, problem);
    }
    Result<std::string> startupScene = readString(data, "startupScene", sourceName);
    if (!startupScene)
    {
        return std::unexpected(startupScene.error());
    }
    if (const std::string problem = startupScenePathProblem(*startupScene); !problem.empty())
    {
        return makeError(ErrorCode::ParseError, "{}: /data/startupScene: {}", sourceName, problem);
    }
    std::string preset;
    if (data.contains("defaultRenderPreset"))
    {
        auto value = readString(data, "defaultRenderPreset", sourceName);
        if (!value)
        {
            return std::unexpected(value.error());
        }
        preset = std::move(*value);
    }
    for (const auto& [field, value] : data.items())
    {
        if (field != "name" && field != "startupScene" && field != "defaultRenderPreset")
        {
            RM_LOG_WARN("Serialization", "{}: /data/{}: unknown field, ignored", sourceName, field);
        }
    }
    return ProjectDescriptor{.name = std::move(*name), .startupScene = std::move(*startupScene),
                             .defaultRenderPreset = std::move(preset)};
}

Result<void> saveProject(const std::filesystem::path& path, const ProjectDescriptor& project)
{
    return writeTextFileAtomically(path, serializeProject(project));
}

Result<ProjectDescriptor> loadProject(const std::filesystem::path& path)
{
    const Result<std::string> text = readTextFile(path);
    if (!text)
    {
        return std::unexpected(text.error());
    }
    return deserializeProject(*text, path.string());
}

} // namespace rm
