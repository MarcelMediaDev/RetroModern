// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Engine/Serialization/GeometrySerializer.h
//  Description: The rm.geometry file format (.rmgeo): one editable polygon mesh.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Result.h"
#include "Engine/Geometry/PolyMesh.h"

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>

namespace rm
{

inline constexpr std::string_view kGeometryFormat = "rm.geometry";
// Increment when the shape or meaning of .rmgeo files changes, and add a migration from the previous version.
inline constexpr uint32_t kGeometryFormatVersion = 1;
inline constexpr std::string_view kGeometryExtension = ".rmgeo";

// The mesh as rm.geometry JSON text. Positions, face sizes, face slots and corners are little-endian binary arrays
// stored as base64 strings, so a mesh with thousands of faces stays a small file. The same mesh gives the same text.
[[nodiscard]] std::string serializeGeometry(const geometry::PolyMesh& mesh);

// Reads rm.geometry JSON text and checks the mesh with geometry::validate. Fails with ParseError
// ("<sourceName>: <JSON pointer>: <problem>") for damaged or invalid content, or Unsupported for a newer engine's file.
[[nodiscard]] Result<geometry::PolyMesh> deserializeGeometry(std::string_view text, std::string_view sourceName);

[[nodiscard]] Result<void> saveGeometry(const std::filesystem::path& path, const geometry::PolyMesh& mesh);
[[nodiscard]] Result<geometry::PolyMesh> loadGeometry(const std::filesystem::path& path);

} // namespace rm
