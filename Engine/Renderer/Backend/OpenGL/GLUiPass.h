// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/Renderer/Backend/OpenGL/GLUiPass.h
//  Description: Draws the interface rectangles of a frame (UiQuad) over the output with the "Ui/Quad" shader.
// =====================================================================================================================

#pragma once

#include "Engine/Renderer/Backend/OpenGL/GLObjects.h"
#include "Engine/Renderer/RenderTypes.h"

#include <glad/glad.h>

#include <cstdint>
#include <functional>
#include <span>

namespace rm::gl
{

class GLUiPass
{
public:
    // Needs the graphics context to be current.
    [[nodiscard]] static GLUiPass create();

    GLUiPass() = default;

    struct Drawn
    {
        uint32_t drawCalls = 0;
        uint64_t triangles = 0;
    };

    // Draws `quads` in order into the bound framebuffer, which is `width` x `height` pixels, with alpha blending and
    // without depth. Quads that share a texture and filter are drawn in one call. `textureName` turns a handle into
    // the texture to sample (0: not a texture of the renderer, the quad is drawn as plain colour); `vertexArray` is
    // any vertex array (the shader reads no attributes) and `whiteTexture` is sampled for plain colour.
    Drawn draw(GLuint program, GLuint vertexArray, GLuint whiteTexture, std::span<const UiQuad> quads, uint32_t width,
               uint32_t height, const std::function<GLuint(TextureHandle)>& textureName);

    // Memory of the buffers.
    [[nodiscard]] uint64_t bufferBytes() const { return m_quadBytes + sizeof(float) * 4; }

private:
    GLSampler m_nearest;
    GLSampler m_bilinear;
    GLBuffer m_viewport;
    GLBuffer m_quads;
    std::size_t m_capacity = 0; // quads the buffer holds
    uint64_t m_quadBytes = 0;
};

} // namespace rm::gl