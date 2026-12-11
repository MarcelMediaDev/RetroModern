// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/Gameplay/PlayerControllers.h
//  Description: Moves the players of a scene from the player's input: steers their characters in the physics world,
//               turns them and places their cameras.
// =====================================================================================================================

#pragma once

#include "Engine/Scene/GameObject.h"

#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

namespace rm
{

class PhysicsWorld;
class Scene;

// What the player does this frame, whatever device it comes from.
struct PlayerInput
{
    glm::vec2 move{0.0f}; // x to the right, y forward, each -1 to 1
    glm::vec2 look{0.0f}; // how far the mouse moved this frame, in pixels: x to the right, y down
    bool jump = false;    // held: a player standing on the ground jumps again as soon as it lands
    bool sprint = false;
};

// Runs once per frame, before the objects are drawn. Every active object with a PlayerControllerComponent and a
// CharacterControllerComponent gets `input`:
// - the look turns where it faces (yaw) and how far it looks up or down (pitch);
// - the move and jump go to its character through PhysicsWorld::setCharacterInput, relative to where it looks;
// - first person: the body turns with the look and the camera pitches; third person: the camera orbits the player
//   and moves closer when a wall is in the way, and the body turns towards where it walks.
// The camera is the first active camera below the player. A player without a character or camera is reported once
// and does what it still can (a player without a camera still walks).
void updatePlayerControllers(Scene& scene, PhysicsWorld& physics, const PlayerInput& input, float seconds);

// The first active object with a PlayerControllerComponent; an invalid object when there is none.
[[nodiscard]] GameObject findPlayer(Scene& scene);

// Where the player looks, as a unit vector: its turn and pitch once updatePlayerControllers has run, the way the object
// faces before that.
[[nodiscard]] glm::vec3 playerLookDirection(const GameObject& player);

// Where the player's eyes are, in the world: its camera in first person, the point the camera orbits in third person
// (the feet raised by the controller's camera height).
[[nodiscard]] glm::vec3 playerEyes(const GameObject& player);

} // namespace rm
