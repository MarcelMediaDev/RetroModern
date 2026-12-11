// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Tests/Unit/Editor/EditableMeshTests.cpp
//  Description: Tests of editable meshes: the geometry library, Make Editable and Reset to Shape, duplicating, and
//               saving to .rmgeo files.
// =====================================================================================================================

#include "Editor/Commands/CommandHistory.h"
#include "Editor/Commands/GeometryCommands.h"
#include "Editor/Commands/SceneCommands.h"
#include "Editor/Scene/Duplicate.h"
#include "Editor/Scene/GeometryAssets.h"
#include "Editor/Scene/ObjectFactory.h"
#include "Engine/Assets/AssetDatabase.h"
#include "Engine/Assets/ImporterRegistry.h"
#include "Engine/Core/FileSystem.h"
#include "Engine/Geometry/GeometryLibrary.h"
#include "Engine/Geometry/TerrainLibrary.h"
#include "Engine/Geometry/Shapes.h"
#include "Engine/Scene/ComponentRegistry.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/WorldComponents.h"
#include "Engine/Serialization/AssetMetaSerializer.h"
#include "Engine/Serialization/GeometrySerializer.h"
#include "Engine/Serialization/SceneSerializer.h"
#include "Tests/TestUtilities.h"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

using rm::editor::CommandHistory;

namespace
{

rm::ComponentRegistry makeRegistry()
{
    rm::ComponentRegistry registry;
    rm::registerSceneTypes(registry);
    return registry;
}

rm::geometry::PolyMesh triangle()
{
    rm::geometry::PolyMesh mesh;
    const std::array<uint32_t, 3> loop{mesh.addVertex({0, 0, 0}), mesh.addVertex({1, 0, 0}), mesh.addVertex({0, 1, 0})};
    mesh.addFace(loop, rm::geometry::SurfaceSlot::Top);
    return mesh;
}

} // namespace

TEST_CASE("The geometry library versions, copies and tracks unsaved meshes", "[geometry][library]")
{
    rm::geometry::GeometryLibrary library;
    const rm::Guid id = rm::Guid::generate();
    CHECK(library.find(id) == nullptr);
    CHECK(library.revision(id) == 0);
    CHECK(library.mutate(id) == nullptr);

    library.set(id, triangle());
    REQUIRE(library.find(id) != nullptr);
    CHECK(library.isChanged(id));
    const uint64_t first = library.revision(id);
    CHECK(first != 0);

    library.markSaved(id);
    CHECK_FALSE(library.isChanged(id));
    CHECK(library.revision(id) == first);

    library.mutate(id)->positions[0].x = 0.5f;
    CHECK(library.isChanged(id));
    CHECK(library.revision(id) != first);

    const rm::Guid copy = library.duplicate(id);
    REQUIRE(copy.isValid());
    CHECK(copy != id);
    CHECK(*library.find(copy) == *library.find(id));
    library.mutate(copy)->positions[0].x = 0.75f;
    CHECK(library.find(id)->positions[0].x == 0.5f);
    CHECK(library.changed().size() == 2);
    CHECK_FALSE(library.duplicate(rm::Guid::generate()).isValid());

    // A mesh read from a file is not unsaved, and replacing it never reuses a revision.
    const uint64_t before = library.revision(id);
    library.setLoaded(id, triangle());
    CHECK_FALSE(library.isChanged(id));
    CHECK(library.revision(id) != before);

    library.remove(id);
    CHECK(library.find(id) == nullptr);
    library.clear();
    CHECK(library.size() == 0);
}

TEST_CASE("Make Editable and Reset to Shape undo and redo", "[editor][geometry]")
{
    const rm::ComponentRegistry registry = makeRegistry();
    rm::Scene scene;
    rm::geometry::GeometryLibrary library;
    CommandHistory history;
    const rm::Guid id = rm::editor::createShapeObject(scene, rm::geometry::ShapeKind::Ramp, {0, 0, 0}).guid();
    const rm::geometry::PolyMesh ramp =
        rm::geometry::generateShape(scene.findByGuid(id).getComponent<rm::ShapeComponent>());

    history.execute(std::make_unique<rm::editor::MakeEditableCommand>(scene, library, id));
    REQUIRE(scene.findByGuid(id).hasComponent<rm::EditableMeshComponent>());
    const rm::Guid geometry = scene.findByGuid(id).getComponent<rm::EditableMeshComponent>().geometry;
    REQUIRE(library.find(geometry) != nullptr);
    CHECK(*library.find(geometry) == ramp);
    CHECK(scene.findByGuid(id).hasComponent<rm::ShapeComponent>());

    history.undo();
    CHECK_FALSE(scene.findByGuid(id).hasComponent<rm::EditableMeshComponent>());
    CHECK(library.size() == 0);
    history.redo();
    REQUIRE(scene.findByGuid(id).hasComponent<rm::EditableMeshComponent>());
    CHECK(scene.findByGuid(id).getComponent<rm::EditableMeshComponent>().geometry == geometry);
    CHECK(*library.find(geometry) == ramp);

    // Edits made after Make Editable come back with undo of Reset to Shape.
    library.mutate(geometry)->positions[0].y = 7.0f;
    history.execute(std::make_unique<rm::editor::ResetToShapeCommand>(scene, id));
    CHECK_FALSE(scene.findByGuid(id).hasComponent<rm::EditableMeshComponent>());
    CHECK(library.find(geometry) != nullptr);
    history.undo();
    REQUIRE(scene.findByGuid(id).hasComponent<rm::EditableMeshComponent>());
    CHECK(library.find(geometry)->positions[0].y == 7.0f);
}

