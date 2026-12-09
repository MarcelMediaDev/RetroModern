// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/RenderTypes.h
//  Description: Backend-neutral renderer vocabulary: resource handles, vertex and mesh data, per-frame parameters
//               and device information.
// =====================================================================================================================

#pragma once

#include <glm/vec3.hpp>
#include <glm/vec4.hpp>

#include <cstdint>
#include <limits>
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
    glm::vec4 color{1.0f};
};

struct MeshData
{
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
};

struct FrameDesc
{
    uint32_t width = 0;
    uint32_t height = 0;
    glm::vec4 clearColor{0.0f, 0.0f, 0.0f, 1.0f};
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
