// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Tests/Unit/Audio/AudioWorldTests.cpp
//  Description: Unit tests for the audio world, which mixes without a sound device: a source plays and stops, sounds
//               come from their side and fade with distance, buses scale them, and one-shots end.
// =====================================================================================================================

#include "Engine/Assets/ResourceRegistry.h"
#include "Engine/Audio/AudioWorld.h"
#include "Engine/Scene/AudioComponents.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/RenderComponents.h"
#include "Engine/Scene/Scene.h"
#include "Tests/TestUtilities.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/trigonometric.hpp>

#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <numbers>
#include <string>
#include <vector>

namespace
{

constexpr uint32_t kRate = 48000;
constexpr std::size_t kBlockFrames = 4800; // 0.1 s

void put32(std::string& bytes, uint32_t value)
{
    for (int shift = 0; shift < 32; shift += 8)
    {
        bytes.push_back(static_cast<char>((value >> shift) & 0xFFU));
    }
}

void put16(std::string& bytes, uint16_t value)
{
    bytes.push_back(static_cast<char>(value & 0xFFU));
    bytes.push_back(static_cast<char>(value >> 8U));
}

// A mono 16-bit WAV file of a 440 Hz tone at half scale.
rm::Guid addTone(rm::ResourceRegistry& resources, const std::filesystem::path& folder, const std::string& name,
                 double seconds)
{
    const auto frames = static_cast<uint32_t>(seconds * kRate);
    std::string bytes = "RIFF";
    put32(bytes, 36 + frames * 2);
    bytes += "WAVEfmt ";
    put32(bytes, 16);
    put16(bytes, 1);
    put16(bytes, 1);
    put32(bytes, kRate);
    put32(bytes, kRate * 2);
    put16(bytes, 2);
    put16(bytes, 16);
    bytes += "data";
    put32(bytes, frames * 2);
    for (uint32_t frame = 0; frame < frames; ++frame)
    {
        const double sample = 0.5 * std::sin(2.0 * std::numbers::pi * 440.0 * frame / kRate);
        put16(bytes, static_cast<uint16_t>(static_cast<int16_t>(sample * 32767.0)));
    }
    const std::filesystem::path file = folder / name;
    std::ofstream(file, std::ios::binary) << bytes;

    const rm::Guid id = rm::Guid::generate();
    resources.setSound(
        id,
        rm::SoundResource{
            .file = file,
            .info = {.encoding = rm::AudioEncoding::Wav, .channels = 1, .sampleRate = kRate, .frameCount = frames}});
    return id;
}

struct Loudness
{
    float left = 0.0f;
    float right = 0.0f;
};

// The root mean square of each ear over the next `kBlockFrames` frames.
Loudness listen(rm::AudioWorld& audio)
{
    std::vector<float> samples(kBlockFrames * 2);
    audio.mix(samples);
    double left = 0.0;
    double right = 0.0;
    for (std::size_t frame = 0; frame < kBlockFrames; ++frame)
    {
        left += static_cast<double>(samples[frame * 2]) * samples[frame * 2];
        right += static_cast<double>(samples[frame * 2 + 1]) * samples[frame * 2 + 1];
    }
    return {static_cast<float>(std::sqrt(left / kBlockFrames)), static_cast<float>(std::sqrt(right / kBlockFrames))};
}

// Mixes a block that is thrown away, so changes have settled, then listens.
Loudness listenSettled(rm::AudioWorld& audio)
{
    listen(audio);
    return listen(audio);
}

struct Stage
{
    rm::test::TemporaryDirectory folder;
    rm::ResourceRegistry resources;
    rm::Scene scene;
    rm::GameObject source;
    rm::GameObject camera;
    rm::Guid tone;

    explicit Stage(bool loop = true)
    {
        tone = addTone(resources, folder.path(), "tone.wav", 1.0);
        camera = scene.createGameObject("Camera");
        camera.addComponent<rm::CameraComponent>();
        source = scene.createGameObject("Source");
        source.addComponent<rm::AudioSourceComponent>(rm::AudioSourceComponent{.sound = tone, .loop = loop});
    }
};

} // namespace

