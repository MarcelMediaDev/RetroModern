// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Backend/OpenGL/GLObjects.cpp
//  Description: Deletion functions, buffer creation and debug labelling for the OpenGL RAII owners.
// =====================================================================================================================

#include "Engine/Renderer/Backend/OpenGL/GLObjects.h"

#include <string>

namespace rm::gl
{

void destroyBuffer(GLuint id)
{
    glDeleteBuffers(1, &id);
}

void destroyVertexArray(GLuint id)
{
    glDeleteVertexArrays(1, &id);
}

void destroyShader(GLuint id)
{
    glDeleteShader(id);
}

void destroyProgram(GLuint id)
{
    glDeleteProgram(id);
}

void destroyTexture(GLuint id)
{
    glDeleteTextures(1, &id);
}

void destroySampler(GLuint id)
{
    glDeleteSamplers(1, &id);
}

void destroyFramebuffer(GLuint id)
{
    glDeleteFramebuffers(1, &id);
}

GLBuffer createStaticBuffer(std::span<const std::byte> data, std::string_view label)
{
    GLuint id = 0;
    glCreateBuffers(1, &id);
    glNamedBufferStorage(id, static_cast<GLsizeiptr>(data.size()), data.data(), 0);
    setObjectLabel(GL_BUFFER, id, label);
    return GLBuffer(id);
}

GLBuffer createDynamicBuffer(std::size_t size, std::string_view label)
{
    GLuint id = 0;
    glCreateBuffers(1, &id);
    glNamedBufferStorage(id, static_cast<GLsizeiptr>(size), nullptr, GL_DYNAMIC_STORAGE_BIT);
    setObjectLabel(GL_BUFFER, id, label);
    return GLBuffer(id);
}

void setObjectLabel(GLenum type, GLuint id, std::string_view label)
{
    const std::string text(label);
    glObjectLabel(type, id, static_cast<GLsizei>(text.size()), text.c_str());
}

} // namespace rm::gl
