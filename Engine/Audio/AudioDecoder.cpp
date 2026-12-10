// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Audio/AudioDecoder.cpp
//  Description: miniaudio's implementation, with stb_vorbis for OGG Vorbis, and reading sound file formats.
// =====================================================================================================================

#include "Engine/Audio/AudioDecoder.h"

// miniaudio decodes Vorbis only when stb_vorbis's declarations come before its implementation.
#define STB_VORBIS_HEADER_ONLY
#include <stb_vorbis.c>
#define MINIAUDIO_IMPLEMENTATION
#include <miniaudio.h>
#undef STB_VORBIS_HEADER_ONLY
// C4701 comes from code generation, which /external:W0 does not cover.
#pragma warning(push)
#pragma warning(disable : 4701)
#include <stb_vorbis.c>
#pragma warning(pop)

#include <array>

namespace rm
{

std::string_view toString(AudioEncoding encoding)
{
    switch (encoding)
    {
    case AudioEncoding::Wav:
        return "WAV";
    case AudioEncoding::Vorbis:
        return "OGG Vorbis";
    }
    return "Unknown";
}

Result<AudioInfo> readAudioInfo(std::string_view bytes, AudioEncoding encoding, std::string_view sourceName)
{
    ma_decoder_config config = ma_decoder_config_init_default();
    config.encodingFormat = encoding == AudioEncoding::Wav ? ma_encoding_format_wav : ma_encoding_format_vorbis;
    ma_decoder decoder;
    if (bytes.empty() || ma_decoder_init_memory(bytes.data(), bytes.size(), &config, &decoder) != MA_SUCCESS)
    {
        return makeError(ErrorCode::ParseError, "{}: not a readable {} file", sourceName, toString(encoding));
    }

    AudioInfo info{.encoding = encoding};
    ma_format format = ma_format_unknown;
    ma_uint32 channels = 0;
    ma_uint32 sampleRate = 0;
    ma_uint64 frames = 0;
    std::array<float, 1024> samples{};
    ma_uint64 read = 0;
    const bool readable =
        ma_decoder_get_data_format(&decoder, &format, &channels, &sampleRate, nullptr, 0) == MA_SUCCESS &&
        ma_decoder_get_length_in_pcm_frames(&decoder, &frames) == MA_SUCCESS && channels > 0 && sampleRate > 0 &&
        frames > 0;
    // Decoding the first samples catches files whose header is fine but whose data is not.
    const ma_result decoded =
        readable ? ma_decoder_read_pcm_frames(&decoder, samples.data(), samples.size() / channels, &read) : MA_ERROR;
    ma_decoder_uninit(&decoder);
    if (!readable || (decoded != MA_SUCCESS && decoded != MA_AT_END) || read == 0)
    {
        return makeError(ErrorCode::ParseError, "{}: the {} file has no readable sound", sourceName,
                         toString(encoding));
    }
    info.channels = channels;
    info.sampleRate = sampleRate;
    info.frameCount = frames;
    return info;
}

} // namespace rm
