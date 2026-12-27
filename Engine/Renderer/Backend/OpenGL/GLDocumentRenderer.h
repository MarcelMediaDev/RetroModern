// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-16
//  File:        Engine/Renderer/Backend/OpenGL/GLDocumentRenderer.h
//  Description: RmlUi geometry, atlas and clip-mask storage in the OpenGL backend.
// =====================================================================================================================

#pragma once

#include "Engine/Renderer/Backend/OpenGL/GLObjects.h"
#include "Engine/Renderer/DocumentRenderer.h"

#include <RmlUi/Core/RenderInterface.h>

#include <array>
#include <functional>
#include <unordered_map>

namespace rm
{
class Renderer;
}

namespace rm::gl
{

class GLDocumentRenderer final : public DocumentRenderer, private Rml::RenderInterface
{
public:
    using Publish = std::function<TextureHandle(TextureHandle, GLTexture, uint32_t, uint32_t, GLsizei)>;
    struct ViewImage
    {
        GLuint texture = 0;
        uint32_t width = 0;
        uint32_t height = 0;
    };
    using ViewSource = std::function<ViewImage(uint32_t)>;
    GLDocumentRenderer(Renderer& renderer, GLuint white, std::function<GLuint()> program, Publish publish,
                       ViewSource views);

    Rml::RenderInterface& interface() override { return *this; }
    void setImageLoader(ImageLoader loader) override
    {
        m_imageLoader = loader;
#if defined(RM_ENABLE_ASSERTS)
        // The textures persist across worlds. Do not expose the previous world's screens.
        if (!loader)
        {
            for (auto& slot : m_slots)
                slot.ready = false;
        }
#endif
    }
#if defined(RM_ENABLE_ASSERTS)
    [[nodiscard]] ViewImage captureSource(uint32_t slot) const
    {
        if (slot >= m_slots.size() || !m_slots[slot].ready || &m_slots[slot] == m_active)
            return {};
        const auto& source = m_slots[slot];
        return {source.color, source.width, source.height};
    }
#endif
    void updateVideo(const TextureData& frame) override;
    void setView(std::optional<uint32_t> target) override { m_view = target; }
    TextureHandle begin(uint32_t slot, uint32_t width, uint32_t height) override;
    void end() override;
    MaterialHandle material(uint32_t slot) const override;
    void addStats(RendererStats& stats);

private:
    Rml::CompiledGeometryHandle CompileGeometry(Rml::Span<const Rml::Vertex> vertices,
                                                Rml::Span<const int> indices) override;
    void RenderGeometry(Rml::CompiledGeometryHandle geometry, Rml::Vector2f translation,
                        Rml::TextureHandle texture) override;
    void ReleaseGeometry(Rml::CompiledGeometryHandle geometry) override;
    ImageLoader m_imageLoader = nullptr;
    Rml::TextureHandle LoadTexture(Rml::Vector2i& size, const Rml::String& path) override;
    Rml::TextureHandle GenerateTexture(Rml::Span<const Rml::byte> data, Rml::Vector2i size) override;
    void ReleaseTexture(Rml::TextureHandle texture) override;
    void EnableScissorRegion(bool enabled) override;
    void SetScissorRegion(Rml::Rectanglei region) override;
    void EnableClipMask(bool enabled) override;
    void RenderToClipMask(Rml::ClipMaskOperation operation, Rml::CompiledGeometryHandle geometry,
                          Rml::Vector2f translation) override;
    void SetTransform(const Rml::Matrix4f* transform) override;

    struct Target
    {
        uint32_t width = 0;
        uint32_t height = 0;
#if defined(RM_ENABLE_ASSERTS)
        bool ready = false;
#endif
        GLuint color = 0; // Renderer holds the owning texture for material binding.
        TextureHandle texture;
        MaterialHandle material;
        GLTexture stencil;
        GLFramebuffer framebuffer;
    };
    struct Geometry
    {
        GLBuffer vertices;
        GLBuffer indices;
        GLVertexArray vao;
        GLsizei count;
        uint64_t bytes;
    };
    struct Atlas
    {
        GLTexture texture;
        uint64_t bytes;
    };

    Renderer& m_renderer;
    GLuint m_white;
    std::function<GLuint()> m_program;
    Publish m_publish;
    ViewSource m_views;
    std::optional<uint32_t> m_view;
    std::array<Target, kSlotCount> m_slots{};
    Target* m_active = nullptr;
    GLuint m_currentProgram = 0;
    bool m_drawingView = false;
    GLTexture m_movie;
    GLint m_mask = 0;
    bool m_scissor = false;
    glm::mat4 m_projection{1.f};
    std::unordered_map<Rml::CompiledGeometryHandle, Geometry> m_geometry;
    std::unordered_map<Rml::TextureHandle, Atlas> m_atlases;
    uint64_t m_bufferBytes = 0;
    uint64_t m_textureBytes = 0;
    uint32_t m_calls = 0;
    uint64_t m_triangles = 0;
};

} // namespace rm::gl
