// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Tests/Dependencies/ThirdPartyImplementations.cpp
//  Description: Compiles the single-header implementations the tests need that no engine module owns yet:
//               miniaudio, and stb_image_write for writing test images.
// =====================================================================================================================

// stb_image's implementation is in Engine/Assets/TextureImporter.cpp. Once Engine/Audio owns miniaudio's
// implementation unit, delete the define here to avoid duplicate symbols.
#define MINIAUDIO_IMPLEMENTATION
#include <miniaudio.h>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>
