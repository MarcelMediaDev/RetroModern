// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/UI/WelcomeScreen.h
//  Description: The screen shown while no project is open: recent projects, opening a project file and creating a
//               new project.
// =====================================================================================================================

#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>

namespace rm
{
class Platform;
}

namespace rm::editor
{

class RecentProjects;

struct WelcomeRequest
{
    enum class Kind : uint8_t
    {
        Open,         // open the project file `path`
        ChooseToOpen, // let the user pick a project file to open
        Create,       // create the project `name` in the folder `path`
    };
    Kind kind = Kind::Open;
    std::filesystem::path path;
    std::string name;
};

class WelcomeScreen
{
public:
    WelcomeScreen(Platform& platform, RecentProjects& recent);

    // Where new projects are created unless the user picks another folder.
    void setDefaultLocation(const std::filesystem::path& location);

    // Draws the screen over the window's area below the main menu. Returns what the user asked for, if anything.
    [[nodiscard]] std::optional<WelcomeRequest> draw();

    // Shown until the next request.
    void showError(std::string message) { m_error = std::move(message); }

private:
    void drawRecentProjects(std::optional<WelcomeRequest>& request);
    void drawNewProject(std::optional<WelcomeRequest>& request);

    Platform& m_platform;
    RecentProjects& m_recent;
    std::array<char, 128> m_name{};
    std::array<char, 1024> m_location{}; // UTF-8
    std::string m_error;
};

} // namespace rm::editor
