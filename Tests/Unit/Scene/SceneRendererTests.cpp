// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Tests/Unit/Scene/SceneRendererTests.cpp
//  Description: Tests of the resource registry and of building a frame from a scene: draws, inactive objects,
//               missing resources and their stand-ins, lights, the primary camera, the environment, folders and several
//               scenes.
// =====================================================================================================================

#include "Engine/Assets/BuiltinResources.h"
#include "Engine/Assets/ResourceRegistry.h"
#include "Engine/Renderer/Primitives.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/RenderComponents.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/SceneRenderer.h"
#include "Tests/TestUtilities.h"

#include <catch2/catch_test_macros.hpp>
#include <glm/geometric.hpp>
#include <glm/gtc/quaternion.hpp>

namespace
{

const rm::Guid kMesh(10, 1);
const rm::Guid kMaterial(10, 2);
constexpr rm::MeshHandle kMeshHandle{.index = 3};
constexpr rm::MaterialHandle kMaterialHandle{.index = 5};

rm::ResourceRegistry makeResources()
{
    rm::ResourceRegistry resources;
    REQUIRE(resources.addMesh(kMesh, kMeshHandle, rm::primitives::cube()).has_value());
    REQUIRE(resources.addMaterial(kMaterial, kMaterialHandle).has_value());
    return resources;
}

rm::GameObject addMeshObject(rm::Scene& scene, const glm::vec3& position)
{
    rm::GameObject object = scene.createGameObject("Mesh");
    object.getTransform().position = position;
    object.addComponent<rm::MeshRendererComponent>(rm::MeshRendererComponent{.mesh = kMesh, .material = kMaterial});
    return object;
}

bool near(const glm::vec3& a, const glm::vec3& b)
{
    return glm::length(a - b) < 1e-5f;
}

} // namespace

TEST_CASE("The resource registry finds registered handles and rejects bad registrations", "[scene][assets]")
{
    rm::ResourceRegistry resources = makeResources();
    CHECK(resources.findMesh(kMesh) == kMeshHandle);
    CHECK(resources.findMaterial(kMaterial) == kMaterialHandle);
    CHECK_FALSE(resources.findMesh(kMaterial).isValid());
    CHECK_FALSE(resources.findMaterial(rm::Guid(99, 99)).isValid());

    CHECK_FALSE(resources.addMesh(kMesh, rm::MeshHandle{.index = 4}, {}).has_value());
    CHECK_FALSE(resources.addMesh(rm::Guid(), kMeshHandle, {}).has_value());
    CHECK_FALSE(resources.addMesh(rm::Guid(10, 4), rm::MeshHandle{}, {}).has_value());
    CHECK_FALSE(resources.addMaterial(rm::Guid(10, 3), rm::MaterialHandle{}).has_value());
    CHECK(resources.findMesh(kMesh) == kMeshHandle);
}

TEST_CASE("The resource registry keeps each mesh's triangles and bounds", "[scene][assets]")
{
    const rm::ResourceRegistry resources = makeResources();
    const rm::MeshGeometry* geometry = resources.findMeshGeometry(kMesh);
    REQUIRE(geometry != nullptr);
    const rm::MeshData cube = rm::primitives::cube();
    CHECK(geometry->positions.size() == cube.vertices.size());
    CHECK(geometry->indices == cube.indices);
    CHECK(near(geometry->boundsMin, glm::vec3(-0.5f)));
    CHECK(near(geometry->boundsMax, glm::vec3(0.5f)));
    CHECK(resources.findMeshGeometry(kMaterial) == nullptr);
}

TEST_CASE("A scene frame draws active objects at their world transform", "[scene]")
{
    const rm::ResourceRegistry resources = makeResources();
    rm::Scene scene;
    rm::GameObject parent = addMeshObject(scene, {1.0f, 0.0f, 0.0f});
    rm::GameObject child = addMeshObject(scene, {0.0f, 2.0f, 0.0f});
    REQUIRE(child.setParent(parent, false));
    rm::GameObject hidden = addMeshObject(scene, {5.0f, 0.0f, 0.0f});
    rm::GameObject hiddenChild = addMeshObject(scene, {0.0f, 0.0f, 0.0f});
    REQUIRE(hiddenChild.setParent(hidden));
    hidden.setActive(false);

    rm::SceneRenderer sceneRenderer;
    rm::FrameView frame;
    sceneRenderer.buildFrame(scene, resources, frame);
    REQUIRE(frame.draws.size() == 2);
    CHECK(frame.draws[0].mesh == kMeshHandle);
    CHECK(frame.draws[0].material == kMaterialHandle);
    CHECK(near(glm::vec3(frame.draws[0].transform[3]), {1.0f, 0.0f, 0.0f}));
    CHECK(near(glm::vec3(frame.draws[1].transform[3]), {1.0f, 2.0f, 0.0f}));
}

