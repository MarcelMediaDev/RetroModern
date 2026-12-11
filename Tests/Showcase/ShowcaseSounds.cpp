// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Tests/Showcase/ShowcaseSounds.cpp
//  Description: The sounds of the Showcase project, made from sine waves and noise so that the project carries no
//               third-party audio. Every sound is a 16-bit mono WAV at 22050 Hz. The looping ones are periodic in their
//               length, so they repeat without a click.
// =====================================================================================================================

#include "Tests/Showcase/ShowcaseBuilder.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <string>
#include <vector>

namespace rm::showcase::files
{

namespace
{

constexpr int kRate = 22050;
constexpr double kTwoPi = 2.0 * std::numbers::pi;

using Samples = std::vector<float>;

// A repeatable stream of numbers in [-1, 1].
class Noise
{
public:
    explicit Noise(uint32_t seed) : m_state(seed) {}

    float next()
    {
        m_state = m_state * 1664525u + 1013904223u;
        return static_cast<float>(m_state >> 8) / static_cast<float>(1u << 23) - 1.0f;
    }

private:
    uint32_t m_state;
};

Samples silence(double seconds)
{
    return Samples(static_cast<std::size_t>(seconds * kRate), 0.0f);
}

// Adds a sine with its overtones and an exponential decay starting at `start` seconds.
void addNote(Samples& samples, double start, double frequency, double seconds, double decay, float volume,
             bool overtone = true)
{
    const std::size_t first = static_cast<std::size_t>(start * kRate);
    const std::size_t count = static_cast<std::size_t>(seconds * kRate);
    for (std::size_t index = 0; index < count && first + index < samples.size(); ++index)
    {
        const double time = static_cast<double>(index) / kRate;
        const double attack = std::min(1.0, time * 400.0);
        const double envelope = attack * std::exp(-decay * time);
        double wave = std::sin(kTwoPi * frequency * time);
        if (overtone)
        {
            wave += 0.35 * std::sin(kTwoPi * frequency * 2.0 * time);
        }
        samples[first + index] += static_cast<float>(wave * envelope) * volume;
    }
}

// A triangle wave note, for the music.
void addTriangle(Samples& samples, double start, double frequency, double seconds, float volume)
{
    const std::size_t first = static_cast<std::size_t>(start * kRate);
    const std::size_t count = static_cast<std::size_t>(seconds * kRate);
    for (std::size_t index = 0; index < count && first + index < samples.size(); ++index)
    {
        const double time = static_cast<double>(index) / kRate;
        const double phase = std::fmod(time * frequency, 1.0);
        const double wave = 4.0 * std::abs(phase - 0.5) - 1.0;
        const double envelope = std::min(1.0, time * 300.0) * std::min(1.0, (seconds - time) * 60.0) *
                                std::exp(-2.2 * time);
        samples[first + index] += static_cast<float>(wave * envelope) * volume;
    }
}

void addSquare(Samples& samples, double start, double frequency, double seconds, float volume)
{
    const std::size_t first = static_cast<std::size_t>(start * kRate);
    const std::size_t count = static_cast<std::size_t>(seconds * kRate);
    for (std::size_t index = 0; index < count && first + index < samples.size(); ++index)
    {
        const double time = static_cast<double>(index) / kRate;
        const double wave = std::fmod(time * frequency, 1.0) < 0.5 ? 1.0 : -1.0;
        const double envelope = std::min(1.0, time * 300.0) * std::min(1.0, (seconds - time) * 60.0) *
                                std::exp(-3.0 * time);
        samples[first + index] += static_cast<float>(wave * envelope) * volume;
    }
}

std::string encodeWav(Samples samples, float peak = 0.8f)
{
    float loudest = 0.0f;
    for (const float sample : samples)
    {
        loudest = std::max(loudest, std::abs(sample));
    }
    const float gain = loudest > 0.0f ? peak / loudest : 1.0f;

    const uint32_t dataSize = static_cast<uint32_t>(samples.size() * 2);
    std::string bytes;
    const auto put32 = [&bytes](uint32_t value)
    {
        for (int shift = 0; shift < 32; shift += 8)
        {
            bytes.push_back(static_cast<char>((value >> shift) & 0xffu));
        }
    };
    const auto put16 = [&bytes](uint16_t value)
    {
        bytes.push_back(static_cast<char>(value & 0xffu));
        bytes.push_back(static_cast<char>((value >> 8) & 0xffu));
    };
    bytes += "RIFF";
    put32(36 + dataSize);
    bytes += "WAVEfmt ";
    put32(16);
    put16(1); // PCM
    put16(1); // mono
    put32(kRate);
    put32(kRate * 2);
    put16(2);
    put16(16);
    bytes += "data";
    put32(dataSize);
    for (const float sample : samples)
    {
        const float clipped = std::clamp(sample * gain, -1.0f, 1.0f);
        put16(static_cast<uint16_t>(static_cast<int16_t>(std::lround(clipped * 32767.0f))));
    }
    return bytes;
}

// Noise that repeats every `seconds`: a sum of sines at whole multiples of 1 / seconds with random phases, between
// `lowHz` and `highHz`. Slowly breathing, so wind and water do not sound like a flat hiss.
Samples periodicNoise(double seconds, double lowHz, double highHz, double step, uint32_t seed, double breathing)
{
    Noise noise(seed);
    Samples samples = silence(seconds);
    const double base = 1.0 / seconds;
    for (double frequency = std::ceil(lowHz / base) * base; frequency < highHz; frequency += step * base)
    {
        const double phase = (noise.next() * 0.5 + 0.5) * kTwoPi;
        const double volume = 0.5 + 0.5 * noise.next();
        for (std::size_t index = 0; index < samples.size(); ++index)
        {
            samples[index] += static_cast<float>(volume * std::sin(kTwoPi * frequency * index / kRate + phase));
        }
    }
    for (std::size_t index = 0; index < samples.size(); ++index)
    {
        const double time = static_cast<double>(index) / kRate;
        samples[index] *= static_cast<float>(1.0 + breathing * std::sin(kTwoPi * time / seconds) +
                                             0.4 * breathing * std::sin(kTwoPi * 3.0 * time / seconds + 1.0));
    }
    return samples;
}

Samples chime()
{
    Samples samples = silence(0.9);
    addNote(samples, 0.0, 659.25, 0.7, 5.0, 0.7f);
    addNote(samples, 0.11, 987.77, 0.7, 5.0, 0.6f);
    addNote(samples, 0.22, 1318.5, 0.7, 4.0, 0.5f);
    return samples;
}

Samples bell()
{
    Samples samples = silence(2.2);
    constexpr double kPartials[] = {1.0, 2.0, 2.76, 5.4, 8.93};
    constexpr double kVolumes[] = {1.0, 0.6, 0.45, 0.25, 0.12};
    constexpr double kDecays[] = {2.2, 2.8, 3.6, 5.5, 8.0};
    for (int part = 0; part < 5; ++part)
    {
        addNote(samples, 0.0, 440.0 * kPartials[part], 2.2, kDecays[part], static_cast<float>(kVolumes[part]), false);
    }
    return samples;
}

Samples click()
{
    Noise noise(7);
    Samples samples = silence(0.07);
    for (std::size_t index = 0; index < samples.size(); ++index)
    {
        const double time = static_cast<double>(index) / kRate;
        samples[index] = static_cast<float>(std::exp(-70.0 * time) * (0.5 * noise.next() + std::sin(kTwoPi * 1900.0 * time)));
    }
    return samples;
}

Samples thud()
{
    Noise noise(11);
    Samples samples = silence(0.35);
    float low = 0.0f;
    for (std::size_t index = 0; index < samples.size(); ++index)
    {
        const double time = static_cast<double>(index) / kRate;
        low += (noise.next() - low) * 0.12f;
        const double frequency = 55.0 + 60.0 * std::exp(-30.0 * time);
        samples[index] = static_cast<float>(std::exp(-13.0 * time) * (std::sin(kTwoPi * frequency * time) + 1.6 * low));
    }
    return samples;
}

Samples doorSound()
{
    Noise noise(23);
    Samples samples = silence(0.9);
    float low = 0.0f;
    for (std::size_t index = 0; index < samples.size(); ++index)
    {
        const double time = static_cast<double>(index) / kRate;
        const double fraction = time / 0.9;
        const float cutoff = static_cast<float>(0.03 + 0.18 * std::sin(std::numbers::pi * fraction));
        low += (noise.next() - low) * cutoff;
        const double envelope = std::sin(std::numbers::pi * fraction);
        samples[index] = static_cast<float>(low * envelope) + 0.25f * static_cast<float>(
                             envelope * std::sin(kTwoPi * (70.0 + 25.0 * fraction) * time));
    }
    return samples;
}

Samples footstep()
{
    Noise noise(31);
    Samples samples = silence(0.14);
    float low = 0.0f;
    for (std::size_t index = 0; index < samples.size(); ++index)
    {
        const double time = static_cast<double>(index) / kRate;
        low += (noise.next() - low) * 0.22f;
        samples[index] = static_cast<float>(low * std::exp(-32.0 * time) * std::min(1.0, time * 600.0));
    }
    return samples;
}

Samples fanfare()
{
    Samples samples = silence(1.9);
    constexpr double kNotes[] = {523.25, 659.25, 783.99, 1046.5};
    for (int note = 0; note < 4; ++note)
    {
        addNote(samples, 0.14 * note, kNotes[note], 0.5, 4.5, 0.55f);
    }
    for (const double frequency : {523.25, 659.25, 783.99, 1046.5})
    {
        addNote(samples, 0.6, frequency, 1.3, 2.2, 0.4f);
    }
    return samples;
}

// Four bars of an arpeggio over A minor, F, C and G, with a bass: eight seconds that loop.
Samples music()
{
    Samples samples = silence(8.0);
    constexpr double kChords[4][3] = {
        {220.00, 261.63, 329.63}, // A minor
        {174.61, 220.00, 261.63}, // F
        {261.63, 329.63, 392.00}, // C
        {196.00, 246.94, 293.66}, // G
    };
    constexpr double kBass[4] = {55.0, 43.65, 65.41, 49.0};
    constexpr int kPattern[8] = {0, 1, 2, 1, 2, 1, 0, 1};
    for (int bar = 0; bar < 4; ++bar)
    {
        const double barStart = 2.0 * bar;
        for (int note = 0; note < 8; ++note)
        {
            const double frequency = kChords[bar][kPattern[note]] * 2.0;
            addTriangle(samples, barStart + 0.25 * note, frequency, 0.24, 0.5f);
        }
        addSquare(samples, barStart, kBass[bar] * 2.0, 0.9, 0.22f);
        addSquare(samples, barStart + 1.0, kBass[bar] * 2.0, 0.9, 0.22f);
    }
    return samples;
}

} // namespace

std::map<std::string, std::string> synthesizeSounds()
{
    std::map<std::string, std::string> sounds;
    sounds["Chime.wav"] = encodeWav(chime());
    sounds["Bell.wav"] = encodeWav(bell());
    sounds["Click.wav"] = encodeWav(click());
    sounds["Thud.wav"] = encodeWav(thud());
    sounds["Door.wav"] = encodeWav(doorSound(), 0.7f);
    sounds["Step.wav"] = encodeWav(footstep(), 0.6f);
    sounds["Wind.wav"] = encodeWav(periodicNoise(4.0, 150.0, 700.0, 6.0, 5, 0.45), 0.5f);
    sounds["Water.wav"] = encodeWav(periodicNoise(4.0, 500.0, 2400.0, 14.0, 9, 0.6), 0.5f);
    sounds["Music.wav"] = encodeWav(music(), 0.7f);
    sounds["Fanfare.wav"] = encodeWav(fanfare());
    return sounds;
}

} // namespace rm::showcase::files
