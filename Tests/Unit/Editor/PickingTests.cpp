// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Tests/Unit/Editor/PickingTests.cpp
//  Description: Unit tests for viewport picking: mapping viewport points into the image (with bars), camera rays,
//               ray-triangle tests, picking the nearest drawn object and object bounds.
// =====================================================================================================================

#include "Editor/Viewport/Picking.h"
#include "Engine/Assets/BuiltinResources.h"
#include "Engine/Assets/ResourceRegistry.h"
#include "Engine/Renderer/Primitives.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/RenderComponents.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/WorldComponents.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <glm/geometric.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/trigonometric.hpp>

using Catch::Approx;
namespace editor = rm::editor;

namespace
{

const rm::Guid kCube(20, 1);
const rm::Guid kMaterial(20, 2);
const rm::Guid kUnregisteredMaterial(20, 3);

rm::ResourceRegistry makeResources()
{
    rm::ResourceRegistry resources;
    REQUIRE(resources.addMesh(kCube, rm::MeshHandle{.index = 0}, rm::primitives::cube()).has_value());
    REQUIRE(resources.addMaterial(kMaterial, rm::MaterialHandle{.index = 0}).has_value());
    return resources;
}

rm::GameObject addCube(rm::Scene& scene, const glm::vec3& position, const rm::Guid& material = kMaterial)
{
    rm::GameObject object = scene.createGameObject("Cube");
    object.getTransform().position = position;
    object.addComponent<rm::MeshRendererComponent>(rm::MeshRendererComponent{.mesh = kCube, .material = material});
    return object;
}

// Looking down -Z from z = 10.
const editor::Ray kForwardRay{.origin = {0.0f, 0.0f, 10.0f}, .direction = {0.0f, 0.0f, -1.0f}};

} // namespace

TEST_CASE("Viewport points map into the image and miss on the black bars", "[editor][picking]")
{
    const rm::RenderSettings fullWindow;
    const auto centre = editor::viewportToImage(fullWindow, 800, 400, {400.0f, 200.0f});
    REQUIRE(centre.has_value());
    CHECK(centre->ndc.x == Approx(0.0f).margin(1e-6));
    CHECK(centre->ndc.y == Approx(0.0f).margin(1e-6));
    CHECK(centre->aspectRatio == Approx(2.0f));

    // The top-left corner of the viewport is the image's (-1, 1).
    const auto corner = editor::viewportToImage(fullWindow, 800, 400, {0.0f, 0.0f});
    REQUIRE(corner.has_value());
    CHECK(corner->ndc.x == Approx(-1.0f));
    CHECK(corner->ndc.y == Approx(1.0f));

    // A 1:1 image in an 800 x 400 viewport is 400 wide with 200-pixel bars on each side.
    const rm::RenderSettings square{.aspectRatio = 1.0f};
    CHECK_FALSE(editor::viewportToImage(square, 800, 400, {100.0f, 200.0f}).has_value());
    const auto inside = editor::viewportToImage(square, 800, 400, {500.0f, 200.0f});
    REQUIRE(inside.has_value());
    CHECK(inside->ndc.x == Approx(0.5f));
    CHECK(inside->aspectRatio == Approx(1.0f));

    CHECK_FALSE(editor::viewportToImage(fullWindow, 0, 400, {0.0f, 0.0f}).has_value());
    CHECK_FALSE(editor::viewportToImage(fullWindow, 800, 400, {900.0f, 10.0f}).has_value());
}

TEST_CASE("The image rectangle leaves out the black bars", "[editor][picking]")
{
    const auto full = editor::viewportImageRect(rm::RenderSettings{}, 800, 400);
    REQUIRE(full.has_value());
    CHECK(full->topLeft == glm::vec2(0.0f));
    CHECK(full->size == glm::vec2(800.0f, 400.0f));

    // Bars above and below a 2:1 image in a 400 x 400 viewport.
    const auto wide = editor::viewportImageRect(rm::RenderSettings{.aspectRatio = 2.0f}, 400, 400);
    REQUIRE(wide.has_value());
    CHECK(wide->topLeft == glm::vec2(0.0f, 100.0f));
    CHECK(wide->size == glm::vec2(400.0f, 200.0f));
    CHECK(wide->aspectRatio == Approx(2.0f));

    CHECK_FALSE(editor::viewportImageRect(rm::RenderSettings{}, 0, 400).has_value());
}

