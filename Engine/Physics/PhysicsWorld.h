// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/Physics/PhysicsWorld.h
//  Description: Simulates the bodies of one scene with Jolt Physics at a fixed rate and writes the moving ones back
//               into their transforms.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Guid.h"

#include <glm/vec3.hpp>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>

namespace rm
{

class GeometrySystem;
class ResourceRegistry;
class Scene;

namespace geometry
{
class GeometryLibrary;
class TerrainLibrary;
} // namespace geometry

enum class PhysicsEventType : uint8_t
{
    TriggerEnter,   // a moving body came into a trigger
    TriggerExit,    // and left it again
    CollisionEnter, // two bodies that are not triggers started touching
    CollisionExit,  // and stopped touching
};

// Something that happened between two objects during a step. For trigger events `first` is the trigger and `second`
// the moving object; for collision events the order means nothing.
struct PhysicsEvent
{
    PhysicsEventType type = PhysicsEventType::TriggerEnter;
    Guid first;
    Guid second;
};

struct RayHit
{
    Guid object;                        // what was hit
    float distance = 0.0f;              // from the origin to the hit, metres
    glm::vec3 point{0.0f};              // where it was hit
    glm::vec3 normal{0.0f, 1.0f, 0.0f}; // the way the surface faces there
};

struct CharacterState
{
    bool onGround = false;    // standing on ground it can stand on (not on a slope too steep or in the air)
    glm::vec3 velocity{0.0f}; // metres per second, as of the last step
};

// What collides: an object with a ColliderComponent collides as that simple solid, or as the meshes it and the objects
// under it draw for a Mesh collider (their convex hull when moving). Otherwise shapes, editable shapes, paths and
// terrain collide as the geometry they are drawn with; a moving shape uses the convex hull of its corners (a ball, a
// true sphere), and terrain cannot be moving. Objects without either do not collide. Inactive objects have no body.
//
// How it moves: a RigidBodyComponent sets the motion, mass, friction and bounciness; without one an object is static.
// The simulation owns the position of moving bodies: changing their Transform from outside puts them there at rest.
// Static and scripted bodies follow their Transform. Each step brings the bodies in line with the scene first, so
// objects that are added, removed, changed or loaded take effect on the next step.
//
// Triggers: a ColliderComponent with isTrigger is a body that blocks nothing and never sleeps, following its Transform
// like a scripted body. It reports the moving (simulated) bodies that come into it and leave it; static and scripted
// bodies are not reported. Contacts between other bodies are reported as collision events; a body that falls asleep
// stays in contact, so a crate that lands and settles gives one enter and no exit.
//
// Characters: an object with a CharacterControllerComponent is moved by the world, not simulated as a body. It collides
// with everything that collides except triggers, and enters and leaves triggers like a moving body (the character is
// the `second` of the event). Rays and sphere casts pass through it. The simulation owns its position, like a moving
// body's: changing it from outside puts the character there at rest.
class PhysicsWorld
{
public:
    PhysicsWorld();
    ~PhysicsWorld();
    PhysicsWorld(const PhysicsWorld&) = delete;
    PhysicsWorld& operator=(const PhysicsWorld&) = delete;
    PhysicsWorld(PhysicsWorld&&) = delete;
    PhysicsWorld& operator=(PhysicsWorld&&) = delete;

    // One fixed step of `seconds`. Paths collide once the geometry system has built them; editable shapes and
    // terrain come from the libraries, the meshes of Mesh colliders from `resources`. Moving bodies end up in their
    // transforms at their new positions.
    void step(Scene& scene, const GeometrySystem& geometry, const geometry::GeometryLibrary& library,
              const geometry::TerrainLibrary& terrains, const ResourceRegistry& resources, float seconds);
    // Puts moving bodies between their positions before and after the last step (alpha 0 to 1), for drawing a frame
    // that falls between two steps.
    void interpolate(Scene& scene, float alpha);

    // What happened during the last step, in order. Replaced by the next step; destroyed objects are left out.
    [[nodiscard]] std::span<const PhysicsEvent> events() const;

    // The nearest body a ray from `origin` along `direction` (any length but not zero) hits within `maxDistance`
    // metres, as the last step left the bodies. Triggers and the object `ignore` (if valid) are skipped.
    [[nodiscard]] std::optional<RayHit> raycast(const glm::vec3& origin, const glm::vec3& direction, float maxDistance,
                                                const Guid& ignore = Guid{}) const;
    // The same for a sphere of `radius` metres swept along the ray; `point` is where it touches the surface.
    [[nodiscard]] std::optional<RayHit> sphereCast(const glm::vec3& origin, const glm::vec3& direction, float radius,
                                                   float maxDistance, const Guid& ignore = Guid{}) const;

    // Where the character of `object` tries to go from the next steps on: `wishVelocity` (metres per second, its
    // height ignored) holds until it is set again, and a positive `jumpSpeed` makes it jump once at that upward speed
    // if it is standing on the ground when the next step starts. Does nothing for objects that are not characters,
    // and for characters until the first step has made them.
    void setCharacterInput(const Guid& object, const glm::vec3& wishVelocity, float jumpSpeed = 0.0f);
    // Empty for objects that are not characters, and for characters until the first step has made them.
    [[nodiscard]] std::optional<CharacterState> characterState(const Guid& object) const;

    // Bodies only; characters are not counted.
    [[nodiscard]] std::size_t bodyCount() const;

private:
    struct State;
    std::unique_ptr<State> m_state;
};

} // namespace rm
