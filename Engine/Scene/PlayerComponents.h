// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/Scene/PlayerComponents.h
//  Description: The component that makes an object the player: how it moves and how its camera follows.
// =====================================================================================================================

#pragma once

#include <cstdint>

namespace rm
{

enum class PlayerView : uint8_t
{
    FirstPerson, // looks out of the camera placed at the player's eyes
    ThirdPerson, // looks at the player from behind
};

// Steers the object's Character Controller from the player's input while the game runs: walking, sprinting, jumping
// and looking around. The camera is the first active Camera among the objects below the player: first person looks
// through it where it is placed, third person puts it behind the player.
struct PlayerControllerComponent
{
    PlayerView view = PlayerView::FirstPerson;
    float walkSpeed = 4.0f;        // metres per second
    float sprintSpeed = 7.0f;      // metres per second
    float jumpHeight = 1.0f;       // metres
    float lookSensitivity = 0.15f; // degrees turned per pixel the mouse moves
    float minPitch = -80.0f;       // how far down it can look, degrees
    float maxPitch = 80.0f;        // how far up it can look, degrees
    float cameraDistance = 4.0f;   // third person: metres behind the player
    float cameraHeight = 1.6f;     // third person: the height above the feet the camera orbits around, metres
};

// Runtime only, never serialized: where the player is looking and what it has warned about.
struct PlayerStateComponent
{
    bool started = false;
    float yaw = 0.0f;            // radians, 0 looks along -Z and positive turns left
    float pitch = 0.0f;          // radians, positive looks up
    float bodyYaw = 0.0f;        // which way the body faces; the same as yaw in first person
    float cameraDistance = 0.0f; // third person: how far behind the camera is now, metres
    bool warnedCharacter = false;
    bool warnedCamera = false;
};

} // namespace rm
