// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/Audio/AudioWorld.h
//  Description: Plays the sounds of one scene with miniaudio: the audio sources of its objects, one-shot sounds,
//               volume buses and the listener.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Guid.h"
#include "Engine/Scene/AudioComponents.h"

#include <glm/vec3.hpp>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <vector>

namespace rm
{

class ResourceRegistry;
class Scene;

enum class AudioOutput : uint8_t
{
    Device, // plays through the default sound device
    None,   // no device: nothing is heard and mix() reads what would have been played, for tests
};

// What plays: an object with an AudioSourceComponent plays its sound from its position, as heard from the first
// active primary camera in hierarchy order (from the origin looking along -Z when there is none). Each update() brings
// the sounds in line with the scene, so objects that are added, removed, changed or loaded take effect then: a source
// is made when its object is active and its sound is registered, and goes when either stops being so. A source with
// Play On Start starts when it is made; one without waits for play(). A sound that ended stays ended until play().
//
// Buses: Master scales everything; Music, Effects and Voice scale the sources on them. Bus volumes are not saved.
//
// Without a working sound device the world is silent but everything else behaves the same.
class AudioWorld
{
public:
    // `resources` names the sound files and must outlive the world.
    explicit AudioWorld(const ResourceRegistry& resources, AudioOutput output = AudioOutput::Device);
    ~AudioWorld();
    AudioWorld(const AudioWorld&) = delete;
    AudioWorld& operator=(const AudioWorld&) = delete;
    AudioWorld(AudioWorld&&) = delete;
    AudioWorld& operator=(AudioWorld&&) = delete;

    // Whether sounds can be played at all: the engine started, and with AudioOutput::Device a device opened.
    [[nodiscard]] bool available() const;

    // Brings the sources and the listener in line with the scene and forgets one-shot sounds that ended. Does nothing
    // while paused.
    void update(Scene& scene);
    // Holds every playing sound where it is, and lets it go on when resumed.
    void setPaused(bool paused);

    // Keep a focused screen's mono 24 kHz track in sync. Silence it on updates with no request.
    void screenTrack(const std::shared_ptr<const std::vector<int16_t>>& pcm, float seconds, float gain);

    // Starts the sound of the object's Audio Source from the beginning, or stops it. Do nothing for objects without a
    // source, and for sources until the first update() has made them.
    void play(const Guid& object);
    void stop(const Guid& object);
    [[nodiscard]] bool isPlaying(const Guid& object) const;

    // Plays a registered sound once, from `position` as a 3D sound, at 1 m to 25 m, and forgets it when it ends.
    void playOneShot(const Guid& sound, const glm::vec3& position, float volume = 1.0f,
                     AudioBus bus = AudioBus::Effects);

    // 0 is silent, 1 is the sounds' own loudness. Changes what is heard at once.
    void setBusVolume(AudioBus bus, float volume);
    [[nodiscard]] float busVolume(AudioBus bus) const;

    // Only with AudioOutput::None: the next frames of what is being played, as interleaved stereo samples at 48 kHz.
    // `samples` holds twice as many floats as frames.
    void mix(std::span<float> samples);

private:
    struct State;
    std::unique_ptr<State> m_state;
};

} // namespace rm
