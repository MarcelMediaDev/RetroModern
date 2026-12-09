// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Application/Main.cpp
//  Description: Entry point of RetroModernEditor.exe.
// =====================================================================================================================

#include "Editor/Application/EditorApplication.h"

int main(int /*argc*/, char** /*argv*/)
{
    rm::editor::EditorApplication application;
    return application.run();
}
