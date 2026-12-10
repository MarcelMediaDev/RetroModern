// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/UI/WelcomeScreen.cpp
//  Description: Implementation of the welcome screen.
// =====================================================================================================================

#include "Editor/UI/WelcomeScreen.h"

#include "Editor/Project/Project.h"
#include "Editor/Project/RecentProjects.h"
#include "Editor/UI/Theme.h"
#include "Engine/Core/FileSystem.h"
#include "Engine/Platform/Platform.h"
#include "Engine/Serialization/ProjectSerializer.h"

#include <imgui.h>

#include <algorithm>
#include <string_view>
#include <system_error>

namespace rm::editor
{

namespace
{

constexpr std::string_view kStartingName = "MyGame";

template <std::size_t Size>
void copyToBuffer(std::array<char, Size>& buffer, std::string_view text)
{
    const std::size_t length = std::min(text.size(), Size - 1);
    std::copy_n(text.data(), length, buffer.data());
    buffer[length] = '\0';
}

} // namespace

WelcomeScreen::WelcomeScreen(Platform& platform, RecentProjects& recent)
    : m_platform(platform)
    , m_recent(recent)
{
    copyToBuffer(m_name, kStartingName);
}

void WelcomeScreen::setDefaultLocation(const std::filesystem::path& location)
{
    copyToBuffer(m_location, pathToUtf8(location));
}

std::optional<WelcomeRequest> WelcomeScreen::draw()
{
    const ImGuiViewport& viewport = *ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport.WorkPos);
    ImGui::SetNextWindowSize(viewport.WorkSize);
    constexpr ImGuiWindowFlags kFlags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                                        ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoDocking |
                                        ImGuiWindowFlags_NoBringToFrontOnFocus;
    std::optional<WelcomeRequest> request;
    if (ImGui::Begin("##Welcome", nullptr, kFlags))
    {
        const EditorTheme& theme = defaultTheme();
        const float fontSize = ImGui::GetFontSize();
        const float width = std::min(ImGui::GetContentRegionAvail().x, fontSize * 52.0f);
        const float left = std::max((ImGui::GetWindowWidth() - width) * 0.5f, ImGui::GetStyle().WindowPadding.x);
        ImGui::SetCursorPos(ImVec2(left, std::max(viewport.WorkSize.y * 0.12f, fontSize * 2.0f)));
        ImGui::BeginGroup();
        ImGui::PushStyleColor(ImGuiCol_Text, theme.colors.accent);
        ImGui::SetWindowFontScale(2.0f);
        ImGui::TextUnformatted("RetroModern");
        ImGui::SetWindowFontScale(1.0f);
        ImGui::PopStyleColor();
        ImGui::TextColored(theme.colors.textMuted,
                           "Authentic retro visuals, modern functionality, accessible development.");
        ImGui::Dummy(ImVec2(0.0f, fontSize));

        if (ImGui::BeginTable("welcome", 2, ImGuiTableFlags_SizingStretchSame, ImVec2(width, 0.0f)))
        {
            ImGui::TableNextColumn();
            drawRecentProjects(request);
            ImGui::TableNextColumn();
            drawNewProject(request);
            ImGui::EndTable();
        }

        if (!m_error.empty())
        {
            ImGui::Dummy(ImVec2(0.0f, fontSize * 0.5f));
            ImGui::PushTextWrapPos(left + width);
            ImGui::TextColored(theme.colors.error, "%s", m_error.c_str());
            ImGui::PopTextWrapPos();
        }
        ImGui::EndGroup();
    }
    ImGui::End();
    if (request)
    {
        m_error.clear();
    }
    return request;
}

