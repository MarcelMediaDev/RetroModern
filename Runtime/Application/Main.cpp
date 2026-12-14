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
#include <string_view>

int wmain(int argc, wchar_t** argv)
{
    if (argc != 1 && (argc != 3 || std::wstring_view(argv[1]) != L"--project" || argv[2][0] == L'\0'))
    {
        std::cerr << "Usage: RetroModernRuntime [--project <file.rmproject>]\n";
        return 2;
    }
    std::filesystem::path project;
    if (argc == 3)
    {
        project = argv[2];
    }
    else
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
    rm::RuntimeApplication application(project);
    return application.run();
}
