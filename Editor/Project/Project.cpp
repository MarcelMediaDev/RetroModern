// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Project/Project.cpp
//  Description: Implementation of project creation.
// =====================================================================================================================

#include "Editor/Project/Project.h"

#include "Engine/Core/FileSystem.h"
#include "Engine/Serialization/SceneSerializer.h"

#include <array>
#include <string>
#include <system_error>

namespace rm::editor
{

namespace
{

// The layout in ENGINE_ARCHITECTURE.md; Cache/ is made when something is cached.
constexpr std::array<std::string_view, 11> kProjectFolders{
    "Scenes",       "Assets/Models",     "Assets/Textures", "Assets/Materials",
    "Assets/Audio", "Assets/Animations", "Scripts/Lua",     "Scripts/Visual",
    "UI",           "Prefabs",           "ProjectSettings",
};

} // namespace

std::filesystem::path EditorProject::startupScenePath() const
{
    return (root() / pathFromUtf8(descriptor.startupScene)).make_preferred();
}

std::filesystem::path projectFolder(const std::filesystem::path& location, std::string_view name)
{
    return location / pathFromUtf8(name);
}

Result<std::filesystem::path> createProject(const std::filesystem::path& location, std::string_view name,
                                            const Scene& startupScene, const ComponentRegistry& registry)
{
    if (const std::string problem = projectNameProblem(name); !problem.empty())
    {
        return makeError(ErrorCode::InvalidArgument, "{}", problem);
    }
    if (location.empty() || !location.is_absolute())
    {
        return makeError(ErrorCode::InvalidArgument, "Choose the folder to create the project in.");
    }
    const std::filesystem::path root = projectFolder(location, name);
    std::error_code error;
    if (std::filesystem::exists(root, error) && !std::filesystem::is_empty(root, error))
    {
        return makeError(ErrorCode::InvalidArgument, "{} already exists and is not empty.", pathToUtf8(root));
    }
    for (const std::string_view folder : kProjectFolders)
    {
        std::filesystem::create_directories(root / folder, error);
        if (error)
        {
            return makeError(ErrorCode::IoError, "Could not create {}: {}", pathToUtf8(root / folder), error.message());
        }
    }

    const EditorProject project{
        .file = root / pathFromUtf8(std::string(name) + std::string(kProjectFileExtension)),
        .descriptor = ProjectDescriptor{.name = std::string(name), .startupScene = std::string(kDefaultStartupScene)},
    };
    if (Result<void> saved = saveScene(project.startupScenePath(), startupScene, registry); !saved)
    {
        return std::unexpected(saved.error());
    }
    if (Result<void> saved = saveProject(project.file, project.descriptor); !saved)
    {
        return std::unexpected(saved.error());
    }
    return project.file;
}

} // namespace rm::editor
