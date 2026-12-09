// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Tests/Dependencies/ThirdPartyImplementations.cpp
//  Description: Compiles the single-header implementations of stb_image and miniaudio for the
//               dependency smoke tests.
// =====================================================================================================================

// Single-header library implementations for the dependency smoke tests. Once Engine/Assets and Engine/Audio own
// these implementation units and rm_tests links them, delete the matching define here to avoid duplicate symbols.
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#define MINIAUDIO_IMPLEMENTATION
#include <miniaudio.h>
