// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/Physics/PhysicsWorld.cpp
//  Description: The Jolt Physics setup, keeping bodies in line with a scene, stepping and writing back.
// =====================================================================================================================

#include "Engine/Physics/PhysicsWorld.h"

#include "Engine/Physics/CharacterControllers.h"

// Jolt.h comes before every other Jolt header.
#include <Jolt/Jolt.h>

#include <Jolt/Core/Factory.h>
#include <Jolt/Core/JobSystemThreadPool.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Body/BodyFilter.h>
#include <Jolt/Physics/Body/BodyInterface.h>
#include <Jolt/Physics/Body/BodyLock.h>
#include <Jolt/Physics/Collision/BroadPhase/BroadPhaseLayer.h>
#include <Jolt/Physics/Collision/CastResult.h>
#include <Jolt/Physics/Collision/CollisionCollectorImpl.h>
#include <Jolt/Physics/Collision/ContactListener.h>
#include <Jolt/Physics/Collision/ObjectLayer.h>
#include <Jolt/Physics/Collision/RayCast.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/CapsuleShape.h>
#include <Jolt/Physics/Collision/Shape/ConvexHullShape.h>
#include <Jolt/Physics/Collision/Shape/HeightFieldShape.h>
#include <Jolt/Physics/Collision/Shape/MeshShape.h>
#include <Jolt/Physics/Collision/Shape/RotatedTranslatedShape.h>
#include <Jolt/Physics/Collision/Shape/ScaledShape.h>
#include <Jolt/Physics/Collision/Shape/SphereShape.h>
#include <Jolt/Physics/Collision/ShapeCast.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/RegisterTypes.h>

#include "Engine/Assets/ResourceRegistry.h"
#include "Engine/Core/Assert.h"
#include "Engine/Core/Log.h"
#include "Engine/Geometry/ContentKey.h"
#include "Engine/Geometry/GeometryLibrary.h"
#include "Engine/Geometry/Heightfield.h"
#include "Engine/Geometry/PolyMesh.h"
#include "Engine/Geometry/TerrainLibrary.h"
#include "Engine/Geometry/Triangulate.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/GeometrySystem.h"
#include "Engine/Scene/PhysicsComponents.h"
#include "Engine/Scene/RenderComponents.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/WorldComponents.h"

