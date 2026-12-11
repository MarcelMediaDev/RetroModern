// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/Gameplay/Interaction.cpp
//  Description: Implementation of the look-at ray that picks what the player can use.
// =====================================================================================================================

#include "Engine/Gameplay/Interaction.h"

#include "Engine/Gameplay/PlayerControllers.h"
#include "Engine/Physics/PhysicsWorld.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/InteractionComponents.h"
#include "Engine/Scene/Scene.h"

#include <optional>

namespace rm
{

InteractionTarget findInteractionTarget(Scene& scene, const PhysicsWorld& physics)
{
    const GameObject player = findPlayer(scene);
    if (!player.isValid())
    {
        return {};
    }
    const std::optional<RayHit> hit =
        physics.raycast(playerEyes(player), playerLookDirection(player), kInteractionReach, player.guid());
    if (!hit)
    {
        return {};
    }
    // The nearest Interactable from the hit object upwards decides; a disabled one is not skipped for one further up.
    for (GameObject object = scene.findByGuid(hit->object); object.isValid(); object = object.parent())
    {
        const auto* interactable = object.tryGetComponent<InteractableComponent>();
        if (interactable == nullptr)
        {
            continue;
        }
        if (!interactable->enabled || !object.isActiveInHierarchy() || hit->distance > interactable->maxDistance)
        {
            return {};
        }
        return {object.guid(), interactable->prompt};
    }
    return {};
}

} // namespace rm