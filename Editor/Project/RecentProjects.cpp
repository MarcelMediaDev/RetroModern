// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Project/RecentProjects.cpp
//  Description: Implementation of the recent projects list.
// =====================================================================================================================

#include "Editor/Project/RecentProjects.h"

#include "Engine/Core/FileSystem.h"
#include "Engine/Core/Log.h"

#include <algorithm>
#include <string>
#include <string_view>

namespace rm::editor
{

namespace
{

// Existing files are compared by the file system, so two spellings of one file are one entry; missing files by their
// normalised paths.
bool samePath(const std::filesystem::path& left, const std::filesystem::path& right)
{
    std::error_code error;
    if (std::filesystem::equivalent(left, right, error))
    {
        return true;
    }
    return left.lexically_normal() == right.lexically_normal();
}

} // namespace

void RecentProjects::load(const std::filesystem::path& file)
{
    m_file = file;
    m_entries.clear();
    if (file.empty())
    {
        return;
    }
    const Result<std::string> text = readTextFile(file);
    if (!text)
    {
        if (text.error().code != ErrorCode::NotFound)
        {
            RM_LOG_WARN("Editor", "Cannot read the recent projects: {}", text.error().message);
        }
        return;
    }
    std::string_view rest = *text;
    while (!rest.empty() && m_entries.size() < kMaxEntries)
    {
        const std::size_t end = std::min(rest.find('\n'), rest.size());
        std::string_view line = rest.substr(0, end);
        rest.remove_prefix(std::min(end + 1, rest.size()));
        if (line.ends_with('\r'))
        {
            line.remove_suffix(1);
        }
        if (!line.empty())
        {
            const std::filesystem::path entry = pathFromUtf8(line);
            if (std::ranges::none_of(m_entries, [&](const auto& known) { return samePath(known, entry); }))
            {
                m_entries.push_back(entry);
            }
        }
    }
}

void RecentProjects::save() const
{
    if (m_file.empty())
    {
        return;
    }
    std::string text;
    for (const std::filesystem::path& entry : m_entries)
    {
        text += pathToUtf8(entry);
        text += '\n';
    }
    if (const Result<void> written = writeTextFileAtomically(m_file, text); !written)
    {
        RM_LOG_WARN("Editor", "Cannot save the recent projects: {}", written.error().message);
    }
}

void RecentProjects::add(const std::filesystem::path& project)
{
    remove(project);
    m_entries.insert(m_entries.begin(), project);
    if (m_entries.size() > kMaxEntries)
    {
        m_entries.resize(kMaxEntries);
    }
}

void RecentProjects::remove(const std::filesystem::path& project)
{
    std::erase_if(m_entries, [&](const std::filesystem::path& entry) { return samePath(entry, project); });
}

} // namespace rm::editor
