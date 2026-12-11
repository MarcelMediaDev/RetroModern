// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/Gameplay/PlayerControllers.cpp
//  Description: Implementation of the player controllers.
// =====================================================================================================================

#include "Engine/Gameplay/PlayerControllers.h"

#include "Engine/Core/Log.h"
#include "Engine/Physics/PhysicsWorld.h"
#include "Engine/Scene/Components.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/PhysicsComponents.h"
#include "Engine/Scene/PlayerComponents.h"
#include "Engine/Scene/RenderComponents.h"
#include "Engine/Scene/Scene.h"

#include <glm/common.hpp>
#include <glm/geometric.hpp>
#include <glm/gtc/constants.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/mat3x3.hpp>
#include <glm/mat4x4.hpp>
#include <glm/trigonometric.hpp>

#include <algorithm>
#include <cmath>
#include <optional>
#include <vector>

namespace rm
{

namespace
{

constexpr glm::vec3 kUp{0.0f, 1.0f, 0.0f};
constexpr glm::vec3 kRight{1.0f, 0.0f, 0.0f};
constexpr float kBodyTurnRate = glm::radians(720.0f); // third person: how fast the body turns to face where it walks
constexpr float kCameraRadius = 0.2f;                 // third person: the camera keeps this far from walls
constexpr float kCameraEaseRate = 8.0f;               // third person: how fast the camera moves out again, per second
constexpr float kMinWalkInput = 0.01f;

float turnTowards(float current, float target, float maxStep)
{
    const float difference = std::remainder(target - current, glm::two_pi<float>());
    return current + std::clamp(difference, -maxStep, maxStep);
}

float yawOf(const glm::vec3& forward)
{
    return std::atan2(-forward.x, -forward.z);
}

glm::quat rotationOf(const glm::mat4& matrix)
{
    glm::mat3 basis(matrix);
    for (glm::length_t column = 0; column < 3; ++column)
    {
        basis[column] = glm::normalize(basis[column]);
    }
    return glm::quat_cast(basis);
}

glm::mat4 parentMatrix(const GameObject& object)
{
    const GameObject parent = object.parent();
    return parent.isValid() ? parent.getComponent<WorldTransformComponent>().matrix : glm::mat4(1.0f);
}

// Sets the transform so the object's world rotation is `rotation`, from the world matrices of its parent chain as of
// the last updateWorldTransforms().
void setWorldRotation(GameObject object, const glm::quat& rotation)
{
    object.getTransform().rotation = glm::inverse(rotationOf(parentMatrix(object))) * rotation;
}

void setWorldPosition(GameObject object, const glm::vec3& position)
{
    object.getTransform().position = glm::vec3(glm::inverse(parentMatrix(object)) * glm::vec4(position, 1.0f));
}

GameObject findCamera(const GameObject& object)
{
    for (const GameObject& child : object.children())
    {
        if (!child.isActive())
        {
            continue;
        }
        if (child.hasComponent<CameraComponent>())
        {
            return child;
        }
        if (const GameObject inner = findCamera(child); inner.isValid())
        {
            return inner;
        }
    }
    return {};
}

glm::quat lookRotation(float yaw, float pitch)
{
    return glm::angleAxis(yaw, kUp) * glm::angleAxis(pitch, kRight);
}

// Turns the player's look, passes its movement on to its character and decides which way the body faces.
void steer(PhysicsWorld& physics, const GameObject& player, const PlayerControllerComponent& controller,
           PlayerStateComponent& state, const PlayerInput& input, float seconds)
{
    state.yaw =
        std::remainder(state.yaw - glm::radians(input.look.x * controller.lookSensitivity), glm::two_pi<float>());
    state.pitch = std::clamp(state.pitch - glm::radians(input.look.y * controller.lookSensitivity),
                             glm::radians(std::min(controller.minPitch, controller.maxPitch)),
                             glm::radians(std::max(controller.minPitch, controller.maxPitch)));

    const glm::vec3 forward(-std::sin(state.yaw), 0.0f, -std::cos(state.yaw));
    const glm::vec3 right(std::cos(state.yaw), 0.0f, -std::sin(state.yaw));
    glm::vec3 direction = forward * input.move.y + right * input.move.x;
    if (glm::length(direction) > 1.0f)
    {
        direction = glm::normalize(direction);
    }
    const float speed = input.sprint ? controller.sprintSpeed : controller.walkSpeed;

    if (const auto* character = player.tryGetComponent<CharacterControllerComponent>())
    {
        // The speed that carries it up to the jump height against the character's gravity.
        const float jumpSpeed =
            input.jump ? std::sqrt(2.0f * character->gravity * std::max(controller.jumpHeight, 0.0f)) : 0.0f;
        physics.setCharacterInput(player.guid(), direction * speed, jumpSpeed);
    }

    if (controller.view == PlayerView::FirstPerson)
    {
        state.bodyYaw = state.yaw;
    }
    else if (glm::length(direction) > kMinWalkInput)
    {
        state.bodyYaw = turnTowards(state.bodyYaw, yawOf(direction), kBodyTurnRate * seconds);
    }
}

void placeCamera(const PhysicsWorld& physics, const GameObject& player, const GameObject& camera,
                 const PlayerControllerComponent& controller, PlayerStateComponent& state, float seconds)
{
    const glm::quat rotation = lookRotation(state.yaw, state.pitch);
    setWorldRotation(camera, rotation);
    if (controller.view == PlayerView::FirstPerson)
    {
        return;
    }

    const glm::vec3 feet(player.getComponent<WorldTransformComponent>().matrix[3]);
    const glm::vec3 pivot = feet + kUp * controller.cameraHeight;
    const glm::vec3 back = rotation * glm::vec3(0.0f, 0.0f, 1.0f);
    float allowed = controller.cameraDistance;
    if (const std::optional<RayHit> hit =
            physics.sphereCast(pivot, back, kCameraRadius, controller.cameraDistance, player.guid()))
    {
        allowed = std::max(hit->distance, 0.0f);
    }
    // Moves in at once so the view never shows the inside of a wall, and eases back out.
    if (allowed < state.cameraDistance)
    {
        state.cameraDistance = allowed;
    }
    else
    {
        state.cameraDistance += (allowed - state.cameraDistance) * (1.0f - std::exp(-kCameraEaseRate * seconds));
    }
    setWorldPosition(camera, pivot + back * state.cameraDistance);
}

} // namespace

GameObject findPlayer(Scene& scene)
{
    for (const entt::entity entity : scene.registry().view<PlayerControllerComponent>())
    {
        const GameObject player(&scene, entity);
        if (player.isActiveInHierarchy())
        {
            return player;
        }
    }
    return {};
}

glm::vec3 playerLookDirection(const GameObject& player)
{
    if (const auto* state = player.tryGetComponent<PlayerStateComponent>(); state != nullptr && state->started)
    {
        return lookRotation(state->yaw, state->pitch) * glm::vec3(0.0f, 0.0f, -1.0f);
    }
    return -glm::normalize(glm::vec3(player.worldMatrix()[2]));
}

glm::vec3 playerEyes(const GameObject& player)
{
    const auto& controller = player.getComponent<PlayerControllerComponent>();
    if (controller.view == PlayerView::FirstPerson)
    {
        if (const GameObject camera = findCamera(player); camera.isValid())
        {
            return glm::vec3(camera.worldMatrix()[3]);
        }
    }
    return glm::vec3(player.worldMatrix()[3]) + kUp * controller.cameraHeight;
}

void updatePlayerControllers(Scene& scene, PhysicsWorld& physics, const PlayerInput& input, float seconds)
{
    entt::registry& registry = scene.registry();
    const auto players = registry.view<PlayerControllerComponent, MetadataComponent>();
    if (players.begin() == players.end())
    {
        return;
    }
    scene.updateWorldTransforms();

    std::vector<GameObject> active;
    for (const entt::entity entity : players)
    {
        GameObject player(&scene, entity);
        if (player.isActiveInHierarchy())
        {
            active.push_back(player);
        }
    }

    for (const GameObject& player : active)
    {
        const auto& controller = player.getComponent<PlayerControllerComponent>();
        auto& state = registry.get_or_emplace<PlayerStateComponent>(player.entity());
        if (!state.started)
        {
            state.started = true;
            state.yaw = yawOf(-glm::vec3(player.getComponent<WorldTransformComponent>().matrix[2]));
            state.bodyYaw = state.yaw;
            state.cameraDistance = controller.cameraDistance;
        }
        if (!player.hasComponent<CharacterControllerComponent>() && !state.warnedCharacter)
        {
            state.warnedCharacter = true;
            RM_LOG_WARN("Player", "'{}' has a Player Controller but no Character Controller, so it cannot walk",
                        player.name());
        }
        steer(physics, player, controller, state, input, seconds);
        setWorldRotation(player, glm::angleAxis(state.bodyYaw, kUp));
    }

    // The cameras sit below the players, so they are placed once the players' own turns are in the world matrices.
    scene.updateWorldTransforms();
    for (const GameObject& player : active)
    {
        auto& state = registry.get<PlayerStateComponent>(player.entity());
        const GameObject camera = findCamera(player);
        if (!camera.isValid())
        {
            if (!state.warnedCamera)
            {
                state.warnedCamera = true;
                RM_LOG_WARN("Player", "'{}' has a Player Controller but no active Camera below it, so it cannot look",
                            player.name());
            }
            continue;
        }
        placeCamera(physics, player, camera, player.getComponent<PlayerControllerComponent>(), state, seconds);
    }
}

} // namespace rm
