// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/Serialization/VisualGraphSerializer.h
//  Description: Reading and writing visual scripts (.rmgraph files).
// =====================================================================================================================

#pragma once

#include "Engine/Core/Result.h"
#include "Engine/Scripting/VisualGraph.h"

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>

namespace rm
{

inline constexpr std::string_view kGraphFormat = "rm.graph";
// Increment when the shape or meaning of .rmgraph files changes, and add a migration from the previous version.
inline constexpr uint32_t kGraphFormatVersion = 1;

[[nodiscard]] std::string serializeGraph(const VisualGraph& graph);

// Fails with ParseError ("<sourceName>: <JSON pointer>: <problem>") for damaged content, or Unsupported for a newer
// engine's file. It checks the shape of the file only; compileGraph() checks that the graph makes sense.
[[nodiscard]] Result<VisualGraph> deserializeGraph(std::string_view text, std::string_view sourceName);

[[nodiscard]] Result<void> saveGraph(const std::filesystem::path& path, const VisualGraph& graph);
[[nodiscard]] Result<VisualGraph> loadGraph(const std::filesystem::path& path);

} // namespace rm