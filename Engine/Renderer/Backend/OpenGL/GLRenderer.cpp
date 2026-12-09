// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Backend/OpenGL/GLRenderer.cpp
//  Description: OpenGL 4.5 implementation of rm::Renderer: function loading, device checks, debug output,
//               mesh and shader resources (with the error-shader fallback), uniform buffers and frame rendering.
// =====================================================================================================================

#include "Engine/Renderer/Renderer.h"

#include "Engine/Core/Assert.h"
#include "Engine/Core/FileSystem.h"
#include "Engine/Core/Log.h"
#include "Engine/Renderer/Backend/OpenGL/GLObjects.h"
#include "Engine/Renderer/Backend/OpenGL/GLShaderCompiler.h"
#include "Engine/Renderer/ShaderBindings.h"

#include <glad/glad.h>
#include <glm/gtc/matrix_inverse.hpp>

#include <algorithm>
#include <cstddef>
#include <cstring>
#include <format>
#include <functional>
#include <span>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace rm
{

namespace
{

// std140 mirrors of Shaders/Common/Frame.glsl and Shaders/Common/Object.glsl.
struct FrameUniforms
{
    glm::mat4 view;
    glm::mat4 projection;
    glm::mat4 viewProjection;
    glm::vec4 cameraPosition;
};
static_assert(sizeof(FrameUniforms) == 208);

struct ObjectUniforms
{
    glm::mat4 model;
    glm::mat4 normalMatrix;
};
static_assert(sizeof(ObjectUniforms) == 128);

// Minimal built-in shader used when a shader fails to build, so mistakes show up as magenta objects instead of
// missing ones. Kept in C++ so it works even when the shader folder is broken.
constexpr std::string_view kErrorVertexShader = R"(#version 450 core
layout(location = RM_ATTRIB_POSITION) in vec3 inPosition;
layout(std140, binding = RM_UBO_FRAME) uniform FrameData
{
    mat4 uView;
    mat4 uProjection;
    mat4 uViewProjection;
    vec4 uCameraPosition;
};
layout(std140, binding = RM_UBO_OBJECT) uniform ObjectData
{
    mat4 uModel;
    mat4 uNormalMatrix;
};
void main()
{
    gl_Position = uViewProjection * uModel * vec4(inPosition, 1.0);
}
)";

constexpr std::string_view kErrorFragmentShader = R"(#version 450 core
layout(location = 0) out vec4 outColor;
void main()
{
    outColor = vec4(1.0, 0.0, 1.0, 1.0);
}
)";

struct GLMesh
{
    gl::GLVertexArray vertexArray;
    gl::GLBuffer vertexBuffer;
    gl::GLBuffer indexBuffer;
    GLsizei indexCount = 0;
};

struct ShaderSlot
{
    // Empty when the shader failed to build; drawing then uses the error program.
    gl::GLProgram program;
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

Result<gl::GLProgram> buildProgram(std::string_view vertexSource, std::string_view fragmentSource,
                                   std::string_view name, const gl::ShaderIncludeLoader& loadInclude)
{
    Result<gl::PreprocessedShader> vertex =
        gl::preprocessShader(vertexSource, std::format("{}.vert", name), loadInclude);
    if (!vertex)
    {
        return std::unexpected(vertex.error());
    }
    Result<gl::PreprocessedShader> fragment =
        gl::preprocessShader(fragmentSource, std::format("{}.frag", name), loadInclude);
    if (!fragment)
    {
        return std::unexpected(fragment.error());
    }
    return gl::compileProgram(*vertex, *fragment, name);
}

void addVertexAttribute(GLuint vertexArray, GLuint location, GLint components, std::size_t offset, GLuint bindingIndex)
{
    glEnableVertexArrayAttrib(vertexArray, location);
    glVertexArrayAttribFormat(vertexArray, location, components, GL_FLOAT, GL_FALSE, static_cast<GLuint>(offset));
    glVertexArrayAttribBinding(vertexArray, location, bindingIndex);
}

std::size_t alignUp(std::size_t value, std::size_t alignment)
{
    return (value + alignment - 1) / alignment * alignment;
}

} // namespace

struct Renderer::Impl
{
    RendererInfo info;
    std::filesystem::path shaderDirectory;
    std::vector<GLMesh> meshes;
    std::vector<ShaderSlot> shaders;
    std::unordered_map<std::string, ShaderHandle, StringHash, std::equal_to<>> shaderByName;
    gl::GLProgram errorProgram;

    gl::GLBuffer frameUniforms;
    gl::GLBuffer objectUniforms;
    std::size_t objectUniformCapacity = 0;
    std::size_t objectUniformStride = 0;

    // Reused every frame so steady-state rendering does not allocate.
    std::vector<uint32_t> drawOrder;
    std::vector<std::byte> objectUniformData;

    [[nodiscard]] bool isValid(const DrawItem& item) const
    {
        return item.mesh.isValid() && item.mesh.index < meshes.size() && item.shader.isValid() &&
               item.shader.index < shaders.size();
    }

    [[nodiscard]] GLuint programFor(ShaderHandle shader) const
    {
        const gl::GLProgram& program = shaders[shader.index].program;
        return program ? program.id() : errorProgram.id();
    }

    void reserveObjectUniforms(std::size_t drawCount)
    {
        const std::size_t required = drawCount * objectUniformStride;
        if (required <= objectUniformCapacity)
        {
            return;
        }
        objectUniformCapacity = std::max({required, objectUniformCapacity * 2, objectUniformStride * 64});
        objectUniforms = gl::createDynamicBuffer(objectUniformCapacity, "Object uniforms");
    }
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

