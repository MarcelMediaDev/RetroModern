// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Core/FileSystem.h
//  Description: File helpers that report failures as rm::Result instead of throwing.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Result.h"

#include <filesystem>
#include <string>

namespace rm
{

// Reads a whole file as text. Returns NotFound if the file does not exist and IoError if it cannot be read.
[[nodiscard]] Result<std::string> readTextFile(const std::filesystem::path& path);

} // namespace rm