void WelcomeScreen::drawRecentProjects(std::optional<WelcomeRequest>& request)
{
    const EditorTheme& theme = defaultTheme();
    ImGui::SeparatorText("Recent projects");
    if (m_recent.entries().empty())
    {
        ImGui::TextColored(theme.colors.textMuted, "Projects you open or create appear here.");
    }
    std::optional<std::filesystem::path> removed;
    int index = 0;
    for (const std::filesystem::path& entry : m_recent.entries())
    {
        ImGui::PushID(index++);
        std::error_code error;
        const bool exists = std::filesystem::is_regular_file(entry, error);
        const std::string name = pathToUtf8(entry.stem());
        const std::string location = pathToUtf8(entry.parent_path());
        if (ImGui::Selectable("##entry", false, ImGuiSelectableFlags_AllowOverlap,
                              ImVec2(0.0f, ImGui::GetTextLineHeightWithSpacing() * 2.0f)))
        {
            request = WelcomeRequest{.kind = WelcomeRequest::Kind::Open, .path = entry, .name = {}};
        }
        if (ImGui::BeginPopupContextItem("entry menu"))
        {
            if (ImGui::MenuItem("Remove from List"))
            {
                removed = entry;
            }
            ImGui::EndPopup();
        }
        ImGui::SetItemTooltip("%s", exists ? "Open this project. Right-click to remove it from the list."
                                           : "The project file is no longer there. Right-click to remove it.");
        ImGui::SameLine(ImGui::GetStyle().FramePadding.x);
        ImGui::BeginGroup();
        ImGui::TextColored(exists ? theme.colors.text : theme.colors.textMuted, "%s", name.c_str());
        ImGui::TextColored(theme.colors.textMuted, "%s%s", location.c_str(), exists ? "" : " (not found)");
        ImGui::EndGroup();
        ImGui::PopID();
    }
    if (removed)
    {
        m_recent.remove(*removed);
        m_recent.save();
    }
    ImGui::Spacing();
    if (ImGui::Button("Open Project..."))
    {
        request = WelcomeRequest{.kind = WelcomeRequest::Kind::ChooseToOpen, .path = {}, .name = {}};
    }
    ImGui::SetItemTooltip("Choose a .rmproject file to open (Ctrl+O).");
}

void WelcomeScreen::drawNewProject(std::optional<WelcomeRequest>& request)
{
    const EditorTheme& theme = defaultTheme();
    ImGui::SeparatorText("New project");
    ImGui::TextUnformatted("Name");
    ImGui::SetNextItemWidth(-1.0f);
    ImGui::InputText("##name", m_name.data(), m_name.size());
    ImGui::SetItemTooltip("The project's name, also used for its folder and project file.");

    ImGui::TextUnformatted("Location");
    const float browseWidth = ImGui::CalcTextSize("Browse...").x + ImGui::GetStyle().FramePadding.x * 2.0f;
    ImGui::SetNextItemWidth(-(browseWidth + ImGui::GetStyle().ItemSpacing.x));
    ImGui::InputText("##location", m_location.data(), m_location.size());
    ImGui::SetItemTooltip("The folder the project's folder is created in.");
    ImGui::SameLine();
    if (ImGui::Button("Browse..."))
    {
        m_platform.showOpenFolderDialog(pathFromUtf8(m_location.data()), [this](const std::filesystem::path& folder)
                                        { copyToBuffer(m_location, pathToUtf8(folder)); });
    }
    ImGui::SetItemTooltip("Choose the folder with the system's folder dialog.");

    const std::string_view name(m_name.data());
    const std::filesystem::path location = pathFromUtf8(m_location.data());
    std::string problem = projectNameProblem(name);
    if (problem.empty() && (location.empty() || !location.is_absolute()))
    {
        problem = "Choose a location: a full folder path such as C:/Users/You/Documents/RetroModern.";
    }
    ImGui::PushTextWrapPos(0.0f);
    if (problem.empty())
    {
        ImGui::TextColored(theme.colors.textMuted, "Creates %s", pathToUtf8(projectFolder(location, name)).c_str());
    }
    else
    {
        ImGui::TextColored(theme.colors.warning, "%s", problem.c_str());
    }
    ImGui::PopTextWrapPos();

    ImGui::BeginDisabled(!problem.empty());
    if (ImGui::Button("Create Project"))
    {
        request = WelcomeRequest{.kind = WelcomeRequest::Kind::Create, .path = location, .name = std::string(name)};
    }
    ImGui::EndDisabled();
    ImGui::SetItemTooltip("Create the folders, a first scene with sample objects, and the project file, then open it.");
}

} // namespace rm::editor
