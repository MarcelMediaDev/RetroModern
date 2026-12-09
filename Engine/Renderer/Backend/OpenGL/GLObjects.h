// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Backend/OpenGL/GLObjects.h
//  Description: Move-only RAII owners for OpenGL objects (buffers, vertex arrays, shaders, programs, textures,
//               samplers, framebuffers, queries). Destroying the owner deletes the GL object; no other code calls
//               glDelete*.
// =====================================================================================================================

#pragma once

#include <glad/glad.h>

#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
#include <utility>

namespace rm::gl
{

void destroyBuffer(GLuint id);
void destroyVertexArray(GLuint id);
void destroyShader(GLuint id);
void destroyProgram(GLuint id);
void destroyTexture(GLuint id);
void destroySampler(GLuint id);
void destroyFramebuffer(GLuint id);
void destroyQuery(GLuint id);

template <void (*Destroy)(GLuint)>
class GLObject
{
public:
    GLObject() = default;
    explicit GLObject(GLuint id)
        : m_id(id)
    {
    }

    ~GLObject() { reset(); }

    GLObject(const GLObject&) = delete;
    GLObject& operator=(const GLObject&) = delete;

    GLObject(GLObject&& other) noexcept
        : m_id(std::exchange(other.m_id, 0))
    {
    }

    GLObject& operator=(GLObject&& other) noexcept
    {
        if (this != &other)
        {
            reset();
            m_id = std::exchange(other.m_id, 0);
        }
        return *this;
    }

    [[nodiscard]] GLuint id() const { return m_id; }
    [[nodiscard]] explicit operator bool() const { return m_id != 0; }

    void reset()
    {
        if (m_id != 0)
        {
            Destroy(m_id);
            m_id = 0;
        }
    }

private:
    GLuint m_id = 0;
};

using GLBuffer = GLObject<&destroyBuffer>;
using GLVertexArray = GLObject<&destroyVertexArray>;
using GLShader = GLObject<&destroyShader>;
using GLProgram = GLObject<&destroyProgram>;
using GLTexture = GLObject<&destroyTexture>;
using GLSampler = GLObject<&destroySampler>;
using GLFramebuffer = GLObject<&destroyFramebuffer>;
using GLQuery = GLObject<&destroyQuery>;

// Creates an immutable buffer initialised with `data` and labels it for graphics debuggers.
[[nodiscard]] GLBuffer createStaticBuffer(std::span<const std::byte> data, std::string_view label);

// Creates an uninitialised buffer of `size` bytes whose contents are updated with glNamedBufferSubData.
[[nodiscard]] GLBuffer createDynamicBuffer(std::size_t size, std::string_view label);

// Creates an immutable 2D texture with `levels` mip levels and labels it.
[[nodiscard]] GLTexture createTexture2D(uint32_t width, uint32_t height, GLsizei levels, GLenum format,
                                        std::string_view label);

// Attaches a debug label visible in tools such as RenderDoc and Nsight.
void setObjectLabel(GLenum type, GLuint id, std::string_view label);

} // namespace rm::gl
