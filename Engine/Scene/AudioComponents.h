// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/Scene/AudioComponents.h
//  Description: Components of audio: a sound that plays from an object.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Guid.h"

#include <cstdint>

namespace rm
{

// A volume group. Every sound is on one; Master is the one all of them end up in, so its volume scales everything.
enum class AudioBus : uint8_t
{
    Master,
    Music,
    Effects,
    Voice,
};

// A sound that plays while the scene runs, from the object's position: louder when close, and to the side it comes
// from, as heard from the scene's primary camera.
struct AudioSourceComponent
{
    Guid sound; // an imported WAV or OGG asset
    float volume = 1.0f;
    float pitch = 1.0f; // 2 is an octave higher and twice as fast
    bool loop = false;
    bool playOnStart = true;   // starts when the scene starts running, or when the source is added or its sound changed
    bool spatial = true;       // false plays the same everywhere
    float minDistance = 1.0f;  // full volume up to this far from the listener, metres
    float maxDistance = 25.0f; // silent beyond this
    AudioBus bus = AudioBus::Effects;
};

} // namespace rm
