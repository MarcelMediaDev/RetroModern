// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Assets/HeightmapIO.h
//  Description: Reads and writes terrain heights as greyscale images (PNG) and 16-bit RAW files.
// =====================================================================================================================
#pragma once

#include "Engine/Core/Result.h"

#include <cstdint>
#include <filesystem>
#include <vector>

namespace rm
{

#if defined(RM_ENABLE_ASSERTS)
struct CapturedFrame;
// Store the visible display colours as a top-down RGB PNG, independently of framebuffer alpha.
[[nodiscard]] Result<void> saveCapture(const std::filesystem::path& path, const CapturedFrame& frame);
#endif

// A square grid of height samples, 0 the lowest and 65535 the highest, row after row.
struct HeightmapSamples
{
    uint32_t side = 0;
    std::vector<uint16_t> values; // side x side
};

// Reads a PNG (8 or 16 bits; colour images use their brightness) or a .raw / .r16 file of little-endian 16-bit samples
// whose count is a square. Fails with a message saying what is wrong, for example when the image is not square or is
// smaller than 3 or larger than 513 samples a side.
[[nodiscard]] Result<HeightmapSamples> loadHeightmap(const std::filesystem::path& path);

// An 8-bit greyscale PNG (the 16-bit samples lose their low byte; use RAW for the full range).
[[nodiscard]] Result<void> saveHeightmapPng(const std::filesystem::path& path, const HeightmapSamples& samples);
// 16-bit little-endian samples with no header, as terrain tools such as Unity and World Machine read.
[[nodiscard]] Result<void> saveHeightmapRaw(const std::filesystem::path& path, const HeightmapSamples& samples);

} // namespace rm