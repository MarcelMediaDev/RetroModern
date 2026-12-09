// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Backend/OpenGL/GLRenderer.cpp
//  Description: OpenGL 4.5 implementation of rm::Renderer: function loading, device checks, debug output,
//               mesh and shader resources, and frame recording.
// =====================================================================================================================

#include "Engine/Renderer/Renderer.h"

#include "Engine/Core/Assert.h"
#include "Engine/Core/FileSystem.h"
#include "Engine/Core/Log.h"
#include "Engine/Renderer/Backend/OpenGL/GLObjects.h"
#include "Engine/Renderer/Backend/OpenGL/GLShaderCompiler.h"
#include "Engine/Renderer/ShaderBindings.h"

#include <glad/glad.h>

#include <cstddef>
#include <format>
#include <functional>
#include <span>
#include <string>
#include <unordered_map>
#include <vector>

namespace rm
{

namespace
{

struct GLMesh
{
    gl::GLVertexArray vertexArray;
    gl::GLBuffer vertexBuffer;
    gl::GLBuffer indexBuffer;
    GLsizei indexCount = 0;
};

struct StringHash
{
    using is_transparent = void;
    [[nodiscard]] std::size_t operator()(std::string_view text) const { return std::hash<std::string_view>{}(text); }
};

std::string glString(GLenum name)
{
    const GLubyte* value = glGetString(name);
    return value != nullptr ? std::string(reinterpret_cast<const char*>(value)) : std::string("unknown");
}

void APIENTRY onDebugMessage(GLenum /*source*/, GLenum type, GLuint id, GLenum severity, GLsizei /*length*/,
                             const GLchar* message, const void* /*userParam*/)
{
    switch (severity)
    {
    case GL_DEBUG_SEVERITY_HIGH:
        RM_LOG_ERROR("GL", "[{}] {}", id, message);
        break;
    case GL_DEBUG_SEVERITY_MEDIUM:
        if (type == GL_DEBUG_TYPE_ERROR)
        {
            RM_LOG_ERROR("GL", "[{}] {}", id, message);
        }
        else
        {
            RM_LOG_WARN("GL", "[{}] {}", id, message);
        }
        break;
    case GL_DEBUG_SEVERITY_LOW:
        RM_LOG_DEBUG("GL", "[{}] {}", id, message);
        break;
    default:
        RM_LOG_TRACE("GL", "[{}] {}", id, message);
        break;
    }
}

void enableDebugOutput()
{
    GLint flags = 0;
    glGetIntegerv(GL_CONTEXT_FLAGS, &flags);
    if ((flags & GL_CONTEXT_FLAG_DEBUG_BIT) == 0)
    {
        RM_LOG_WARN("Renderer", "Debug output requested but the context is not a debug context");
        return;
    }
    glEnable(GL_DEBUG_OUTPUT);
    glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
    glDebugMessageCallback(onDebugMessage, nullptr);
    glDebugMessageControl(GL_DONT_CARE, GL_DONT_CARE, GL_DEBUG_SEVERITY_NOTIFICATION, 0, nullptr, GL_FALSE);
}

} // namespace

struct Renderer::Impl
{
    RendererInfo info;
    std::filesystem::path shaderDirectory;
    std::vector<GLMesh> meshes;
    std::vector<gl::GLProgram> programs;
    std::unordered_map<std::string, ShaderHandle, StringHash, std::equal_to<>> shaderByName;
};

Result<std::unique_ptr<Renderer>> Renderer::create(const RendererDesc& desc)
{
    if (desc.loadProc == nullptr)
    {
        return makeError(ErrorCode::InvalidArgument, "Renderer requires a function loader");
    }
    if (gladLoadGLLoader(desc.loadProc) == 0)
    {
        return makeError(ErrorCode::Unsupported, "Could not load OpenGL functions; is a GL context current?");
    }

    auto impl = std::make_unique<Impl>();
    impl->shaderDirectory = desc.shaderDirectory;
    impl->info.vendor = glString(GL_VENDOR);
    impl->info.device = glString(GL_RENDERER);
    impl->info.version = glString(GL_VERSION);
    glGetIntegerv(GL_MAJOR_VERSION, &impl->info.majorVersion);
    glGetIntegerv(GL_MINOR_VERSION, &impl->info.minorVersion);

    if (GLAD_GL_VERSION_4_5 == 0)
    {
        return makeError(ErrorCode::Unsupported, "OpenGL 4.5 is required, but the driver provides {} on {}",
                         impl->info.version, impl->info.device);
    }

    if (desc.enableDebugOutput)
    {
        enableDebugOutput();
    }

    // Reverse-Z: depth range [0, 1] with 1 at the near plane; the depth buffer is cleared to 0.
    glClipControl(GL_LOWER_LEFT, GL_ZERO_TO_ONE);

    RM_LOG_INFO("Renderer", "OpenGL {} on {} ({})", impl->info.version, impl->info.device, impl->info.vendor);
    return std::make_unique<Renderer>(PrivateTag{}, std::move(impl));
}

Renderer::Renderer(PrivateTag, std::unique_ptr<Impl> impl)
    : m_impl(std::move(impl))
{
}

Renderer::~Renderer() = default;

const RendererInfo& Renderer::info() const
{
    return m_impl->info;
}

Result<ShaderHandle> Renderer::loadShader(std::string_view name)
{
    if (const auto it = m_impl->shaderByName.find(name); it != m_impl->shaderByName.end())
    {
        return it->second;
    }

    const std::filesystem::path basePath = m_impl->shaderDirectory / std::filesystem::path(name);
    std::filesystem::path vertexPath = basePath;
    vertexPath += ".vert";
    std::filesystem::path fragmentPath = basePath;
    fragmentPath += ".frag";

    const Result<std::string> vertexSource = readTextFile(vertexPath);
    if (!vertexSource)
    {
        return std::unexpected(vertexSource.error());
    }
    const Result<std::string> fragmentSource = readTextFile(fragmentPath);
    if (!fragmentSource)
    {
        return std::unexpected(fragmentSource.error());
    }

    Result<gl::GLProgram> program = gl::compileProgram(*vertexSource, *fragmentSource, name);
    if (!program)
    {
        RM_LOG_ERROR("Renderer", "{}", program.error().message);
        return std::unexpected(program.error());
    }

    const ShaderHandle handle{static_cast<uint32_t>(m_impl->programs.size())};
    m_impl->programs.push_back(std::move(*program));
    m_impl->shaderByName.emplace(std::string(name), handle);
    RM_LOG_DEBUG("Renderer", "Loaded shader '{}'", name);
    return handle;
}

Result<MeshHandle> Renderer::createMesh(const MeshData& data)
{
    if (data.vertices.empty() || data.indices.empty())
    {
        return makeError(ErrorCode::InvalidArgument, "Mesh must have at least one vertex and one index");
    }
    if (data.indices.size() % 3 != 0)
    {
        return makeError(ErrorCode::InvalidArgument, "Mesh index count {} is not a multiple of 3", data.indices.size());
    }
    for (const uint32_t index : data.indices)
    {
        if (index >= data.vertices.size())
        {
            return makeError(ErrorCode::InvalidArgument, "Mesh index {} is out of range ({} vertices)", index,
                             data.vertices.size());
        }
    }

    const uint32_t meshIndex = static_cast<uint32_t>(m_impl->meshes.size());
    GLMesh mesh;
    mesh.vertexBuffer =
        gl::createStaticBuffer(std::as_bytes(std::span(data.vertices)), std::format("Mesh {} vertices", meshIndex));
    mesh.indexBuffer =
        gl::createStaticBuffer(std::as_bytes(std::span(data.indices)), std::format("Mesh {} indices", meshIndex));
    mesh.indexCount = static_cast<GLsizei>(data.indices.size());

    GLuint vertexArray = 0;
    glCreateVertexArrays(1, &vertexArray);
    mesh.vertexArray = gl::GLVertexArray(vertexArray);
    gl::setObjectLabel(GL_VERTEX_ARRAY, vertexArray, std::format("Mesh {}", meshIndex));

    constexpr GLuint kBindingIndex = 0;
    glVertexArrayVertexBuffer(vertexArray, kBindingIndex, mesh.vertexBuffer.id(), 0, sizeof(Vertex));
    glVertexArrayElementBuffer(vertexArray, mesh.indexBuffer.id());

    glEnableVertexArrayAttrib(vertexArray, shader_bindings::kAttribPosition);
    glVertexArrayAttribFormat(vertexArray, shader_bindings::kAttribPosition, 3, GL_FLOAT, GL_FALSE,
                              offsetof(Vertex, position));
    glVertexArrayAttribBinding(vertexArray, shader_bindings::kAttribPosition, kBindingIndex);

    glEnableVertexArrayAttrib(vertexArray, shader_bindings::kAttribColor);
    glVertexArrayAttribFormat(vertexArray, shader_bindings::kAttribColor, 4, GL_FLOAT, GL_FALSE,
                              offsetof(Vertex, color));
    glVertexArrayAttribBinding(vertexArray, shader_bindings::kAttribColor, kBindingIndex);

    m_impl->meshes.push_back(std::move(mesh));
    return MeshHandle{meshIndex};
}

void Renderer::beginFrame(const FrameDesc& frame)
{
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, static_cast<GLsizei>(frame.width), static_cast<GLsizei>(frame.height));
    glClearColor(frame.clearColor.r, frame.clearColor.g, frame.clearColor.b, frame.clearColor.a);
    glClearDepth(0.0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
}

void Renderer::draw(MeshHandle mesh, ShaderHandle shader)
{
    RM_ASSERT(mesh.isValid() && mesh.index < m_impl->meshes.size(), "Invalid mesh handle");
    RM_ASSERT(shader.isValid() && shader.index < m_impl->programs.size(), "Invalid shader handle");
    if (mesh.index >= m_impl->meshes.size() || shader.index >= m_impl->programs.size())
    {
        return;
    }

    const GLMesh& gpuMesh = m_impl->meshes[mesh.index];
    glUseProgram(m_impl->programs[shader.index].id());
    glBindVertexArray(gpuMesh.vertexArray.id());
    glDrawElements(GL_TRIANGLES, gpuMesh.indexCount, GL_UNSIGNED_INT, nullptr);
}

} // namespace rm
