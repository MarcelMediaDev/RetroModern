// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Tests/TestSounds.h
//  Description: Test helper: writes a short sound file and registers it, so tests can play a sound without assets.
// =====================================================================================================================

#pragma once

#include "Engine/Assets/ResourceRegistry.h"
#include "Engine/Core/Guid.h"

#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <numbers>
#include <string>

namespace rm::test
{

inline constexpr uint32_t kToneRate = 48000;

namespace detail
{

inline void put32(std::string& bytes, uint32_t value)
{
    for (int shift = 0; shift < 32; shift += 8)
    {
        bytes.push_back(static_cast<char>((value >> shift) & 0xFFU));
    }
}

inline void put16(std::string& bytes, uint16_t value)
{
    bytes.push_back(static_cast<char>(value & 0xFFU));
    bytes.push_back(static_cast<char>(value >> 8U));
}

} // namespace detail

// A mono 16-bit WAV file of a 440 Hz tone at half scale in `folder`, registered in `resources` under a new GUID, which
// is returned.
inline Guid addTone(ResourceRegistry& resources, const std::filesystem::path& folder, const std::string& name,
                    double seconds)
{
    using detail::put16;
    using detail::put32;
    const auto frames = static_cast<uint32_t>(seconds * kToneRate);
    std::string bytes = "RIFF";
    put32(bytes, 36 + frames * 2);
    bytes += "WAVEfmt ";
    put32(bytes, 16);
    put16(bytes, 1);
    put16(bytes, 1);
    put32(bytes, kToneRate);
    put32(bytes, kToneRate * 2);
    put16(bytes, 2);
    put16(bytes, 16);
    bytes += "data";
    put32(bytes, frames * 2);
    for (uint32_t frame = 0; frame < frames; ++frame)
    {
        const double sample = 0.5 * std::sin(2.0 * std::numbers::pi * 440.0 * frame / kToneRate);
        put16(bytes, static_cast<uint16_t>(static_cast<int16_t>(sample * 32767.0)));
    }
    const std::filesystem::path file = folder / name;
    std::ofstream(file, std::ios::binary) << bytes;

    const Guid id = Guid::generate();
    resources.setSound(
        id,
        SoundResource{
            .file = file,
            .info = {.encoding = AudioEncoding::Wav, .channels = 1, .sampleRate = kToneRate, .frameCount = frames}});
    return id;
}

} // namespace rm::test