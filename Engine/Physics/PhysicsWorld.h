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

#include <cstddef>
#include <memory>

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

// What collides: an object with a ColliderComponent collides as that simple solid, or as the meshes it and the objects
// under it draw for a Mesh collider (their convex hull when moving). Otherwise shapes, editable shapes, paths and
// terrain collide as the geometry they are drawn with; a moving shape uses the convex hull of its corners (a ball, a
// true sphere), and terrain cannot be moving. Objects without either do not collide. Inactive objects have no body.
//
// How it moves: a RigidBodyComponent sets the motion, mass, friction and bounciness; without one an object is static.
// The simulation owns the position of moving bodies: changing their Transform from outside puts them there at rest.
// Static and scripted bodies follow their Transform. Each step brings the bodies in line with the scene first, so
// objects that are added, removed, changed or loaded take effect on the next step.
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

    [[nodiscard]] std::size_t bodyCount() const;

private:
    struct State;
    std::unique_ptr<State> m_state;
};

} // namespace rm
