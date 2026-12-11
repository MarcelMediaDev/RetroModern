// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/Physics/CharacterControllers.h
//  Description: The characters of one physics world: upright capsules that Jolt moves by hand (JPH::CharacterVirtual)
//               instead of simulating them as bodies. Internal to PhysicsWorld.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Guid.h"
#include "Engine/Physics/PhysicsWorld.h"

// Jolt.h comes before every other Jolt header.
#include <Jolt/Jolt.h>

#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Physics/Character/CharacterVirtual.h>
#include <Jolt/Physics/Collision/ObjectLayer.h>
#include <Jolt/Physics/PhysicsSystem.h>

#include <glm/vec3.hpp>

#include <cstdint>
#include <optional>
#include <unordered_map>
#include <vector>

namespace rm
{

class Scene;

class CharacterControllers
{
public:
    // `layer` is the object layer the characters collide as; `bodies` names the object of every body, which is how
    // the triggers a character is in are told apart from other bodies.
    CharacterControllers(JPH::PhysicsSystem& system, JPH::ObjectLayer layer,
                         const std::unordered_map<uint32_t, Guid>& bodies);

    // Makes the characters match the scene, moves them for `seconds` and writes their new positions into the
    // transforms. Appends the trigger events of this step to `events`.
    void step(Scene& scene, JPH::TempAllocator& temp, float seconds, std::vector<PhysicsEvent>& events);
    // Puts the characters between their positions before and after the last step (alpha 0 to 1).
    void interpolate(Scene& scene, float alpha);

    void setInput(const Guid& object, const glm::vec3& wishVelocity, float jumpSpeed);
    [[nodiscard]] std::optional<CharacterState> state(const Guid& object) const;

private:
    struct Character
    {
        JPH::Ref<JPH::CharacterVirtual> body;
        Guid key; // what the capsule was made from; a different key makes a new one
        glm::vec3 wish{0.0f};
        float jumpSpeed = 0.0f;
        glm::vec3 previous{0.0f};
        glm::vec3 current{0.0f};
        glm::vec3 written{0.0f};        // where the transform last put it (world), to tell if something else moved it
        std::vector<uint32_t> triggers; // the bodies of the triggers it is in, sorted
    };

    JPH::PhysicsSystem& m_system;
    JPH::ObjectLayer m_layer;
    const std::unordered_map<uint32_t, Guid>& m_bodies;
    std::unordered_map<Guid, Character> m_characters;
};

} // namespace rm
