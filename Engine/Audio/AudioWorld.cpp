// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/Audio/AudioWorld.cpp
//  Description: The miniaudio engine, keeping its sounds in line with the audio sources of a scene, and the buses.
// =====================================================================================================================

#include "Engine/Audio/AudioWorld.h"

#include <miniaudio.h>

#include "Engine/Assets/ResourceRegistry.h"
#include "Engine/Core/Assert.h"
#include "Engine/Core/Log.h"
#include "Engine/Scene/Components.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/RenderComponents.h"
#include "Engine/Scene/Scene.h"

#include <glm/common.hpp>
#include <glm/geometric.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace rm
{

namespace
{

constexpr ma_uint32 kMixChannels = 2; // without a device
constexpr ma_uint32 kMixSampleRate = 48000;
// Longer sounds are read from the file as they play instead of being decoded up front.
constexpr double kStreamAboveSeconds = 10.0;
constexpr float kOneShotMinDistance = 1.0f;
constexpr float kOneShotMaxDistance = 25.0f;
constexpr float kMinPitch = 0.1f;

struct SoundDeleter
{
    void operator()(ma_sound* sound) const
    {
        ma_sound_uninit(sound);
        delete sound;
    }
};
using SoundPtr = std::unique_ptr<ma_sound, SoundDeleter>;

// What a sound is played with, whether it comes from a source or a one-shot.
struct Playback
{
    float volume = 1.0f;
    float pitch = 1.0f;
    bool loop = false;
    bool spatial = true;
    float minDistance = kOneShotMinDistance;
    float maxDistance = kOneShotMaxDistance;
    glm::vec3 position{0.0f};
};

void configure(ma_sound& sound, const Playback& playback)
{
    ma_sound_set_volume(&sound, std::max(playback.volume, 0.0f));
    ma_sound_set_pitch(&sound, std::max(playback.pitch, kMinPitch));
    ma_sound_set_looping(&sound, playback.loop ? MA_TRUE : MA_FALSE);
    ma_sound_set_spatialization_enabled(&sound, playback.spatial ? MA_TRUE : MA_FALSE);
    if (!playback.spatial)
    {
        return;
    }
    // Full volume up to the minimum distance, fading to nothing at the maximum.
    const float minDistance = std::max(playback.minDistance, 0.0f);
    ma_sound_set_attenuation_model(&sound, ma_attenuation_model_linear);
    ma_sound_set_rolloff(&sound, 1.0f);
    ma_sound_set_min_distance(&sound, minDistance);
    ma_sound_set_max_distance(&sound, std::max(playback.maxDistance, minDistance + 0.01f));
    ma_sound_set_doppler_factor(&sound, 0.0f);
    ma_sound_set_position(&sound, playback.position.x, playback.position.y, playback.position.z);
}

bool playing(ma_sound& sound)
{
    return ma_sound_is_playing(&sound) == MA_TRUE && ma_sound_at_end(&sound) == MA_FALSE;
}

void restart(ma_sound& sound)
{
    ma_sound_seek_to_pcm_frame(&sound, 0);
    ma_sound_start(&sound);
}

} // namespace

struct AudioWorld::State
{
    // A source of an object: the sound is null while there is nothing to play (no sound chosen, or not registered, or
    // it could not be opened).
    struct Source
    {
        SoundPtr sound;
        Guid soundId; // what the source was made for; a different sound makes a new source
        AudioBus bus = AudioBus::Effects;
        bool failed = false;   // opening the sound failed, so it is not tried again
        bool reported = false; // the sound was missing, reported once
        bool paused = false;   // playing when the world was paused
    };

    struct OneShot
    {
        SoundPtr sound;
        bool paused = false;
    };

    const ResourceRegistry& resources;
    ma_engine engine{};
    bool ready = false;
    bool paused = false;
    std::array<ma_sound_group, 3> groups{}; // Music, Effects, Voice
    std::array<bool, 3> groupReady{};
    std::array<float, 4> volumes{1.0f, 1.0f, 1.0f, 1.0f};
    std::unordered_map<Guid, Source> sources;
    std::vector<OneShot> oneShots;
    struct Track
    {
        std::shared_ptr<const std::vector<int16_t>> pcm;
        ma_audio_buffer buffer{};
        SoundPtr sound;
        bool initialized = false, requested = false, held = false;
        ~Track()
        {
            sound.reset();
            if (initialized)
                ma_audio_buffer_uninit(&buffer);
        }
    };
    std::unique_ptr<Track> track;

    State(const ResourceRegistry& registry, AudioOutput output)
        : resources(registry)
    {
        ma_engine_config config = ma_engine_config_init();
        if (output == AudioOutput::None)
        {
            config.noDevice = MA_TRUE;
            config.channels = kMixChannels;
            config.sampleRate = kMixSampleRate;
        }
        if (const ma_result result = ma_engine_init(&config, &engine); result != MA_SUCCESS)
        {
            RM_LOG_WARN("Audio", "No sound: the audio engine could not start ({})", ma_result_description(result));
            return;
        }
        ready = true;
        for (std::size_t index = 0; index < groups.size(); ++index)
        {
            groupReady[index] = ma_sound_group_init(&engine, 0, nullptr, &groups[index]) == MA_SUCCESS;
        }
    }

    ~State()
    {
        if (!ready)
        {
            return;
        }
        sources.clear();
        track.reset();
        oneShots.clear();
        for (std::size_t index = 0; index < groups.size(); ++index)
        {
            if (groupReady[index])
            {
                ma_sound_group_uninit(&groups[index]);
            }
        }
        ma_engine_uninit(&engine);
    }

    State(const State&) = delete;
    State& operator=(const State&) = delete;

    // The node a sound of the bus plays into: the engine's own output for Master.
    ma_node* outputOf(AudioBus bus)
    {
        const std::size_t index = static_cast<std::size_t>(bus);
        if (bus == AudioBus::Master || !groupReady[index - 1])
        {
            return ma_engine_get_endpoint(&engine);
        }
        return &groups[index - 1];
    }

    // Opens a registered sound into the bus; null (and a warning) when it cannot be opened.
    SoundPtr open(const SoundResource& resource, AudioBus bus, const std::string& what)
    {
        auto sound = std::make_unique<ma_sound>();
        const ma_uint32 flags =
            resource.info.durationSeconds() > kStreamAboveSeconds ? MA_SOUND_FLAG_STREAM : MA_SOUND_FLAG_DECODE;
        const ma_result result =
            ma_sound_init_from_file_w(&engine, resource.file.wstring().c_str(), flags, nullptr, nullptr, sound.get());
        if (result != MA_SUCCESS)
        {
            RM_LOG_WARN("Audio", "{} could not open its sound '{}': {}", what, resource.file.string(),
                        ma_result_description(result));
            return nullptr;
        }
        SoundPtr opened(sound.release());
        ma_node_attach_output_bus(opened.get(), 0, outputOf(bus), 0);
        return opened;
    }

    void updateSource(const Guid& id, const std::string& name, const AudioSourceComponent& component,
                      const glm::vec3& position)
    {
        auto [entry, isNew] = sources.try_emplace(id);
        Source& source = entry->second;
        if (!isNew && source.soundId != component.sound)
        {
            source = Source{};
            isNew = true;
        }
        if (isNew)
        {
            source.soundId = component.sound;
            source.bus = component.bus;
        }
        if (!source.sound && !source.failed && component.sound.isValid())
        {
            if (const SoundResource* resource = resources.findSound(component.sound); resource != nullptr)
            {
                source.sound = open(*resource, component.bus, std::format("'{}'", name));
                source.failed = !source.sound;
                if (source.sound && component.playOnStart)
                {
                    ma_sound_start(source.sound.get());
                }
            }
            else if (!source.reported)
            {
                source.reported = true;
                RM_LOG_WARN("Audio", "'{}' has an Audio Source whose sound is not imported", name);
            }
        }
        if (!source.sound)
        {
            return;
        }
        if (source.bus != component.bus)
        {
            source.bus = component.bus;
            ma_node_attach_output_bus(source.sound.get(), 0, outputOf(component.bus), 0);
        }
        configure(*source.sound, Playback{.volume = component.volume,
                                          .pitch = component.pitch,
                                          .loop = component.loop,
                                          .spatial = component.spatial,
                                          .minDistance = component.minDistance,
                                          .maxDistance = component.maxDistance,
                                          .position = position});
    }
};

AudioWorld::AudioWorld(const ResourceRegistry& resources, AudioOutput output)
    : m_state(std::make_unique<State>(resources, output))
{
}

AudioWorld::~AudioWorld() = default;

bool AudioWorld::available() const
{
    return m_state->ready;
}

void AudioWorld::screenTrack(const std::shared_ptr<const std::vector<int16_t>>& pcm, float seconds, float gain)
{
    auto& s = *m_state;
    if (!s.ready || s.paused || !pcm || pcm->empty() || !std::isfinite(seconds) || seconds < 0 ||
        !std::isfinite(gain) || seconds >= static_cast<float>(pcm->size()) / 24000.f)
        return;
    if (!s.track || s.track->pcm != pcm)
    {
        s.track = std::make_unique<State::Track>();
        auto& track = *s.track;
        track.pcm = pcm;
        auto cfg = ma_audio_buffer_config_init(ma_format_s16, 1, pcm->size(), pcm->data(), nullptr);
        cfg.sampleRate = 24000;
        track.initialized = ma_audio_buffer_init(&cfg, &track.buffer) == MA_SUCCESS;
        auto sound = std::make_unique<ma_sound>();
        if (!track.initialized ||
            ma_sound_init_from_data_source(&s.engine, &track.buffer, MA_SOUND_FLAG_NO_SPATIALIZATION, nullptr,
                                           sound.get()) != MA_SUCCESS)
        {
            RM_LOG_WARN("Audio", "Could not initialize screen soundtrack");
            return;
        }
        track.sound.reset(sound.release());
        ma_node_attach_output_bus(track.sound.get(), 0, s.outputOf(AudioBus::Effects), 0);
    }
    if (!s.track->sound)
        return;
    s.track->requested = true;
    auto* sound = s.track->sound.get();
    ma_sound_set_volume(sound, std::clamp(gain, 0.f, 1.f));
    ma_uint64 cursor = 0;
    ma_sound_get_cursor_in_pcm_frames(sound, &cursor);
    const bool running = playing(*sound);
    if (!running || std::abs(static_cast<double>(cursor) / 24000. - seconds) > .085)
        ma_sound_seek_to_pcm_frame(sound, static_cast<ma_uint64>(seconds * 24000.f));
    if (!running)
        ma_sound_start(sound);
}

void AudioWorld::update(Scene& scene)
{
    State& state = *m_state;
    if (!state.ready || state.paused)
    {
        return;
    }
    if (state.track && state.track->sound)
    {
        if (!state.track->requested && playing(*state.track->sound))
            ma_sound_stop(state.track->sound.get());
        state.track->requested = false;
    }
    scene.updateWorldTransforms();
    const entt::registry& registry = scene.registry();

    // Depth-first in hierarchy order, skipping inactive objects and everything below them.
    std::unordered_set<Guid> present;
    bool foundListener = false;
    std::vector<Guid> pending(scene.rootObjects().rbegin(), scene.rootObjects().rend());
    while (!pending.empty())
    {
        const Guid id = pending.back();
        pending.pop_back();
        const entt::entity entity = scene.findByGuid(id).entity();
        const auto& metadata = registry.get<MetadataComponent>(entity);
        if (!metadata.active)
        {
            continue;
        }
        const auto& children = registry.get<HierarchyComponent>(entity).children;
        pending.insert(pending.end(), children.rbegin(), children.rend());
        const glm::mat4& world = registry.get<WorldTransformComponent>(entity).matrix;

        if (const auto* camera = registry.try_get<CameraComponent>(entity);
            camera != nullptr && camera->primary && !foundListener)
        {
            foundListener = true;
            const glm::vec3 position(world[3]);
            const glm::vec3 forward = glm::normalize(-glm::vec3(world[2]));
            ma_engine_listener_set_position(&state.engine, 0, position.x, position.y, position.z);
            ma_engine_listener_set_direction(&state.engine, 0, forward.x, forward.y, forward.z);
            ma_engine_listener_set_world_up(&state.engine, 0, 0.0f, 1.0f, 0.0f);
        }
        if (const auto* source = registry.try_get<AudioSourceComponent>(entity))
        {
            present.insert(id);
            state.updateSource(id, metadata.name, *source, glm::vec3(world[3]));
        }
    }
    if (!foundListener)
    {
        ma_engine_listener_set_position(&state.engine, 0, 0.0f, 0.0f, 0.0f);
        ma_engine_listener_set_direction(&state.engine, 0, 0.0f, 0.0f, -1.0f);
        ma_engine_listener_set_world_up(&state.engine, 0, 0.0f, 1.0f, 0.0f);
    }
    std::erase_if(state.sources, [&present](const auto& entry) { return !present.contains(entry.first); });
    std::erase_if(state.oneShots,
                  [](const State::OneShot& shot) { return !shot.paused && ma_sound_at_end(shot.sound.get()); });
}

void AudioWorld::setPaused(bool paused)
{
    State& state = *m_state;
    if (!state.ready || state.paused == paused)
    {
        return;
    }
    state.paused = paused;
    const auto hold = [paused](ma_sound& sound, bool& held)
    {
        if (paused && playing(sound))
        {
            held = true;
            ma_sound_stop(&sound);
        }
        else if (!paused && held)
        {
            held = false;
            ma_sound_start(&sound);
        }
    };
    if (state.track && state.track->sound)
        hold(*state.track->sound, state.track->held);
    for (auto& [id, source] : state.sources)
    {
        if (source.sound)
        {
            hold(*source.sound, source.paused);
        }
    }
    for (State::OneShot& shot : state.oneShots)
    {
        hold(*shot.sound, shot.paused);
    }
}

void AudioWorld::play(const Guid& object)
{
    if (const auto found = m_state->sources.find(object); found != m_state->sources.end() && found->second.sound)
    {
        restart(*found->second.sound);
    }
}

void AudioWorld::stop(const Guid& object)
{
    if (const auto found = m_state->sources.find(object); found != m_state->sources.end() && found->second.sound)
    {
        ma_sound_stop(found->second.sound.get());
        ma_sound_seek_to_pcm_frame(found->second.sound.get(), 0);
    }
}

bool AudioWorld::isPlaying(const Guid& object) const
{
    const auto found = m_state->sources.find(object);
    return found != m_state->sources.end() && found->second.sound && playing(*found->second.sound);
}

void AudioWorld::playOneShot(const Guid& sound, const glm::vec3& position, float volume, AudioBus bus)
{
    State& state = *m_state;
    if (!state.ready)
    {
        return;
    }
    const SoundResource* resource = state.resources.findSound(sound);
    if (resource == nullptr)
    {
        RM_LOG_WARN("Audio", "A one-shot sound {} is not imported, so it is not played", sound.toString());
        return;
    }
    SoundPtr opened = state.open(*resource, bus, "A one-shot sound");
    if (!opened)
    {
        return;
    }
    configure(*opened, Playback{.volume = volume, .position = position});
    ma_sound_start(opened.get());
    state.oneShots.push_back(State::OneShot{.sound = std::move(opened)});
}

void AudioWorld::setBusVolume(AudioBus bus, float volume)
{
    State& state = *m_state;
    const float clamped = std::max(volume, 0.0f);
    state.volumes[static_cast<std::size_t>(bus)] = clamped;
    if (!state.ready)
    {
        return;
    }
    if (bus == AudioBus::Master)
    {
        ma_engine_set_volume(&state.engine, clamped);
    }
    else if (const std::size_t index = static_cast<std::size_t>(bus) - 1; state.groupReady[index])
    {
        ma_sound_group_set_volume(&state.groups[index], clamped);
    }
}

float AudioWorld::busVolume(AudioBus bus) const
{
    return m_state->volumes[static_cast<std::size_t>(bus)];
}

void AudioWorld::mix(std::span<float> samples)
{
    State& state = *m_state;
    RM_ASSERT(ma_engine_get_device(&state.engine) == nullptr, "mix() is for worlds without a sound device");
    std::ranges::fill(samples, 0.0f);
    if (!state.ready)
    {
        return;
    }
    ma_uint64 read = 0;
    ma_engine_read_pcm_frames(&state.engine, samples.data(), samples.size() / kMixChannels, &read);
}

} // namespace rm
