// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Project/RecentProjects.h
//  Description: The list of recently opened project files shown on the welcome screen, kept in a per-user text file
//               (one UTF-8 path per line, most recent first).
// =====================================================================================================================

#pragma once

#include <cstddef>
#include <filesystem>
#include <vector>

namespace rm::editor
{

class RecentProjects
{
public:
    static constexpr std::size_t kMaxEntries = 10;

    // Reads the list from `file`; a missing file is an empty list. An empty path keeps the list in memory only.
    void load(const std::filesystem::path& file);
    // Writes the list to the file given to load(); failures are logged.
    void save() const;

    // Moves `project` to the top, adding it when it is new; the oldest entry beyond kMaxEntries is dropped.
    void add(const std::filesystem::path& project);
    void remove(const std::filesystem::path& project);

    [[nodiscard]] const std::vector<std::filesystem::path>& entries() const { return m_entries; }

private:
    std::filesystem::path m_file;
    std::vector<std::filesystem::path> m_entries;
};

} // namespace rm::editor
