// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/Scene/InteractionComponents.h
//  Description: The component that makes an object something the player can use by looking at it and pressing E.
// =====================================================================================================================

#pragma once

#include <string>

namespace rm
{

// While the game runs, the player's look ray picks the nearest solid; if that object (or one of its parents) has this
// component, is enabled and is within `maxDistance` of the player's eyes, it is the player's target: its prompt is
// shown and E calls the `onInteract` function of its script.
struct InteractableComponent
{
    std::string prompt = "Use"; // what pressing E does, shown to the player
    float maxDistance = 2.5f;   // metres from the player's eyes
    bool enabled = true;
};

} // namespace rm