// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Audio/AudioDecoder.h
//  Description: Reading the format of WAV and OGG Vorbis sound files with miniaudio, which this module owns.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Result.h"

#include <cstdint>
#include <string_view>

namespace rm
{

enum class AudioEncoding : uint8_t
{
    Wav,
    Vorbis,
};

[[nodiscard]] std::string_view toString(AudioEncoding encoding);

struct AudioInfo
{
    AudioEncoding encoding = AudioEncoding::Wav;
    uint32_t channels = 0;
    uint32_t sampleRate = 0;
    uint64_t frameCount = 0;

    [[nodiscard]] double durationSeconds() const
    {
        return sampleRate == 0 ? 0.0 : static_cast<double>(frameCount) / sampleRate;
    }
};

// Opens `bytes` as a sound of the given encoding and decodes its start, so damaged and mislabelled files are refused.
// Errors are ParseError and name `sourceName`.
[[nodiscard]] Result<AudioInfo> readAudioInfo(std::string_view bytes, AudioEncoding encoding,
                                              std::string_view sourceName);

} // namespace rm
