// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-10
//  File:        Editor/Scene/MaterialAssets.cpp
//  Description: Implementation of creating material files.
// =====================================================================================================================
#include "Editor/Scene/MaterialAssets.h"

#include "Engine/Core/FileSystem.h"

#include <format>
#include <system_error>

namespace rm::editor
{

namespace
{

constexpr int kMaxAttempts = 1000;

std::string candidateName(std::string_view name, int attempt)
{
    return attempt == 1 ? std::string(name) : std::format("{} {}", name, attempt);
}

std::string relativePath(std::string_view name)
{
    return std::format("{}/{}{}", kMaterialFolder, name, kMaterialExtension);
}

// The image as the .rmmat file refers to it: relative to the material folder, with '/' separators.
std::string textureReference(std::string_view texturePath)
{
    const std::filesystem::path relative =
        pathFromUtf8(texturePath).lexically_relative(pathFromUtf8(kMaterialFolder));
    return relative.generic_string();
}

} // namespace

Result<std::string> createMaterialFile(const std::filesystem::path& projectRoot, std::string_view name,
                                       const MaterialFile& material)
{
    std::error_code error;
    std::filesystem::create_directories(projectRoot / pathFromUtf8(kMaterialFolder), error);
    if (error)
    {
        return makeError(ErrorCode::IoError, "Cannot create the folder {}: {}", kMaterialFolder, error.message());
    }
    for (int attempt = 1; attempt <= kMaxAttempts; ++attempt)
    {
        const std::string path = relativePath(candidateName(name, attempt));
        if (!std::filesystem::exists(projectRoot / pathFromUtf8(path), error))
        {
            if (const Result<void> saved = saveMaterial(projectRoot / pathFromUtf8(path), material); !saved)
            {
                return std::unexpected(saved.error());
            }
            return path;
        }
    }
    return makeError(ErrorCode::IoError, "Too many materials called \"{}\" in {}", name, kMaterialFolder);
}

Result<std::string> materialFileForTexture(const std::filesystem::path& projectRoot, std::string_view texturePath)
{
    MaterialFile wanted;
    wanted.texture = textureReference(texturePath);
    const std::string stem = pathToUtf8(pathFromUtf8(texturePath).stem());
    std::error_code error;
    for (int attempt = 1; attempt <= kMaxAttempts; ++attempt)
    {
        const std::string path = relativePath(candidateName(stem, attempt));
        const std::filesystem::path file = projectRoot / pathFromUtf8(path);
        if (!std::filesystem::exists(file, error))
        {
            break;
        }
        if (const Result<MaterialFile> existing = loadMaterial(file); existing && *existing == wanted)
        {
            return path;
        }
    }
    return createMaterialFile(projectRoot, stem, wanted);
}

} // namespace rm::editor