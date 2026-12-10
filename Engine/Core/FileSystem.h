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
#include <string_view>

namespace rm
{

// Reads a whole file as text. Returns NotFound if the file does not exist and IoError if it cannot be read.
[[nodiscard]] Result<std::string> readTextFile(const std::filesystem::path& path);

// Writes `text` to `path`.tmp and then replaces `path` with it, so a crash never leaves a half-written file behind.
// Creates missing parent folders. Returns IoError on failure, leaving any existing file at `path` unchanged.
[[nodiscard]] Result<void> writeTextFileAtomically(const std::filesystem::path& path, std::string_view text);

// A path as UTF-8 text and back, for showing paths in the UI and storing them in text files. Unlike
// path::string(), these never lose characters outside the system code page.
[[nodiscard]] std::string pathToUtf8(const std::filesystem::path& path);
[[nodiscard]] std::filesystem::path pathFromUtf8(std::string_view text);

} // namespace rm
