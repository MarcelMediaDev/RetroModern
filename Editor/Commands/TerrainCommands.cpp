// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Editor/Commands/TerrainCommands.cpp
//  Description: Implementation of the terrain commands.
// =====================================================================================================================
#include "Editor/Commands/TerrainCommands.h"

#include "Engine/Geometry/TerrainLibrary.h"

#include <algorithm>
#include <utility>

namespace rm::editor
{

namespace
{

geometry::PointRect cutToTerrain(const geometry::Heightfield& field, const geometry::PointRect& rect)
{
    const uint32_t points = field.points();
    const geometry::PointRect cut{.x0 = std::min(rect.x0, points),
                                  .z0 = std::min(rect.z0, points),
                                  .x1 = std::min(rect.x1, points),
                                  .z1 = std::min(rect.z1, points)};
    return cut.empty() ? geometry::PointRect{} : cut;
}

geometry::PointRect unionOf(const geometry::PointRect& a, const geometry::PointRect& b)
{
    return {.x0 = std::min(a.x0, b.x0), .z0 = std::min(a.z0, b.z0), .x1 = std::max(a.x1, b.x1), .z1 = std::max(a.z1, b.z1)};
}

uint32_t cellLimit(const geometry::Heightfield& field, uint32_t pointEnd)
{
    return std::min(pointEnd, field.cells);
}

// Writes `tile` into the terrain, where it overlaps it.
void writeTile(geometry::Heightfield& field, const TerrainTile& tile)
{
    const geometry::PointRect rect = cutToTerrain(field, tile.rect);
    const uint32_t width = tile.rect.x1 - tile.rect.x0;
    for (uint32_t z = rect.z0; z < rect.z1; ++z)
    {
        for (uint32_t x = rect.x0; x < rect.x1; ++x)
        {
            field.height(x, z) = tile.heights[static_cast<std::size_t>(z - tile.rect.z0) * width + (x - tile.rect.x0)];
        }
    }
    const uint32_t cellWidth = cellLimit(field, tile.rect.x1) > tile.rect.x0 ? cellLimit(field, tile.rect.x1) - tile.rect.x0 : 0;
    for (uint32_t z = tile.rect.z0; z < cellLimit(field, tile.rect.z1); ++z)
    {
        for (uint32_t x = tile.rect.x0; x < cellLimit(field, tile.rect.x1); ++x)
        {
            field.layers[static_cast<std::size_t>(z) * field.cells + x] =
                tile.layers[static_cast<std::size_t>(z - tile.rect.z0) * cellWidth + (x - tile.rect.x0)];
        }
    }
}

// Copies the part of `source` that lies inside `target` onto it.
void paste(TerrainTile& target, const TerrainTile& source, const geometry::Heightfield& field)
{
    const uint32_t width = target.rect.x1 - target.rect.x0;
    const uint32_t sourceWidth = source.rect.x1 - source.rect.x0;
    for (uint32_t z = source.rect.z0; z < source.rect.z1; ++z)
    {
        for (uint32_t x = source.rect.x0; x < source.rect.x1; ++x)
        {
            target.heights[static_cast<std::size_t>(z - target.rect.z0) * width + (x - target.rect.x0)] =
                source.heights[static_cast<std::size_t>(z - source.rect.z0) * sourceWidth + (x - source.rect.x0)];
        }
    }
    const uint32_t cellWidth = cellLimit(field, target.rect.x1) > target.rect.x0 ? cellLimit(field, target.rect.x1) - target.rect.x0 : 0;
    const uint32_t sourceCellWidth = cellLimit(field, source.rect.x1) > source.rect.x0 ? cellLimit(field, source.rect.x1) - source.rect.x0 : 0;
    for (uint32_t z = source.rect.z0; z < cellLimit(field, source.rect.z1); ++z)
    {
        for (uint32_t x = source.rect.x0; x < cellLimit(field, source.rect.x1); ++x)
        {
            target.layers[static_cast<std::size_t>(z - target.rect.z0) * cellWidth + (x - target.rect.x0)] =
                source.layers[static_cast<std::size_t>(z - source.rect.z0) * sourceCellWidth + (x - source.rect.x0)];
        }
    }
}

} // namespace

TerrainTile readTerrainTile(const geometry::Heightfield& field, const geometry::PointRect& rect)
{
    TerrainTile tile;
    tile.rect = cutToTerrain(field, rect);
    if (tile.rect.empty())
    {
        return tile;
    }
    const uint32_t width = tile.rect.x1 - tile.rect.x0;
    tile.heights.reserve(static_cast<std::size_t>(width) * (tile.rect.z1 - tile.rect.z0));
    for (uint32_t z = tile.rect.z0; z < tile.rect.z1; ++z)
    {
        for (uint32_t x = tile.rect.x0; x < tile.rect.x1; ++x)
        {
            tile.heights.push_back(field.height(x, z));
        }
    }
    for (uint32_t z = tile.rect.z0; z < cellLimit(field, tile.rect.z1); ++z)
    {
        for (uint32_t x = tile.rect.x0; x < cellLimit(field, tile.rect.x1); ++x)
        {
            tile.layers.push_back(field.layers[static_cast<std::size_t>(z) * field.cells + x]);
        }
    }
    return tile;
}

EditTerrainCommand::EditTerrainCommand(geometry::TerrainLibrary& library, Guid terrain, TerrainTile before,
                                       TerrainTile after, std::string name)
    : m_library(library),
      m_terrain(terrain),
      m_before(std::move(before)),
      m_after(std::move(after)),
      m_name(std::move(name))
{
}

std::size_t EditTerrainCommand::memoryBytes() const
{
    return 256 + (m_before.heights.size() + m_after.heights.size()) * sizeof(float) + m_before.layers.size() +
           m_after.layers.size();
}

void EditTerrainCommand::execute()
{
    if (geometry::Heightfield* field = m_library.mutate(m_terrain, m_after.rect); field != nullptr)
    {
        writeTile(*field, m_after);
    }
}

void EditTerrainCommand::undo()
{
    if (geometry::Heightfield* field = m_library.mutate(m_terrain, m_before.rect); field != nullptr)
    {
        writeTile(*field, m_before);
    }
}

bool EditTerrainCommand::canMergeWith(const ICommand& next) const
{
    const auto* other = dynamic_cast<const EditTerrainCommand*>(&next);
    return other != nullptr && other->m_terrain == m_terrain && other->m_name == m_name;
}

bool EditTerrainCommand::mergeWith(const ICommand& next)
{
    const geometry::Heightfield* field = m_library.find(m_terrain);
    if (!canMergeWith(next) || field == nullptr)
    {
        return false;
    }
    const auto& other = static_cast<const EditTerrainCommand&>(next);
    const geometry::PointRect united = unionOf(m_before.rect, other.m_before.rect);
    // The terrain already shows both edits, which is the state after them; before them, anything neither edit touched
    // is the same, the area of the later edit was as that edit found it, and the first edit's old values win.
    TerrainTile after = readTerrainTile(*field, united);
    TerrainTile before = after;
    paste(before, other.m_before, *field);
    paste(before, m_before, *field);
    m_before = std::move(before);
    m_after = std::move(after);
    return true;
}

ReplaceTerrainCommand::ReplaceTerrainCommand(geometry::TerrainLibrary& library, Guid terrain,
                                             geometry::Heightfield before, geometry::Heightfield after,
                                             std::string name)
    : m_library(library),
      m_terrain(terrain),
      m_before(std::move(before)),
      m_after(std::move(after)),
      m_name(std::move(name))
{
}

std::size_t ReplaceTerrainCommand::memoryBytes() const
{
    const auto bytes = [](const geometry::Heightfield& field) { return field.heights.size() * sizeof(float) + field.layers.size(); };
    return 256 + bytes(m_before) + bytes(m_after);
}

void ReplaceTerrainCommand::execute()
{
    m_library.set(m_terrain, m_after);
}

void ReplaceTerrainCommand::undo()
{
    m_library.set(m_terrain, m_before);
}

} // namespace rm::editor