// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/Physics/CharacterControllers.cpp
//  Description: Creates, moves and removes the characters of a physics world and tells which triggers they are in.
// =====================================================================================================================

#include "Engine/Physics/CharacterControllers.h"

#include <Jolt/Physics/Body/Body.h>
#include <Jolt/Physics/Body/BodyFilter.h>
#include <Jolt/Physics/Collision/CollideShape.h>
#include <Jolt/Physics/Collision/CollisionCollectorImpl.h>
#include <Jolt/Physics/Collision/Shape/CapsuleShape.h>
#include <Jolt/Physics/Collision/Shape/RotatedTranslatedShape.h>
#include <Jolt/Physics/Collision/ShapeFilter.h>

#include "Engine/Geometry/ContentKey.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/PhysicsComponents.h"
#include "Engine/Scene/Scene.h"

#include <glm/common.hpp>
#include <glm/geometric.hpp>
#include <glm/matrix.hpp>
#include <glm/trigonometric.hpp>

#include <algorithm>
#include <iterator>
#include <unordered_set>

namespace rm
{

namespace
{

constexpr float kTeleportDistance = 1e-3f; // metres a transform may differ from where the character put it
constexpr float kMinHeightAboveRadii = 0.01f;

// Characters walk into everything solid, but not into triggers.
class SolidsOnly final : public JPH::BodyFilter
{
public:
    [[nodiscard]] bool ShouldCollideLocked(const JPH::Body& body) const override { return !body.IsSensor(); }
};

class TriggersOnly final : public JPH::BodyFilter
{
public:
    [[nodiscard]] bool ShouldCollideLocked(const JPH::Body& body) const override { return body.IsSensor(); }
};

JPH::Vec3 toJolt(const glm::vec3& value)
{
    return {value.x, value.y, value.z};
}

glm::vec3 fromJolt(JPH::Vec3Arg value)
{
    return {value.GetX(), value.GetY(), value.GetZ()};
}

struct Capsule
{
    float radius = 0.0f;
    float height = 0.0f;
};

// The settings made usable: a capsule needs some cylinder between its ends.
Capsule capsuleOf(const CharacterControllerComponent& settings)
{
    const float radius = std::max(settings.radius, 0.01f);
    return {radius, std::max(settings.height, radius * 2.0f + kMinHeightAboveRadii)};
}

Guid keyOf(const CharacterControllerComponent& settings)
{
    const Capsule capsule = capsuleOf(settings);
    geometry::ContentHasher key;
    key.add(capsule.radius);
    key.add(capsule.height);
    key.add(settings.maxSlope);
    key.add(settings.pushStrength);
    return key.finish();
}

// Feet at the origin of the character, the way the supporting volume below expects.
JPH::Ref<JPH::CharacterVirtual> makeCharacter(JPH::PhysicsSystem& system, const CharacterControllerComponent& settings,
                                              const glm::vec3& feet)
{
    const Capsule capsule = capsuleOf(settings);
    const JPH::RefConst<JPH::Shape> body =
        JPH::RotatedTranslatedShapeSettings(
            JPH::Vec3(0.0f, capsule.height * 0.5f, 0.0f), JPH::Quat::sIdentity(),
            new JPH::CapsuleShape(capsule.height * 0.5f - capsule.radius, capsule.radius))
            .Create()
            .Get();
    JPH::CharacterVirtualSettings creation;
    creation.mShape = body;
    creation.mUp = JPH::Vec3::sAxisY();
    creation.mMaxSlopeAngle = glm::radians(settings.maxSlope);
    creation.mMaxStrength = settings.pushStrength;
    // Only the rounded foot of the capsule counts as standing on something.
    creation.mSupportingVolume = JPH::Plane(JPH::Vec3::sAxisY(), -capsule.radius);
    return new JPH::CharacterVirtual(&creation, toJolt(feet), JPH::Quat::sIdentity(), &system);
}

// Puts the character's position into the transform, leaving its rotation and scale as they are.
void write(GameObject& object, const glm::vec3& position)
{
    const GameObject parent = object.parent();
    object.getTransform().position =
        parent.isValid() ? glm::vec3(glm::inverse(parent.worldMatrix()) * glm::vec4(position, 1.0f)) : position;
}

} // namespace

CharacterControllers::CharacterControllers(JPH::PhysicsSystem& system, JPH::ObjectLayer layer,
                                           const std::unordered_map<uint32_t, Guid>& bodies)
    : m_system(system)
    , m_layer(layer)
    , m_bodies(bodies)
{
}

void CharacterControllers::step(Scene& scene, JPH::TempAllocator& temp, float seconds,
                                std::vector<PhysicsEvent>& events)
{
    entt::registry& registry = scene.registry();
    std::unordered_set<Guid> present;
    for (const auto [entity, settings] : registry.view<CharacterControllerComponent>().each())
    {
        const GameObject object(&scene, entity);
        if (!object.isActiveInHierarchy())
        {
            continue;
        }
        const Guid id = object.guid();
        const glm::vec3 feet(registry.get<WorldTransformComponent>(entity).matrix[3]);
        const Guid key = keyOf(settings);
        present.insert(id);

        auto found = m_characters.find(id);
        if (found == m_characters.end() || found->second.key != key)
        {
            // A changed capsule is made again where the old one stood, with the same input.
            Character made;
            if (found != m_characters.end())
            {
                made = std::move(found->second);
            }
            const bool existed = found != m_characters.end();
            made.body = makeCharacter(m_system, settings, existed ? made.current : feet);
            made.key = key;
            if (!existed)
            {
                made.previous = made.current = made.written = feet;
            }
            found = m_characters.insert_or_assign(id, std::move(made)).first;
        }
        else if (glm::distance(feet, found->second.written) > kTeleportDistance)
        {
            Character& moved = found->second;
            moved.body->SetPosition(toJolt(feet));
            moved.body->SetLinearVelocity(JPH::Vec3::sZero());
            moved.previous = moved.current = moved.written = feet;
        }
    }
    std::erase_if(m_characters, [&present](const auto& entry) { return !present.contains(entry.first); });

    const JPH::DefaultBroadPhaseLayerFilter broadPhaseFilter = m_system.GetDefaultBroadPhaseLayerFilter(m_layer);
    const JPH::DefaultObjectLayerFilter layerFilter = m_system.GetDefaultLayerFilter(m_layer);
    const JPH::Vec3 up = JPH::Vec3::sAxisY();
    for (auto& [id, character] : m_characters)
    {
        GameObject object = scene.findByGuid(id);
        const auto& settings = object.getComponent<CharacterControllerComponent>();
        JPH::CharacterVirtual& body = *character.body;

        // On the ground it rides the ground and does not fall (gravity would slide it down gentle slopes); otherwise it
        // keeps its vertical speed and falls.
        const JPH::Vec3 gravity(0.0f, -settings.gravity, 0.0f);
        const JPH::Vec3 vertical(0.0f, body.GetLinearVelocity().GetY(), 0.0f);
        const JPH::Vec3 ground = body.GetGroundVelocity();
        JPH::Vec3 velocity = vertical + gravity * seconds;
        if (body.GetGroundState() == JPH::CharacterBase::EGroundState::OnGround &&
            vertical.GetY() - ground.GetY() < 0.1f)
        {
            velocity = ground + up * std::max(character.jumpSpeed, 0.0f);
        }
        character.jumpSpeed = 0.0f;
        velocity += JPH::Vec3(character.wish.x, 0.0f, character.wish.z);
        body.SetLinearVelocity(velocity);

        JPH::CharacterVirtual::ExtendedUpdateSettings walking;
        walking.mStickToFloorStepDown = -up * settings.stepHeight;
        walking.mWalkStairsStepUp = up * settings.stepHeight;
        body.ExtendedUpdate(seconds, gravity, walking, broadPhaseFilter, layerFilter, SolidsOnly(), JPH::ShapeFilter(),
                            temp);

        character.previous = character.current;
        character.current = fromJolt(body.GetPosition());
        character.written = character.current;
        write(object, character.current);

        // The triggers it is in now against the ones it was in.
        JPH::AllHitCollisionCollector<JPH::CollideShapeCollector> overlaps;
        m_system.GetNarrowPhaseQuery().CollideShape(
            body.GetShape(), JPH::Vec3::sReplicate(1.0f), body.GetCenterOfMassTransform(), JPH::CollideShapeSettings(),
            JPH::RVec3::sZero(), overlaps, broadPhaseFilter, layerFilter, TriggersOnly());
        std::vector<uint32_t> now;
        for (const JPH::CollideShapeResult& hit : overlaps.mHits)
        {
            now.push_back(hit.mBodyID2.GetIndexAndSequenceNumber());
        }
        std::ranges::sort(now);
        now.erase(std::unique(now.begin(), now.end()), now.end());

        const auto report = [&](PhysicsEventType type, uint32_t trigger)
        {
            if (const auto owner = m_bodies.find(trigger); owner != m_bodies.end())
            {
                events.push_back(PhysicsEvent{.type = type, .first = owner->second, .second = id});
            }
        };
        std::vector<uint32_t> changed;
        std::ranges::set_difference(now, character.triggers, std::back_inserter(changed));
        for (const uint32_t trigger : changed)
        {
            report(PhysicsEventType::TriggerEnter, trigger);
        }
        changed.clear();
        std::ranges::set_difference(character.triggers, now, std::back_inserter(changed));
        for (const uint32_t trigger : changed)
        {
            report(PhysicsEventType::TriggerExit, trigger);
        }
        character.triggers = std::move(now);
    }
}

void CharacterControllers::interpolate(Scene& scene, float alpha)
{
    for (auto& [id, character] : m_characters)
    {
        GameObject object = scene.findByGuid(id);
        if (object.isValid())
        {
            character.written = glm::mix(character.previous, character.current, alpha);
            write(object, character.written);
        }
    }
}

void CharacterControllers::setInput(const Guid& object, const glm::vec3& wishVelocity, float jumpSpeed)
{
    if (const auto found = m_characters.find(object); found != m_characters.end())
    {
        found->second.wish = wishVelocity;
        found->second.jumpSpeed = jumpSpeed;
    }
}

std::optional<CharacterState> CharacterControllers::state(const Guid& object) const
{
    const auto found = m_characters.find(object);
    if (found == m_characters.end())
    {
        return std::nullopt;
    }
    const JPH::CharacterVirtual& body = *found->second.body;
    return CharacterState{.onGround = body.GetGroundState() == JPH::CharacterBase::EGroundState::OnGround,
                          .velocity = fromJolt(body.GetLinearVelocity())};
}

} // namespace rm
