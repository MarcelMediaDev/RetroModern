// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Application/ShowcaseScene.cpp
//  Description: Builds and animates the sample scene.
// =====================================================================================================================

#include "Engine/Application/ShowcaseScene.h"

#include "Engine/Assets/BuiltinResources.h"
#include "Engine/Assets/ResourceRegistry.h"
#include "Engine/Core/Assert.h"
#include "Engine/Renderer/Primitives.h"
#include "Engine/Renderer/Renderer.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/RenderComponents.h"
#include "Engine/Scene/Scene.h"

#include <glm/gtc/color_space.hpp>
#include <glm/gtc/quaternion.hpp>

#include <array>
#include <cmath>
#include <string_view>

namespace rm
{

namespace
{

constexpr Guid kFloorMesh{0x726d'7368'6f77'6300ULL, 1};
constexpr Guid kCheckerMaterial{0x726d'7368'6f77'6300ULL, 101};
constexpr Guid kBlueMaterial{0x726d'7368'6f77'6300ULL, 102};
constexpr Guid kGreenMaterial{0x726d'7368'6f77'6300ULL, 103};

constexpr Guid kFloorObject{0x726d'7368'6f77'6300ULL, 201};
constexpr Guid kCubeObject{0x726d'7368'6f77'6300ULL, 202};
constexpr Guid kSphereObject{0x726d'7368'6f77'6300ULL, 203};
constexpr Guid kCylinderObject{0x726d'7368'6f77'6300ULL, 204};
constexpr Guid kWarmLightObject{0x726d'7368'6f77'6300ULL, 205};
constexpr Guid kSpotLightObject{0x726d'7368'6f77'6300ULL, 206};
constexpr Guid kCameraObject{0x726d'7368'6f77'6300ULL, 207};

constexpr float kFloorSize = 40.0f; // metres
constexpr float kOrbitRadius = 7.0f;
constexpr float kOrbitHeight = 3.5f;
constexpr float kOrbitSpeed = 0.25f; // radians per second
constexpr float kSpinSpeed = 0.8f;   // radians per second
constexpr float kSpotOrbitRadius = 3.0f;
constexpr float kSpotHeight = 4.0f;
constexpr float kSpotOrbitSpeed = 0.6f; // radians per second
constexpr glm::vec3 kUp{0.0f, 1.0f, 0.0f};
constexpr glm::vec3 kCubePosition{-2.2f, 0.5f, 0.0f};
constexpr glm::vec3 kCylinderPosition{2.2f, 0.75f, 0.0f};
constexpr float kSphereHeight = 0.75f;

// Material colours are linear; these are picked as display (sRGB) colours.
glm::vec4 fromSrgb(float red, float green, float blue)
{
    return glm::convertSRGBToLinear(glm::vec4(red, green, blue, 1.0f));
}

// A light/dark checker with kCheckerCells texels per side, so texture filtering is visible on the cube.
constexpr uint32_t kCheckerCells = 8;

TextureData checkerTexture()
{
    constexpr uint8_t kLight = 255;
    constexpr uint8_t kDark = 150;
    TextureData texture{.width = kCheckerCells, .height = kCheckerCells, .pixels = {}};
    texture.pixels.reserve(std::size_t{kCheckerCells} * kCheckerCells * 4);
    for (uint32_t y = 0; y < kCheckerCells; ++y)
    {
        for (uint32_t x = 0; x < kCheckerCells; ++x)
        {
            const uint8_t value = (x + y) % 2 == 0 ? kLight : kDark;
            texture.pixels.insert(texture.pixels.end(), {value, value, value, 255});
        }
    }
    return texture;
}

GameObject createShowcaseObject(Scene& scene, const Guid& id, std::string_view name)
{
    Result<GameObject> object = scene.createGameObjectWithId(id, name);
    RM_ASSERT(object.has_value(), "The showcase was created twice in one scene");
    return object ? *object : scene.createGameObject(name);
}

GameObject createMeshObject(Scene& scene, const Guid& id, std::string_view name, const Guid& mesh, const Guid& material,
                            const glm::vec3& position, const glm::vec3& scale)
{
    GameObject object = createShowcaseObject(scene, id, name);
    object.getTransform().position = position;
    object.getTransform().scale = scale;
    object.addComponent<MeshRendererComponent>(MeshRendererComponent{.mesh = mesh, .material = material});
    return object;
}

} // namespace

Result<void> ShowcaseScene::registerResources(Renderer& renderer, ResourceRegistry& resources)
{
    // One vertex per metre, so per-vertex lighting can show the light pools.
    const MeshData floorData = primitives::plane(kFloorSize, static_cast<uint32_t>(kFloorSize));
    const Result<MeshHandle> floor = renderer.createMesh(floorData);
    if (!floor)
    {
        return std::unexpected(floor.error());
    }
    if (Result<void> added = resources.addMesh(kFloorMesh, *floor, floorData); !added)
    {
        return added;
    }

    const Result<ShaderHandle> shader = renderer.loadShader("Lit/Standard");
    if (!shader)
    {
        return std::unexpected(shader.error());
    }
    const Result<TextureHandle> checker = renderer.createTexture(checkerTexture());
    if (!checker)
    {
        return std::unexpected(checker.error());
    }
    struct ShowcaseMaterial
    {
        Guid id;
        MaterialDesc desc;
    };
    const std::array materials{
        ShowcaseMaterial{
            kCheckerMaterial,
            MaterialDesc{.shader = *shader, .baseColor = fromSrgb(0.92f, 0.55f, 0.25f), .baseColorTexture = *checker}},
        ShowcaseMaterial{kBlueMaterial, MaterialDesc{.shader = *shader, .baseColor = fromSrgb(0.35f, 0.55f, 0.95f)}},
        ShowcaseMaterial{kGreenMaterial, MaterialDesc{.shader = *shader, .baseColor = fromSrgb(0.4f, 0.8f, 0.45f)}},
    };
    for (const ShowcaseMaterial& material : materials)
    {
        const Result<MaterialHandle> handle = renderer.createMaterial(material.desc);
        if (!handle)
        {
            return std::unexpected(handle.error());
        }
        if (Result<void> added = resources.addMaterial(material.id, *handle); !added)
        {
            return added;
        }
    }
    return {};
}

void ShowcaseScene::create(Scene& scene)
{
    createMeshObject(scene, kFloorObject, "Floor", kFloorMesh, builtin::kDefaultMaterial, glm::vec3(0.0f),
                     glm::vec3(1.0f));
    createMeshObject(scene, kCubeObject, "Cube", builtin::kCubeMesh, kCheckerMaterial, kCubePosition, glm::vec3(1.0f));
    // The built-in sphere has a 0.5 m radius and the cylinder is 1 m tall; scale them to 0.75 m and 1.5 m.
    createMeshObject(scene, kSphereObject, "Sphere", builtin::kSphereMesh, kBlueMaterial, {0.0f, kSphereHeight, 0.0f},
                     glm::vec3(1.5f));
    createMeshObject(scene, kCylinderObject, "Cylinder", builtin::kCylinderMesh, kGreenMaterial, kCylinderPosition,
                     {1.0f, 1.5f, 1.0f});

    GameObject warmLight = createShowcaseObject(scene, kWarmLightObject, "Warm Light");
    warmLight.getTransform().position = {0.0f, 1.2f, 1.6f};
    warmLight.addComponent<LightComponent>(LightComponent{
        .type = LightType::Point, .color = fromSrgb(1.0f, 0.6f, 0.3f), .intensity = 12.0f, .range = 8.0f});

    GameObject spotLight = createShowcaseObject(scene, kSpotLightObject, "Spot Light");
    // Turn -Z (the light's direction) to point straight down.
    spotLight.getTransform().rotation = glm::angleAxis(glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
    spotLight.addComponent<LightComponent>(LightComponent{.type = LightType::Spot,
                                                          .color = fromSrgb(0.6f, 0.8f, 1.0f),
                                                          .intensity = 60.0f,
                                                          .range = 10.0f,
                                                          .innerConeAngle = 0.3f,
                                                          .outerConeAngle = 0.45f,
                                                          .castsShadows = true});

    GameObject camera = createShowcaseObject(scene, kCameraObject, "Camera");
    camera.addComponent<CameraComponent>();

    m_time = 0.0;
    update(scene, 0.0f);
}

void ShowcaseScene::update(Scene& scene, float deltaSeconds)
{
    m_time += deltaSeconds;
    const auto time = static_cast<float>(m_time);

    if (GameObject cube = scene.findByGuid(kCubeObject); cube.isValid())
    {
        cube.getTransform().rotation = glm::angleAxis(time * kSpinSpeed, kUp);
    }
    if (GameObject sphere = scene.findByGuid(kSphereObject); sphere.isValid())
    {
        sphere.getTransform().position.y = kSphereHeight + 0.15f * std::sin(time * 2.0f);
    }
    if (GameObject cylinder = scene.findByGuid(kCylinderObject); cylinder.isValid())
    {
        cylinder.getTransform().rotation = glm::angleAxis(-time * kSpinSpeed, kUp);
    }
    if (GameObject spotLight = scene.findByGuid(kSpotLightObject); spotLight.isValid())
    {
        spotLight.getTransform().position = {kSpotOrbitRadius * std::sin(time * kSpotOrbitSpeed), kSpotHeight,
                                             kSpotOrbitRadius * std::cos(time * kSpotOrbitSpeed)};
    }
    if (GameObject camera = scene.findByGuid(kCameraObject); camera.isValid())
    {
        const float angle = time * kOrbitSpeed;
        Camera view;
        view.position = {kOrbitRadius * std::sin(angle), kOrbitHeight, kOrbitRadius * std::cos(angle)};
        view.lookAt({0.0f, 0.5f, 0.0f});
        camera.getTransform().position = view.position;
        camera.getTransform().rotation = view.rotation;
    }
}

} // namespace rm
