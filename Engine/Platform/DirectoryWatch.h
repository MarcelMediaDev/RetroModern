// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-20
//  File:        Engine/Platform/DirectoryWatch.h
//  Description: Internal development worker for recursive directory notifications.
// =====================================================================================================================

#pragma once

#if defined(RM_ENABLE_ASSERTS)
#include <atomic>
#include <cstdint>
#include <filesystem>
#include <stop_token>

namespace rm::detail
{
// The filesystem identifies an atomic replacement by file ID even when its size and write time are preserved.
// ChangeTime also covers in-place edits followed by restoring the write time.
struct FileRevision
{
    uint64_t fileId = 0;
    int64_t changeTime = 0;
    bool operator==(const FileRevision&) const = default;
};

[[nodiscard]] FileRevision fileRevision(const std::filesystem::path& path);
void watchDirectory(std::stop_token stop, const std::filesystem::path& root, std::atomic<bool>& dirty,
                    std::atomic<bool>& unavailable);
}
#endif
