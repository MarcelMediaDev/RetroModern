// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Tests/Unit/Scene/WorldComponentTests.cpp
//  Description: Tests of the world-building components: their metadata and limits, content keys, conversion of
//               geometry to renderer meshes, saving shapes (generated meshes are never saved) and drawing generated
//               parts.
// =====================================================================================================================

#include "Engine/Assets/BuiltinResources.h"
#include "Engine/Assets/ResourceRegistry.h"
#include "Engine/Geometry/ContentKey.h"
#include "Engine/Geometry/Path.h"
#include "Engine/Geometry/Shapes.h"
#include "Engine/Geometry/Triangulate.h"
#include "Engine/Renderer/Primitives.h"
#include "Engine/Scene/ComponentRegistry.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/GeometryConversion.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/SceneRenderer.h"
#include "Engine/Scene/WorldComponents.h"
#include "Engine/Serialization/SceneSerializer.h"
#include "Tests/TestUtilities.h"

#include <catch2/catch_test_macros.hpp>

#include <set>
#include <string>

namespace
{

rm::ComponentRegistry makeRegistry()
{
    rm::ComponentRegistry registry;
    rm::registerSceneTypes(registry);
    return registry;
}

// A value of the property's type that differs from `value` by more than the limits of the property forbid.
rm::PropertyValue changed(const rm::PropertyInfo& property, const rm::PropertyValue& value)
{
    switch (property.type)
    {
    case rm::PropertyType::Enum:
        for (const rm::EnumOption& option : property.enumOptions)
        {
            if (option.value != std::get<int32_t>(value))
            {
                return rm::PropertyValue(option.value);
            }
        }
        break;
    case rm::PropertyType::Float:
        return rm::PropertyValue(std::get<float>(value) + 0.5f);
    case rm::PropertyType::Vec3:
        return rm::PropertyValue(std::get<glm::vec3>(value) + glm::vec3(0.5f));
    case rm::PropertyType::Bool:
        return rm::PropertyValue(!std::get<bool>(value));
    case rm::PropertyType::Int:
        return rm::PropertyValue(std::get<int32_t>(value) + 1);
    case rm::PropertyType::Color:
    case rm::PropertyType::Quat:
    case rm::PropertyType::String:
    case rm::PropertyType::Guid:
    case rm::PropertyType::Table:
        break;
    }
    FAIL_CHECK("The test cannot change a property of this type: " << property.name);
    return value;
}

} // namespace

TEST_CASE("Shape components are registered with the shape table's kinds and size limits", "[scene][world]")
{
    const rm::ComponentRegistry registry = makeRegistry();
    const rm::ComponentInfo* shape = registry.findComponent<rm::ShapeComponent>();
    REQUIRE(shape != nullptr);
    CHECK(shape->type.name == "Shape");
    CHECK(registry.findComponent<rm::SurfaceMaterialsComponent>() != nullptr);
    CHECK(registry.findComponent<rm::GeneratedMeshComponent>() == nullptr);

    const rm::PropertyInfo* kind = shape->type.findProperty("kind");
    REQUIRE(kind != nullptr);
    REQUIRE(kind->enumOptions.size() == rm::geometry::shapeKinds().size());
    for (const rm::geometry::ShapeInfo& info : rm::geometry::shapeKinds())
    {
        const rm::EnumOption* option = kind->findEnumOption(std::string_view(info.name));
        REQUIRE(option != nullptr);
        CHECK(option->value == static_cast<int32_t>(info.kind));
    }

    rm::ShapeComponent valid;
    CHECK(shape->type.check(&valid).has_value());
    rm::ShapeComponent tooSmall;
    tooSmall.size = {1.0f, 0.001f, 1.0f};
    CHECK_FALSE(shape->type.check(&tooSmall).has_value());
    rm::ShapeComponent tooLarge;
    tooLarge.size = {1.0f, 1.0f, 500.0f};
    CHECK_FALSE(shape->type.check(&tooLarge).has_value());

    rm::SurfaceMaterialsComponent materials;
    materials.metresPerTextureRepeat = 0.0f;
    CHECK_FALSE(registry.findComponent<rm::SurfaceMaterialsComponent>()->type.check(&materials).has_value());
}

