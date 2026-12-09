// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/RenderTypes.h
//  Description: Backend-neutral renderer vocabulary: resource handles, vertex and mesh data, the per-frame view
//               (camera + draw list) and device information.
// =====================================================================================================================

#pragma once

#include "Engine/Renderer/Camera.h"

#include <glm/mat4x4.hpp>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>

#include <cstdint>
#include <limits>
#include <span>
#include <string>
#include <vector>

namespace rm
{

template <typename Tag>
struct RenderHandle
{
    static constexpr uint32_t kInvalidIndex = std::numeric_limits<uint32_t>::max();

    uint32_t index = kInvalidIndex;

    [[nodiscard]] constexpr bool isValid() const { return index != kInvalidIndex; }
    constexpr bool operator==(const RenderHandle&) const = default;
};

using MeshHandle = RenderHandle<struct MeshTag>;
using ShaderHandle = RenderHandle<struct ShaderTag>;

struct Vertex
{
    glm::vec3 position{0.0f};
    glm::vec3 normal{0.0f, 1.0f, 0.0f};
    // (0, 0) is the bottom-left of a texture.
    glm::vec2 uv{0.0f};
    glm::vec4 color{1.0f};
};

// Triangle list with counter-clockwise front faces.
struct MeshData
{
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
};

struct DrawItem
{
    MeshHandle mesh;
    ShaderHandle shader;
    glm::mat4 transform{1.0f};
};

// Everything the renderer needs for one frame. Built by the application (later by scene systems); the renderer
// keeps no reference to it after render() returns.
struct FrameView
{
    uint32_t width = 0;
    uint32_t height = 0;
    glm::vec4 clearColor{0.0f, 0.0f, 0.0f, 1.0f};
    Camera camera;
    std::span<const DrawItem> draws;
};

struct RendererInfo
{
    std::string vendor;
    std::string device;
    std::string version;
    int majorVersion = 0;
    int minorVersion = 0;
};

} // namespace rm