TEST_CASE("Camera rays go through the image point", "[editor][picking]")
{
    rm::Camera camera;
    camera.position = {1.0f, 2.0f, 3.0f};
    const editor::Ray centre = editor::cameraRay(camera, {.ndc = {0.0f, 0.0f}, .aspectRatio = 2.0f});
    CHECK(centre.origin == camera.position);
    CHECK(glm::length(centre.direction - glm::vec3(0.0f, 0.0f, -1.0f)) < 1e-6f);

    // The top edge of the image is half the vertical field of view above the view direction.
    const editor::Ray top = editor::cameraRay(camera, {.ndc = {0.0f, 1.0f}, .aspectRatio = 2.0f});
    CHECK(std::asin(top.direction.y) == Approx(camera.verticalFov * 0.5f));
    CHECK(glm::length(top.direction) == Approx(1.0f));
}

TEST_CASE("Segments are cut at the near plane before they are projected", "[editor][picking]")
{
    const rm::Camera camera; // at the origin, looking down -Z
    const rm::RenderSettings settings;

    const auto ahead =
        editor::projectSegmentToViewport(camera, settings, 800, 400, {0.0f, 0.0f, -5.0f}, {0.0f, 1.0f, -5.0f});
    REQUIRE(ahead.has_value());
    CHECK(ahead->start.x == Approx(400.0f));
    CHECK(ahead->start.y == Approx(200.0f));
    CHECK(ahead->end.y < ahead->start.y);

    // From in front to behind the camera: the part behind is left out, so the end lands far to the left.
    const auto crossing =
        editor::projectSegmentToViewport(camera, settings, 800, 400, {-1.0f, 0.0f, -5.0f}, {-1.0f, 0.0f, 5.0f});
    REQUIRE(crossing.has_value());
    CHECK(crossing->start.x < 400.0f);
    CHECK(crossing->end.x < crossing->start.x);
    CHECK(crossing->end.y == Approx(200.0f));

    CHECK_FALSE(editor::projectSegmentToViewport(camera, settings, 800, 400, {0.0f, 0.0f, 1.0f}, {1.0f, 0.0f, 2.0f})
                    .has_value());
}

TEST_CASE("The distance to a segment is measured to its nearest point", "[editor][picking]")
{
    const editor::ViewportSegment segment{.start = {0.0f, 0.0f}, .end = {10.0f, 0.0f}};
    CHECK(editor::distanceToSegment({5.0f, 3.0f}, segment) == Approx(3.0f));
    CHECK(editor::distanceToSegment({13.0f, 4.0f}, segment) == Approx(5.0f));
    CHECK(editor::distanceToSegment({-3.0f, 0.0f}, segment) == Approx(3.0f));
    const editor::ViewportSegment point{.start = {1.0f, 1.0f}, .end = {1.0f, 1.0f}};
    CHECK(editor::distanceToSegment({4.0f, 5.0f}, point) == Approx(5.0f));
}

TEST_CASE("Rays hit triangles from either side and only in front", "[editor][picking]")
{
    const glm::vec3 a(-1.0f, -1.0f, 0.0f);
    const glm::vec3 b(1.0f, -1.0f, 0.0f);
    const glm::vec3 c(0.0f, 1.0f, 0.0f);
    const auto front = editor::intersectTriangle(kForwardRay, a, b, c);
    REQUIRE(front.has_value());
    CHECK(*front == Approx(10.0f));
    CHECK(editor::intersectTriangle(kForwardRay, a, c, b).has_value());

    const editor::Ray away{.origin = {0.0f, 0.0f, 10.0f}, .direction = {0.0f, 0.0f, 1.0f}};
    CHECK_FALSE(editor::intersectTriangle(away, a, b, c).has_value());
    const editor::Ray beside{.origin = {5.0f, 0.0f, 10.0f}, .direction = {0.0f, 0.0f, -1.0f}};
    CHECK_FALSE(editor::intersectTriangle(beside, a, b, c).has_value());
    const editor::Ray parallel{.origin = {0.0f, 0.0f, 10.0f}, .direction = {1.0f, 0.0f, 0.0f}};
    CHECK_FALSE(editor::intersectTriangle(parallel, a, b, c).has_value());
}