TEST_CASE("Objects with unregistered resources are skipped with one warning", "[scene]")
{
    const rm::test::LogCapture capture;
    const rm::ResourceRegistry resources = makeResources();
    rm::Scene scene;
    rm::GameObject object = scene.createGameObject("Broken");
    object.addComponent<rm::MeshRendererComponent>(
        rm::MeshRendererComponent{.mesh = rm::Guid(77, 77), .material = kMaterial});

    rm::SceneRenderer sceneRenderer;
    rm::FrameView frame;
    sceneRenderer.buildFrame(scene, resources, frame);
    sceneRenderer.buildFrame(scene, resources, frame);
    CHECK(frame.draws.empty());
    CHECK(capture.countAtLeast(rm::LogLevel::Warn) == 1);
}

TEST_CASE("Missing meshes and materials draw the error stand-ins with one warning per object", "[scene][assets]")
{
    const rm::test::LogCapture capture;
    rm::ResourceRegistry resources = makeResources();
    constexpr rm::MeshHandle kErrorMesh{.index = 7};
    constexpr rm::MaterialHandle kErrorMaterial{.index = 8};
    constexpr rm::MaterialHandle kDefaultMaterial{.index = 9};
    REQUIRE(resources.addMesh(rm::builtin::kErrorMesh, kErrorMesh, rm::primitives::cube()).has_value());
    REQUIRE(resources.addMaterial(rm::builtin::kErrorMaterial, kErrorMaterial).has_value());
    REQUIRE(resources.addMaterial(rm::builtin::kDefaultMaterial, kDefaultMaterial).has_value());

    const rm::Guid missing(77, 77);
    const auto drawn = [&](const rm::Guid& mesh, const rm::Guid& material)
    { return rm::drawnResources(rm::MeshRendererComponent{.mesh = mesh, .material = material}, resources); };
    const auto missingMesh = drawn(missing, kMaterial);
    REQUIRE(missingMesh.has_value());
    CHECK(missingMesh->meshId == rm::builtin::kErrorMesh);
    CHECK(missingMesh->mesh == kErrorMesh);
    CHECK(missingMesh->material == kErrorMaterial);
    CHECK(missingMesh->substituted);
    const auto missingMaterial = drawn(kMesh, missing);
    REQUIRE(missingMaterial.has_value());
    CHECK(missingMaterial->mesh == kMeshHandle);
    CHECK(missingMaterial->material == kErrorMaterial);
    CHECK(missingMaterial->substituted);
    const auto noMaterial = drawn(kMesh, rm::Guid());
    REQUIRE(noMaterial.has_value());
    CHECK(noMaterial->material == kDefaultMaterial);
    CHECK_FALSE(noMaterial->substituted);
    CHECK_FALSE(drawn(rm::Guid(), kMaterial).has_value());

    rm::Scene scene;
    scene.createGameObject("No Mesh").addComponent<rm::MeshRendererComponent>(
        rm::MeshRendererComponent{.material = kMaterial});
    scene.createGameObject("Missing Mesh")
        .addComponent<rm::MeshRendererComponent>(rm::MeshRendererComponent{.mesh = missing, .material = kMaterial});
    scene.createGameObject("Missing Material")
        .addComponent<rm::MeshRendererComponent>(rm::MeshRendererComponent{.mesh = kMesh, .material = missing});
    rm::SceneRenderer sceneRenderer;
    rm::FrameView frame;
    sceneRenderer.buildFrame(scene, resources, frame);
    sceneRenderer.buildFrame(scene, resources, frame);
    REQUIRE(frame.draws.size() == 2);
    CHECK(frame.draws[0].mesh == kErrorMesh);
    CHECK(frame.draws[1].material == kErrorMaterial);
    CHECK(capture.countAtLeast(rm::LogLevel::Warn) == 2);
}