TEST_CASE("The defaults of every shape kind and path profile are valid components", "[scene][world]")
{
    // Objects are created and loaded through these checks, so a default outside them cannot be created or opened.
    const rm::ComponentRegistry registry = makeRegistry();
    const rm::ComponentInfo* shape = registry.findComponent<rm::ShapeComponent>();
    const rm::ComponentInfo* path = registry.findComponent<rm::PathComponent>();
    REQUIRE(shape != nullptr);
    REQUIRE(path != nullptr);
    for (const rm::geometry::ShapeInfo& info : rm::geometry::shapeKinds())
    {
        const rm::ShapeComponent defaults = info.defaults;
        const rm::Result<void> checked = shape->type.check(&defaults);
        INFO(info.name << ": " << (checked ? std::string() : checked.error().message));
        CHECK(checked.has_value());
    }
    for (const rm::geometry::PathProfileInfo& info : rm::geometry::pathProfiles())
    {
        const rm::PathComponent defaults = info.defaults;
        const rm::Result<void> checked = path->type.check(&defaults);
        INFO(info.name << ": " << (checked ? std::string() : checked.error().message));
        CHECK(checked.has_value());
    }
}

TEST_CASE("Every shape property is part of the content key", "[scene][world]")
{
    const rm::ComponentRegistry registry = makeRegistry();
    const rm::ComponentInfo& shapeInfo = *registry.findComponent<rm::ShapeComponent>();
    const rm::ShapeComponent base;
    const rm::Guid baseKey = rm::geometry::contentKey(base, 1.0f);
    CHECK(baseKey.isValid());
    CHECK(baseKey == rm::geometry::contentKey(rm::ShapeComponent{}, 1.0f));

    std::set<rm::Guid> keys{baseKey};
    for (const rm::PropertyInfo& property : shapeInfo.type.properties)
    {
        rm::ShapeComponent edited = base;
        property.set(&edited, changed(property, property.get(&base)));
        CHECK_FALSE(edited == base);
        const rm::Guid key = rm::geometry::contentKey(edited, 1.0f);
        INFO("Property " << property.name);
        CHECK(keys.insert(key).second);
    }
    // The texture size changes the generated texture coordinates.
    CHECK(keys.insert(rm::geometry::contentKey(base, 2.0f)).second);
    // The surface materials do not change the mesh, so they are not part of the key.
    CHECK(rm::geometry::contentKey(base, 1.0f) == baseKey);
}

TEST_CASE("Content keys ignore the sign of zero and are told apart per part", "[scene][world]")
{
    rm::geometry::ContentHasher positive;
    positive.add(0.0f);
    rm::geometry::ContentHasher negative;
    negative.add(-0.0f);
    CHECK(positive.finish() == negative.finish());

    const rm::Guid key = rm::geometry::contentKey(rm::ShapeComponent{}, 1.0f);
    const rm::Guid first = rm::geometry::derivedKey(key, 0);
    const rm::Guid second = rm::geometry::derivedKey(key, 1);
    CHECK(first.isValid());
    CHECK(first != second);
    CHECK(first != key);
    CHECK(rm::geometry::derivedKey(key, 0) == first);
    CHECK(rm::geometry::derivedKey(rm::geometry::contentKey(rm::ShapeComponent{}, 2.0f), 0) != first);
}

TEST_CASE("Geometry converts to renderer meshes without changing the triangles", "[scene][world]")
{
    const rm::ShapeComponent shape{.kind = rm::geometry::ShapeKind::Ramp, .size = {2.0f, 1.0f, 3.0f}};
    const std::vector<rm::geometry::SurfaceMesh> surfaces =
        rm::geometry::triangulate(rm::geometry::generateShape(shape));
    REQUIRE_FALSE(surfaces.empty());
    for (const rm::geometry::SurfaceMesh& surface : surfaces)
    {
        const rm::MeshData data = rm::toMeshData(surface.mesh);
        REQUIRE(data.vertices.size() == surface.mesh.positions.size());
        CHECK(data.indices == surface.mesh.indices);
        for (std::size_t i = 0; i < data.vertices.size(); ++i)
        {
            CHECK(data.vertices[i].position == surface.mesh.positions[i]);
            CHECK(data.vertices[i].normal == surface.mesh.normals[i]);
            CHECK(data.vertices[i].uv == surface.mesh.uvs[i]);
            CHECK(data.vertices[i].color == glm::vec4(1.0f));
        }
    }
}