TEST_CASE("Picking finds the nearest drawn object", "[editor][picking]")
{
    const rm::ResourceRegistry resources = makeResources();
    rm::Scene scene;
    const rm::GameObject farCube = addCube(scene, {0.0f, 0.0f, -5.0f});
    rm::GameObject nearCube = addCube(scene, {0.0f, 0.0f, 0.0f});
    addCube(scene, {5.0f, 0.0f, 0.0f});
    scene.updateWorldTransforms();

    auto hit = editor::pickObject(scene, resources, kForwardRay);
    REQUIRE(hit.has_value());
    CHECK(hit->object == nearCube.guid());
    CHECK(hit->distance == Approx(9.5f));

    nearCube.setActive(false);
    hit = editor::pickObject(scene, resources, kForwardRay);
    REQUIRE(hit.has_value());
    CHECK(hit->object == farCube.guid());

    const editor::Ray miss{.origin = {0.0f, 5.0f, 10.0f}, .direction = {0.0f, 0.0f, -1.0f}};
    CHECK_FALSE(editor::pickObject(scene, resources, miss).has_value());
}

TEST_CASE("Picking uses the world transform and skips objects that are not drawn", "[editor][picking]")
{
    const rm::ResourceRegistry resources = makeResources();
    rm::Scene scene;
    rm::GameObject parent = scene.createGameObject("Parent");
    parent.getTransform().position = {3.0f, 0.0f, 0.0f};
    rm::GameObject cube = addCube(scene, {0.0f, 0.0f, 0.0f});
    cube.getTransform().scale = glm::vec3(4.0f);
    cube.getTransform().rotation = glm::angleAxis(glm::radians(45.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    REQUIRE(cube.setParent(parent, false));
    addCube(scene, {0.0f, 0.0f, 5.0f}, kUnregisteredMaterial);
    scene.updateWorldTransforms();

    // The scaled, rotated cube spans x 3 +- 2.83 m; a ray at x = 5 hits it, the unregistered one is ignored.
    const editor::Ray ray{.origin = {5.0f, 0.0f, 10.0f}, .direction = {0.0f, 0.0f, -1.0f}};
    const auto hit = editor::pickObject(scene, resources, ray);
    REQUIRE(hit.has_value());
    CHECK(hit->object == cube.guid());
    // The cube's corner edge is at x = 3 + 2.83 along z = 0; at x = 5 the face is 0.83 m in front of it.
    CHECK(hit->distance == Approx(10.0f - (2.0f * std::sqrt(2.0f) - 2.0f)).margin(1e-3));
}

TEST_CASE("Objects drawn with the error stand-ins can be picked", "[editor][picking]")
{
    rm::ResourceRegistry resources = makeResources();
    REQUIRE(resources.addMesh(rm::builtin::kErrorMesh, rm::MeshHandle{.index = 1}, rm::primitives::cube()).has_value());
    REQUIRE(resources.addMaterial(rm::builtin::kErrorMaterial, rm::MaterialHandle{.index = 1}).has_value());
    rm::Scene scene;
    const rm::GameObject broken = addCube(scene, {0.0f, 0.0f, 0.0f}, kUnregisteredMaterial);
    rm::GameObject missingMesh = scene.createGameObject("Missing Mesh");
    missingMesh.getTransform().position = {0.0f, 5.0f, 0.0f};
    missingMesh.addComponent<rm::MeshRendererComponent>(
        rm::MeshRendererComponent{.mesh = rm::Guid(20, 9), .material = kMaterial});
    scene.updateWorldTransforms();

    const auto hit = editor::pickObject(scene, resources, kForwardRay);
    REQUIRE(hit.has_value());
    CHECK(hit->object == broken.guid());
    const auto high = editor::pickObject(scene, resources,
                                         editor::Ray{.origin = {0.0f, 5.0f, 10.0f}, .direction = {0.0f, 0.0f, -1.0f}});
    REQUIRE(high.has_value());
    CHECK(high->object == missingMesh.guid());
}

TEST_CASE("World points project into the viewport where the picking ray starts", "[editor][picking]")
{
    rm::Camera camera;
    camera.position = {0.0f, 1.0f, 6.0f};
    camera.lookAt({0.5f, 0.0f, 0.0f});
    const rm::RenderSettings settings{.aspectRatio = 4.0f / 3.0f};
    const glm::vec3 point(1.0f, 0.5f, -1.0f);

    const auto projected = editor::projectToViewport(camera, settings, 1000, 500, point);
    REQUIRE(projected.has_value());
    const auto imagePoint = editor::viewportToImage(settings, 1000, 500, *projected);
    REQUIRE(imagePoint.has_value());
    const editor::Ray ray = editor::cameraRay(camera, *imagePoint);
    const glm::vec3 toPoint = glm::normalize(point - camera.position);
    CHECK(glm::dot(ray.direction, toPoint) == Approx(1.0f).margin(1e-5));

    CHECK_FALSE(editor::projectToViewport(camera, settings, 1000, 500, {0.0f, 1.0f, 20.0f}).has_value());
    CHECK_FALSE(editor::projectToViewport(camera, settings, 0, 500, point).has_value());
}

TEST_CASE("Object bounds surround the drawn mesh, or the position of other objects", "[editor][picking]")
{
    const rm::ResourceRegistry resources = makeResources();
    rm::Scene scene;
    rm::GameObject cube = addCube(scene, {1.0f, 2.0f, 3.0f});
    cube.getTransform().scale = glm::vec3(2.0f);
    const auto cubeBounds = editor::objectBounds(cube, resources);
    REQUIRE(cubeBounds.has_value());
    CHECK(glm::length(cubeBounds->center - glm::vec3(1.0f, 2.0f, 3.0f)) < 1e-5f);
    CHECK(cubeBounds->radius == Approx(std::sqrt(3.0f)));

    rm::GameObject empty = scene.createGameObject("Empty");
    empty.getTransform().position = {4.0f, 0.0f, 0.0f};
    const auto emptyBounds = editor::objectBounds(empty, resources);
    REQUIRE(emptyBounds.has_value());
    CHECK(glm::length(emptyBounds->center - glm::vec3(4.0f, 0.0f, 0.0f)) < 1e-5f);
    CHECK(emptyBounds->radius == Approx(0.5f));

    CHECK_FALSE(editor::objectBounds(scene.createFolder(), resources).has_value());
}

TEST_CASE("Objects with generated shape parts are picked and bounded by all of their parts", "[editor][picking]")
{
    rm::ResourceRegistry resources = makeResources();
    const rm::Guid farCube(20, 4);
    rm::MeshData shifted = rm::primitives::cube();
    for (rm::Vertex& vertex : shifted.vertices)
    {
        vertex.position.x += 3.0f;
    }
    REQUIRE(resources.addMesh(farCube, rm::MeshHandle{.index = 2}, shifted).has_value());

    rm::Scene scene;
    rm::GameObject shape = scene.createGameObject("Shape");
    shape.addComponent<rm::GeneratedMeshComponent>(rm::GeneratedMeshComponent{
        .parts = {rm::GeneratedPart{kCube, kMaterial}, rm::GeneratedPart{farCube, kMaterial}}});
    scene.updateWorldTransforms();

    const auto nearHit = editor::pickObject(scene, resources, kForwardRay);
    REQUIRE(nearHit.has_value());
    CHECK(nearHit->object == shape.guid());
    const auto farHit = editor::pickObject(
        scene, resources, editor::Ray{.origin = {3.0f, 0.0f, 10.0f}, .direction = {0.0f, 0.0f, -1.0f}});
    REQUIRE(farHit.has_value());
    CHECK(farHit->object == shape.guid());
    CHECK_FALSE(editor::pickObject(scene, resources,
                                   editor::Ray{.origin = {1.5f, 0.0f, 10.0f}, .direction = {0.0f, 0.0f, -1.0f}})
                    .has_value());

    const editor::DrawnGeometry drawn = editor::drawnGeometry(shape, resources);
    CHECK(drawn.count == 2);
    const auto box = drawn.bounds();
    REQUIRE(box.has_value());
    CHECK(box->min == glm::vec3(-0.5f));
    CHECK(box->max == glm::vec3(3.5f, 0.5f, 0.5f));
    const auto bounds = editor::objectBounds(shape, resources);
    REQUIRE(bounds.has_value());
    CHECK(glm::length(bounds->center - glm::vec3(1.5f, 0.0f, 0.0f)) < 1e-5f);
    CHECK(bounds->radius == Approx(std::sqrt(18.0f) * 0.5f));
}
