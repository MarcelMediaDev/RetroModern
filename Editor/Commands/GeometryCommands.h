// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Editor/Commands/GeometryCommands.h
//  Description: Undoable commands that change an object's editable mesh.
// =====================================================================================================================

#pragma once

#include "Editor/Commands/Command.h"
#include "Engine/Core/Guid.h"
#include "Engine/Geometry/PolyMesh.h"

#include <cstddef>
#include <glm/vec3.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace rm
{
class Scene;
namespace geometry
{
class GeometryLibrary;
} // namespace geometry
} // namespace rm

namespace rm::editor
{

// Turns the object's shape into an editable mesh: its polygon mesh is copied into the library under a new GUID and an
// EditableMeshComponent points to it. The ShapeComponent stays, so ResetToShapeCommand can bring the shape back.
class MakeEditableCommand final : public ICommand
{
public:
    // Asserts that the object has a ShapeComponent and no EditableMeshComponent.
    MakeEditableCommand(Scene& scene, geometry::GeometryLibrary& library, Guid object);
    // The same with a mesh made from the shape in some other way, such as subdivided for brushes.
    MakeEditableCommand(Scene& scene, geometry::GeometryLibrary& library, Guid object, geometry::PolyMesh mesh);

    [[nodiscard]] std::string name() const override { return "Make Shape Editable"; }
    [[nodiscard]] std::size_t memoryBytes() const override;
    void execute() override;
    void undo() override;

private:
    Scene& m_scene;
    geometry::GeometryLibrary& m_library;
    Guid m_object;
    Guid m_geometry;
    geometry::PolyMesh m_mesh; // the mesh as it was made, kept so redo is exact
};

// One point of an editable mesh moved.
struct PointEdit
{
    uint32_t point = 0;
    glm::vec3 before{0.0f};
    glm::vec3 after{0.0f};
};

// Moves points of an editable mesh in the library. Only the moved points are stored, so a long brush stroke stays
// small. Merges with a later edit of the same mesh in the same continuous edit (a stroke): a point moved by both keeps
// the first command's old position and the last one's new position.
class EditGeometryCommand final : public ICommand
{
public:
    EditGeometryCommand(geometry::GeometryLibrary& library, Guid geometry, std::vector<PointEdit> edits,
                        std::string name);

    [[nodiscard]] std::string name() const override { return m_name; }
    [[nodiscard]] std::size_t memoryBytes() const override { return 256 + m_edits.size() * sizeof(PointEdit); }
    void execute() override;
    void undo() override;
    [[nodiscard]] bool canMergeWith(const ICommand& next) const override;
    [[nodiscard]] bool mergeWith(const ICommand& next) override;

private:
    geometry::GeometryLibrary& m_library;
    Guid m_geometry;
    std::vector<PointEdit> m_edits;
    std::string m_name;
};

// Replaces a whole editable mesh, for edits that change its faces (extrude, subdivide). Merges with a later replacement
// of the same mesh in the same continuous edit, keeping the first one's old mesh and the last one's new mesh.
class ReplaceGeometryCommand final : public ICommand
{
public:
    ReplaceGeometryCommand(geometry::GeometryLibrary& library, Guid geometry, geometry::PolyMesh before,
                           geometry::PolyMesh after, std::string name);

    [[nodiscard]] std::string name() const override { return m_name; }
    [[nodiscard]] std::size_t memoryBytes() const override;
    void execute() override;
    void undo() override;
    [[nodiscard]] bool canMergeWith(const ICommand& next) const override;
    [[nodiscard]] bool mergeWith(const ICommand& next) override;

private:
    geometry::GeometryLibrary& m_library;
    Guid m_geometry;
    geometry::PolyMesh m_before;
    geometry::PolyMesh m_after;
    std::string m_name;
};

// Removes the object's editable mesh, so it shows its ShapeComponent again. The mesh stays in the library, so undo
// brings back every edit; a mesh no object uses is not saved.
class ResetToShapeCommand final : public ICommand
{
public:
    // Asserts that the object has an EditableMeshComponent.
    ResetToShapeCommand(Scene& scene, Guid object);

    [[nodiscard]] std::string name() const override { return "Reset to Shape"; }
    void execute() override;
    void undo() override;

private:
    Scene& m_scene;
    Guid m_object;
    Guid m_geometry;
};

} // namespace rm::editor
