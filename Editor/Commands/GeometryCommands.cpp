// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Editor/Commands/GeometryCommands.cpp
//  Description: Implementation of the editable mesh commands.
// =====================================================================================================================

#include "Editor/Commands/GeometryCommands.h"

#include "Engine/Core/Assert.h"
#include "Engine/Geometry/GeometryLibrary.h"
#include "Engine/Geometry/Shapes.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/WorldComponents.h"

#include <unordered_map>
#include <utility>

namespace rm::editor
{

MakeEditableCommand::MakeEditableCommand(Scene& scene, geometry::GeometryLibrary& library, Guid object)
    : m_scene(scene), m_library(library), m_object(object), m_geometry(Guid::generate())
{
    const GameObject target = scene.findByGuid(object);
    RM_ASSERT(target.isValid() && target.hasComponent<ShapeComponent>() && !target.hasComponent<EditableMeshComponent>(),
              "MakeEditableCommand needs an object with a shape that is not editable yet");
    m_mesh = geometry::generateShape(target.getComponent<ShapeComponent>());
}

MakeEditableCommand::MakeEditableCommand(Scene& scene, geometry::GeometryLibrary& library, Guid object,
                                         geometry::PolyMesh mesh)
    : m_scene(scene), m_library(library), m_object(object), m_geometry(Guid::generate()), m_mesh(std::move(mesh))
{
    const GameObject target = scene.findByGuid(object);
    RM_ASSERT(target.isValid() && target.hasComponent<ShapeComponent>() && !target.hasComponent<EditableMeshComponent>(),
              "MakeEditableCommand needs an object with a shape that is not editable yet");
}

std::size_t MakeEditableCommand::memoryBytes() const
{
    return 256 + m_mesh.positions.size() * sizeof(glm::vec3) + m_mesh.corners.size() * sizeof(uint32_t) +
           m_mesh.faces.size() * sizeof(geometry::PolyFace);
}

void MakeEditableCommand::execute()
{
    m_library.set(m_geometry, m_mesh);
    m_scene.findByGuid(m_object).addComponent<EditableMeshComponent>(EditableMeshComponent{m_geometry});
}

void MakeEditableCommand::undo()
{
    m_scene.findByGuid(m_object).removeComponent<EditableMeshComponent>();
    m_library.remove(m_geometry);
}

EditGeometryCommand::EditGeometryCommand(geometry::GeometryLibrary& library, Guid geometry,
                                         std::vector<PointEdit> edits, std::string name)
    : m_library(library), m_geometry(geometry), m_edits(std::move(edits)), m_name(std::move(name))
{
}

void EditGeometryCommand::execute()
{
    if (geometry::PolyMesh* mesh = m_library.mutate(m_geometry); mesh != nullptr)
    {
        for (const PointEdit& edit : m_edits)
        {
            mesh->positions[edit.point] = edit.after;
        }
    }
}

void EditGeometryCommand::undo()
{
    if (geometry::PolyMesh* mesh = m_library.mutate(m_geometry); mesh != nullptr)
    {
        for (const PointEdit& edit : m_edits)
        {
            mesh->positions[edit.point] = edit.before;
        }
    }
}

bool EditGeometryCommand::canMergeWith(const ICommand& next) const
{
    const auto* other = dynamic_cast<const EditGeometryCommand*>(&next);
    return other != nullptr && other->m_geometry == m_geometry;
}

bool EditGeometryCommand::mergeWith(const ICommand& next)
{
    if (!canMergeWith(next))
    {
        return false;
    }
    const auto& other = static_cast<const EditGeometryCommand&>(next);
    std::unordered_map<uint32_t, std::size_t> known;
    known.reserve(m_edits.size() + other.m_edits.size());
    for (std::size_t i = 0; i < m_edits.size(); ++i)
    {
        known.emplace(m_edits[i].point, i);
    }
    for (const PointEdit& edit : other.m_edits)
    {
        if (const auto found = known.find(edit.point); found != known.end())
        {
            m_edits[found->second].after = edit.after;
        }
        else
        {
            known.emplace(edit.point, m_edits.size());
            m_edits.push_back(edit);
        }
    }
    return true;
}

ReplaceGeometryCommand::ReplaceGeometryCommand(geometry::GeometryLibrary& library, Guid geometry,
                                               geometry::PolyMesh before, geometry::PolyMesh after, std::string name)
    : m_library(library),
      m_geometry(geometry),
      m_before(std::move(before)),
      m_after(std::move(after)),
      m_name(std::move(name))
{
}

std::size_t ReplaceGeometryCommand::memoryBytes() const
{
    const auto bytes = [](const geometry::PolyMesh& mesh)
    {
        return mesh.positions.size() * sizeof(glm::vec3) + mesh.corners.size() * sizeof(uint32_t) +
               mesh.faces.size() * sizeof(geometry::PolyFace);
    };
    return 256 + bytes(m_before) + bytes(m_after);
}

void ReplaceGeometryCommand::execute()
{
    m_library.set(m_geometry, m_after);
}

void ReplaceGeometryCommand::undo()
{
    m_library.set(m_geometry, m_before);
}

bool ReplaceGeometryCommand::canMergeWith(const ICommand& next) const
{
    const auto* other = dynamic_cast<const ReplaceGeometryCommand*>(&next);
    return other != nullptr && other->m_geometry == m_geometry;
}

bool ReplaceGeometryCommand::mergeWith(const ICommand& next)
{
    if (!canMergeWith(next))
    {
        return false;
    }
    m_after = static_cast<const ReplaceGeometryCommand&>(next).m_after;
    return true;
}

ResetToShapeCommand::ResetToShapeCommand(Scene& scene, Guid object) : m_scene(scene), m_object(object)
{
    const GameObject target = scene.findByGuid(object);
    RM_ASSERT(target.isValid() && target.hasComponent<EditableMeshComponent>(),
              "ResetToShapeCommand needs an object with an editable mesh");
    m_geometry = target.getComponent<EditableMeshComponent>().geometry;
}

void ResetToShapeCommand::execute()
{
    m_scene.findByGuid(m_object).removeComponent<EditableMeshComponent>();
}

void ResetToShapeCommand::undo()
{
    m_scene.findByGuid(m_object).addComponent<EditableMeshComponent>(EditableMeshComponent{m_geometry});
}

} // namespace rm::editor
