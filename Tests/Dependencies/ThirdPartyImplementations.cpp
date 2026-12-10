// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Tests/Dependencies/ThirdPartyImplementations.cpp
//  Description: Compiles the single-header implementations the tests need that no engine module owns:
//               stb_image_write for writing test images.
// =====================================================================================================================

// stb_image's implementation is in Engine/Assets/TextureImporter.cpp, miniaudio's and stb_vorbis's in
// Engine/Audio/AudioDecoder.cpp.
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>