#include <glm/common.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/matrix.hpp>
#include <glm/vector_relational.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <mutex>
#include <optional>
#include <span>
#include <string_view>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace rm
{

namespace
{

constexpr uint32_t kMaxBodies = 65536;
constexpr uint32_t kMaxBodyPairs = 65536;
constexpr uint32_t kMaxContactConstraints = 10240;
constexpr std::size_t kTempMemoryBytes = 16 * 1024 * 1024;
// Adding at least this many bodies in one step rebuilds the broad phase so the first queries stay fast.
constexpr std::size_t kBodiesBeforeOptimizing = 64;
constexpr float kMinScale = 1e-4f;

constexpr JPH::ObjectLayer kStillLayer = 0;
constexpr JPH::ObjectLayer kMovingLayer = 1;
const JPH::BroadPhaseLayer kStillBroadPhase(0);
const JPH::BroadPhaseLayer kMovingBroadPhase(1);

class BroadPhaseLayers final : public JPH::BroadPhaseLayerInterface
{
public:
    [[nodiscard]] JPH::uint GetNumBroadPhaseLayers() const override { return 2; }
    [[nodiscard]] JPH::BroadPhaseLayer GetBroadPhaseLayer(JPH::ObjectLayer layer) const override
    {
        return layer == kMovingLayer ? kMovingBroadPhase : kStillBroadPhase;
    }
#if defined(JPH_EXTERNAL_PROFILE) || defined(JPH_PROFILE_ENABLED)
    [[nodiscard]] const char* GetBroadPhaseLayerName(JPH::BroadPhaseLayer layer) const override
    {
        return layer == kMovingBroadPhase ? "Moving" : "Still";
    }
#endif
};

// Still bodies (static ones) never need testing against each other.
class ObjectVsBroadPhase final : public JPH::ObjectVsBroadPhaseLayerFilter
{
public:
    [[nodiscard]] bool ShouldCollide(JPH::ObjectLayer layer, JPH::BroadPhaseLayer broadPhase) const override
    {
        return layer == kMovingLayer || broadPhase == kMovingBroadPhase;
    }
};

class ObjectPairs final : public JPH::ObjectLayerPairFilter
{
public:
    [[nodiscard]] bool ShouldCollide(JPH::ObjectLayer first, JPH::ObjectLayer second) const override
    {
        return first == kMovingLayer || second == kMovingLayer;
    }
};

// A contact starting or ending, as Jolt reports it from its worker threads.
struct RawContact
{
    bool added = false;
    uint32_t first = 0;
    uint32_t second = 0;
    bool firstIsSensor = false; // added contacts only
    bool secondIsSensor = false;
};

// Keeps the contacts of a step until the (single) thread that stepped can turn them into events.
class ContactCollector final : public JPH::ContactListener
{
public:
    void OnContactAdded(const JPH::Body& first, const JPH::Body& second, const JPH::ContactManifold&,
                        JPH::ContactSettings&) override
    {
        const std::scoped_lock lock(m_mutex);
        m_contacts.push_back({.added = true,
                              .first = first.GetID().GetIndexAndSequenceNumber(),
                              .second = second.GetID().GetIndexAndSequenceNumber(),
                              .firstIsSensor = first.IsSensor(),
                              .secondIsSensor = second.IsSensor()});
    }

    void OnContactRemoved(const JPH::SubShapeIDPair& pair) override
    {
        const std::scoped_lock lock(m_mutex);
        m_contacts.push_back({.added = false,
                              .first = pair.GetBody1ID().GetIndexAndSequenceNumber(),
                              .second = pair.GetBody2ID().GetIndexAndSequenceNumber()});
    }

    std::vector<RawContact> take()
    {
        const std::scoped_lock lock(m_mutex);
        return std::exchange(m_contacts, {});
    }

private:
    std::mutex m_mutex;
    std::vector<RawContact> m_contacts;
};

// Two bodies touching, or a body inside a trigger. Jolt reports one contact per pair of sub shapes, so a body on a
// mesh touches it in many places at once; `count` is how many.
struct Contact
{
    uint32_t first = 0; // the trigger for triggers
    uint32_t second = 0;
    int count = 0;
    bool trigger = false;
    bool asleep = false; // touching, but a body went to sleep, which Jolt reports as the contact ending
};

uint64_t pairKey(uint32_t first, uint32_t second)
{
    return (static_cast<uint64_t>(std::min(first, second)) << 32U) | std::max(first, second);
}

// Skips triggers and the bodies of one object.
class RayFilter final : public JPH::BodyFilter
{
public:
    RayFilter(const std::unordered_map<uint32_t, Guid>& owners, const Guid& ignore)
        : m_owners(owners)
        , m_ignore(ignore)
    {
    }

    [[nodiscard]] bool ShouldCollide(const JPH::BodyID& body) const override
    {
        const auto owner = m_owners.find(body.GetIndexAndSequenceNumber());
        return !m_ignore.isValid() || owner == m_owners.end() || owner->second != m_ignore;
    }

    [[nodiscard]] bool ShouldCollideLocked(const JPH::Body& body) const override { return !body.IsSensor(); }

private:
    const std::unordered_map<uint32_t, Guid>& m_owners;
    const Guid& m_ignore;
};

void traceToLog(const char* format, ...)
{
    std::array<char, 1024> text{};
    va_list arguments;
    va_start(arguments, format);
    std::vsnprintf(text.data(), text.size(), format, arguments);
    va_end(arguments);
    RM_LOG_INFO("Physics", "{}", text.data());
}

#ifdef JPH_ENABLE_ASSERTS
bool assertToLog(const char* expression, const char* message, const char* file, JPH::uint line)
{
    RM_LOG_ERROR("Physics", "Jolt assertion failed: {} ({}) at {}:{}", expression, message != nullptr ? message : "",
                 file, line);
    return false;
}
#endif

// Jolt's allocator, factory and type registry are global; the first world sets them up and the last one tears them
// down.
class JoltUser
{
public:
    JoltUser()
    {
        const std::scoped_lock lock(mutex());
        if (users()++ == 0)
        {
            JPH::RegisterDefaultAllocator();
            JPH::Trace = traceToLog;
            JPH_IF_ENABLE_ASSERTS(JPH::AssertFailed = assertToLog;)
            factory() = std::make_unique<JPH::Factory>();
            JPH::Factory::sInstance = factory().get();
            JPH::RegisterTypes();
        }
    }
    ~JoltUser()
    {
        const std::scoped_lock lock(mutex());
        if (--users() == 0)
        {
            JPH::UnregisterTypes();
            JPH::Factory::sInstance = nullptr;
            factory().reset();
        }
    }
    JoltUser(const JoltUser&) = delete;
    JoltUser& operator=(const JoltUser&) = delete;

private:
    static std::mutex& mutex()
    {
        static std::mutex instance;
        return instance;
    }
    static int& users()
    {
        static int count = 0;
        return count;
    }
    static std::unique_ptr<JPH::Factory>& factory()
    {
        static std::unique_ptr<JPH::Factory> instance;
        return instance;
    }
};

int workerThreads()
{
    return static_cast<int>(std::max(1U, std::thread::hardware_concurrency()) - 1U);
}

JPH::Vec3 toJolt(const glm::vec3& value)
{
    return {value.x, value.y, value.z};
}

JPH::Quat toJolt(const glm::quat& value)
{
    const glm::quat unit = glm::normalize(value);
    return {unit.x, unit.y, unit.z, unit.w};
}

glm::vec3 fromJolt(JPH::Vec3Arg value)
{
    return {value.GetX(), value.GetY(), value.GetZ()};
}

glm::quat fromJolt(JPH::QuatArg value)
{
    return {value.GetW(), value.GetX(), value.GetY(), value.GetZ()};
}

bool sameTransform(const TransformComponent& first, const TransformComponent& second)
{
    return first.position == second.position && first.rotation == second.rotation && first.scale == second.scale;
}

JPH::EMotionType motionType(BodyMotion motion)
{
    switch (motion)
    {
    case BodyMotion::Static:
        return JPH::EMotionType::Static;
    case BodyMotion::Moving:
        return JPH::EMotionType::Dynamic;
    case BodyMotion::Scripted:
        return JPH::EMotionType::Kinematic;
    }
    return JPH::EMotionType::Static;
}

// Why an object has no body, each reported once per object.
enum class Problem : uint32_t
{
    NoCollider,
    NoMesh,
    MovingTerrain,
    FlatScale,
    BadShape,
};

// A drawn mesh a Mesh collider is made of, placed in the space of the object the collider is on.
struct MeshPart
{
    const MeshGeometry* geometry = nullptr;
    glm::mat4 placement{1.0f};
};

// What an object's body is made from. Exactly one of collider, shape, mesh, parts and terrain is set.
struct Source
{
    Guid key; // of the unscaled solid; nil for colliders, which are built at their scale
    std::optional<ColliderComponent> collider;
    const ShapeComponent* shape = nullptr; // generated only when its solid is not cached yet
    const geometry::PolyMesh* mesh = nullptr;
    std::vector<MeshPart> parts;
    const geometry::Heightfield* terrain = nullptr;
    bool hull = false; // a moving body made from geometry collides as its convex hull
};

// Adds the meshes of `object` and the objects under it, and hashes them into `key`. Missing meshes add nothing; objects
// with their own Rigid Body or Collider are left out with everything under them. Placements come from local transforms
// only, so the key stays the same while the simulation moves the object.
void collectMeshes(const GameObject& object, const glm::mat4& placement, const ResourceRegistry& resources,
                   std::vector<MeshPart>& parts, geometry::ContentHasher& key)
{
    if (const auto* renderer = object.tryGetComponent<MeshRendererComponent>())
    {
        const MeshGeometry* mesh = resources.findMeshGeometry(renderer->mesh);
        if (mesh != nullptr && !mesh->indices.empty())
        {
            parts.push_back(MeshPart{.geometry = mesh, .placement = placement});
            key.add(renderer->mesh.high());
            key.add(renderer->mesh.low());
            key.add(mesh->revision);
            for (int column = 0; column < 4; ++column)
            {
                key.add(glm::vec3(placement[column]));
            }
        }
    }
    for (const GameObject& child : object.children())
    {
        if (child.isActiveInHierarchy() && !child.hasComponent<RigidBodyComponent>() &&
            !child.hasComponent<ColliderComponent>())
        {
            collectMeshes(child, placement * child.getTransform().localMatrix(), resources, parts, key);
        }
    }
}

JPH::TriangleList trianglesOf(const geometry::PolyMesh& mesh)
{
    JPH::TriangleList triangles;
    std::vector<uint32_t> loop;
    for (std::size_t face = 0; face < mesh.faceCount(); ++face)
    {
        loop.clear();
        geometry::triangulateFace(mesh, face, loop);
        const std::span<const uint32_t> corners = mesh.faceCorners(face);
        for (std::size_t index = 0; index + 2 < loop.size(); index += 3)
        {
            const glm::vec3& a = mesh.positions[corners[loop[index]]];
            const glm::vec3& b = mesh.positions[corners[loop[index + 1]]];
            const glm::vec3& c = mesh.positions[corners[loop[index + 2]]];
            triangles.emplace_back(JPH::Float3(a.x, a.y, a.z), JPH::Float3(b.x, b.y, b.z), JPH::Float3(c.x, c.y, c.z));
        }
    }
    return triangles;
}

JPH::Shape::ShapeResult geometrySolid(const geometry::PolyMesh& mesh, bool hull)
{
    if (hull)
    {
        JPH::Array<JPH::Vec3> points;
        points.reserve(mesh.positions.size());
        for (const glm::vec3& position : mesh.positions)
        {
            points.push_back(toJolt(position));
        }
        return JPH::ConvexHullShapeSettings(points).Create();
    }
    return JPH::MeshShapeSettings(trianglesOf(mesh)).Create();
}

JPH::Shape::ShapeResult partsSolid(std::span<const MeshPart> parts, bool hull)
{
    if (hull)
    {
        JPH::Array<JPH::Vec3> points;
        for (const MeshPart& part : parts)
        {
            for (const glm::vec3& position : part.geometry->positions)
            {
                points.push_back(toJolt(glm::vec3(part.placement * glm::vec4(position, 1.0f))));
            }
        }
        return JPH::ConvexHullShapeSettings(points).Create();
    }
    JPH::TriangleList triangles;
    for (const MeshPart& part : parts)
    {
        // A mirrored placement turns the triangles inside out unless their winding is swapped back.
        const bool mirrored = glm::determinant(glm::mat3(part.placement)) < 0.0f;
        const std::vector<glm::vec3>& positions = part.geometry->positions;
        const std::vector<uint32_t>& indices = part.geometry->indices;
        const auto placed = [&](uint32_t index)
        {
            const glm::vec3 point(part.placement * glm::vec4(positions[index], 1.0f));
            return JPH::Float3(point.x, point.y, point.z);
        };
        for (std::size_t index = 0; index + 2 < indices.size(); index += 3)
        {
            const JPH::Float3 a = placed(indices[index]);
            const JPH::Float3 b = placed(indices[index + (mirrored ? 2 : 1)]);
            const JPH::Float3 c = placed(indices[index + (mirrored ? 1 : 2)]);
            triangles.emplace_back(a, b, c);
        }
    }
    return JPH::MeshShapeSettings(triangles).Create();
}

JPH::Shape::ShapeResult terrainSolid(const geometry::Heightfield& field)
{
    const float half = field.sizeMetres() * 0.5f;
    return JPH::HeightFieldShapeSettings(field.heights.data(), JPH::Vec3(-half, 0.0f, -half),
                                         JPH::Vec3(field.spacing, 1.0f, field.spacing), field.points())
        .Create();
}

// The collider at the object's scale (spheres take the largest axis, capsules the largest across).
JPH::Shape::ShapeResult colliderSolid(const ColliderComponent& collider, const glm::vec3& scale)
{
    const glm::vec3 size = glm::abs(scale);
    JPH::Shape::ShapeResult inner;
    switch (collider.shape)
    {
    case ColliderShape::Box:
    {
        const glm::vec3 half = glm::max(collider.size * size * 0.5f, glm::vec3(0.005f));
        const float rounding = std::min(JPH::cDefaultConvexRadius, std::min({half.x, half.y, half.z}));
        inner = JPH::BoxShapeSettings(toJolt(half), rounding).Create();
        break;
    }
    case ColliderShape::Sphere:
        inner = JPH::SphereShapeSettings(collider.radius * std::max({size.x, size.y, size.z})).Create();
        break;
    case ColliderShape::Capsule:
    {
        const float radius = collider.radius * std::max(size.x, size.z);
        const float halfCylinder = collider.height * size.y * 0.5f - radius;
        inner = halfCylinder > 0.001f ? JPH::CapsuleShapeSettings(halfCylinder, radius).Create()
                                      : JPH::SphereShapeSettings(radius).Create();
        break;
    }
    case ColliderShape::Mesh:
        RM_ASSERT(false, "Mesh colliders are made from their object's meshes (partsSolid)");
        break;
    }
    if (!inner.IsValid() || collider.offset == glm::vec3(0.0f))
    {
        return inner;
    }
    return JPH::RotatedTranslatedShapeSettings(toJolt(collider.offset * scale), JPH::Quat::sIdentity(), inner.Get())
        .Create();
}

} // namespace

struct PhysicsWorld::State
{
    // First, so Jolt is set up before the members below use it and torn down after them.
    JoltUser jolt;
    BroadPhaseLayers broadPhaseLayers;
    ObjectVsBroadPhase objectVsBroadPhase;
    ObjectPairs objectPairs;
    ContactCollector collector; // before `system`, which calls it until it is gone
    JPH::TempAllocatorImpl temp{kTempMemoryBytes};
    JPH::JobSystemThreadPool jobs{JPH::cMaxPhysicsJobs, JPH::cMaxPhysicsBarriers, workerThreads()};
    JPH::PhysicsSystem system;
    // Solids by key: unscaled ones by their source's key, and the ones bodies use by that key and the scale.
    std::unordered_map<Guid, JPH::RefConst<JPH::Shape>> solids;
    // Every body, by its Jolt ID, with the object it belongs to.
    std::unordered_map<uint32_t, Guid> bodies;
    std::unordered_set<Guid> reported;
    // Bodies removed since the last step, whose contacts are forgotten without events.
    std::unordered_set<uint32_t> gone;
    std::unordered_map<uint64_t, Contact> contacts;
    std::vector<PhysicsEvent> events;
    CharacterControllers characters{system, kMovingLayer, bodies}; // after what it uses, so it goes first

    State()
    {
        system.Init(kMaxBodies, 0, kMaxBodyPairs, kMaxContactConstraints, broadPhaseLayers, objectVsBroadPhase,
                    objectPairs);
        system.SetContactListener(&collector);
    }

    ~State()
    {
        JPH::BodyInterface& bodyInterface = system.GetBodyInterface();
        for (const auto& [body, owner] : bodies)
        {
            bodyInterface.RemoveBody(JPH::BodyID(body));
            bodyInterface.DestroyBody(JPH::BodyID(body));
        }
    }

    State(const State&) = delete;
    State& operator=(const State&) = delete;

    void report(const GameObject& object, Problem problem, std::string_view message)
    {
        if (reported.insert(geometry::derivedKey(object.guid(), static_cast<uint32_t>(problem))).second)
        {
            RM_LOG_WARN("Physics", "'{}' {}", object.name(), message);
        }
    }

    // What the object collides as, or nothing; may change `motion` when the solid cannot move.
    std::optional<Source> sourceOf(const GameObject& object, BodyMotion& motion, const GeometrySystem& geometry,
                                   const geometry::GeometryLibrary& library, const geometry::TerrainLibrary& terrains,
                                   const ResourceRegistry& resources)
    {
        Source source;
        if (const auto* collider = object.tryGetComponent<ColliderComponent>())
        {
            if (collider->shape != ColliderShape::Mesh)
            {
                source.collider = *collider;
                return source;
            }
            source.hull = motion == BodyMotion::Moving;
            geometry::ContentHasher key;
            key.add(source.hull ? 1U : 0U);
            collectMeshes(object, glm::mat4(1.0f), resources, source.parts, key);
            if (source.parts.empty())
            {
                report(object, Problem::NoMesh, "has a Mesh collider but draws no mesh, so it does not collide");
                return std::nullopt;
            }
            source.key = key.finish();
            return source;
        }
        if (const auto* terrain = object.tryGetComponent<TerrainComponent>())
        {
            source.terrain = terrains.find(terrain->terrain);
            if (source.terrain == nullptr)
            {
                return std::nullopt;
            }
            if (motion == BodyMotion::Moving)
            {
                report(object, Problem::MovingTerrain, "is terrain, which cannot be moving; it stays still");
                motion = BodyMotion::Static;
            }
            geometry::ContentHasher hasher;
            hasher.add(terrain->terrain.high());
            hasher.add(terrain->terrain.low());
            hasher.add(terrains.revision(terrain->terrain));
            source.key = hasher.finish();
            return source;
        }
        source.hull = motion == BodyMotion::Moving;
        const auto keyed = [&source](const Guid& key)
        {
            source.key = geometry::derivedKey(key, source.hull ? 1U : 0U);
            return source;
        };
        if (const auto* editable = object.tryGetComponent<EditableMeshComponent>())
        {
            if (const geometry::PolyMesh* mesh = library.find(editable->geometry); mesh != nullptr)
            {
                source.mesh = mesh;
                return keyed(geometry::editableKey(editable->geometry, library.revision(editable->geometry), 1.0f));
            }
        }
        if (const auto* shape = object.tryGetComponent<ShapeComponent>())
        {
            // A moving ball rolls as a true sphere; the hull of its faces would tip from face to face.
            if (source.hull && shape->kind == geometry::ShapeKind::Sphere && shape->size.x == shape->size.y &&
                shape->size.y == shape->size.z)
            {
                source.collider = ColliderComponent{.shape = ColliderShape::Sphere,
                                                    .radius = shape->size.x * 0.5f,
                                                    .offset = {0.0f, shape->size.y * 0.5f, 0.0f}};
                return source;
            }
            source.shape = shape;
            return keyed(geometry::contentKey(*shape, 1.0f));
        }
        if (object.hasComponent<PathComponent>())
        {
            const auto* generated = object.tryGetComponent<GeneratedMeshComponent>();
            source.mesh = generated != nullptr ? geometry.pathMesh(generated->key) : nullptr;
            if (source.mesh == nullptr)
            {
                return std::nullopt; // not built yet
            }
            return keyed(generated->key);
        }
        if (object.hasComponent<RigidBodyComponent>())
        {
            report(object, Problem::NoCollider, "has a Rigid Body but nothing to collide as; add a Collider");
        }
        return std::nullopt;
    }

    // The solid a body of this source at this scale uses, cached by `key`.
    JPH::RefConst<JPH::Shape> solidOf(const Source& source, const Guid& key, const glm::vec3& scale)
    {
        if (const auto found = solids.find(key); found != solids.end())
        {
            return found->second;
        }
        JPH::Shape::ShapeResult result;
        if (source.collider)
        {
            result = colliderSolid(*source.collider, scale);
        }
        else
        {
            JPH::RefConst<JPH::Shape> base;
            if (const auto found = solids.find(source.key); found != solids.end())
            {
                base = found->second;
            }
            else
            {
                JPH::Shape::ShapeResult made;
                if (source.terrain != nullptr)
                {
                    made = terrainSolid(*source.terrain);
                }
                else if (source.mesh != nullptr)
                {
                    made = geometrySolid(*source.mesh, source.hull);
                }
                else if (!source.parts.empty())
                {
                    made = partsSolid(source.parts, source.hull);
                }
                else
                {
                    made = geometrySolid(geometry::generateShape(*source.shape), source.hull);
                }
                if (!made.IsValid())
                {
                    return nullptr;
                }
                base = made.Get();
                solids.emplace(source.key, base);
            }
            if (scale == glm::vec3(1.0f))
            {
                return base;
            }
            result = JPH::ScaledShapeSettings(base, toJolt(scale)).Create();
        }
        if (!result.IsValid())
        {
            return nullptr;
        }
        solids.emplace(key, result.Get());
        return result.Get();
    }

    void removeBody(uint32_t body)
    {
        JPH::BodyInterface& bodyInterface = system.GetBodyInterface();
        bodyInterface.RemoveBody(JPH::BodyID(body));
        bodyInterface.DestroyBody(JPH::BodyID(body));
        bodies.erase(body);
        gone.insert(body);
    }

    // Turns the contacts the last update reported into events.
    void collectEvents()
    {
        JPH::BodyInterface& bodyInterface = system.GetBodyInterface();
        const auto asleep = [&bodyInterface](uint32_t body)
        {
            const JPH::BodyID id(body);
            return bodyInterface.GetMotionType(id) != JPH::EMotionType::Static && !bodyInterface.IsActive(id);
        };
        const auto emit = [this](bool enter, const Contact& contact)
        {
            const auto first = bodies.find(contact.first);
            const auto second = bodies.find(contact.second);
            if (first == bodies.end() || second == bodies.end())
            {
                return;
            }
            const PhysicsEventType type =
                contact.trigger ? (enter ? PhysicsEventType::TriggerEnter : PhysicsEventType::TriggerExit)
                                : (enter ? PhysicsEventType::CollisionEnter : PhysicsEventType::CollisionExit);
            events.push_back(PhysicsEvent{.type = type, .first = first->second, .second = second->second});
        };

        for (const RawContact& raw : collector.take())
        {
            if (!bodies.contains(raw.first) || !bodies.contains(raw.second))
            {
                continue;
            }
            const uint64_t key = pairKey(raw.first, raw.second);
            if (raw.added)
            {
                const auto [entry, isNew] = contacts.try_emplace(key);
                Contact& contact = entry->second;
                ++contact.count;
                contact.asleep = false;
                if (isNew)
                {
                    contact.trigger = raw.firstIsSensor || raw.secondIsSensor;
                    const bool secondFirst = raw.secondIsSensor && !raw.firstIsSensor;
                    contact.first = secondFirst ? raw.second : raw.first;
                    contact.second = secondFirst ? raw.first : raw.second;
                    emit(true, contact);
                }
                continue;
            }
            const auto found = contacts.find(key);
            if (found == contacts.end() || --found->second.count > 0)
            {
                continue;
            }
            const Contact& contact = found->second;
            if (!contact.trigger && (asleep(contact.first) || asleep(contact.second)))
            {
                found->second.asleep = true;
                continue;
            }
            emit(false, contact);
            contacts.erase(found);
        }
        // Bodies that woke up and are not touching any more: Jolt reports nothing for them.
        std::erase_if(contacts,
                      [&](const auto& entry)
                      {
                          const Contact& contact = entry.second;
                          if (contact.count > 0 || asleep(contact.first) || asleep(contact.second))
                          {
                              return false;
                          }
                          emit(false, contact);
                          return true;
                      });
    }

    // Writes a moving body's pose into the object's transform, keeping its scale.
    static void write(GameObject& object, PhysicsBodyComponent& body, const glm::vec3& position,
                      const glm::quat& rotation)
    {
        const glm::mat4 world =
            glm::scale(glm::translate(glm::mat4(1.0f), position) * glm::mat4_cast(rotation), body.scale);
        const GameObject parent = object.parent();
        TransformComponent& transform = object.getTransform();
        transform.setLocalMatrix(parent.isValid() ? glm::inverse(parent.worldMatrix()) * world : world);
        body.written = transform;
    }
};

PhysicsWorld::PhysicsWorld()
    : m_state(std::make_unique<State>())
{
}

PhysicsWorld::~PhysicsWorld() = default;

void PhysicsWorld::step(Scene& scene, const GeometrySystem& geometry, const geometry::GeometryLibrary& library,
                        const geometry::TerrainLibrary& terrains, const ResourceRegistry& resources, float seconds)
{
    State& state = *m_state;
    JPH::BodyInterface& bodyInterface = state.system.GetBodyInterface();
    entt::registry& registry = scene.registry();
    // Visual-only scenes have no simulation work. Recheck every tick so adding the first collider still works.
    // Existing bodies must go through normal retirement, and a removed character must lose its cached state.
    if (state.bodies.empty() && registry.view<PhysicsBodyComponent>().empty() &&
        registry.view<CharacterControllerComponent>().empty() && registry.view<ColliderComponent>().empty() &&
        registry.view<RigidBodyComponent>().empty() && registry.view<ShapeComponent>().empty() &&
        registry.view<EditableMeshComponent>().empty() && registry.view<TerrainComponent>().empty() &&
        registry.view<PathComponent>().empty())
    {
        state.events.clear();
        state.characters.step(scene, state.temp, seconds, state.events);
        return;
    }
    scene.updateWorldTransforms();

    std::unordered_set<uint32_t> kept;
    std::size_t added = 0;
    std::vector<entt::entity> entities;
    for (const entt::entity entity : registry.view<TransformComponent>())
    {
        if (registry.any_of<PhysicsBodyComponent, ColliderComponent, RigidBodyComponent, ShapeComponent,
                            EditableMeshComponent, TerrainComponent, PathComponent>(entity))
        {
            entities.push_back(entity);
        }
    }
    for (const entt::entity entity : entities)
    {
        GameObject object(&scene, entity);
        PhysicsBodyComponent* body = object.tryGetComponent<PhysicsBodyComponent>();
        const auto* settings = object.tryGetComponent<RigidBodyComponent>();
        BodyMotion motion = settings != nullptr ? settings->motion : BodyMotion::Static;
        const auto* colliderSettings = object.tryGetComponent<ColliderComponent>();
        const bool trigger = colliderSettings != nullptr && colliderSettings->isTrigger;
        if (trigger)
        {
            motion = BodyMotion::Scripted; // kinematic bodies never sleep, so they keep seeing what rests in them
        }
        std::optional<Source> source;
        if (object.isActiveInHierarchy() &&
            registry.any_of<ColliderComponent, RigidBodyComponent, ShapeComponent, EditableMeshComponent,
                            TerrainComponent, PathComponent>(entity))
        {
            source = state.sourceOf(object, motion, geometry, library, terrains, resources);
        }
        const glm::mat4& world = registry.get<WorldTransformComponent>(entity).matrix;
        TransformComponent placement;
        placement.setLocalMatrix(world);
        if (source && glm::any(glm::lessThan(glm::abs(placement.scale), glm::vec3(kMinScale))))
        {
            state.report(object, Problem::FlatScale, "is scaled to nothing on an axis, so it does not collide");
            source.reset();
        }
        if (!source)
        {
            if (body != nullptr)
            {
                state.removeBody(body->body);
                object.removeComponent<PhysicsBodyComponent>();
            }
            continue;
        }

        // The simulation never changes a moving body's scale, and reading it back from its turned transform differs in
        // the last bits, which would make a new body (at rest) every step.
        if (body != nullptr && body->motion == BodyMotion::Moving &&
            sameTransform(object.getTransform(), body->written))
        {
            placement.scale = body->scale;
        }
        geometry::ContentHasher solidKey;
        if (source->collider)
        {
            const ColliderComponent& collider = *source->collider;
            solidKey.add(static_cast<uint32_t>(collider.shape));
            solidKey.add(collider.size);
            solidKey.add(collider.radius);
            solidKey.add(collider.height);
            solidKey.add(collider.offset);
        }
        else
        {
            solidKey.add(source->key.high());
            solidKey.add(source->key.low());
        }
        solidKey.add(placement.scale);
        const Guid solid = solidKey.finish();
        geometry::ContentHasher bodyKey;
        bodyKey.add(solid.high());
        bodyKey.add(solid.low());
        bodyKey.add(static_cast<uint32_t>(motion));
        bodyKey.add(trigger ? 1U : 0U);
        if (settings != nullptr)
        {
            bodyKey.add(settings->mass);
            bodyKey.add(settings->friction);
            bodyKey.add(settings->bounciness);
        }
        const Guid key = bodyKey.finish();

        if (body != nullptr && body->key == key)
        {
            const JPH::BodyID id(body->body);
            switch (body->motion)
            {
            case BodyMotion::Static:
                if (body->placed != world)
                {
                    bodyInterface.SetPositionAndRotation(id, toJolt(placement.position), toJolt(placement.rotation),
                                                         JPH::EActivation::DontActivate);
                    body->placed = world;
                }
                break;
            case BodyMotion::Scripted:
                // Every step, so a body that stopped following its transform also stops moving.
                bodyInterface.MoveKinematic(id, toJolt(placement.position), toJolt(placement.rotation), seconds);
                body->placed = world;
                break;
            case BodyMotion::Moving:
                if (!sameTransform(object.getTransform(), body->written))
                {
                    bodyInterface.SetPositionAndRotation(id, toJolt(placement.position), toJolt(placement.rotation),
                                                         JPH::EActivation::Activate);
                    bodyInterface.SetLinearAndAngularVelocity(id, JPH::Vec3::sZero(), JPH::Vec3::sZero());
                    body->previousPosition = body->currentPosition = placement.position;
                    body->previousRotation = body->currentRotation = placement.rotation;
                    body->written = object.getTransform();
                }
                break;
            }
            kept.insert(body->body);
            continue;
        }

        if (body != nullptr)
        {
            state.removeBody(body->body);
        }
        const JPH::RefConst<JPH::Shape> shape = state.solidOf(*source, solid, placement.scale);
        if (shape == nullptr)
        {
            state.report(object, Problem::BadShape, "could not be made into a solid, so it does not collide");
            object.removeComponent<PhysicsBodyComponent>();
            continue;
        }
        JPH::BodyCreationSettings creation(shape, toJolt(placement.position), toJolt(placement.rotation),
                                           motionType(motion),
                                           motion == BodyMotion::Static ? kStillLayer : kMovingLayer);
        if (settings != nullptr)
        {
            creation.mFriction = settings->friction;
            creation.mRestitution = settings->bounciness;
            if (motion == BodyMotion::Moving)
            {
                creation.mOverrideMassProperties = JPH::EOverrideMassProperties::CalculateInertia;
                creation.mMassPropertiesOverride.mMass = settings->mass;
            }
        }
        creation.mIsSensor = trigger;
        const JPH::Body* created = bodyInterface.CreateBody(creation);
        if (created == nullptr)
        {
            RM_LOG_ERROR("Physics", "The scene has more than {} colliding objects; '{}' does not collide", kMaxBodies,
                         object.name());
            object.removeComponent<PhysicsBodyComponent>();
            continue;
        }
        const JPH::BodyID id = created->GetID();
        bodyInterface.AddBody(id, motion == BodyMotion::Static ? JPH::EActivation::DontActivate
                                                               : JPH::EActivation::Activate);
        state.bodies.emplace(id.GetIndexAndSequenceNumber(), object.guid());
        kept.insert(id.GetIndexAndSequenceNumber());
        ++added;

        PhysicsBodyComponent& made = registry.emplace_or_replace<PhysicsBodyComponent>(entity);
        made.body = id.GetIndexAndSequenceNumber();
        made.key = key;
        made.motion = motion;
        made.placed = world;
        made.written = object.getTransform();
        made.scale = placement.scale;
        made.previousPosition = made.currentPosition = placement.position;
        made.previousRotation = made.currentRotation = placement.rotation;
    }

    // Bodies of objects that were destroyed, or of a scene that was cleared or loaded.
    std::vector<uint32_t> orphans;
    for (const auto& [body, owner] : state.bodies)
    {
        if (!kept.contains(body))
        {
            orphans.push_back(body);
        }
    }
    for (const uint32_t body : orphans)
    {
        state.removeBody(body);
    }
    if (added >= kBodiesBeforeOptimizing)
    {
        state.system.OptimizeBroadPhase();
    }
    // Solids no body uses any more are only held here.
    std::erase_if(state.solids, [](const auto& entry) { return entry.second->GetRefCount() == 1; });

    std::erase_if(state.contacts, [&state](const auto& entry)
                  { return state.gone.contains(entry.second.first) || state.gone.contains(entry.second.second); });
    state.gone.clear();

    std::vector<PhysicsEvent> characterEvents;
    state.characters.step(scene, state.temp, seconds, characterEvents);

    state.system.Update(seconds, 1, &state.temp, &state.jobs);
    state.events.clear();
    state.collectEvents();
    state.events.insert(state.events.end(), characterEvents.begin(), characterEvents.end());
    for (const PhysicsEvent& event : state.events)
    {
        if (event.type == PhysicsEventType::TriggerEnter || event.type == PhysicsEventType::TriggerExit)
        {
            RM_LOG_INFO("Physics", "'{}' {} trigger '{}'", scene.findByGuid(event.second).name(),
                        event.type == PhysicsEventType::TriggerEnter ? "entered" : "left",
                        scene.findByGuid(event.first).name());
        }
    }

    for (auto [entity, body] : registry.view<PhysicsBodyComponent>().each())
    {
        if (body.motion != BodyMotion::Moving)
        {
            continue;
        }
        JPH::RVec3 position;
        JPH::Quat rotation;
        bodyInterface.GetPositionAndRotation(JPH::BodyID(body.body), position, rotation);
        body.previousPosition = body.currentPosition;
        body.previousRotation = body.currentRotation;
        body.currentPosition = fromJolt(position);
        body.currentRotation = fromJolt(rotation);
        GameObject object(&scene, entity);
        State::write(object, body, body.currentPosition, body.currentRotation);
    }
    scene.updateWorldTransforms();
}

void PhysicsWorld::interpolate(Scene& scene, float alpha)
{
    entt::registry& registry = scene.registry();
    if (registry.view<PhysicsBodyComponent>().empty() && registry.view<CharacterControllerComponent>().empty())
    {
        return;
    }
    for (auto [entity, body] : registry.view<PhysicsBodyComponent>().each())
    {
        if (body.motion != BodyMotion::Moving)
        {
            continue;
        }
        GameObject object(&scene, entity);
        State::write(object, body, glm::mix(body.previousPosition, body.currentPosition, alpha),
                     glm::slerp(body.previousRotation, body.currentRotation, alpha));
    }
    m_state->characters.interpolate(scene, alpha);
    scene.updateWorldTransforms();
}

std::span<const PhysicsEvent> PhysicsWorld::events() const
{
    return m_state->events;
}

std::optional<RayHit> PhysicsWorld::raycast(const glm::vec3& origin, const glm::vec3& direction, float maxDistance,
                                            const Guid& ignore) const
{
    if (!(maxDistance > 0.0f) || glm::length(direction) < 1e-6f)
    {
        return std::nullopt;
    }
    State& state = *m_state;
    const glm::vec3 unit = glm::normalize(direction);
    JPH::RayCastResult result;
    if (!state.system.GetNarrowPhaseQuery().CastRay(JPH::RRayCast(toJolt(origin), toJolt(unit * maxDistance)), result,
                                                    JPH::BroadPhaseLayerFilter(), JPH::ObjectLayerFilter(),
                                                    RayFilter(state.bodies, ignore)))
    {
        return std::nullopt;
    }
    RayHit hit;
    hit.distance = result.mFraction * maxDistance;
    hit.point = origin + unit * hit.distance;
    if (const auto owner = state.bodies.find(result.mBodyID.GetIndexAndSequenceNumber()); owner != state.bodies.end())
    {
        hit.object = owner->second;
    }
    const JPH::BodyLockRead lock(state.system.GetBodyLockInterface(), result.mBodyID);
    if (lock.Succeeded())
    {
        hit.normal = fromJolt(lock.GetBody().GetWorldSpaceSurfaceNormal(result.mSubShapeID2, toJolt(hit.point)));
    }
    return hit;
}

std::optional<RayHit> PhysicsWorld::sphereCast(const glm::vec3& origin, const glm::vec3& direction, float radius,
                                               float maxDistance, const Guid& ignore) const
{
    if (!(maxDistance > 0.0f) || !(radius > 0.0f) || glm::length(direction) < 1e-6f)
    {
        return std::nullopt;
    }
    State& state = *m_state;
    const glm::vec3 unit = glm::normalize(direction);
    const JPH::RefConst<JPH::Shape> sphere = new JPH::SphereShape(radius);
    const JPH::RShapeCast cast = JPH::RShapeCast::sFromWorldTransform(
        sphere, JPH::Vec3::sReplicate(1.0f), JPH::RMat44::sTranslation(toJolt(origin)), toJolt(unit * maxDistance));
    JPH::ClosestHitCollisionCollector<JPH::CastShapeCollector> collector;
    state.system.GetNarrowPhaseQuery().CastShape(cast, JPH::ShapeCastSettings(), JPH::RVec3::sZero(), collector,
                                                 JPH::BroadPhaseLayerFilter(), JPH::ObjectLayerFilter(),
                                                 RayFilter(state.bodies, ignore));
    if (!collector.HadHit())
    {
        return std::nullopt;
    }
    const JPH::ShapeCastResult& found = collector.mHit;
    RayHit hit;
    hit.distance = found.mFraction * maxDistance;
    hit.point = fromJolt(found.mContactPointOn2);
    hit.normal = -glm::normalize(fromJolt(found.mPenetrationAxis));
    if (const auto owner = state.bodies.find(found.mBodyID2.GetIndexAndSequenceNumber()); owner != state.bodies.end())
    {
        hit.object = owner->second;
    }
    return hit;
}

void PhysicsWorld::setCharacterInput(const Guid& object, const glm::vec3& wishVelocity, float jumpSpeed)
{
    m_state->characters.setInput(object, wishVelocity, jumpSpeed);
}

std::optional<CharacterState> PhysicsWorld::characterState(const Guid& object) const
{
    return m_state->characters.state(object);
}

std::size_t PhysicsWorld::bodyCount() const
{
    return m_state->bodies.size();
}

} // namespace rm
