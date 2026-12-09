// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Platform/Windows/DiscreteGpuSelection.cpp
//  Description: Asks NVIDIA Optimus and AMD PowerXpress drivers to run the application on the discrete GPU on
//               laptops and hybrid systems. Compiled directly into each executable by rm_configure_executable(),
//               because drivers only read these exports from the .exe itself.
// =====================================================================================================================

extern "C"
{
    __declspec(dllexport) unsigned long NvOptimusEnablement = 0x00000001;
    __declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;
}
