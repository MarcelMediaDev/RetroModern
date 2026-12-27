// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Serialization/ProjectSerializer.h
//  Description: Saving and loading project files (<Name>.rmproject in the project's root folder) as versioned
//               rm.project JSON.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Result.h"

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>

namespace rm
{

inline constexpr std::string_view kProjectFormat = "rm.project";
// Increment when the shape or meaning of project files changes, and add a migration from the previous version.
inline constexpr uint32_t kProjectFormatVersion = 2;
inline constexpr std::string_view kProjectFileExtension = ".rmproject";

struct ProjectDescriptor
{
    // Shown to people; also the project file's name.
    std::string name;
    // The scene opened with the project, relative to the project's root folder with '/' separators, for example
    // "Scenes/Main.rmscene".
    std::string startupScene;
    // Empty retains the host's default. A scene can override the project by name.
    std::string defaultRenderPreset{};
};

// Empty when `name` can be a project name, otherwise why not: it must not be empty, longer than 64 characters, start
// or end with a space or a dot, or contain < > : " / \ | ? * or control characters, because it is also a file name.
[[nodiscard]] std::string projectNameProblem(std::string_view name);

// Empty when `path` can be a startup scene, otherwise why not: a relative path inside the project (no drive, no
// leading '/', no "." or ".." parts, no '\') ending in ".rmscene".
[[nodiscard]] std::string startupScenePathProblem(std::string_view path);

// The project as rm.project JSON text. The same project always gives the same text.
[[nodiscard]] std::string serializeProject(const ProjectDescriptor& project);

// Reads rm.project JSON text. Fails with ParseError ("<sourceName>: <JSON pointer>: <problem>") when the text is not
// a valid project, including an invalid name or startup scene, or Unsupported when it is from a newer engine.
// Unknown fields are ignored with a warning.
[[nodiscard]] Result<ProjectDescriptor> deserializeProject(std::string_view text, std::string_view sourceName);

[[nodiscard]] Result<void> saveProject(const std::filesystem::path& path, const ProjectDescriptor& project);
[[nodiscard]] Result<ProjectDescriptor> loadProject(const std::filesystem::path& path);

} // namespace rm
