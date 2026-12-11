// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/Scene/PhysicsComponents.h
//  Description: Components of physics: how an object moves, the simple solid it collides as, characters, and the
//               runtime-only link to its body in the physics world.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Guid.h"
#include "Engine/Scene/Components.h"

#include <glm/gtc/quaternion.hpp>
#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>

#include <cstdint>

namespace rm
{

enum class BodyMotion : uint8_t
{
    Static,   // never moves; others collide with it
    Moving,   // falls, slides and is pushed by the simulation, which owns its position while playing
    Scripted, // follows its Transform and pushes moving bodies out of the way, but nothing pushes it
};

// Makes the object take part in the simulation. Without one, an object that collides is static.
struct RigidBodyComponent
{
    BodyMotion motion = BodyMotion::Moving;
    float mass = 1.0f;       // kilograms, for moving bodies
    float friction = 0.5f;   // 0 slides like ice
    float bounciness = 0.0f; // 0 stops dead, 1 bounces back to the same height
};

enum class ColliderShape : uint8_t
{
    Box,
    Sphere,
    Capsule,
    // The meshes the object and the objects under it draw (except those with their own Rigid Body or Collider):
    // their triangles when still or scripted, the convex hull around them when moving.
    Mesh,
};

// The solid the object collides as, in the object's space. Replaces the collision a shape, editable shape, path or
// terrain gets from its geometry.
struct ColliderComponent
{
    ColliderShape shape = ColliderShape::Box;
    glm::vec3 size{1.0f};   // box: width, height and length in metres
    float radius = 0.5f;    // sphere and capsule, metres
    float height = 2.0f;    // capsule: from the bottom of its lower cap to the top of its upper cap, metres
    glm::vec3 offset{0.0f}; // the centre, from the object's origin
    // A trigger blocks nothing; it reports the moving bodies inside it. It never moves by itself but follows its
    // Transform, whatever its Rigid Body says.
    bool isTrigger = false;
};

// Makes the object a character: an upright capsule, with its feet at the object's origin, that the physics moves
// itself while playing. It walks and slides along what it meets, climbs steps and slopes, falls and pushes moving
// bodies. Where it goes is set through the PhysicsWorld; its rotation and scale are left alone and do not matter.
struct CharacterControllerComponent
{
    float radius = 0.4f;
    float height = 1.8f;         // from the feet to the top of the head, metres
    float stepHeight = 0.4f;     // the tallest step it walks up, metres
    float maxSlope = 50.0f;      // the steepest ground it stands on, degrees; steeper ground it slides down
    float gravity = 9.81f;       // metres per second squared
    float pushStrength = 100.0f; // the most force it pushes moving bodies with, newtons
};

// Runtime only, never serialized: the object's body in the PhysicsWorld that made it.
struct PhysicsBodyComponent
{
    uint32_t body = UINT32_MAX; // the Jolt body ID's value
    Guid key;                   // what the body was made from; a different key makes a new body
    BodyMotion motion = BodyMotion::Static;
    glm::mat4 placed{1.0f};     // static and scripted bodies: the world matrix the body was last placed at
    TransformComponent written; // moving bodies: the transform the simulation last wrote
    glm::vec3 scale{1.0f};      // moving bodies: the world scale, which the simulation does not change
    glm::vec3 previousPosition{0.0f};
    glm::quat previousRotation{1.0f, 0.0f, 0.0f, 0.0f};
    glm::vec3 currentPosition{0.0f};
    glm::quat currentRotation{1.0f, 0.0f, 0.0f, 0.0f};
};

} // namespace rm
