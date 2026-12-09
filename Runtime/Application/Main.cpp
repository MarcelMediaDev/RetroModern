// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Runtime/Application/Main.cpp
//  Description: Entry point of RetroModernRuntime.exe.
// =====================================================================================================================

#include "Runtime/Application/RuntimeApplication.h"

int main(int /*argc*/, char** /*argv*/)
{
    rm::RuntimeApplication application;
    return application.run();
}