TEST_CASE("Lights take their position and direction from the object", "[scene]")
{
    rm::Scene scene;
    rm::GameObject spot = scene.createGameObject("Spot");
    spot.getTransform().position = {1.0f, 4.0f, -2.0f};
    spot.getTransform().rotation = glm::angleAxis(glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
    spot.addComponent<rm::LightComponent>(
        rm::LightComponent{.type = rm::LightType::Spot, .intensity = 3.0f, .castsShadows = true});

    rm::SceneRenderer sceneRenderer;
    rm::FrameView frame;
    sceneRenderer.buildFrame(scene, rm::ResourceRegistry{}, frame);
    REQUIRE(frame.lights.size() == 1);
    CHECK(frame.lights[0].type == rm::LightType::Spot);
    CHECK(near(frame.lights[0].position, {1.0f, 4.0f, -2.0f}));
    CHECK(near(frame.lights[0].direction, {0.0f, -1.0f, 0.0f}));
    CHECK(frame.lights[0].intensity == 3.0f);
    CHECK(frame.lights[0].castsShadows);
}

TEST_CASE("The frame uses the first active primary camera", "[scene]")
{
    rm::Scene scene;
    rm::SceneRenderer sceneRenderer;
    rm::FrameView frame;
    frame.camera.position = {9.0f, 9.0f, 9.0f};
    CHECK_FALSE(sceneRenderer.buildFrame(scene, rm::ResourceRegistry{}, frame));
    CHECK(frame.camera.position == glm::vec3(9.0f));

    rm::GameObject inactive = scene.createGameObject("Inactive");
    inactive.addComponent<rm::CameraComponent>();
    inactive.setActive(false);
    rm::GameObject secondary = scene.createGameObject("Secondary");
    secondary.addComponent<rm::CameraComponent>(rm::CameraComponent{.primary = false});
    rm::GameObject primary = scene.createGameObject("Primary");
    primary.getTransform().position = {0.0f, 1.0f, 3.0f};
    primary.getTransform().rotation = glm::angleAxis(glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    primary.getTransform().scale = glm::vec3(2.0f);
    primary.addComponent<rm::CameraComponent>(rm::CameraComponent{.verticalFov = 1.0f, .farPlane = 50.0f});
    scene.createGameObject("Later").addComponent<rm::CameraComponent>();

    CHECK(sceneRenderer.buildFrame(scene, rm::ResourceRegistry{}, frame));
    CHECK(near(frame.camera.position, {0.0f, 1.0f, 3.0f}));
    CHECK(near(frame.camera.forward(), {-1.0f, 0.0f, 0.0f}));
    CHECK(frame.camera.verticalFov == 1.0f);
    CHECK(frame.camera.farPlane == 50.0f);
}

TEST_CASE("The frame takes the sky and fog from the scene environment", "[scene]")
{
    rm::Scene scene;
    rm::SceneRenderer sceneRenderer;
    rm::FrameView frame;
    sceneRenderer.buildFrame(scene, rm::ResourceRegistry{}, frame);
    CHECK(frame.sky.has_value());
    CHECK_FALSE(frame.settings.fog.has_value());

    scene.environment().sky.reset();
    scene.environment().fog = rm::FogSettings{.start = 2.0f};
    sceneRenderer.buildFrame(scene, rm::ResourceRegistry{}, frame);
    CHECK_FALSE(frame.sky.has_value());
    REQUIRE(frame.settings.fog.has_value());
    CHECK(frame.settings.fog->start == 2.0f);
}

TEST_CASE("Objects in folders are drawn, and an inactive folder hides its contents", "[scene]")
{
    const rm::ResourceRegistry resources = makeResources();
    rm::Scene scene;
    rm::GameObject shown = scene.createFolder("Shown");
    REQUIRE(addMeshObject(scene, {1.0f, 0.0f, 0.0f}).setParent(shown));
    rm::GameObject hidden = scene.createFolder("Hidden");
    REQUIRE(addMeshObject(scene, {2.0f, 0.0f, 0.0f}).setParent(hidden));
    hidden.setActive(false);

    rm::SceneRenderer sceneRenderer;
    rm::FrameView frame;
    sceneRenderer.buildFrame(scene, resources, frame);
    REQUIRE(frame.draws.size() == 1);
    CHECK(near(glm::vec3(frame.draws[0].transform[3]), {1.0f, 0.0f, 0.0f}));
}

TEST_CASE("Several scenes are drawn together", "[scene]")
{
    const rm::test::LogCapture capture;
    const rm::ResourceRegistry resources = makeResources();
    rm::Scene level;
    level.environment().fog = rm::FogSettings{.start = 3.0f};
    addMeshObject(level, {1.0f, 0.0f, 0.0f});
    rm::GameObject levelCamera = level.createGameObject("Level Camera");
    levelCamera.addComponent<rm::CameraComponent>(rm::CameraComponent{.primary = false});

    rm::Scene overlay;
    overlay.environment().sky.reset();
    addMeshObject(overlay, {2.0f, 0.0f, 0.0f});
    rm::GameObject overlayCamera = overlay.createGameObject("Overlay Camera");
    overlayCamera.getTransform().position = {0.0f, 5.0f, 0.0f};
    overlayCamera.addComponent<rm::CameraComponent>();
    overlay.createGameObject("Light").addComponent<rm::LightComponent>();

    // The same GUID in two scenes is allowed: scenes never refer to each other.
    rm::Scene broken;
    REQUIRE(broken.createGameObjectWithId(level.rootObjects()[0], "Broken").has_value());
    broken.findByGuid(level.rootObjects()[0])
        .addComponent<rm::MeshRendererComponent>(rm::MeshRendererComponent{.mesh = rm::Guid(77, 77)});

    rm::SceneRenderer sceneRenderer;
    rm::FrameView frame;
    rm::Scene* const scenes[] = {&level, &overlay, &broken};
    CHECK(sceneRenderer.buildFrame(scenes, resources, frame));
    REQUIRE(frame.draws.size() == 2);
    CHECK(near(glm::vec3(frame.draws[0].transform[3]), {1.0f, 0.0f, 0.0f}));
    CHECK(near(glm::vec3(frame.draws[1].transform[3]), {2.0f, 0.0f, 0.0f}));
    CHECK(frame.lights.size() == 1);
    CHECK(near(frame.camera.position, {0.0f, 5.0f, 0.0f}));
    CHECK(frame.sky.has_value());
    REQUIRE(frame.settings.fog.has_value());
    CHECK(frame.settings.fog->start == 3.0f);
    CHECK(capture.countAtLeast(rm::LogLevel::Warn) == 1);

    sceneRenderer.buildFrame(level, resources, frame);
    CHECK(frame.draws.size() == 1);
}
