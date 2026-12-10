// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Tests/Unit/Assets/AudioImporterTests.cpp
//  Description: Tests of reading WAV and OGG Vorbis formats and of the audio importer: format, length, damaged and
//               mislabelled files, and sound assets in the asset database.
// =====================================================================================================================

#include "Engine/Assets/AssetDatabase.h"
#include "Engine/Assets/AudioImporter.h"
#include "Engine/Assets/ImporterRegistry.h"
#include "Engine/Audio/AudioDecoder.h"
#include "Engine/Core/FileSystem.h"
#include "Tests/TestUtilities.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>

namespace
{

void appendLittleEndian(std::string& bytes, uint32_t value, int size)
{
    for (int byte = 0; byte < size; ++byte)
    {
        bytes.push_back(static_cast<char>((value >> (8 * byte)) & 0xFF));
    }
}

// 16-bit PCM: a rising ramp of `frames` frames per channel.
std::string encodeWav(uint32_t channels, uint32_t sampleRate, uint32_t frames)
{
    const uint32_t dataSize = frames * channels * 2;
    std::string bytes = "RIFF";
    appendLittleEndian(bytes, 36 + dataSize, 4);
    bytes += "WAVEfmt ";
    appendLittleEndian(bytes, 16, 4);
    appendLittleEndian(bytes, 1, 2); // PCM
    appendLittleEndian(bytes, channels, 2);
    appendLittleEndian(bytes, sampleRate, 4);
    appendLittleEndian(bytes, sampleRate * channels * 2, 4);
    appendLittleEndian(bytes, channels * 2, 2);
    appendLittleEndian(bytes, 16, 2);
    bytes += "data";
    appendLittleEndian(bytes, dataSize, 4);
    for (uint32_t sample = 0; sample < frames * channels; ++sample)
    {
        appendLittleEndian(bytes, (sample * 37) & 0xFFFF, 2);
    }
    return bytes;
}

std::string readFixture(const char* name)
{
    const rm::Result<std::string> bytes = rm::readTextFile(std::filesystem::path(RM_TEST_DATA_DIR) / "Audio" / name);
    REQUIRE(bytes);
    return *bytes;
}

void writeFile(const std::filesystem::path& path, std::string_view bytes)
{
    std::filesystem::create_directories(path.parent_path());
    std::ofstream stream(path, std::ios::binary);
    stream.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
}

} // namespace

TEST_CASE("WAV files report their channels, sample rate and length", "[assets][audio]")
{
    const rm::Result<rm::AudioInfo> info = rm::readAudioInfo(encodeWav(2, 8000, 4000), rm::AudioEncoding::Wav, "a.wav");
    REQUIRE(info);
    CHECK(info->encoding == rm::AudioEncoding::Wav);
    CHECK(info->channels == 2);
    CHECK(info->sampleRate == 8000);
    CHECK(info->frameCount == 4000);
    CHECK(info->durationSeconds() == Catch::Approx(0.5));
}

TEST_CASE("OGG Vorbis files report their channels, sample rate and length", "[assets][audio]")
{
    // Tests/Data/Audio/tone.ogg: one second of a 440 Hz tone, stereo, 22050 Hz.
    const rm::Result<rm::AudioInfo> info =
        rm::readAudioInfo(readFixture("tone.ogg"), rm::AudioEncoding::Vorbis, "tone.ogg");
    REQUIRE(info);
    CHECK(info->encoding == rm::AudioEncoding::Vorbis);
    CHECK(info->channels == 2);
    CHECK(info->sampleRate == 22050);
    CHECK(info->frameCount == 22050);
    CHECK(info->durationSeconds() == Catch::Approx(1.0));
}

TEST_CASE("Damaged, empty and mislabelled sound files are refused", "[assets][audio]")
{
    const std::string wav = encodeWav(1, 8000, 100);
    const std::string ogg = readFixture("tone.ogg");
    CHECK_FALSE(rm::readAudioInfo("", rm::AudioEncoding::Wav, "empty.wav"));
    CHECK_FALSE(rm::readAudioInfo("not a sound", rm::AudioEncoding::Wav, "text.wav"));
    CHECK_FALSE(rm::readAudioInfo(wav.substr(0, 20), rm::AudioEncoding::Wav, "cut.wav"));
    CHECK_FALSE(rm::readAudioInfo(ogg.substr(0, 64), rm::AudioEncoding::Vorbis, "cut.ogg"));
    CHECK_FALSE(rm::readAudioInfo(ogg, rm::AudioEncoding::Wav, "ogg.wav"));
    const rm::Result<rm::AudioInfo> wrong = rm::readAudioInfo(wav, rm::AudioEncoding::Vorbis, "wav.ogg");
    REQUIRE_FALSE(wrong);
    CHECK(wrong.error().code == rm::ErrorCode::ParseError);
    CHECK(wrong.error().message == "wav.ogg: not a readable OGG Vorbis file");
}

TEST_CASE("The audio importer checks the file named by its extension", "[assets][audio]")
{
    const rm::test::TemporaryDirectory directory;
    writeFile(directory.path() / "step.WAV", encodeWav(1, 11025, 1103));
    writeFile(directory.path() / "music.ogg", readFixture("tone.ogg"));
    writeFile(directory.path() / "fake.ogg", encodeWav(1, 11025, 100));
    const rm::AudioImporter importer;
    const rm::AssetMeta meta{.id = rm::Guid::generate(), .importer = "audio", .importerVersion = 1};

    const rm::Result<rm::ImportedAsset> step = importer.import(directory.path() / "step.WAV", meta);
    REQUIRE(step);
    REQUIRE(step->audio);
    CHECK(step->audio->encoding == rm::AudioEncoding::Wav);
    CHECK(step->audio->sampleRate == 11025);
    CHECK(step->textures.empty());
    CHECK(step->meshes.empty());

    const rm::Result<rm::ImportedAsset> music = importer.import(directory.path() / "music.ogg", meta);
    REQUIRE(music);
    REQUIRE(music->audio);
    CHECK(music->audio->encoding == rm::AudioEncoding::Vorbis);

    CHECK_FALSE(importer.import(directory.path() / "fake.ogg", meta));
    CHECK_FALSE(importer.import(directory.path() / "missing.wav", meta));
}

TEST_CASE("Sound assets are found, get .meta files and keep their format", "[assets][audio]")
{
    rm::test::LogCapture capture;
    const rm::test::TemporaryDirectory project;
    writeFile(project.path() / "Assets" / "Audio" / "step.wav", encodeWav(1, 8000, 800));
    writeFile(project.path() / "Assets" / "Audio" / "broken.ogg", "not a sound");
    rm::ImporterRegistry importers;
    rm::registerBuiltinImporters(importers);

    rm::AssetDatabase database;
    database.refresh(project.path(), importers);
    REQUIRE(database.assets().size() == 2);
    const rm::AssetRecord* step = database.findByPath("Assets/Audio/step.wav");
    const rm::AssetRecord* broken = database.findByPath("Assets/Audio/broken.ogg");
    REQUIRE(step != nullptr);
    REQUIRE(broken != nullptr);
    CHECK(step->type == rm::AssetType::Audio);
    CHECK(step->meta.importer == "audio");
    CHECK(step->meta.settings.empty());
    CHECK(std::filesystem::exists(project.path() / "Assets" / "Audio" / "step.wav.meta"));
    CHECK(database.findAudio(step->id) == nullptr);
}
