// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Application/PrimitiveShowcase.cpp
//  Description: Creates, animates and submits the Phase 2 primitive showcase.
// =====================================================================================================================

#include "Engine/Application/PrimitiveShowcase.h"

#include "Engine/Renderer/Primitives.h"
#include "Engine/Renderer/Renderer.h"

#include <glm/gtc/color_space.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <cmath>

namespace rm
{

namespace
{

constexpr std::size_t kFloor = 0;
constexpr std::size_t kCube = 1;
constexpr std::size_t kSphere = 2;
constexpr std::size_t kCylinder = 3;

constexpr float kOrbitRadius = 7.0f;
constexpr float kOrbitHeight = 3.5f;
constexpr float kOrbitSpeed = 0.25f; // radians per second
constexpr float kSpinSpeed = 0.8f;   // radians per second

constexpr uint32_t kCheckerSize = 64;
constexpr uint32_t kCheckerCell = 8;

// Material colours are linear; these are picked as display (sRGB) colours.
glm::vec4 fromSrgb(float red, float green, float blue)
{
    return glm::convertSRGBToLinear(glm::vec4(red, green, blue, 1.0f));
}

TextureData checkerTexture()
{
    TextureData texture{.width = kCheckerSize, .height = kCheckerSize};
    texture.pixels.reserve(static_cast<std::size_t>(kCheckerSize) * kCheckerSize * 4);
    for (uint32_t y = 0; y < kCheckerSize; ++y)
    {
        for (uint32_t x = 0; x < kCheckerSize; ++x)
        {
            const bool light = ((x / kCheckerCell) + (y / kCheckerCell)) % 2 == 0;
            const uint8_t value = light ? 168 : 120;
            texture.pixels.insert(texture.pixels.end(), {value, value, value, 255});
        }
    }
    return texture;
}

} // namespace

Result<void> PrimitiveShowcase::create(Renderer& renderer)
{
    const Result<ShaderHandle> shader = renderer.loadShader("Debug/NormalShaded");
    if (!shader)
    {
        return std::unexpected(shader.error());
    }
    const Result<TextureHandle> checker = renderer.createTexture(checkerTexture());
    if (!checker)
    {
        return std::unexpected(checker.error());
    }

    const std::array<MeshData, 4> meshes = {
        primitives::plane(10.0f, 10),
        primitives::cube(1.0f),
        primitives::sphere(0.75f, 16, 12),
        primitives::cylinder(0.5f, 1.5f, 12),
    };
    const std::array<MaterialDesc, 4> materials = {
        MaterialDesc{.shader = *shader, .baseColor = glm::vec4(1.0f), .baseColorTexture = *checker},
        MaterialDesc{.shader = *shader, .baseColor = fromSrgb(0.92f, 0.55f, 0.25f)},
        MaterialDesc{.shader = *shader, .baseColor = fromSrgb(0.35f, 0.55f, 0.95f)},
        MaterialDesc{.shader = *shader, .baseColor = fromSrgb(0.4f, 0.8f, 0.45f)},
    };
    for (std::size_t index = 0; index < meshes.size(); ++index)
    {
        const Result<MeshHandle> mesh = renderer.createMesh(meshes[index]);
        if (!mesh)
        {
            return std::unexpected(mesh.error());
        }
        const Result<MaterialHandle> material = renderer.createMaterial(materials[index]);
        if (!material)
        {
            return std::unexpected(material.error());
        }
        m_draws[index] = DrawItem{*mesh, *material, glm::mat4(1.0f)};
    }
    update(0.0f);
    return {};
}

void PrimitiveShowcase::update(float deltaSeconds)
{
    m_time += deltaSeconds;
    const auto time = static_cast<float>(m_time);
    const glm::vec3 up{0.0f, 1.0f, 0.0f};

    m_draws[kFloor].transform = glm::mat4(1.0f);
    m_draws[kCube].transform = glm::rotate(glm::translate(glm::mat4(1.0f), {-2.2f, 0.5f, 0.0f}), time * kSpinSpeed, up);
    m_draws[kSphere].transform = glm::translate(glm::mat4(1.0f), {0.0f, 0.75f + 0.15f * std::sin(time * 2.0f), 0.0f});
    m_draws[kCylinder].transform =
        glm::rotate(glm::translate(glm::mat4(1.0f), {2.2f, 0.75f, 0.0f}), -time * kSpinSpeed, up);

    const float angle = time * kOrbitSpeed;
    m_camera.position = {kOrbitRadius * std::sin(angle), kOrbitHeight, kOrbitRadius * std::cos(angle)};
    m_camera.lookAt({0.0f, 0.5f, 0.0f});
}

void PrimitiveShowcase::buildFrame(FrameView& frame) const
{
    frame.camera = m_camera;
    frame.draws = m_draws;
}

} // namespace rm
