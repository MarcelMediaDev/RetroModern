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
constexpr float kFloorSize = 40.0f;  // metres

constexpr std::size_t kWarmLight = 0;
constexpr std::size_t kSpotLight = 1;
constexpr float kSpotOrbitRadius = 3.0f;
constexpr float kSpotHeight = 4.0f;
constexpr float kSpotOrbitSpeed = 0.6f; // radians per second

// Material colours are linear; these are picked as display (sRGB) colours.
glm::vec4 fromSrgb(float red, float green, float blue)
{
    return glm::convertSRGBToLinear(glm::vec4(red, green, blue, 1.0f));
}

// A light/dark checker with kCheckerCells texels per side, so texture filtering is visible on the cube.
constexpr uint32_t kCheckerCells = 8;

TextureData checkerTexture()
{
    constexpr uint8_t kLight = 255;
    constexpr uint8_t kDark = 150;
    TextureData texture{.width = kCheckerCells, .height = kCheckerCells, .pixels = {}};
    texture.pixels.reserve(std::size_t{kCheckerCells} * kCheckerCells * 4);
    for (uint32_t y = 0; y < kCheckerCells; ++y)
    {
        for (uint32_t x = 0; x < kCheckerCells; ++x)
        {
            const uint8_t value = (x + y) % 2 == 0 ? kLight : kDark;
            texture.pixels.insert(texture.pixels.end(), {value, value, value, 255});
        }
    }
    return texture;
}

} // namespace

Result<void> PrimitiveShowcase::create(Renderer& renderer)
{
    const Result<ShaderHandle> shader = renderer.loadShader("Lit/Standard");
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
        // One vertex per metre, so per-vertex lighting can show the light pools.
        primitives::plane(kFloorSize, static_cast<uint32_t>(kFloorSize)),
        primitives::cube(1.0f),
        primitives::sphere(0.75f, 16, 12),
        primitives::cylinder(0.5f, 1.5f, 12),
    };
    const std::array<MaterialDesc, 4> materials = {
        MaterialDesc{.shader = *shader, .baseColor = glm::vec4(1.0f)},
        MaterialDesc{.shader = *shader, .baseColor = fromSrgb(0.92f, 0.55f, 0.25f), .baseColorTexture = *checker},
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

    m_lights[kWarmLight] = Light{.type = LightType::Point,
                                 .position = {0.0f, 1.2f, 1.6f},
                                 .color = fromSrgb(1.0f, 0.6f, 0.3f),
                                 .intensity = 12.0f,
                                 .range = 8.0f};
    m_lights[kSpotLight] = Light{.type = LightType::Spot,
                                 .direction = {0.0f, -1.0f, 0.0f},
                                 .color = fromSrgb(0.6f, 0.8f, 1.0f),
                                 .intensity = 60.0f,
                                 .range = 10.0f,
                                 .innerConeAngle = 0.3f,
                                 .outerConeAngle = 0.45f,
                                 .castsShadows = true};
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

    m_lights[kSpotLight].position = {kSpotOrbitRadius * std::sin(time * kSpotOrbitSpeed), kSpotHeight,
                                     kSpotOrbitRadius * std::cos(time * kSpotOrbitSpeed)};

    const float angle = time * kOrbitSpeed;
    m_camera.position = {kOrbitRadius * std::sin(angle), kOrbitHeight, kOrbitRadius * std::cos(angle)};
    m_camera.lookAt({0.0f, 0.5f, 0.0f});
}

void PrimitiveShowcase::buildFrame(FrameView& frame) const
{
    frame.camera = m_camera;
    frame.draws = m_draws;
    frame.grid = GridSettings{};
    frame.sky = SkySettings{};
    frame.lights = m_lights;
    frame.settings.shadows = ShadowSettings{};
}

} // namespace rm