TEST_CASE("An editable mesh is saved with the scene and the generated mesh is not", "[editor][geometry]")
{
    const rm::ComponentRegistry registry = makeRegistry();
    rm::Scene original;
    rm::geometry::GeometryLibrary library;
    const rm::Guid id = rm::editor::createShapeObject(original, rm::geometry::ShapeKind::Box, {0, 0, 0}).guid();
    CommandHistory history;
    history.execute(std::make_unique<rm::editor::MakeEditableCommand>(original, library, id));

    const std::string text = rm::serializeScene(original, registry);
    CHECK(text.find("EditableMesh") != std::string::npos);
    CHECK(text.find("GeneratedMesh") == std::string::npos);
    rm::Scene loaded;
    REQUIRE(rm::deserializeScene(text, "memory", registry, loaded));
    REQUIRE(loaded.findByGuid(id).hasComponent<rm::EditableMeshComponent>());
    CHECK(loaded.findByGuid(id).getComponent<rm::EditableMeshComponent>().geometry ==
          original.findByGuid(id).getComponent<rm::EditableMeshComponent>().geometry);
}

TEST_CASE("A duplicate has a mesh of its own", "[editor][geometry]")
{
    const rm::ComponentRegistry registry = makeRegistry();
    rm::Scene scene;
    rm::geometry::GeometryLibrary library;
    rm::geometry::TerrainLibrary terrains;
    CommandHistory history;
    const rm::Guid id = rm::editor::createShapeObject(scene, rm::geometry::ShapeKind::Box, {0, 0, 0}).guid();
    history.execute(std::make_unique<rm::editor::MakeEditableCommand>(scene, library, id));
    const rm::Guid original = scene.findByGuid(id).getComponent<rm::EditableMeshComponent>().geometry;

    const rm::editor::DuplicatedObjects copies = rm::editor::duplicateObjects(scene, std::vector{id}, registry, library, terrains);
    history.execute(std::make_unique<rm::editor::CreateObjectsCommand>(scene, registry, copies.text, "Duplicate"));
    REQUIRE(copies.roots.size() == 1);
    const rm::Guid copyMesh = scene.findByGuid(copies.roots[0]).getComponent<rm::EditableMeshComponent>().geometry;
    CHECK(copyMesh != original);
    REQUIRE(library.find(copyMesh) != nullptr);
    CHECK(*library.find(copyMesh) == *library.find(original));
    library.mutate(copyMesh)->positions[0].x += 1.0f;
    CHECK(*library.find(copyMesh) != *library.find(original));
    CHECK(scene.findByGuid(id).getComponent<rm::EditableMeshComponent>().geometry == original);
}

TEST_CASE("Changed editable meshes are written with a .meta file and found again", "[editor][geometry]")
{
    rm::test::LogCapture capture;
    const rm::test::TemporaryDirectory project;
    rm::Scene scene;
    rm::geometry::GeometryLibrary library;
    CommandHistory history;
    const rm::Guid id = rm::editor::createShapeObject(scene, rm::geometry::ShapeKind::Box, {0, 0, 0}).guid();
    history.execute(std::make_unique<rm::editor::MakeEditableCommand>(scene, library, id));
    const rm::Guid geometry = scene.findByGuid(id).getComponent<rm::EditableMeshComponent>().geometry;
    // A mesh that no object uses (an undone Make Editable, a deleted object) is not written.
    library.set(rm::Guid::generate(), triangle());

    rm::ImporterRegistry importers;
    rm::registerBuiltinImporters(importers);
    rm::AssetDatabase assets;
    const rm::Result<std::size_t> first = rm::editor::saveChangedGeometry(project.path(), assets, library, scene);
    REQUIRE(first);
    CHECK(*first == 1);
    CHECK_FALSE(library.isChanged(geometry));
    CHECK(library.changed().size() == 1);

    assets.refresh(project.path(), importers);
    const rm::AssetRecord* record = assets.find(geometry);
    REQUIRE(record != nullptr);
    CHECK(record->type == rm::AssetType::Geometry);
    CHECK(record->path.starts_with("Assets/World/Shape-"));
    const rm::Result<rm::geometry::PolyMesh> onDisk = rm::loadGeometry(project.path() / rm::pathFromUtf8(record->path));
    REQUIRE(onDisk);
    CHECK(*onDisk == *library.find(geometry));

    // Nothing changed: nothing written. After an edit the same file is replaced, not a second one made.
    const rm::Result<std::size_t> none = rm::editor::saveChangedGeometry(project.path(), assets, library, scene);
    REQUIRE(none);
    CHECK(*none == 0);
    for (glm::vec3& position : library.mutate(geometry)->positions)
    {
        position.x += 2.0f;
    }
    const rm::Result<std::size_t> again = rm::editor::saveChangedGeometry(project.path(), assets, library, scene);
    REQUIRE(again);
    CHECK(*again == 1);
    std::size_t files = 0;
    for (const auto& entry : std::filesystem::directory_iterator(project.path() / "Assets" / "World"))
    {
        files += entry.path().extension() == ".rmgeo" ? 1 : 0;
    }
    CHECK(files == 1);
    const rm::Result<rm::geometry::PolyMesh> reloaded = rm::loadGeometry(project.path() / rm::pathFromUtf8(record->path));
    REQUIRE(reloaded);
    CHECK(*reloaded == *library.find(geometry));
    CHECK(capture.countAtLeast(rm::LogLevel::Warn) == 0);
}