TEST_CASE("An audio source plays its sound, and stops and plays again on request", "[audio]")
{
    Stage stage;
    rm::AudioWorld audio(stage.resources, rm::AudioOutput::None);
    REQUIRE(audio.available());
    stage.source.getTransform().position = {0.0f, 0.0f, -2.0f};

    audio.update(stage.scene);
    CHECK(audio.isPlaying(stage.source.guid()));
    const Loudness playing = listenSettled(audio);
    CHECK(playing.left > 0.05f);
    CHECK(playing.right > 0.05f);

    audio.stop(stage.source.guid());
    CHECK_FALSE(audio.isPlaying(stage.source.guid()));
    const Loudness stopped = listenSettled(audio);
    CHECK(stopped.left < 0.001f);
    CHECK(stopped.right < 0.001f);

    audio.play(stage.source.guid());
    CHECK(listenSettled(audio).left > 0.05f);

    stage.source.getComponent<rm::AudioSourceComponent>().playOnStart = false;
    stage.source.getComponent<rm::AudioSourceComponent>().sound = rm::Guid::generate();
    audio.update(stage.scene);
    CHECK_FALSE(audio.isPlaying(stage.source.guid()));
}

TEST_CASE("A sound comes from the side it is on and fades with distance", "[audio]")
{
    Stage stage;
    rm::AudioWorld audio(stage.resources, rm::AudioOutput::None);
    const auto place = [&](const glm::vec3& position)
    {
        stage.source.getTransform().position = position;
        audio.update(stage.scene);
        return listenSettled(audio);
    };

    const Loudness right = place({4.0f, 0.0f, 0.0f});
    CHECK(right.right > right.left * 2.0f);
    const Loudness left = place({-4.0f, 0.0f, 0.0f});
    CHECK(left.left > left.right * 2.0f);

    const Loudness near = place({0.0f, 0.0f, -1.0f});
    const Loudness half = place({0.0f, 0.0f, -13.0f}); // halfway from 1 m to 25 m
    const Loudness far = place({0.0f, 0.0f, -30.0f});
    CHECK(half.left == Catch::Approx(near.left * 0.5f).margin(near.left * 0.1f));
    CHECK(far.left < 0.001f);
    CHECK(far.right < 0.001f);

    // Turning the camera puts the source on the other side.
    stage.source.getTransform().position = {4.0f, 0.0f, 0.0f};
    stage.camera.getTransform().rotation = glm::angleAxis(glm::radians(180.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    audio.update(stage.scene);
    const Loudness behind = listenSettled(audio);
    CHECK(behind.left > behind.right * 2.0f);

    // Not 3D: the same in both ears wherever it is.
    stage.source.getComponent<rm::AudioSourceComponent>().spatial = false;
    stage.source.getTransform().position = {0.0f, 0.0f, -100.0f};
    audio.update(stage.scene);
    const Loudness flat = listenSettled(audio);
    CHECK(flat.left > 0.05f);
    CHECK(flat.left == Catch::Approx(flat.right).margin(0.005f));
}

TEST_CASE("Bus volumes scale the sources on them, and one-shots play once", "[audio]")
{
    Stage stage;
    rm::AudioWorld audio(stage.resources, rm::AudioOutput::None);
    stage.source.getTransform().position = {0.0f, 0.0f, -1.0f};
    audio.update(stage.scene);
    const Loudness full = listenSettled(audio);
    REQUIRE(full.left > 0.05f);

    audio.setBusVolume(rm::AudioBus::Effects, 0.5f);
    CHECK(audio.busVolume(rm::AudioBus::Effects) == 0.5f);
    CHECK(listenSettled(audio).left == Catch::Approx(full.left * 0.5f).margin(full.left * 0.05f));
    audio.setBusVolume(rm::AudioBus::Music, 0.0f); // not the bus of this source
    CHECK(listenSettled(audio).left == Catch::Approx(full.left * 0.5f).margin(full.left * 0.05f));
    audio.setBusVolume(rm::AudioBus::Master, 0.0f);
    CHECK(listenSettled(audio).left < 0.001f);

    stage.source.getComponent<rm::AudioSourceComponent>().bus = rm::AudioBus::Music;
    audio.setBusVolume(rm::AudioBus::Master, 1.0f);
    audio.update(stage.scene);
    CHECK(listenSettled(audio).left < 0.001f); // now on the silent Music bus

    stage.source.destroy();
    audio.update(stage.scene);
    CHECK(listenSettled(audio).left < 0.001f);

    const rm::Guid blip = addTone(stage.resources, stage.folder.path(), "blip.wav", 0.2);
    audio.playOneShot(blip, {0.0f, 0.0f, -1.0f}, 1.0f, rm::AudioBus::Effects);
    CHECK(listen(audio).left > 0.01f);
    listen(audio); // 0.2 s are over after this block
    audio.update(stage.scene);
    CHECK(listen(audio).left < 0.001f);
}