TEST_CASE("Shapes are saved with their size and materials but never their generated meshes", "[scene][world]")
{
    const rm::ComponentRegistry registry = makeRegistry();
    rm::Scene original;
    rm::GameObject object = original.createGameObject("Ramp");
    object.addComponent<rm::ShapeComponent>(
        rm::ShapeComponent{.kind = rm::geometry::ShapeKind::Ramp, .size = {2.0f, 0.5f, 6.0f}});
    object.addComponent<rm::SurfaceMaterialsComponent>(rm::SurfaceMaterialsComponent{
        .top = rm::builtin::kDefaultMaterial, .trim = rm::Guid(5, 6), .metresPerTextureRepeat = 2.0f});
    const std::string withoutGenerated = rm::serializeScene(original, registry);
    object.addComponent<rm::GeneratedMeshComponent>(
        rm::GeneratedMeshComponent{.key = rm::Guid(1, 2), .parts = {{rm::Guid(3, 4), rm::Guid(5, 6)}}});
    const std::string text = rm::serializeScene(original, registry);
    CHECK(text == withoutGenerated);
    CHECK(text.find("Generated") == std::string::npos);

    rm::Scene loaded;
    REQUIRE(rm::deserializeScene(text, "memory", registry, loaded).has_value());
    CHECK(rm::serializeScene(loaded, registry) == text);
    const rm::GameObject copy = loaded.findByGuid(object.guid());
    REQUIRE(copy.isValid());
    CHECK(copy.getComponent<rm::ShapeComponent>() == object.getComponent<rm::ShapeComponent>());
    const auto& materials = copy.getComponent<rm::SurfaceMaterialsComponent>();
    CHECK(materials.top == rm::builtin::kDefaultMaterial);
    CHECK(materials.sides == rm::Guid());
    CHECK(materials.trim == rm::Guid(5, 6));
    CHECK(materials.metresPerTextureRepeat == 2.0f);
    CHECK_FALSE(copy.hasComponent<rm::GeneratedMeshComponent>());
}

TEST_CASE("Generated parts are drawn with their slot materials", "[scene][world]")
{
    const rm::test::LogCapture capture;
    const rm::Guid mesh(30, 1);
    const rm::Guid otherMesh(30, 2);
    const rm::Guid grass(30, 3);
    rm::ResourceRegistry resources;
    REQUIRE(resources.addMesh(mesh, rm::MeshHandle{.index = 1}, rm::primitives::cube()).has_value());
    REQUIRE(resources.addMesh(otherMesh, rm::MeshHandle{.index = 2}, rm::primitives::cube()).has_value());
    REQUIRE(resources.addMaterial(grass, rm::MaterialHandle{.index = 3}).has_value());
    REQUIRE(resources.addMaterial(rm::builtin::kDefaultMaterial, rm::MaterialHandle{.index = 4}).has_value());

    rm::Scene scene;
    rm::GameObject shape = scene.createGameObject("Shape");
    shape.getTransform().position = {0.0f, 2.0f, 0.0f};
    shape.addComponent<rm::GeneratedMeshComponent>(
        rm::GeneratedMeshComponent{.parts = {{mesh, grass}, {otherMesh, rm::Guid()}}});
    rm::GameObject hidden = scene.createGameObject("Hidden");
    hidden.addComponent<rm::GeneratedMeshComponent>(rm::GeneratedMeshComponent{.parts = {{mesh, grass}}});
    hidden.setActive(false);

    rm::SceneRenderer sceneRenderer;
    rm::FrameView frame;
    sceneRenderer.buildFrame(scene, resources, frame);
    REQUIRE(frame.draws.size() == 2);
    CHECK(frame.draws[0].mesh == rm::MeshHandle{.index = 1});
    CHECK(frame.draws[0].material == rm::MaterialHandle{.index = 3});
    CHECK(frame.draws[1].mesh == rm::MeshHandle{.index = 2});
    CHECK(frame.draws[1].material == rm::MaterialHandle{.index = 4}); // nil: the default material
    CHECK(frame.draws[0].transform[3].y == 2.0f);
    CHECK(capture.countAtLeast(rm::LogLevel::Warn) == 0);
}
