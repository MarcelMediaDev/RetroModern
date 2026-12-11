// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Editor/Assets/Thumbnails.cpp
//  Description: Implementation of model thumbnails.
// =====================================================================================================================

#include "Editor/Assets/Thumbnails.h"

#include "Engine/Assets/AssetDatabase.h"
#include "Engine/Assets/BuiltinResources.h"
#include "Engine/Assets/ResourceRegistry.h"
#include "Engine/Renderer/RenderPresets.h"
#include "Engine/Renderer/Renderer.h"

#include <glm/geometric.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

#include <algorithm>
#include <cmath>
#include <limits>

namespace rm::editor
{

namespace
{

// Linear; the Asset Browser's tile background.
constexpr glm::vec4 kBackground{0.035f, 0.037f, 0.042f, 1.0f};
const glm::vec3 kViewDirection = glm::normalize(glm::vec3(1.0f, 0.8f, 1.4f));
constexpr float kMargin = 1.1f;
constexpr float kMinRadius = 0.01f;

} // namespace

ModelDraws materialDraws(const Guid& material, const ResourceRegistry& resources)
{
    const MeshHandle mesh = resources.findMesh(builtin::kCubeMesh);
    const MaterialHandle handle = resources.findMaterial(material);
    ModelDraws result;
    if (mesh.isValid() && handle.isValid())
    {
        result.draws.push_back(DrawItem{.mesh = mesh, .material = handle, .transform = glm::mat4(1.0f)});
        result.boundsMin = glm::vec3(-0.5f);
        result.boundsMax = glm::vec3(0.5f);
    }
    return result;
}

ModelDraws modelDraws(const ModelDescription& model, const ResourceRegistry& resources)
{
    ModelDraws result;
    std::vector<glm::mat4> worlds;
    worlds.reserve(model.nodes.size());
    glm::vec3 low(std::numeric_limits<float>::max());
    glm::vec3 high(std::numeric_limits<float>::lowest());
    for (const ModelNode& node : model.nodes)
    {
        const glm::mat4 local = glm::translate(glm::mat4(1.0f), node.position) * glm::mat4_cast(node.rotation) *
                                glm::scale(glm::mat4(1.0f), node.scale);
        const glm::mat4 world = node.parent && *node.parent < worlds.size() ? worlds[*node.parent] * local : local;
        worlds.push_back(world);

        const MeshHandle mesh = resources.findMesh(node.mesh);
        const MeshGeometry* geometry = resources.findMeshGeometry(node.mesh);
        MaterialHandle material = resources.findMaterial(node.material);
        if (!material.isValid())
        {
            material = resources.findMaterial(builtin::kDefaultMaterial);
        }
        if (!mesh.isValid() || geometry == nullptr || !material.isValid())
        {
            continue;
        }
        result.draws.push_back(DrawItem{.mesh = mesh, .material = material, .transform = world});
        for (uint32_t corner = 0; corner < 8; ++corner)
        {
            const glm::vec3 point((corner & 1U) != 0 ? geometry->boundsMax.x : geometry->boundsMin.x,
                                  (corner & 2U) != 0 ? geometry->boundsMax.y : geometry->boundsMin.y,
                                  (corner & 4U) != 0 ? geometry->boundsMax.z : geometry->boundsMin.z);
            const glm::vec3 transformed(world * glm::vec4(point, 1.0f));
            low = glm::min(low, transformed);
            high = glm::max(high, transformed);
        }
    }
    if (!result.draws.empty())
    {
        result.boundsMin = low;
        result.boundsMax = high;
    }
    return result;
}

Camera thumbnailCamera(const glm::vec3& boundsMin, const glm::vec3& boundsMax)
{
    Camera camera;
    const glm::vec3 center = (boundsMin + boundsMax) * 0.5f;
    const float radius = std::max(glm::length(boundsMax - boundsMin) * 0.5f, kMinRadius);
    // The sphere around the box fits the narrower half-angle of a square image.
    const float distance = radius * kMargin / std::sin(camera.verticalFov * 0.5f);
    camera.position = center + kViewDirection * distance;
    camera.nearPlane = std::max(distance - radius * 2.0f, distance * 0.01f);
    camera.farPlane = distance + radius * 2.0f;
    camera.lookAt(center);
    return camera;
}

uint64_t ThumbnailCache::modelThumbnail(const Guid& model, const Renderer& renderer)
{
    auto [entry, added] = m_entries.try_emplace(model);
    if (added)
    {
        entry->second.target = m_nextTarget++;
        m_requested.push_back(model);
    }
    return entry->second.rendered ? renderer.outputTexture(entry->second.target) : 0;
}

void ThumbnailCache::renderNext(Renderer& renderer, const AssetDatabase& assets, const ResourceRegistry& resources)
{
    while (!m_requested.empty())
    {
        const Guid id = m_requested.front();
        m_requested.erase(m_requested.begin());
        Entry& entry = m_entries.at(id);
        const ModelDescription* model = assets.findModel(id);
        const AssetRecord* record = assets.find(id);
        ModelDraws draws;
        if (model != nullptr)
        {
            draws = modelDraws(*model, resources);
        }
        else if (record != nullptr && record->type == AssetType::Material)
        {
            draws = materialDraws(id, resources);
        }
        if (draws.draws.empty())
        {
            entry.rendered = false; // Nothing to show; the browser shows its placeholder.
            continue;
        }
        RenderSettings settings = modernLowPolyPreset();
        settings.shadows.reset();
        const FrameView frame{.width = kSize,
                              .height = kSize,
                              .clearColor = kBackground,
                              .camera = thumbnailCamera(draws.boundsMin, draws.boundsMax),
                              .draws = draws.draws,
                              .settings = settings,
                              .output = FrameOutput::Texture,
                              .target = entry.target};
        renderer.render(frame);
        entry.rendered = true;
        return;
    }
}

void ThumbnailCache::invalidate(const Guid& model)
{
    if (m_entries.contains(model) && !std::ranges::contains(m_requested, model))
    {
        m_requested.push_back(model);
    }
}

void ThumbnailCache::clear()
{
    m_entries.clear();
    m_requested.clear();
    m_nextTarget = kFirstTarget;
}

} // namespace rm::editor
