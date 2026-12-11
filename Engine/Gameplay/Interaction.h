// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/Gameplay/Interaction.h
//  Description: Finds the object the player is looking at and may use (an Interactable), from the player's look ray.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Guid.h"

#include <string>

namespace rm
{

class PhysicsWorld;
class Scene;

// How far the look ray reaches, in metres; an Interactable's own Max Distance is at most this.
inline constexpr float kInteractionReach = 10.0f;

// What the player can use right now.
struct InteractionTarget
{
    Guid object;        // the object with the Interactable component; nil when there is nothing to use
    std::string prompt; // its prompt
};

// Casts a ray from the eyes of the first active player along where it looks and returns the nearest solid it hits, or
// the Interactable above it (the object itself or the nearest parent that has the component) when that is enabled,
// active and within its Max Distance of the eyes. Triggers do not block the ray and are not hit. Nothing when there is
// no player or the nearest solid is not usable.
[[nodiscard]] InteractionTarget findInteractionTarget(Scene& scene, const PhysicsWorld& physics);

} // namespace rm