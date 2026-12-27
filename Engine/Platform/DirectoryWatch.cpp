// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-20
//  File:        Engine/Platform/DirectoryWatch.cpp
//  Description: Watches subtree changes on a worker and retries lost watches.
// =====================================================================================================================

#include "Engine/Platform/DirectoryWatch.h"

#if defined(RM_ENABLE_ASSERTS)
#include <windows.h>
#include <chrono>
#include <memory>
#include <thread>

namespace rm::detail
{
FileRevision fileRevision(const std::filesystem::path& path)
{
    const auto handle = CreateFileW(path.c_str(), FILE_READ_ATTRIBUTES,
                                    FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
                                    FILE_ATTRIBUTE_NORMAL, nullptr);
    if (handle == INVALID_HANDLE_VALUE)
    {
        return {};
    }
    const std::unique_ptr<void, decltype(&CloseHandle)> file(handle, &CloseHandle);
    FileRevision revision;
    BY_HANDLE_FILE_INFORMATION identity{};
    if (GetFileInformationByHandle(file.get(), &identity))
    {
        revision.fileId = (uint64_t{identity.nFileIndexHigh} << 32) | identity.nFileIndexLow;
    }
    FILE_BASIC_INFO basic{};
    if (GetFileInformationByHandleEx(file.get(), FileBasicInfo, &basic, sizeof(basic)))
    {
        revision.changeTime = basic.ChangeTime.QuadPart;
    }
    return revision;
}

void watchDirectory(std::stop_token stop, const std::filesystem::path& root, std::atomic<bool>& dirty,
                    std::atomic<bool>& unavailable)
{
    using Watch = std::unique_ptr<void, decltype(&FindCloseChangeNotification)>;
    while (!stop.stop_requested())
    {
        const auto handle = FindFirstChangeNotificationW(root.c_str(), TRUE,
                                                         FILE_NOTIFY_CHANGE_FILE_NAME | FILE_NOTIFY_CHANGE_DIR_NAME |
                                                             FILE_NOTIFY_CHANGE_LAST_WRITE | FILE_NOTIFY_CHANGE_SIZE);
        if (handle != INVALID_HANDLE_VALUE)
        {
            const Watch watch(handle, &FindCloseChangeNotification);
            unavailable.store(false);
            // Cover the gap between initial load and arming or recovering a watch.
            dirty.store(true);
            while (!stop.stop_requested())
            {
                const auto result = WaitForSingleObject(handle, 50);
                if (result == WAIT_TIMEOUT)
                {
                    continue;
                }
                if (result != WAIT_OBJECT_0 || !FindNextChangeNotification(handle))
                {
                    break;
                }
                dirty.store(true);
            }
        }
        unavailable.store(true);
        dirty.store(true);
        for (int i = 0; i < 10 && !stop.stop_requested(); ++i)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
    }
}
} // namespace rm::detail
#endif
