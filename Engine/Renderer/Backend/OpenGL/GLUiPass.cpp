// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Engine/Renderer/Backend/OpenGL/GLUiPass.cpp
//  Description: Implementation of the interface pass: all rectangles go to one storage buffer and the shader builds
//               their corners from the vertex index, so no vertex buffer is needed.
// =====================================================================================================================

#include "Engine/Renderer/Backend/OpenGL/GLUiPass.h"

#include "Engine/Renderer/ShaderBindings.h"

#include <glm/vec2.hpp>
#include <glm/vec4.hpp>

#include <algorithm>
#include <bit>
#include <vector>

namespace rm::gl
{

namespace
{

// std430 layout of UiQuad in Common/Ui.glsl.
struct GpuQuad
{
    glm::vec4 rect; // x, y, width, height in pixels
    glm::vec4 uv;   // top-left (u, v) and bottom-right (u, v)
    glm::vec4 color;
};
static_assert(sizeof(GpuQuad) == 48);

constexpr std::size_t kMinimumCapacity = 256;
constexpr uint32_t kVerticesPerQuad = 6;

GLSampler createSampler(GLenum filter, std::string_view label)
{
    GLuint id = 0;
    glCreateSamplers(1, &id);
    glSamplerParameteri(id, GL_TEXTURE_MIN_FILTER, static_cast<GLint>(filter));
    glSamplerParameteri(id, GL_TEXTURE_MAG_FILTER, static_cast<GLint>(filter));
    glSamplerParameteri(id, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glSamplerParameteri(id, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    setObjectLabel(GL_SAMPLER, id, label);
    return GLSampler(id);
}

} // namespace

GLUiPass GLUiPass::create()
{
    GLUiPass pass;
    pass.m_nearest = createSampler(GL_NEAREST, "Interface nearest sampler");
    pass.m_bilinear = createSampler(GL_LINEAR, "Interface bilinear sampler");
    pass.m_viewport = createDynamicBuffer(sizeof(float) * 4, "Interface uniforms");
    return pass;
}

GLUiPass::Drawn GLUiPass::draw(GLuint program, GLuint vertexArray, GLuint whiteTexture, std::span<const UiQuad> quads,
                               uint32_t width, uint32_t height, const std::function<GLuint(TextureHandle)>& textureName)
{
    Drawn drawn;
    if (quads.empty() || program == 0)
    {
        return drawn;
    }
    if (quads.size() > m_capacity)
    {
        m_capacity = std::bit_ceil(std::max(quads.size(), kMinimumCapacity));
        m_quadBytes = static_cast<uint64_t>(m_capacity) * sizeof(GpuQuad);
        m_quads = createDynamicBuffer(m_capacity * sizeof(GpuQuad), "Interface quads");
    }

    std::vector<GpuQuad> data;
    data.reserve(quads.size());
    for (const UiQuad& quad : quads)
    {
        data.push_back(GpuQuad{
            .rect = {quad.position, quad.size}, .uv = {quad.uvTopLeft, quad.uvBottomRight}, .color = quad.color});
    }
    glNamedBufferSubData(m_quads.id(), 0, static_cast<GLsizeiptr>(data.size() * sizeof(GpuQuad)), data.data());
    const float viewport[4] = {static_cast<float>(width), static_cast<float>(height), 0.0f, 0.0f};
    glNamedBufferSubData(m_viewport.id(), 0, sizeof(viewport), viewport);

    glViewport(0, 0, static_cast<GLsizei>(width), static_cast<GLsizei>(height));
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_FRAMEBUFFER_SRGB);
    glEnable(GL_BLEND);
    // The opacity of the image behind is kept, so the output texture stays opaque.
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE);
    glUseProgram(program);
    glBindVertexArray(vertexArray);
    glBindBufferBase(GL_UNIFORM_BUFFER, shader_bindings::kUniformBlockUi, m_viewport.id());
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, shader_bindings::kStorageBufferUiQuads, m_quads.id());

    std::size_t first = 0;
    while (first < quads.size())
    {
        const UiQuad& head = quads[first];
        GLuint texture = head.texture.isValid() ? textureName(head.texture) : 0;
        if (texture == 0)
        {
            texture = whiteTexture;
        }
        std::size_t last = first + 1;
        while (last < quads.size() && quads[last].texture == head.texture && quads[last].smooth == head.smooth)
        {
            ++last;
        }
        glBindTextureUnit(shader_bindings::kTextureBaseColor, texture);
        glBindSampler(shader_bindings::kTextureBaseColor, (head.smooth ? m_bilinear : m_nearest).id());
        const auto count = static_cast<GLsizei>((last - first) * kVerticesPerQuad);
        glDrawArrays(GL_TRIANGLES, static_cast<GLint>(first * kVerticesPerQuad), count);
        ++drawn.drawCalls;
        drawn.triangles += (last - first) * 2;
        first = last;
    }
    glDisable(GL_BLEND);
    return drawn;
}

} // namespace rm::gl