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

MeshData tinted(MeshData mesh, const glm::vec4& color)
{
    for (Vertex& vertex : mesh.vertices)
    {
        vertex.color = color;
    }
    return mesh;
}

} // namespace

Result<void> PrimitiveShowcase::create(Renderer& renderer)
{
    const Result<ShaderHandle> shader = renderer.loadShader("Debug/NormalShaded");
    if (!shader)
    {
        return std::unexpected(shader.error());
    }

    const std::array<MeshData, 4> meshes = {
        tinted(primitives::plane(10.0f, 10), {0.55f, 0.56f, 0.6f, 1.0f}),
        tinted(primitives::cube(1.0f), {0.92f, 0.55f, 0.25f, 1.0f}),
        tinted(primitives::sphere(0.75f, 16, 12), {0.35f, 0.55f, 0.95f, 1.0f}),
        tinted(primitives::cylinder(0.5f, 1.5f, 12), {0.4f, 0.8f, 0.45f, 1.0f}),
    };
    for (std::size_t index = 0; index < meshes.size(); ++index)
    {
        const Result<MeshHandle> mesh = renderer.createMesh(meshes[index]);
        if (!mesh)
        {
            return std::unexpected(mesh.error());
        }
        m_draws[index] = DrawItem{*mesh, *shader, glm::mat4(1.0f)};
    }
    update(0.0f);
    return {};
}

void PrimitiveShowcase::update(float deltaSeconds)
{
    m_time += deltaSeconds;
    const auto time = static_cast<float>(m_time);
    const glm::vec3 up{0.0f, 1.0f, 0.0f};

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
