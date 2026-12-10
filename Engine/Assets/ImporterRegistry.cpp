// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Assets/ImporterRegistry.cpp
//  Description: Importer lookup by extension and id, and the engine's built-in importers.
// =====================================================================================================================

#include "Engine/Assets/ImporterRegistry.h"

#include "Engine/Assets/GltfImporter.h"
#include "Engine/Assets/ObjImporter.h"
#include "Engine/Assets/TextureImporter.h"
#include "Engine/Core/Assert.h"

#include <algorithm>
#include <cctype>
#include <string>

namespace rm
{

namespace
{

std::string lowercase(std::string_view text)
{
    std::string result(text);
    std::ranges::transform(result, result.begin(), [](char character)
                           { return static_cast<char>(std::tolower(static_cast<unsigned char>(character))); });
    return result;
}

bool isValidExtension(std::string_view extension)
{
    return extension.size() > 1 && extension.front() == '.' && extension == lowercase(extension);
}

} // namespace

Result<void> ImporterRegistry::add(std::unique_ptr<IAssetImporter> importer)
{
    if (!importer || importer->id().empty())
    {
        return makeError(ErrorCode::InvalidArgument, "An importer needs an id");
    }
    if (find(importer->id()) != nullptr)
    {
        return makeError(ErrorCode::InvalidArgument, "An importer with the id {} is already registered",
                         importer->id());
    }
    for (const std::string_view extension : importer->extensions())
    {
        if (!isValidExtension(extension))
        {
            return makeError(ErrorCode::InvalidArgument,
                             "Importer {}: the extension \"{}\" must be lowercase and start with a dot", importer->id(),
                             extension);
        }
        if (const IAssetImporter* owner = findByExtension(extension))
        {
            return makeError(ErrorCode::InvalidArgument, "Importer {}: {} files are already read by importer {}",
                             importer->id(), extension, owner->id());
        }
    }
    m_importers.push_back(std::move(importer));
    return {};
}

const IAssetImporter* ImporterRegistry::findByExtension(std::string_view extension) const
{
    const std::string wanted = lowercase(extension);
    for (const std::unique_ptr<IAssetImporter>& importer : m_importers)
    {
        if (std::ranges::contains(importer->extensions(), std::string_view(wanted)))
        {
            return importer.get();
        }
    }
    return nullptr;
}

const IAssetImporter* ImporterRegistry::find(std::string_view id) const
{
    const auto found = std::ranges::find_if(m_importers, [id](const auto& importer) { return importer->id() == id; });
    return found == m_importers.end() ? nullptr : found->get();
}

void registerBuiltinImporters(ImporterRegistry& registry)
{
    [[maybe_unused]] const Result<void> texture = registry.add(std::make_unique<TextureImporter>());
    [[maybe_unused]] const Result<void> obj = registry.add(std::make_unique<ObjImporter>());
    [[maybe_unused]] const Result<void> gltf = registry.add(std::make_unique<GltfImporter>());
    RM_ASSERT(texture && obj && gltf, "The built-in importers must register");
}

} // namespace rm
