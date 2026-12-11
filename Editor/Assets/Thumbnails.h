// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Assets/Thumbnails.h
//  Description: Asset Browser thumbnails of models, rendered once each into a renderer target of their own, and the
//               draws and camera they are rendered with.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Guid.h"
#include "Engine/Renderer/Camera.h"
#include "Engine/Renderer/RenderTypes.h"

#include <glm/vec3.hpp>

#include <cstdint>
#include <unordered_map>
#include <vector>

namespace rm
{
class AssetDatabase;
class Renderer;
class ResourceRegistry;
struct ModelDescription;
} // namespace rm

namespace rm::editor
{

// A model's draws with the model at the origin, and the box around everything drawn.
struct ModelDraws
{
    std::vector<DrawItem> draws;
    glm::vec3 boundsMin{0.0f};
    glm::vec3 boundsMax{0.0f};
};

// A 1 m cube with the material, for the thumbnail of a material asset; empty when either is not registered.
[[nodiscard]] ModelDraws materialDraws(const Guid& material, const ResourceRegistry& resources);

// Objects whose mesh or material is not registered are left out (a missing material uses the default one).
[[nodiscard]] ModelDraws modelDraws(const ModelDescription& model, const ResourceRegistry& resources);

// A camera looking down at the box from the front right, far enough away for all of it to fit a square image.
[[nodiscard]] Camera thumbnailCamera(const glm::vec3& boundsMin, const glm::vec3& boundsMax);

class ThumbnailCache
{
public:
    static constexpr uint32_t kSize = 128; // pixels, square
    // Renderer targets from here on are used for thumbnails; 0 and 1 are the Scene and Game views.
    static constexpr uint32_t kFirstTarget = 2;

    // The texture with the thumbnail of a model or material asset, or 0 until it is rendered; asks for it to be
    // rendered.
    [[nodiscard]] uint64_t modelThumbnail(const Guid& model, const Renderer& renderer);

    // Renders one thumbnail that was asked for. Call once per frame, outside the UI's drawing.
    void renderNext(Renderer& renderer, const AssetDatabase& assets, const ResourceRegistry& resources);

    // Renders the model's thumbnail again, into the same target, when it was asked for (after the model is imported
    // again). The old image is shown until then.
    void invalidate(const Guid& model);

    // Forgets every thumbnail (when another project opens). The targets are reused.
    void clear();

private:
    struct Entry
    {
        uint32_t target = 0;
        bool rendered = false;
    };

    std::unordered_map<Guid, Entry> m_entries;
    std::vector<Guid> m_requested;
    uint32_t m_nextTarget = kFirstTarget;
};

} // namespace rm::editor
