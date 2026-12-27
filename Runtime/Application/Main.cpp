// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Runtime/Application/Main.cpp
//  Description: Entry point of RetroModernRuntime.exe.
// =====================================================================================================================

#include "Runtime/Application/RuntimeApplication.h"

#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>
#include <string_view>

#include <windows.h>

int wmain(int argc, wchar_t** argv)
{
    uint32_t frames = 0;
    std::filesystem::path project;
    bool valid = true;
#if defined(RM_RUNTIME_LAPTOP_DEFAULTS)
    constexpr bool laptopDefaults = true;
#else
    constexpr bool laptopDefaults = false;
#endif
    // Native swap is the default. A black client area restarts the player on the surface path.
    bool native = true;
    bool filtered = laptopDefaults;
    bool displaySelected = false;
    bool trianglesSelected = false;
    for (int i = 1; i < argc; i += 2)
    {
        if (i + 1 >= argc || !argv[i + 1][0])
        {
            valid = false;
            break;
        }
        const std::wstring_view key(argv[i]);
        if (key == L"--project" && project.empty())
        {
            project = argv[i + 1];
        }
        else if (key == L"--display" && !displaySelected)
        {
            const std::wstring_view mode(argv[i + 1]);
            displaySelected = true;
            native = mode == L"native";
            if (!native && mode != L"surface")
                valid = false;
        }
        else if (key == L"--triangles" && !trianglesSelected)
        {
            const std::wstring_view mode(argv[i + 1]);
            trianglesSelected = true;
            filtered = mode == L"filtered";
            if (!filtered && mode != L"standard")
                valid = false;
        }
        else if (key == L"--profile-frames" && !frames)
        {
            for (const wchar_t c : std::wstring_view(argv[i + 1]))
            {
                if (c < L'0' || c > L'9' ||
                    (frames = frames * 10 + static_cast<uint32_t>(c - L'0')) > rm::RuntimeProfile::kLimit)
                {
                    valid = false;
                    break;
                }
            }
            if (!frames)
                valid = false;
        }
        else
            valid = false;
    }
    if (!valid)
    {
        std::cerr << "Usage: RetroModernRuntime [--project <file.rmproject>] [--display native|surface] "
                     "[--triangles filtered|standard] [--profile-frames 1..131072]\n";
        return 2;
    }
    if (project.empty())
    {
        // A portable build ships Name.exe beside Name/Name.rmproject. Use the actual executable
        // location even when started through a shortcut with a different working directory.
        wchar_t* program = nullptr;
        if (_get_wpgmptr(&program) != 0 || !program)
        {
            std::cerr << "Cannot locate the runtime executable.\n";
            return 1;
        }
        const std::filesystem::path executable(program);
        const auto name = executable.stem();
        const auto bundled = executable.parent_path() / name / (name.wstring() + L".rmproject");
        std::error_code error;
        if (std::filesystem::exists(bundled, error) || error)
        {
            project = bundled;
        }
    }
    rm::RuntimeApplication application(project, frames, native, filtered, !displaySelected);
    const int code = application.run();
    if (!application.surfaceFallback())
    {
        return code;
    }
    // The OpenGL context cannot move onto a surface window, so start again on the compatibility path.
    wchar_t module[MAX_PATH]{};
    GetModuleFileNameW(nullptr, module, MAX_PATH);
    std::wstring command = L"\"";
    command += module;
    command += L"\"";
    for (int i = 1; i < argc; ++i)
    {
        command += L" \"";
        command += argv[i];
        command += L'"';
    }
    command += L" --display surface";
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(nullptr, command.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &startup, &process))
    {
        std::cerr << "Cannot restart with surface presentation.\n";
        return 1;
    }
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return 0;
}
