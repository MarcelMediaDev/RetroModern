// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Editor/Commands/TerrainCommands.h
//  Description: Undoable edits of terrains in the terrain library.
// =====================================================================================================================
#pragma once

#include "Editor/Commands/Command.h"
#include "Engine/Core/Guid.h"
#include "Engine/Geometry/Heightfield.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace rm::geometry
{
class TerrainLibrary;
} // namespace rm::geometry

namespace rm::editor
{

// The heights of the points of a rectangle and the layers of the cells whose lowest corner is in it.
struct TerrainTile
{
    geometry::PointRect rect;
    std::vector<float> heights;  // rect width x height, row after row
    std::vector<uint8_t> layers; // the cells in x [x0, min(x1, cells)) and z [z0, min(z1, cells))
};

// Copies the tile out of the terrain; the rectangle is cut to the terrain.
[[nodiscard]] TerrainTile readTerrainTile(const geometry::Heightfield& field, const geometry::PointRect& rect);

// Replaces the heights and layers of the tile's area with the stored ones and what the sculpting of one brush step or
// more changed. Only the changed area is stored, so a long stroke stays small: merges with a later edit of the same
// terrain in the same continuous edit (a stroke), keeping the first command's old values and the last one's new ones.
class EditTerrainCommand final : public ICommand
{
public:
    // `before` and `after` cover the same rectangle; the terrain already shows `after`.
    EditTerrainCommand(geometry::TerrainLibrary& library, Guid terrain, TerrainTile before, TerrainTile after,
                       std::string name);

    [[nodiscard]] std::string name() const override { return m_name; }
    [[nodiscard]] std::size_t memoryBytes() const override;
    void execute() override;
    void undo() override;
    [[nodiscard]] bool canMergeWith(const ICommand& next) const override;
    [[nodiscard]] bool mergeWith(const ICommand& next) override;

private:
    geometry::TerrainLibrary& m_library;
    Guid m_terrain;
    TerrainTile m_before;
    TerrainTile m_after;
    std::string m_name;
};

// Swaps the whole terrain, for edits that change its size or all of it: a new detail, an imported heightmap, a reset.
class ReplaceTerrainCommand final : public ICommand
{
public:
    ReplaceTerrainCommand(geometry::TerrainLibrary& library, Guid terrain, geometry::Heightfield before,
                          geometry::Heightfield after, std::string name);

    [[nodiscard]] std::string name() const override { return m_name; }
    [[nodiscard]] std::size_t memoryBytes() const override;
    void execute() override;
    void undo() override;

private:
    geometry::TerrainLibrary& m_library;
    Guid m_terrain;
    geometry::Heightfield m_before;
    geometry::Heightfield m_after;
    std::string m_name;
};

} // namespace rm::editor