    const gl::ShaderIncludeLoader noIncludes = [](std::string_view path) -> Result<std::string>
    { return makeError(ErrorCode::NotFound, "the error shader cannot include '{}'", path); };
    Result<gl::GLProgram> errorProgram =
        buildProgram(kErrorVertexShader, kErrorFragmentShader, "Built-in/Error", noIncludes);
    if (!errorProgram)
    {
        return makeError(ErrorCode::Internal, "Built-in error shader failed: {}", errorProgram.error().message);
    }
    impl->errorProgram = std::move(*errorProgram);

    GLint uniformAlignment = 0;
    glGetIntegerv(GL_UNIFORM_BUFFER_OFFSET_ALIGNMENT, &uniformAlignment);
    impl->objectUniformStride =
        alignUp(sizeof(ObjectUniforms), static_cast<std::size_t>(std::max(uniformAlignment, 1)));
    impl->frameUniforms = gl::createDynamicBuffer(sizeof(FrameUniforms), "Frame uniforms");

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

    const gl::ShaderIncludeLoader loadInclude = [this](std::string_view path)
    { return readTextFile(m_impl->shaderDirectory / std::filesystem::path(path)); };

    ShaderSlot slot;
    if (Result<gl::GLProgram> program = buildProgram(*vertexSource, *fragmentSource, name, loadInclude))
    {
        slot.program = std::move(*program);
        RM_LOG_DEBUG("Renderer", "Loaded shader '{}'", name);
    }
    else
    {
        RM_LOG_ERROR("Renderer", "{}\nShader '{}' will draw with the error shader (magenta).", program.error().message,
                     name);
    }

    const ShaderHandle handle{static_cast<uint32_t>(m_impl->shaders.size())};
    m_impl->shaders.push_back(std::move(slot));
    m_impl->shaderByName.emplace(std::string(name), handle);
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
    addVertexAttribute(vertexArray, shader_bindings::kAttribPosition, 3, offsetof(Vertex, position), kBindingIndex);
    addVertexAttribute(vertexArray, shader_bindings::kAttribNormal, 3, offsetof(Vertex, normal), kBindingIndex);
    addVertexAttribute(vertexArray, shader_bindings::kAttribUv, 2, offsetof(Vertex, uv), kBindingIndex);
    addVertexAttribute(vertexArray, shader_bindings::kAttribColor, 4, offsetof(Vertex, color), kBindingIndex);

    m_impl->meshes.push_back(std::move(mesh));
    return MeshHandle{meshIndex};
}

void Renderer::render(const FrameView& frame)
{
    Impl& impl = *m_impl;

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, static_cast<GLsizei>(frame.width), static_cast<GLsizei>(frame.height));
    glDepthMask(GL_TRUE);
    glClearColor(frame.clearColor.r, frame.clearColor.g, frame.clearColor.b, frame.clearColor.a);
    glClearDepth(0.0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
    if (frame.width == 0 || frame.height == 0)
    {
        return;
    }

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_GREATER);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);

    const float aspectRatio = static_cast<float>(frame.width) / static_cast<float>(frame.height);
    const glm::mat4 view = frame.camera.viewMatrix();
    const glm::mat4 projection = frame.camera.projectionMatrix(aspectRatio);
    const FrameUniforms frameUniforms{view, projection, projection * view, glm::vec4(frame.camera.position, 1.0f)};
    glNamedBufferSubData(impl.frameUniforms.id(), 0, sizeof(FrameUniforms), &frameUniforms);
    glBindBufferBase(GL_UNIFORM_BUFFER, shader_bindings::kUniformBlockFrame, impl.frameUniforms.id());

    impl.drawOrder.clear();
    for (uint32_t index = 0; index < frame.draws.size(); ++index)
    {
        const bool valid = impl.isValid(frame.draws[index]);
        RM_ASSERT(valid, "Draw item has an invalid mesh or shader handle");
        if (valid)
        {
            impl.drawOrder.push_back(index);
        }
    }
    if (impl.drawOrder.empty())
    {
        return;
    }
    std::ranges::sort(impl.drawOrder, {}, [&frame](uint32_t index)
                      { return std::pair(frame.draws[index].shader.index, frame.draws[index].mesh.index); });

    impl.reserveObjectUniforms(impl.drawOrder.size());
    impl.objectUniformData.resize(impl.drawOrder.size() * impl.objectUniformStride);
    for (std::size_t slot = 0; slot < impl.drawOrder.size(); ++slot)
    {
        const glm::mat4& model = frame.draws[impl.drawOrder[slot]].transform;
        const ObjectUniforms object{model, glm::mat4(glm::inverseTranspose(glm::mat3(model)))};
        std::memcpy(impl.objectUniformData.data() + slot * impl.objectUniformStride, &object, sizeof(object));
    }
    glNamedBufferSubData(impl.objectUniforms.id(), 0, static_cast<GLsizeiptr>(impl.objectUniformData.size()),
                         impl.objectUniformData.data());

    GLuint currentProgram = 0;
    for (std::size_t slot = 0; slot < impl.drawOrder.size(); ++slot)
    {
        const DrawItem& item = frame.draws[impl.drawOrder[slot]];
        const GLuint program = impl.programFor(item.shader);
        if (program != currentProgram)
        {
            glUseProgram(program);
            currentProgram = program;
        }
        const GLMesh& mesh = impl.meshes[item.mesh.index];
        glBindVertexArray(mesh.vertexArray.id());
        glBindBufferRange(GL_UNIFORM_BUFFER, shader_bindings::kUniformBlockObject, impl.objectUniforms.id(),
                          static_cast<GLintptr>(slot * impl.objectUniformStride), sizeof(ObjectUniforms));
        glDrawElements(GL_TRIANGLES, mesh.indexCount, GL_UNSIGNED_INT, nullptr);
    }
}

} // namespace rm
