// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Project/Project.h
//  Description: The project open in the editor, and creating new projects with the standard folder layout.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Result.h"
#include "Engine/Serialization/ProjectSerializer.h"

#include <filesystem>
#include <string_view>

namespace rm
{
class ComponentRegistry;
class Scene;
} // namespace rm

namespace rm::editor
{

// Where new projects keep their first scene.
inline constexpr std::string_view kDefaultStartupScene = "Scenes/Main.rmscene";

struct EditorProject
{
    // The <Name>.rmproject file; its folder is the project's root.
    std::filesystem::path file;
    ProjectDescriptor descriptor;

    [[nodiscard]] std::filesystem::path root() const { return file.parent_path(); }
    [[nodiscard]] std::filesystem::path startupScenePath() const;
};

// The folder createProject() makes for `name` in `location`.
[[nodiscard]] std::filesystem::path projectFolder(const std::filesystem::path& location, std::string_view name);

// Creates <location>/<name>/ with the standard folders (Scenes, Assets/{Models,Textures,Materials,Audio,Animations},
// Scripts/{Lua,Visual}, UI, Prefabs, ProjectSettings), saves `startupScene` as Scenes/Main.rmscene and writes
// <name>.rmproject, whose path it returns. Fails without creating anything when the name is invalid or the folder
// already exists and is not empty.
[[nodiscard]] Result<std::filesystem::path> createProject(const std::filesystem::path& location, std::string_view name,
                                                          const Scene& startupScene, const ComponentRegistry& registry);

} // namespace rm::editor
