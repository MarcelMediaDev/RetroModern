// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Application/TestTriangle.cpp
//  Description: Creates and draws the Phase 1 test triangle.
// =====================================================================================================================

#include "Engine/Application/TestTriangle.h"

#include "Engine/Renderer/Renderer.h"

namespace rm
{

Result<void> TestTriangle::create(Renderer& renderer)
{
    Result<ShaderHandle> shader = renderer.loadShader("Debug/VertexColor");
    if (!shader)
    {
        return std::unexpected(shader.error());
    }

    // Clip-space positions; z = 0.5 lies inside the [0, 1] depth range used by the renderer.
    const MeshData triangle{
        .vertices =
            {
                {{-0.6f, -0.5f, 0.5f}, {0.95f, 0.25f, 0.25f, 1.0f}},
                {{0.6f, -0.5f, 0.5f}, {0.25f, 0.9f, 0.35f, 1.0f}},
                {{0.0f, 0.6f, 0.5f}, {0.3f, 0.45f, 0.95f, 1.0f}},
            },
        .indices = {0, 1, 2},
    };
    Result<MeshHandle> mesh = renderer.createMesh(triangle);
    if (!mesh)
    {
        return std::unexpected(mesh.error());
    }

    m_shader = *shader;
    m_mesh = *mesh;
    return {};
}

void TestTriangle::draw(Renderer& renderer) const
{
    if (m_mesh.isValid() && m_shader.isValid())
    {
        renderer.draw(m_mesh, m_shader);
    }
}

} // namespace rm
