// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-16
//  File:        Engine/Renderer/Backend/OpenGL/GLDocumentRenderer.cpp
//  Description: Draw retained RmlUi documents into persistent, mipmapped scene textures.
// =====================================================================================================================

#include "Engine/Renderer/Backend/OpenGL/GLDocumentRenderer.h"

#include "Engine/Core/Log.h"
#include "Engine/Renderer/Renderer.h"
#include "Engine/Renderer/ShaderBindings.h"

#include <algorithm>
#include <bit>
#include <limits>
#include <utility>

namespace rm::gl
{
namespace
{
constexpr auto kMovie = std::numeric_limits<Rml::TextureHandle>::max();
constexpr auto kView = kMovie - 1;
constexpr GLint kViewUniform = 5;
} // namespace

void GLDocumentRenderer::updateVideo(const TextureData& frame)
{
    constexpr uint32_t bytes = 320 * 180 * 4;
    if (frame.pixels.empty())
    {
        if (m_movie.id())
            m_textureBytes -= bytes;
        m_movie = {};
        return;
    }
    if (frame.width != 320 || frame.height != 180 || frame.pixels.size() != bytes)
        return;
    if (!m_movie.id())
    {
        m_movie = createTexture2D(320, 180, 1, GL_RGBA8, "Document video");
        glTextureParameteri(m_movie.id(), GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTextureParameteri(m_movie.id(), GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        m_textureBytes += bytes;
    }
    glTextureSubImage2D(m_movie.id(), 0, 0, 0, 320, 180, GL_RGBA, GL_UNSIGNED_BYTE, frame.pixels.data());
}

GLDocumentRenderer::GLDocumentRenderer(Renderer& renderer, GLuint white, std::function<GLuint()> program,
                                       Publish publish, ViewSource views)
    : m_renderer(renderer)
    , m_white(white)
    , m_program(std::move(program))
    , m_publish(std::move(publish))
    , m_views(std::move(views))
{
}

TextureHandle GLDocumentRenderer::begin(uint32_t slot, uint32_t width, uint32_t height)
{
    if (m_active || slot >= kSlotCount || width == 0 || height == 0 || width > kMaxDimension || height > kMaxDimension)
        return {};
    m_currentProgram = m_program();
    if (!m_currentProgram)
        return {};

    Target& target = m_slots[slot];
    if (width != target.width || height != target.height)
    {
        const auto display = m_renderer.loadShader("Lit/Display");
        if (!display)
        {
            RM_LOG_ERROR("Renderer", "Document material unavailable: {}", display.error().message);
            return {};
        }
        const GLsizei levels = std::bit_width(std::max(width, height));
        auto color = createTexture2D(width, height, levels, GL_SRGB8_ALPHA8, "Document colour");
        glTextureParameteri(color.id(), GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTextureParameteri(color.id(), GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTextureParameteri(color.id(), GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTextureParameteri(color.id(), GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        auto stencil = createTexture2D(width, height, 1, GL_STENCIL_INDEX8, "Document clips");
        GLuint id = 0;
        glCreateFramebuffers(1, &id);
        GLFramebuffer framebuffer(id);
        glNamedFramebufferTexture(id, GL_COLOR_ATTACHMENT0, color.id(), 0);
        glNamedFramebufferTexture(id, GL_STENCIL_ATTACHMENT, stencil.id(), 0);
        if (glCheckNamedFramebufferStatus(id, GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        {
            RM_LOG_ERROR("Renderer", "Document framebuffer incomplete at {}x{}", width, height);
            return {};
        }
        const GLuint colorId = color.id();
        target.texture = m_publish(target.texture, std::move(color), width, height, levels);
        if (!target.material.isValid())
        {
            const auto result = m_renderer.createMaterial(
                MaterialDesc{.shader = *display, .baseColorTexture = target.texture, .cullMode = CullMode::None});
            if (!result)
            {
                RM_LOG_ERROR("Renderer", "Document material creation failed: {}", result.error().message);
                return {};
            }
            target.material = *result;
        }
        m_textureBytes -= uint64_t{target.width} * target.height;
        m_textureBytes += uint64_t{width} * height;
        target.width = width;
        target.height = height;
        target.color = colorId;
        target.stencil = std::move(stencil);
        target.framebuffer = std::move(framebuffer);
    }

    m_active = &target;
    m_mask = 0;
    m_scissor = false;
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, target.framebuffer.id());
    glViewport(0, 0, static_cast<GLsizei>(width), static_cast<GLsizei>(height));
    glClipControl(GL_LOWER_LEFT, GL_ZERO_TO_ONE);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_STENCIL_TEST);
    glDisable(GL_PRIMITIVE_RESTART);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    // RmlUi supplies premultiplied display values. Store those bytes unchanged, then decode on material sampling.
    glDisable(GL_FRAMEBUFFER_SRGB);
    glEnable(GL_BLEND);
    glBlendEquation(GL_FUNC_ADD);
    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    constexpr GLfloat clear[4]{};
    glClearNamedFramebufferfv(target.framebuffer.id(), GL_COLOR, 0, clear);
    glBindSampler(shader_bindings::kTextureBaseColor, 0);
    glUseProgram(m_currentProgram);
    glUniform1i(kViewUniform, 0);
    m_drawingView = false;
    m_projection = glm::mat4(1.f);
    m_projection[0][0] = 2.f / static_cast<float>(width);
    m_projection[1][1] = -2.f / static_cast<float>(height);
    m_projection[3] = glm::vec4(-1.f, 1.f, 0.f, 1.f);
    SetTransform(nullptr);
    return target.texture;
}

void GLDocumentRenderer::end()
{
    if (!m_active)
        return;
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
    glBindVertexArray(0);
    glUseProgram(0);
    glBindTextureUnit(shader_bindings::kTextureBaseColor, 0);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_STENCIL_TEST);
    glStencilMask(0xff);
    glDisable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glGenerateTextureMipmap(m_active->color);
#if defined(RM_ENABLE_ASSERTS)
    m_active->ready = true;
#endif
    m_active = nullptr;
}

MaterialHandle GLDocumentRenderer::material(uint32_t slot) const
{
    return slot < kSlotCount ? m_slots[slot].material : MaterialHandle{};
}

void GLDocumentRenderer::addStats(RendererStats& stats)
{
    stats.drawCalls += std::exchange(m_calls, 0);
    stats.triangles += std::exchange(m_triangles, 0);
    stats.textureBytes += m_textureBytes;
    stats.bufferBytes += m_bufferBytes;
}

Rml::CompiledGeometryHandle GLDocumentRenderer::CompileGeometry(Rml::Span<const Rml::Vertex> vertices,
                                                                Rml::Span<const int> indices)
{
    if (!vertices.size() || !indices.size() || indices.size() > std::numeric_limits<GLsizei>::max())
        return 0;
    const auto vertexBytes = std::as_bytes(std::span(vertices.data(), vertices.size()));
    const auto indexBytes = std::as_bytes(std::span(indices.data(), indices.size()));
    auto vertexBuffer = createStaticBuffer(vertexBytes, "Document vertices");
    auto indexBuffer = createStaticBuffer(indexBytes, "Document indices");
    GLuint vao = 0;
    glCreateVertexArrays(1, &vao);
    glVertexArrayVertexBuffer(vao, 0, vertexBuffer.id(), 0, sizeof(Rml::Vertex));
    glVertexArrayElementBuffer(vao, indexBuffer.id());
    const auto attribute = [vao](GLuint index, GLint components, GLenum type, GLuint offset)
    {
        glEnableVertexArrayAttrib(vao, index);
        glVertexArrayAttribFormat(vao, index, components, type, type == GL_UNSIGNED_BYTE ? GL_TRUE : GL_FALSE, offset);
        glVertexArrayAttribBinding(vao, index, 0);
    };
    attribute(shader_bindings::kAttribPosition, 2, GL_FLOAT, offsetof(Rml::Vertex, position));
    attribute(shader_bindings::kAttribUv, 2, GL_FLOAT, offsetof(Rml::Vertex, tex_coord));
    attribute(shader_bindings::kAttribColor, 4, GL_UNSIGNED_BYTE, offsetof(Rml::Vertex, colour));
    const uint64_t bytes = vertexBytes.size() + indexBytes.size();
    m_bufferBytes += bytes;
    m_geometry.emplace(vao, Geometry{std::move(vertexBuffer), std::move(indexBuffer), GLVertexArray(vao),
                                     static_cast<GLsizei>(indices.size()), bytes});
    return vao;
}

void GLDocumentRenderer::RenderGeometry(Rml::CompiledGeometryHandle geometry, Rml::Vector2f translation,
                                        Rml::TextureHandle texture)
{
    const auto it = m_geometry.find(geometry);
    if (!m_active || it == m_geometry.end())
        return;
    const bool view = texture == kView;
    GLuint id = static_cast<GLuint>(texture);
    if (texture == kMovie)
        id = m_movie.id();
    else if (view)
    {
        id = m_view ? m_views(*m_view).texture : 0;
        if (!id)
            return;
    }
    if (view != m_drawingView)
    {
        // The rendered image is stored bottom row first and may carry scene alpha.
        glUniform1i(kViewUniform, view ? 1 : 0);
        m_drawingView = view;
    }
    glUniform2f(4, translation.x, translation.y);
    glBindTextureUnit(shader_bindings::kTextureBaseColor, id ? id : m_white);
    glBindVertexArray(it->second.vao.id());
    glDrawElements(GL_TRIANGLES, it->second.count, GL_UNSIGNED_INT, nullptr);
    ++m_calls;
    m_triangles += static_cast<uint64_t>(it->second.count) / 3;
}

void GLDocumentRenderer::ReleaseGeometry(Rml::CompiledGeometryHandle geometry)
{
    if (auto node = m_geometry.extract(geometry))
        m_bufferBytes -= node.mapped().bytes;
}

Rml::TextureHandle GLDocumentRenderer::LoadTexture(Rml::Vector2i& size, const Rml::String& path)
{
    if (path == "player.video" || path.ends_with("/player.video"))
    {
        size = {320, 180};
        return kMovie;
    }
    if (path == "guest.view" || path.ends_with("/guest.view"))
    {
        const auto image = m_view ? m_views(*m_view) : ViewImage{};
        size = image.texture ? Rml::Vector2i{static_cast<int>(image.width), static_cast<int>(image.height)}
                             : Rml::Vector2i{16, 9};
        return kView;
    }
    if (!m_imageLoader)
        return 0;
    const auto image = m_imageLoader(path);
    size = {static_cast<int>(image.width), static_cast<int>(image.height)};
    return GenerateTexture({image.pixels.data(), image.pixels.size()}, size);
}

Rml::TextureHandle GLDocumentRenderer::GenerateTexture(Rml::Span<const Rml::byte> data, Rml::Vector2i size)
{
    if (size.x <= 0 || size.y <= 0 || size.x > 4096 || size.y > 4096 ||
        data.size() != static_cast<size_t>(size.x) * size.y * 4)
        return 0;
    auto atlas =
        createTexture2D(static_cast<uint32_t>(size.x), static_cast<uint32_t>(size.y), 1, GL_RGBA8, "Document atlas");
    const GLuint id = atlas.id();
    glTextureParameteri(id, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTextureParameteri(id, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTextureParameteri(id, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTextureParameteri(id, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTextureSubImage2D(id, 0, 0, 0, size.x, size.y, GL_RGBA, GL_UNSIGNED_BYTE, data.data());
    m_atlases.emplace(id, Atlas{std::move(atlas), data.size()});
    m_textureBytes += data.size();
    return id;
}

void GLDocumentRenderer::ReleaseTexture(Rml::TextureHandle texture)
{
    if (auto node = m_atlases.extract(texture))
        m_textureBytes -= node.mapped().bytes;
}

void GLDocumentRenderer::EnableScissorRegion(bool enabled)
{
    m_scissor = enabled;
    if (enabled)
        glEnable(GL_SCISSOR_TEST);
    else
        glDisable(GL_SCISSOR_TEST);
}

void GLDocumentRenderer::SetScissorRegion(Rml::Rectanglei region)
{
    if (m_active)
        glScissor(region.Left(), static_cast<GLint>(m_active->height) - region.Bottom(), std::max(region.Width(), 0),
                  std::max(region.Height(), 0));
}

void GLDocumentRenderer::EnableClipMask(bool enabled)
{
    if (enabled)
        glEnable(GL_STENCIL_TEST);
    else
        glDisable(GL_STENCIL_TEST);
}

void GLDocumentRenderer::RenderToClipMask(Rml::ClipMaskOperation operation, Rml::CompiledGeometryHandle geometry,
                                          Rml::Vector2f translation)
{
    if (!m_active)
        return;
    glStencilMask(0xff);
    glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
    switch (operation)
    {
    case Rml::ClipMaskOperation::Set:
    case Rml::ClipMaskOperation::SetInverse:
    {
        const GLint inverse = operation == Rml::ClipMaskOperation::SetInverse ? 1 : 0;
        glDisable(GL_SCISSOR_TEST);
        glClearNamedFramebufferiv(m_active->framebuffer.id(), GL_STENCIL, 0, &inverse);
        if (m_scissor)
            glEnable(GL_SCISSOR_TEST);
        glStencilFunc(GL_ALWAYS, 1 - inverse, 0xff);
        glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
        m_mask = 1;
        break;
    }
    case Rml::ClipMaskOperation::Intersect:
        glStencilFunc(GL_EQUAL, m_mask, 0xff);
        glStencilOp(GL_KEEP, GL_KEEP, GL_INCR);
        m_mask = std::min(255, m_mask + 1);
        break;
    }
    RenderGeometry(geometry, translation, 0);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glStencilMask(0);
    glStencilFunc(GL_EQUAL, m_mask, 0xff);
    glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);
}

void GLDocumentRenderer::SetTransform(const Rml::Matrix4f* transform)
{
    if (!m_active)
        return;
    glm::mat4 matrix(1.f);
    if (transform)
    {
        for (int i = 0; i < 4; ++i)
        {
            const auto column = transform->GetColumn(i);
            matrix[i] = glm::vec4(column[0], column[1], column[2], column[3]);
        }
    }
    const glm::mat4 combined = m_projection * matrix;
    glUniformMatrix4fv(0, 1, GL_FALSE, &combined[0][0]);
}

} // namespace rm::gl
