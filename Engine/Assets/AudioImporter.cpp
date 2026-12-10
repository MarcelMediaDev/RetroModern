// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Assets/AudioImporter.cpp
//  Description: WAV and OGG Vorbis checking through the audio module's decoder.
// =====================================================================================================================

#include "Engine/Assets/AudioImporter.h"

#include "Engine/Core/FileSystem.h"

#include <array>
#include <string>

namespace rm
{

namespace
{

constexpr std::array<std::string_view, 2> kExtensions{".wav", ".ogg"};

} // namespace

std::span<const std::string_view> AudioImporter::extensions() const
{
    return kExtensions;
}

Result<ImportedAsset> AudioImporter::import(const std::filesystem::path& source, const AssetMeta& /*meta*/) const
{
    const Result<std::string> bytes = readTextFile(source);
    if (!bytes)
    {
        return std::unexpected(bytes.error());
    }
    const AudioEncoding encoding =
        asciiLowercase(pathToUtf8(source.extension())) == ".ogg" ? AudioEncoding::Vorbis : AudioEncoding::Wav;
    Result<AudioInfo> info = readAudioInfo(*bytes, encoding, pathToUtf8(source));
    if (!info)
    {
        return std::unexpected(info.error());
    }
    ImportedAsset asset;
    asset.audio = *info;
    return asset;
}

} // namespace rm
