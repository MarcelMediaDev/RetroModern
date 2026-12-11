// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Tests/Unit/Scene/ComponentRegistryTests.cpp
//  Description: Tests of component metadata: lookups, type-erased component and property access, defaults, enums
//               and validation of the built-in scene types.
// =====================================================================================================================

#include "Engine/Scene/ComponentRegistry.h"
#include "Engine/Scene/RenderComponents.h"
#include "Engine/Scene/Scene.h"

#include <catch2/catch_test_macros.hpp>

#include <limits>
#include <string>
#include <vector>

namespace
{

rm::ComponentRegistry makeRegistry()
{
    rm::ComponentRegistry registry;
    rm::registerSceneTypes(registry);
    return registry;
}

} // namespace

TEST_CASE("Built-in components and settings are registered with complete metadata", "[scene][registry]")
{
    const rm::ComponentRegistry registry = makeRegistry();
    std::vector<std::string> names;
    for (const rm::ComponentInfo* component : registry.components())
    {
        names.push_back(component->type.name);
        CHECK_FALSE(component->type.displayName.empty());
        CHECK_FALSE(component->type.description.empty());
        CHECK_FALSE(component->type.category.empty());
        CHECK(component->type.docLink.starts_with("Documentation/"));
        CHECK_FALSE(component->type.properties.empty());
    }
    CHECK(names == std::vector<std::string>{"Metadata",
                                            "Transform",
                                            "MeshRenderer",
                                            "Camera",
                                            "Light",
                                            "Shape",
                                            "EditableMesh",
                                            "Path",
                                            "Terrain",
                                            "SurfaceMaterials",
                                            "RigidBody",
                                            "Collider",
                                            "CharacterController",
                                            "AudioSource",
                                            "PlayerController",
                                            "Script",
                                            "Interactable",
                                            "UiCanvas",
                                            "UiRect",
                                            "UiPanel",
                                            "UiImage",
                                            "UiText",
                                            "UiButton"});
    CHECK(registry.findComponent("Light") == registry.findComponent<rm::LightComponent>());
    CHECK(registry.findComponent("Missing") == nullptr);
    CHECK(registry.findComponent<rm::IdComponent>() == nullptr);
    REQUIRE(registry.findType<rm::SkySettings>() != nullptr);
    CHECK(registry.findType<rm::FogSettings>()->name == "Fog");
    CHECK(registry.findComponent<rm::MetadataComponent>()->sceneManaged);
    CHECK_FALSE(registry.findComponent<rm::TransformComponent>()->sceneManaged);
}

TEST_CASE("Components can be added, read and written through their metadata", "[scene][registry]")
{
    const rm::ComponentRegistry registry = makeRegistry();
    rm::Scene scene;
    rm::GameObject object = scene.createGameObject("Lamp");
    const rm::ComponentInfo& light = *registry.findComponent("Light");

    CHECK_FALSE(light.has(object));
    light.add(object);
    REQUIRE(light.has(object));

    const rm::PropertyInfo& intensity = *light.type.findProperty("intensity");
    CHECK(intensity.type == rm::PropertyType::Float);
    intensity.set(light.get(object), rm::PropertyValue(4.5f));
    CHECK(object.getComponent<rm::LightComponent>().intensity == 4.5f);
    CHECK(std::get<float>(intensity.get(light.getConst(object))) == 4.5f);

    const rm::PropertyInfo& color = *light.type.findProperty("color");
    CHECK(color.type == rm::PropertyType::Color);

    light.remove(object);
    CHECK_FALSE(light.has(object));

    const rm::ComponentInfo& metadata = *registry.findComponent("Metadata");
    metadata.remove(object);
    CHECK(metadata.has(object));
    metadata.type.findProperty("name")->set(metadata.get(object), rm::PropertyValue(std::string("Renamed")));
    CHECK(object.name() == "Renamed");
}

TEST_CASE("Enum properties map names to values", "[scene][registry]")
{
    const rm::ComponentRegistry registry = makeRegistry();
    const rm::PropertyInfo& type = *registry.findComponent("Light")->type.findProperty("type");
    REQUIRE(type.type == rm::PropertyType::Enum);
    REQUIRE(type.findEnumOption("Spot") != nullptr);
    CHECK(type.findEnumOption("Spot")->value == static_cast<int32_t>(rm::LightType::Spot));
    CHECK(type.findEnumOption(static_cast<int32_t>(rm::LightType::Point))->name == "Point");
    CHECK(type.findEnumOption("Laser") == nullptr);

    rm::LightComponent light;
    type.set(&light, rm::PropertyValue(static_cast<int32_t>(rm::LightType::Directional)));
    CHECK(light.type == rm::LightType::Directional);
}

TEST_CASE("Default values come from default-constructed structs", "[scene][registry]")
{
    const rm::ComponentRegistry registry = makeRegistry();
    const rm::TypeInfo& camera = registry.findComponent<rm::CameraComponent>()->type;
    CHECK(std::get<float>(camera.findProperty("farPlane")->defaultValue) == rm::CameraComponent{}.farPlane);
    CHECK(std::get<bool>(camera.findProperty("primary")->defaultValue));
    const rm::TypeInfo& transform = registry.findComponent<rm::TransformComponent>()->type;
    CHECK(std::get<glm::vec3>(transform.findProperty("scale")->defaultValue) == glm::vec3(1.0f));
}

TEST_CASE("Validation checks limits, finite numbers, enum values and rules", "[scene][registry]")
{
    const rm::ComponentRegistry registry = makeRegistry();
    const rm::TypeInfo& lightType = registry.findComponent<rm::LightComponent>()->type;

    rm::LightComponent light;
    CHECK(lightType.check(&light).has_value());

    light.range = 0.0f;
    CHECK_FALSE(lightType.check(&light).has_value());
    light = {};
    light.intensity = std::numeric_limits<float>::quiet_NaN();
    CHECK_FALSE(lightType.check(&light).has_value());
    light = {};
    light.type = static_cast<rm::LightType>(7);
    CHECK_FALSE(lightType.check(&light).has_value());
    light = {};
    light.innerConeAngle = 0.6f;
    light.outerConeAngle = 0.5f;
    const auto result = lightType.check(&light);
    REQUIRE_FALSE(result.has_value());
    CHECK(result.error().message.find("innerConeAngle") != std::string::npos);

    rm::CameraComponent camera{.nearPlane = 10.0f, .farPlane = 5.0f};
    CHECK_FALSE(registry.findComponent<rm::CameraComponent>()->type.check(&camera).has_value());

    rm::FogSettings fog{.start = 20.0f, .end = 10.0f};
    CHECK_FALSE(registry.findType<rm::FogSettings>()->check(&fog).has_value());

    rm::SkySettings sky;
    CHECK(registry.findType<rm::SkySettings>()->check(&sky).has_value());
    sky.sunDirection = glm::vec3(0.0f);
    CHECK_FALSE(registry.findType<rm::SkySettings>()->check(&sky).has_value());
}
