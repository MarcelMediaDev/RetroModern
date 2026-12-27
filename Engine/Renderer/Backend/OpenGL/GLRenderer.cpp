// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Backend/OpenGL/GLRenderer.cpp
//  Description: OpenGL 4.5 implementation of rm::Renderer: function loading, device checks, debug output,
//               mesh, shader (with the error-shader fallback and hot reload), texture and material resources, uniform
//               buffers, the sRGB / float-depth scene target, the light list, frame rendering (shadow maps, opaque
//               draws, debug views, sky, floor grid, retro colour pass, present) and frame statistics.
// =====================================================================================================================

#include "Engine/Renderer/Renderer.h"

#include "Engine/Core/Assert.h"
#include "Engine/Core/FileSystem.h"
#include "Engine/Core/Log.h"
#include "Engine/Renderer/Backend/OpenGL/GLDocumentRenderer.h"
#include "Engine/Renderer/Backend/OpenGL/GLFrameTimer.h"
#include "Engine/Renderer/Backend/OpenGL/GLObjects.h"
#include "Engine/Renderer/Backend/OpenGL/GLShaderCompiler.h"
#include "Engine/Renderer/Backend/OpenGL/GLShadowMaps.h"
#include "Engine/Renderer/Backend/OpenGL/GLUiPass.h"
#include "Engine/Renderer/RetroColor.h"
#include "Engine/Renderer/ShaderBindings.h"
#include "Engine/Renderer/Sky.h"
#include "Engine/Renderer/UpscaleLayout.h"

#include <glad/glad.h>
#include <emmintrin.h>
#include <glm/geometric.hpp>
#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_inverse.hpp>
#include <glm/matrix.hpp>
#include <glm/vector_relational.hpp>

#include <algorithm>
#include <array>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <format>
#include <functional>
#include <initializer_list>
#include <limits>
#include <span>
#include <string>
#include <optional>
#include <tuple>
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
    glm::vec4 sunDirection;
    glm::vec4 sunColor;
    glm::vec4 ambientColor;
    // x = snap grid in internal pixels, y = vertex precision in metres, z = affine amount, w = depth precision
    glm::vec4 retroVertex;
    glm::vec4 internalSize;
    glm::vec4 retroColor; // x = colour steps per channel (0 = pass off), y = dithering
    glm::vec4 fogColor;   // rgb = linear colour, a = sky amount
    glm::vec4 fogRange;   // x = start, y = end, z = 1 when on
};
static_assert(sizeof(FrameUniforms) == 336);

struct ObjectUniforms
{
    glm::mat4 model;
    glm::mat4 normalMatrix;
    glm::vec4 groundMask;
};
static_assert(sizeof(ObjectUniforms) == 144);

// std140 mirror of Shaders/Common/Material.glsl.
struct MaterialUniforms
{
    glm::vec4 baseColor;
};
static_assert(sizeof(MaterialUniforms) == 16);

// std140 mirror of Shaders/Common/Grid.glsl.
struct GridUniforms
{
    glm::vec4 minorColor;
    glm::vec4 majorColor;
    float cellSize;
    float majorEvery;
    float fadeDistance;
    float padding;
};
static_assert(sizeof(GridUniforms) == 48);

// std140 mirror of Shaders/Common/Sky.glsl.
struct SkyUniforms
{
    glm::mat4 inverseViewProjection;
    float sunIntensity;
    float haze;
    float exposure;
    float padding;
};
static_assert(sizeof(SkyUniforms) == 80);

// std140 mirror of Shaders/Common/Lights.glsl.
struct LightUniforms
{
    glm::vec4 positionRange;
    glm::vec4 directionType;
    glm::vec4 color;
    glm::vec4 spotCosines;
};
struct LightsUniforms
{
    std::array<LightUniforms, kMaxLights> lights;
    int32_t count;
    int32_t lightingMode;
    int32_t padding[2];
};
static_assert(sizeof(LightsUniforms) == kMaxLights * 64 + 16);
static_assert(kMaxLights == 16, "Shaders/Common/Lights.glsl declares kMaxLights = 16");
static_assert(static_cast<int>(LightType::Directional) == 0 && static_cast<int>(LightType::Point) == 1 &&
                  static_cast<int>(LightType::Spot) == 2,
              "Light type values are mirrored in Shaders/Common/Lights.glsl");
static_assert(static_cast<int>(LightingMode::PerPixel) == 0 && static_cast<int>(LightingMode::PerVertex) == 1,
              "Lighting mode values are mirrored in Shaders/Common/Lights.glsl");

// std140 mirror of Shaders/Common/DebugView.glsl.
struct DebugUniforms
{
    int32_t view;
    int32_t padding[3];
};
static_assert(sizeof(DebugUniforms) == 16);
static_assert(static_cast<int>(DebugView::Wireframe) == 1 && static_cast<int>(DebugView::Normals) == 2 &&
                  static_cast<int>(DebugView::Uvs) == 3 && static_cast<int>(DebugView::Depth) == 4 &&
                  static_cast<int>(DebugView::LightingOnly) == 5 && static_cast<int>(DebugView::Shadows) == 6,
              "Debug view values are mirrored in Shaders/Common/DebugView.glsl");

constexpr std::string_view kGridShaderName = "Environment/Grid";
constexpr std::string_view kSkyShaderName = "Environment/Sky";
constexpr std::string_view kShadowShaderName = "Shadow/Depth";
constexpr std::string_view kDebugShaderName = "Debug/View";
constexpr std::string_view kRetroColorShaderName = "Post/RetroColor";
constexpr std::string_view kUiShaderName = "Ui/Quad";

// Background of the data debug views (linear).
constexpr glm::vec4 kDebugBackground{0.02f, 0.02f, 0.02f, 1.0f};

constexpr uint32_t kMinShadowResolution = 256;
constexpr uint32_t kMaxShadowResolution = 8192;

// Light used when the frame has no sky: white, from above and slightly to the side.
constexpr glm::vec3 kNeutralSunDirection{0.4f, 1.0f, 0.3f}; // normalised before use
constexpr float kNeutralSunColor = 5.0f;
constexpr float kNeutralAmbientColor = 1.0f;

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

// Index ranges preserve triangle order, including transparent surfaces. A single word per
// instance is enough to reuse the camera decision across the colour and wireframe passes.
constexpr uint64_t kEntireMesh = ~uint64_t{0};
constexpr std::size_t kMaxRanges = 64;
struct IndexRange
{
    glm::vec3 centre;
    glm::vec3 extent;
    GLsizei first;
    GLsizei count;
};

struct GLMesh
{
    gl::GLVertexArray vertexArray;
    gl::GLBuffer vertexBuffer;
    gl::GLBuffer indexBuffer;
    GLsizei indexCount = 0;
    uint64_t bytes = 0;
    // The box around the vertices, for culling.
    glm::vec3 boundsMin{0.0f};
    glm::vec3 boundsMax{0.0f};
    std::vector<IndexRange> ranges;
    std::vector<glm::vec3> positions;
    std::vector<uint32_t> indices;
};

// OpenGL DrawElementsIndirectCommand layout. firstIndex is an index, not a byte offset.
struct IndexedCommand
{
    GLuint count;
    GLuint instanceCount = 1;
    GLuint firstIndex;
    GLint baseVertex = 0;
    GLuint baseInstance = 0;
};
static_assert(sizeof(IndexedCommand) == 20);

struct CommandSpan
{
    std::size_t offset = 0;
    GLsizei count = 0;
    GLsizei indices = 0;
};

// Both submission paths must draw exactly the same runs in the same order.
template <typename Emit>
void forVisibleRuns(const GLMesh& mesh, uint64_t visible, Emit emit)
{
    if (visible == kEntireMesh)
    {
        emit(0, mesh.indexCount);
        return;
    }
    while (visible)
    {
        const auto first = static_cast<std::size_t>(std::countr_zero(visible));
        const auto last = first + std::countr_one(visible >> first) - 1;
        const auto& end = mesh.ranges[last];
        const auto begin = mesh.ranges[first].first;
        emit(begin, end.first + end.count - begin);
        visible = last == kMaxRanges - 1 ? 0 : visible & (kEntireMesh << (last + 1));
    }
}

// Project once per vertex. The four lanes hold x, y and the distances from the
// opposite two edges. The maximum over three vertices gives all four bounds.
// SSE2 is baseline on x64. Each pixel is sampled at n + 0.5, with 1/8 pixel
// extra slack on both sides to cover rasterizer rounding and ties.
struct ScreenPoint
{
    __m128 edges;
};

struct SampleGrid
{
    static constexpr float kNearGuard = 65536.0f;
    static constexpr float kBehind = 131072.0f;

    __m128 col0, col1, col2, col3;
    __m128 scale, bias;
    __m128i size;

    SampleGrid(const glm::mat4& m, float width, float height)
        : col0(_mm_loadu_ps(&m[0].x)), col1(_mm_loadu_ps(&m[1].x)),
          col2(_mm_loadu_ps(&m[2].x)), col3(_mm_loadu_ps(&m[3].x)),
          scale(_mm_setr_ps(width * .5f, height * .5f, -width * .5f, -height * .5f)),
          bias(_mm_add_ps(_mm_set1_ps(0.626f), _mm_movelh_ps(scale, scale))),
          size(_mm_cvttps_epi32(_mm_setr_ps(width, height, width, height)))
    {
    }

    ScreenPoint project(const glm::vec3& p) const
    {
        const auto xy = _mm_add_ps(_mm_mul_ps(col0, _mm_set1_ps(p.x)), _mm_mul_ps(col1, _mm_set1_ps(p.y)));
        const auto clip = _mm_add_ps(xy, _mm_add_ps(_mm_mul_ps(col2, _mm_set1_ps(p.z)), col3));
        const auto w = _mm_shuffle_ps(clip, clip, _MM_SHUFFLE(3, 3, 3, 3));
        // Separate definite rejections from the near-plane guard. A large mesh can wrap
        // behind the camera even when its bounding box and most ranges intersect the view.
        if (_mm_cvtss_f32(w) <= 0.01f)
            return {_mm_set1_ps(_mm_cvtss_f32(w) < -0.01f ? kBehind : kNearGuard)};
        const auto ndc = _mm_div_ps(_mm_movelh_ps(clip, clip), w);
        return {_mm_add_ps(_mm_mul_ps(ndc, scale), bias)};
    }

    bool coversSample(ScreenPoint a, ScreenPoint b, ScreenPoint c, bool backface) const
    {
        const auto bounds = _mm_max_ps(a.edges, _mm_max_ps(b.edges, c.edges));
        // Only sentinel points have all four lanes large together. Keep straddling
        // triangles intact for hardware clipping, including double-sided materials.
        if (_mm_movemask_ps(_mm_cmpge_ps(bounds, _mm_set1_ps(kNearGuard))) != 0)
        {
            const auto minimum = _mm_min_ps(a.edges, _mm_min_ps(b.edges, c.edges));
            return _mm_movemask_ps(_mm_cmpge_ps(minimum, _mm_set1_ps(kBehind))) != 0xf;
        }
        const auto cells = _mm_cvttps_epi32(bounds);
        const auto flipped = _mm_shuffle_epi32(cells, _MM_SHUFFLE(1, 0, 3, 2));
        // Positive counts from both sides must overlap on at least one pixel in each axis.
        const auto overlap = _mm_cmpgt_epi32(_mm_add_epi32(cells, flipped), size);
        const auto inside = _mm_and_si128(overlap, _mm_cmpgt_epi32(cells, _mm_setzero_si128()));
        const bool onGrid = _mm_movemask_epi8(inside) == 0xffff;
        if (!backface)
            return onGrid;
        const auto d = _mm_sub_ps(b.edges, a.edges);
        const auto e = _mm_sub_ps(c.edges, a.edges);
        const auto products = _mm_mul_ps(d, _mm_shuffle_ps(e, e, _MM_SHUFFLE(2, 3, 0, 1)));
        const auto mask = _mm_set1_ps(-0.0f);
        const auto erosion = _mm_add_ps(_mm_andnot_ps(mask, d), _mm_andnot_ps(mask, e));
        const float area = _mm_cvtss_f32(products) - _mm_cvtss_f32(_mm_shuffle_ps(products, products, 1));
        const float slack = _mm_cvtss_f32(erosion) + _mm_cvtss_f32(_mm_shuffle_ps(erosion, erosion, 1));
        return onGrid & (area >= -0.25f * (slack + 1));
    }
};

struct GLTextureSlot
{
    gl::GLTexture texture;
    // An RGBA8 view of an sRGB texture, so UI code samples its stored bytes; empty for other textures.
    gl::GLTexture preview;
    uint64_t bytes = 0;
    bool document = false;
};

struct WatchedFile
{
    std::filesystem::path path;
    std::optional<size_t> content;
};

std::optional<size_t> fingerprint(const Result<std::string>& source)
{
    if (!source)
    {
        return std::nullopt;
    }
    return std::hash<std::string>{}(*source);
}

bool anyChanged(std::span<const WatchedFile> files)
{
    return std::ranges::any_of(files, [](const WatchedFile& file)
                               { return fingerprint(readTextFile(file.path)) != file.content; });
}

// Record precisely the bytes passed to the compiler, including a distinct missing-file state.
Result<std::string> readWatched(const std::filesystem::path& path, std::vector<WatchedFile>& files)
{
    auto source = readTextFile(path);
    files.push_back(WatchedFile{.path = path, .content = fingerprint(source)});
    return source;
}

std::filesystem::path stagePath(const std::filesystem::path& directory, std::string_view name, std::string_view stage)
{
    std::filesystem::path path = directory / std::filesystem::path(name);
    path += stage;
    return path;
}

struct ShaderSlot
{
    // Empty when the shader failed to build; drawing then uses the error program.
    gl::GLProgram program;
    // See ShaderPrograms::retroDepthProgram.
    gl::GLProgram retroDepthProgram;
    std::string name;
    // Every file the last build read or tried to read.
    std::vector<WatchedFile> files;
};

struct LazyShader
{
    ShaderHandle handle;
    bool unavailable = false;
    // The stage files as they were when loading failed.
    std::vector<WatchedFile> missingFiles;
};

struct GLMaterial
{
    MaterialDesc desc;
    gl::GLBuffer uniforms;
};

// Offscreen colour (sRGB) + 32-bit float depth target the scene is drawn into, sized to the frame.
struct SceneTarget
{
    gl::GLFramebuffer particleTarget; // Shares colour only so the depth attachment can be sampled.
    gl::GLFramebuffer framebuffer;
    gl::GLTexture color;
    gl::GLTexture depth;
    GLsizei levels = 1;
    uint32_t width = 0;
    uint32_t height = 0;
};

// Display-encoded RGBA8 image: the retro colour pass's result (sized like the scene target) or the frame's output
// texture (sized like the frame). Created on first use.
struct ColorTarget
{
    gl::GLFramebuffer framebuffer;
    gl::GLTexture color;
    uint32_t width = 0;
    uint32_t height = 0;
};

// Everything one FrameView::target keeps between frames. Created on its first frame (target 0 with the renderer).
struct ViewTargets
{
    SceneTarget scene;
    ColorTarget post;
    ColorTarget output;
    gl::GLFrameTimer frameTimer;
    RendererStats stats;
};

GLsizei mipLevelCount(const TextureData& data)
{
    return static_cast<GLsizei>(std::bit_width(std::max(data.width, data.height)));
}

void addVertexAttribute(GLuint vertexArray, GLuint location, GLint components, std::size_t offset, GLuint bindingIndex)
{
    glEnableVertexArrayAttrib(vertexArray, location);
    glVertexArrayAttribFormat(vertexArray, location, components, GL_FLOAT, GL_FALSE, static_cast<GLuint>(offset));
    glVertexArrayAttribBinding(vertexArray, location, bindingIndex);
}

Result<void> validateMesh(const MeshData& data)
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
    return {};
}

// `data` must already be validated.
GLMesh uploadMesh(const MeshData& data, uint32_t meshIndex)
{
    GLMesh mesh;
    mesh.vertexBuffer =
        gl::createStaticBuffer(std::as_bytes(std::span(data.vertices)), std::format("Mesh {} vertices", meshIndex));
    mesh.indexBuffer =
        gl::createStaticBuffer(std::as_bytes(std::span(data.indices)), std::format("Mesh {} indices", meshIndex));
    mesh.indexCount = static_cast<GLsizei>(data.indices.size());
    if (mesh.indexCount >= 3 * 128)
    {
        mesh.positions.reserve(data.vertices.size());
        for (const auto& vertex : data.vertices)
            mesh.positions.push_back(vertex.position);
        mesh.indices = data.indices;
    }
    mesh.bytes = data.vertices.size() * sizeof(Vertex) + data.indices.size() * sizeof(uint32_t);
    if (!data.vertices.empty())
    {
        mesh.boundsMin = mesh.boundsMax = data.vertices.front().position;
        for (const Vertex& vertex : data.vertices)
        {
            mesh.boundsMin = glm::min(mesh.boundsMin, vertex.position);
            mesh.boundsMax = glm::max(mesh.boundsMax, vertex.position);
        }
    }

    // Only subdivide substantial meshes. Existing index buffers stay untouched.
    constexpr std::size_t kTrianglesPerRange = 128;
    const auto triangles = data.indices.size() / 3;
    if (triangles >= 3 * kTrianglesPerRange)
    {
        const auto step = 3 * std::max(kTrianglesPerRange, (triangles + kMaxRanges - 1) / kMaxRanges);
        mesh.ranges.reserve((data.indices.size() + step - 1) / step);
        for (std::size_t first = 0; first < data.indices.size(); first += step)
        {
            const auto end = std::min(first + step, data.indices.size());
            auto lo = data.vertices[data.indices[first]].position;
            auto hi = lo;
            for (auto i = first + 1; i < end; ++i)
            {
                const auto& position = data.vertices[data.indices[i]].position;
                lo = glm::min(lo, position);
                hi = glm::max(hi, position);
            }
            mesh.ranges.push_back({(lo + hi) * 0.5f, (hi - lo) * 0.5f, static_cast<GLsizei>(first),
                                   static_cast<GLsizei>(end - first)});
        }
    }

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
    return mesh;
}

Result<void> validateTexture(const TextureData& data, uint32_t maxSize)
{
    if (data.width == 0 || data.height == 0 || data.width > maxSize || data.height > maxSize)
    {
        return makeError(ErrorCode::InvalidArgument, "Texture size {}x{} must be between 1 and {} on each side",
                         data.width, data.height, maxSize);
    }
    const std::size_t expectedBytes = static_cast<std::size_t>(data.width) * data.height * 4;
    if (data.pixels.size() != expectedBytes)
    {
        return makeError(ErrorCode::InvalidArgument, "Texture {}x{} needs {} bytes of RGBA8 pixels but has {}",
                         data.width, data.height, expectedBytes, data.pixels.size());
    }
    return {};
}

// `data` must already be validated (non-zero size, matching pixel count).
gl::GLTexture uploadTexture(const TextureData& data, std::string_view label)
{
    const GLsizei levels = mipLevelCount(data);
    gl::GLTexture texture =
        gl::createTexture2D(data.width, data.height, levels, data.srgb ? GL_SRGB8_ALPHA8 : GL_RGBA8, label);
    // Tightly packed rows, whatever other code on the context set.
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    glPixelStorei(GL_UNPACK_SKIP_ROWS, 0);
    glPixelStorei(GL_UNPACK_SKIP_PIXELS, 0);
    glTextureSubImage2D(texture.id(), 0, 0, 0, static_cast<GLsizei>(data.width), static_cast<GLsizei>(data.height),
                        GL_RGBA, GL_UNSIGNED_BYTE, data.pixels.data());
    glGenerateTextureMipmap(texture.id());
    return texture;
}

void applyCullMode(CullMode mode)
{
    switch (mode)
    {
    case CullMode::Back:
        glEnable(GL_CULL_FACE);
        glCullFace(GL_BACK);
        return;
    case CullMode::None:
        glDisable(GL_CULL_FACE);
        return;
    }
}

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

struct ShaderPrograms
{
    gl::GLProgram program;
    // Built with RM_RETRO_DEPTH defined, for frames with depth precision; empty when the fragment stage does not
    // mention RM_RETRO_DEPTH. Kept separate so the normal program keeps early depth testing.
    gl::GLProgram retroDepthProgram;
};

constexpr std::string_view kRetroDepthDefine = "RM_RETRO_DEPTH";

Result<ShaderPrograms> buildProgram(std::string_view vertexSource, std::string_view fragmentSource,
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
    Result<gl::GLProgram> program = gl::compileProgram(*vertex, *fragment, name);
    if (!program)
    {
        return std::unexpected(program.error());
    }
    ShaderPrograms programs{.program = std::move(*program), .retroDepthProgram = {}};
    if (fragment->source.contains(kRetroDepthDefine))
    {
        // The preprocessor follows the #version line with its defines and a #line directive, so a define inserted
        // directly after #version does not shift error line numbers.
        gl::PreprocessedShader retroFragment = *fragment;
        const std::size_t afterVersion = retroFragment.source.find('\n', retroFragment.source.find("#version")) + 1;
        retroFragment.source.insert(afterVersion, std::format("#define {} 1\n", kRetroDepthDefine));
        Result<gl::GLProgram> retroProgram = gl::compileProgram(*vertex, retroFragment, name);
        if (!retroProgram)
        {
            return std::unexpected(retroProgram.error());
        }
        programs.retroDepthProgram = std::move(*retroProgram);
    }
    return programs;
}

std::size_t alignUp(std::size_t value, std::size_t alignment)
{
    return (value + alignment - 1) / alignment * alignment;
}

bool isValid(const GridSettings& grid)
{
    return grid.cellSize > 0.0f && grid.majorLineEvery >= 1 && grid.fadeDistance > 0.0f;
}

uint64_t textureByteSize(uint32_t width, uint32_t height, GLsizei levels, uint64_t bytesPerTexel)
{
    uint64_t bytes = 0;
    for (GLsizei level = 0; level < levels; ++level)
    {
        bytes += uint64_t{std::max(width >> level, 1u)} * std::max(height >> level, 1u) * bytesPerTexel;
    }
    return bytes;
}

uint64_t uploadedTextureBytes(const TextureData& data)
{
    constexpr uint64_t kBytesPerTexel = 4; // RGBA8
    return textureByteSize(data.width, data.height, mipLevelCount(data), kBytesPerTexel);
}

// The data views replace every material's shader; None and Wireframe draw the materials.
bool isDataView(DebugView view)
{
    switch (view)
    {
    case DebugView::None:
    case DebugView::Wireframe:
        return false;
    case DebugView::Normals:
    case DebugView::Uvs:
    case DebugView::Depth:
    case DebugView::LightingOnly:
    case DebugView::Shadows:
        return true;
    }
    return false;
}

constexpr std::size_t kTextureFilterCount = 3;
static_assert(static_cast<std::size_t>(TextureFilter::Trilinear) + 1 == kTextureFilterCount);

struct TextureFilterModes
{
    GLint minFilter = GL_NEAREST;
    GLint magFilter = GL_NEAREST;
    std::string_view label;
};

TextureFilterModes textureFilterModes(TextureFilter filter)
{
    switch (filter)
    {
    case TextureFilter::Nearest:
        return {.minFilter = GL_NEAREST, .magFilter = GL_NEAREST, .label = "Nearest"};
    case TextureFilter::Bilinear:
        return {.minFilter = GL_LINEAR, .magFilter = GL_LINEAR, .label = "Bilinear"};
    case TextureFilter::Trilinear:
        return {.minFilter = GL_LINEAR_MIPMAP_LINEAR, .magFilter = GL_LINEAR, .label = "Trilinear"};
    }
    return {};
}

GLenum blitFilter(UpscaleFilter filter)
{
    switch (filter)
    {
    case UpscaleFilter::Nearest:
        return GL_NEAREST;
    case UpscaleFilter::Bilinear:
        return GL_LINEAR;
    }
    return GL_NEAREST;
}

bool isValidResolution(const RenderSettings& settings)
{
    const bool validAspect =
        !settings.aspectRatio || (std::isfinite(*settings.aspectRatio) && *settings.aspectRatio > 0.0f);
    return settings.internalHeight <= kMaxInternalHeight && validAspect;
}

// Frame block uRetroVertex; out-of-range settings are asserted and treated as off.
glm::vec4 retroVertexUniform(const RenderSettings& settings)
{
    const auto valid = [](float value, float maximum)
    { return std::isfinite(value) && value >= 0.0f && value <= maximum; };
    const bool validAffine = valid(settings.affineTextureMapping, 1.0f);
    const bool validSnap = valid(settings.vertexSnapPixels, std::numeric_limits<float>::max());
    const bool validPrecision = valid(settings.vertexPrecision, std::numeric_limits<float>::max());
    const bool validDepth = valid(settings.depthPrecision, std::numeric_limits<float>::max());
    RM_ASSERT(validAffine && validSnap && validPrecision && validDepth,
              "affineTextureMapping must be in [0, 1] and vertexSnapPixels, vertexPrecision and depthPrecision >= 0");
    return {validSnap ? settings.vertexSnapPixels : 0.0f, validPrecision ? settings.vertexPrecision : 0.0f,
            validAffine ? settings.affineTextureMapping : 0.0f, validDepth ? settings.depthPrecision : 0.0f};
}

bool isValidFog(const FogSettings& fog)
{
    const bool validColor = glm::all(glm::greaterThanEqual(fog.color, glm::vec3(0.0f))) && std::isfinite(fog.color.r) &&
                            std::isfinite(fog.color.g) && std::isfinite(fog.color.b);
    return validColor && std::isfinite(fog.end) && fog.start >= 0.0f && fog.end > fog.start && fog.skyAmount >= 0.0f &&
           fog.skyAmount <= 1.0f;
}

bool isValid(const ShadowSettings& shadows)
{
    return std::has_single_bit(shadows.resolution) && shadows.resolution >= kMinShadowResolution &&
           shadows.resolution <= kMaxShadowResolution && shadows.distance > 0.0f;
}

bool isValidLight(const Light& light)
{
    const bool hasDirection = glm::dot(light.direction, light.direction) > 0.0f;
    const bool validCone = light.innerConeAngle >= 0.0f && light.innerConeAngle <= light.outerConeAngle &&
                           light.outerConeAngle < glm::half_pi<float>();
    if (light.intensity < 0.0f)
    {
        return false;
    }
    switch (light.type)
    {
    case LightType::Directional:
        return hasDirection;
    case LightType::Point:
        return light.range > 0.0f;
    case LightType::Spot:
        return hasDirection && light.range > 0.0f && validCone;
    }
    return false;
}

// `shadowLayer` is the light's spot shadow map, or -1.
LightUniforms toUniforms(const Light& light, float exposure, int shadowLayer)
{
    const glm::vec3 direction =
        light.type == LightType::Point ? glm::vec3(0.0f, -1.0f, 0.0f) : glm::normalize(light.direction);
    return LightUniforms{
        .positionRange = glm::vec4(light.position, light.range),
        .directionType = glm::vec4(direction, static_cast<float>(light.type)),
        .color = glm::vec4(light.color * (light.intensity * exposure), 0.0f),
        .spotCosines = glm::vec4(std::cos(light.outerConeAngle), std::cos(light.innerConeAngle),
                                 static_cast<float>(shadowLayer), 0.0f),
    };
}

// The frame's sun as uploaded to the frame block.
struct SunLight
{
    glm::vec3 directionToSun{0.0f, 1.0f, 0.0f};
    bool shines = false; // false when the sun is below the horizon
};

} // namespace

struct Renderer::Impl
{
    RendererInfo info;
    std::filesystem::path shaderDirectory;
    std::vector<GLMesh> meshes;
    std::vector<ShaderSlot> shaders;
    std::unordered_map<std::string, ShaderHandle, StringHash, std::equal_to<>> shaderByName;
    gl::GLProgram errorProgram;
    std::vector<GLTextureSlot> textures;
    gl::GLTexture whiteTexture;
    gl::GLTexture groundMaskTexture;
    // Indexed by TextureFilter.
    std::array<gl::GLSampler, kTextureFilterCount> textureSamplers;
    gl::GLSampler cinematicNearest;
    GLint maxTextureSize = 0;
    std::vector<GLMaterial> materials;
    struct UploadJournal;
    UploadJournal* uploads = nullptr;
    std::unordered_map<uint32_t, ViewTargets> views;
    ColorTarget surfaceOverlay;
    // The target of the frame being rendered; set for the whole of render().
    ViewTargets* currentView = nullptr;

    gl::GLBuffer frameUniforms;
    gl::GLBuffer objectUniforms;
    std::size_t objectUniformCapacity = 0;
    std::size_t objectUniformStride = 0;

    // Loaded on the first frame that requests a grid or sky. Unavailable when their files are missing (logged once).
    LazyShader gridShader;
    LazyShader skyShader;
    LazyShader shadowShader;
    LazyShader debugShader;
    LazyShader retroColorShader;
    LazyShader uiShader;
    LazyShader documentSurfaceShader;
    std::unique_ptr<gl::GLDocumentRenderer> documentRenderer;
#if defined(RM_ENABLE_ASSERTS)
    template <typename Visit>
    void visitCaptureTargets(Visit visit) const
    {
        for (const auto& [index, view] : views)
        {
            const auto& out = view.output;
            if (out.color.id())
            {
                visit(std::format("output/{}", index),
                      gl::GLDocumentRenderer::ViewImage{out.color.id(), out.width, out.height});
            }
        }
        if (documentRenderer)
        {
            for (uint32_t slot = 0; slot < DocumentRenderer::kSlotCount; ++slot)
            {
                const auto source = documentRenderer->captureSource(slot);
                if (source.texture)
                    visit(std::format("document/{}", slot), source);
            }
        }
    }
#endif
    std::vector<std::size_t> documentDraws;
    ShaderHandle displayShader;
    gl::GLUiPass uiPass;
    // Colour steps per channel of the current frame's retro colour pass; 0 when it is off.
    uint32_t colorLevels = 0;
    // The current frame's validated retro vertex and depth settings (frame block uRetroVertex); while w (depth
    // precision) is set, surfaces draw with their RM_RETRO_DEPTH variants.
    glm::vec4 retroVertex{0.0f};
    bool retroDepth = false;
    gl::GLBuffer gridUniforms;
    gl::GLBuffer skyUniforms;
    gl::GLBuffer lightUniforms;
    gl::GLBuffer debugUniforms;
    bool warnedAboutLightCount = false;
    gl::GLShadowMaps shadowMaps;
    // The frame's shadow-casting spot lights; index = shadow map layer.
    std::array<Light, kMaxShadowedSpotLights> shadowedSpots{};
    std::size_t shadowedSpotCount = 0;
    bool warnedAboutShadowedSpotCount = false;
    // evaluateSkyLighting integrates the whole sky, so it only runs when the settings change.
    std::optional<SkySettings> cachedSky;
    SkyLighting cachedSkyLighting;
    // Core profile draws need a bound vertex array even when the vertex shader reads no attributes.
    gl::GLVertexArray emptyVertexArray;

    // Memory of resources owned directly by Impl (the shadow maps count their own).
    uint64_t textureBytes = 0;
    uint64_t bufferBytes = 0;

    // Reused every frame so steady-state rendering does not allocate.
    std::vector<uint32_t> drawOrder;
    std::vector<uint64_t> visibleRanges;
    std::vector<IndexedCommand> commands;
    std::vector<CommandSpan> commandSpans;
    gl::GLBuffer indirectBuffer;
    std::size_t indirectCapacity = 0;
    std::vector<ScreenPoint> projected;
    std::vector<CommandSpan> filteredSpans;
    std::vector<uint32_t> filteredIndices;
    gl::GLBuffer filteredBuffer;
    std::size_t filteredCapacity = 0;
    ShaderHandle windowShader;
    ShaderHandle particleShader;
    std::size_t particleStart = 0;
    std::size_t opaqueCount = 0;
    std::vector<std::byte> objectUniformData;

    [[nodiscard]] bool isValid(const DrawItem& item) const
    {
        return item.mesh.isValid() && item.mesh.index < meshes.size() && item.material.isValid() &&
               item.material.index < materials.size();
    }

    // The slot's program for this frame (the RM_RETRO_DEPTH variant while depth precision is on); 0 when the shader
    // failed to build.
    [[nodiscard]] GLuint sceneProgram(const ShaderSlot& slot) const
    {
        if (retroDepth && slot.retroDepthProgram)
        {
            return slot.retroDepthProgram.id();
        }
        return slot.program ? slot.program.id() : 0;
    }

    [[nodiscard]] GLuint programFor(const MaterialDesc& material) const
    {
        const GLuint program = sceneProgram(shaders[material.shader.index]);
        return program != 0 ? program : errorProgram.id();
    }

    // Reads `name`'s stages and includes, recording them in `files`. The outer error is a stage that cannot be read;
    // the inner result is the preprocess/compile/link outcome.
    [[nodiscard]] Result<Result<ShaderPrograms>> buildShader(std::string_view name,
                                                             std::vector<WatchedFile>& files) const
    {
        const Result<std::string> vertexSource = readWatched(stagePath(shaderDirectory, name, ".vert"), files);
        const Result<std::string> fragmentSource = readWatched(stagePath(shaderDirectory, name, ".frag"), files);
        if (!vertexSource)
        {
            return std::unexpected(vertexSource.error());
        }
        if (!fragmentSource)
        {
            return std::unexpected(fragmentSource.error());
        }
        const gl::ShaderIncludeLoader loadInclude = [this, &files](std::string_view path)
        { return readWatched(shaderDirectory / std::filesystem::path(path), files); };
        return buildProgram(*vertexSource, *fragmentSource, name, loadInclude);
    }

    [[nodiscard]] GLuint baseColorTextureFor(const MaterialDesc& material) const
    {
        return material.baseColorTexture.isValid() ? textures[material.baseColorTexture.index].texture.id()
                                                   : whiteTexture.id();
    }

    void resizeSceneTarget(uint32_t width, uint32_t height, bool cinematic)
    {
        SceneTarget& sceneTarget = currentView->scene;
        const GLsizei levels = cinematic ? static_cast<GLsizei>(std::bit_width(std::max(width, height))) : 1;
        if (sceneTarget.framebuffer && sceneTarget.width == width && sceneTarget.height == height &&
            sceneTarget.levels == levels)
        {
            return;
        }
        if (sceneTarget.framebuffer)
        {
            textureBytes -= textureByteSize(sceneTarget.width, sceneTarget.height, sceneTarget.levels, 4) +
                            uint64_t{sceneTarget.width} * sceneTarget.height * 4;
        }
        textureBytes += textureByteSize(width, height, levels, 4) + uint64_t{width} * height * 4;
        sceneTarget.particleTarget = {};
        sceneTarget.levels = levels;
        sceneTarget.color = gl::createTexture2D(width, height, levels, GL_SRGB8_ALPHA8, "Scene colour");
        glTextureParameteri(sceneTarget.color.id(), GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTextureParameteri(sceneTarget.color.id(), GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTextureParameteri(sceneTarget.color.id(), GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        sceneTarget.depth = gl::createTexture2D(width, height, 1, GL_DEPTH_COMPONENT32F, "Scene depth");
        GLuint framebuffer = 0;
        glCreateFramebuffers(1, &framebuffer);
        sceneTarget.framebuffer = gl::GLFramebuffer(framebuffer);
        gl::setObjectLabel(GL_FRAMEBUFFER, framebuffer, "Scene target");
        glNamedFramebufferTexture(framebuffer, GL_COLOR_ATTACHMENT0, sceneTarget.color.id(), 0);
        glNamedFramebufferTexture(framebuffer, GL_DEPTH_ATTACHMENT, sceneTarget.depth.id(), 0);
        const GLenum status = glCheckNamedFramebufferStatus(framebuffer, GL_FRAMEBUFFER);
        RM_ASSERT(status == GL_FRAMEBUFFER_COMPLETE, "Scene target is incomplete");
        if (status != GL_FRAMEBUFFER_COMPLETE)
        {
            RM_LOG_ERROR("Renderer", "Scene target {}x{} is incomplete (status 0x{:X})", width, height, status);
        }
        sceneTarget.width = width;
        sceneTarget.height = height;
    }

    // Other code on the same context (the editor's UI) may leave state behind; sets everything the passes assume and
    // do not set themselves.
    static void resetState()
    {
        glClipControl(GL_LOWER_LEFT, GL_ZERO_TO_ONE);
        glDisable(GL_SCISSOR_TEST);
        glDisable(GL_STENCIL_TEST);
        glDisable(GL_BLEND);
        glDisable(GL_PRIMITIVE_RESTART);
        glDisable(GL_FRAMEBUFFER_SRGB);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glDepthMask(GL_TRUE);
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        glFrontFace(GL_CCW);
    }

    void resizeColorTarget(ColorTarget& target, uint32_t width, uint32_t height, const char* label)
    {
        if (target.framebuffer && target.width == width && target.height == height)
        {
            return;
        }
        constexpr uint64_t kBytesPerPixel = 4;
        textureBytes -= uint64_t{target.width} * target.height * kBytesPerPixel;
        textureBytes += uint64_t{width} * height * kBytesPerPixel;
        target.color = gl::createTexture2D(width, height, 1, GL_RGBA8, label);
        GLuint framebuffer = 0;
        glCreateFramebuffers(1, &framebuffer);
        target.framebuffer = gl::GLFramebuffer(framebuffer);
        gl::setObjectLabel(GL_FRAMEBUFFER, framebuffer, label);
        glNamedFramebufferTexture(framebuffer, GL_COLOR_ATTACHMENT0, target.color.id(), 0);
        const GLenum status = glCheckNamedFramebufferStatus(framebuffer, GL_FRAMEBUFFER);
        RM_ASSERT(status == GL_FRAMEBUFFER_COMPLETE, "Colour target is incomplete");
        if (status != GL_FRAMEBUFFER_COMPLETE)
        {
            RM_LOG_ERROR("Renderer", "{} target {}x{} is incomplete (status 0x{:X})", label, width, height, status);
        }
        target.width = width;
        target.height = height;
    }

    // Reduces the scene image to the frame's colour depth into the post target. Returns its framebuffer, or the
    // scene's when the shader failed to build.
    [[nodiscard]] GLuint drawRetroColor(GLuint sceneFramebuffer);

    // `sky` is null when the frame has no (valid) sky. With `shadows`, also selects the shadowed spot lights.
    [[nodiscard]] SunLight uploadFrameUniforms(const FrameView& frame, const UpscaleLayout& layout,
                                               const SkySettings* sky, bool shadows);
    // Validates and sorts the draws and uploads their object uniforms, for the shadow and scene passes.
    void prepareDraws(const FrameView& frame, const glm::mat4& viewProjection, bool keepCasters);
    // Shadow maps use the opaque prefix. Wireframe includes all prepared items.
    void drawAllWith(const FrameView& frame, GLuint program, std::size_t count, bool shadowPass);
    // Draws the prepared items with their materials, or all with `overrideProgram` when it is not 0.
    void drawItems(const FrameView& frame, GLuint overrideProgram, std::size_t first,
                   std::size_t end);
    void drawWireframe(const FrameView& frame, GLuint program);
    void prepareCommands(const FrameView& frame);
    void filterVisibleTriangles(const FrameView& frame, const glm::mat4& viewProjection);
    void drawRanges(const GLMesh& mesh, uint64_t visible);
    void drawDocumentSurfaces(const FrameView& frame, const PixelRect& output, GLuint program);
    void countDraw(GLsizei indexCount)
    {
        ++currentView->stats.drawCalls;
        currentView->stats.triangles += static_cast<uint64_t>(indexCount) / 3;
    }
    void drawGrid(const GridSettings& grid);
    void drawSky(const SkySettings& sky, const Camera& camera, float aspectRatio);
    [[nodiscard]] const SkyLighting& skyLighting(const SkySettings& sky);

    void reserveObjectUniforms(std::size_t drawCount)
    {
        const std::size_t required = drawCount * objectUniformStride;
        if (required <= objectUniformCapacity)
        {
            return;
        }
        bufferBytes -= objectUniformCapacity;
        objectUniformCapacity = std::max({required, objectUniformCapacity * 2, objectUniformStride * 64});
        bufferBytes += objectUniformCapacity;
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
    Result<ShaderPrograms> errorProgram =
        buildProgram(kErrorVertexShader, kErrorFragmentShader, "Built-in/Error", noIncludes);
    if (!errorProgram)
    {
        return makeError(ErrorCode::Internal, "Built-in error shader failed: {}", errorProgram.error().message);
    }
    impl->errorProgram = std::move(errorProgram->program);

    GLint uniformAlignment = 0;
    glGetIntegerv(GL_UNIFORM_BUFFER_OFFSET_ALIGNMENT, &uniformAlignment);
    impl->objectUniformStride =
        alignUp(sizeof(ObjectUniforms), static_cast<std::size_t>(std::max(uniformAlignment, 1)));
    impl->frameUniforms = gl::createDynamicBuffer(sizeof(FrameUniforms), "Frame uniforms");
    impl->gridUniforms = gl::createDynamicBuffer(sizeof(GridUniforms), "Grid uniforms");
    impl->skyUniforms = gl::createDynamicBuffer(sizeof(SkyUniforms), "Sky uniforms");
    impl->lightUniforms = gl::createDynamicBuffer(sizeof(LightsUniforms), "Light uniforms");
    impl->debugUniforms = gl::createDynamicBuffer(sizeof(DebugUniforms), "Debug uniforms");
    impl->bufferBytes = sizeof(FrameUniforms) + sizeof(GridUniforms) + sizeof(SkyUniforms) + sizeof(LightsUniforms) +
                        sizeof(DebugUniforms);
    // Target 0 exists from the start, so references to its statistics stay valid.
    impl->views[0].frameTimer = gl::GLFrameTimer::create();
    GLuint emptyVertexArray = 0;
    glCreateVertexArrays(1, &emptyVertexArray);
    impl->emptyVertexArray = gl::GLVertexArray(emptyVertexArray);
    gl::setObjectLabel(GL_VERTEX_ARRAY, emptyVertexArray, "Empty vertex array");
    impl->shadowMaps = gl::GLShadowMaps::create();
    impl->uiPass = gl::GLUiPass::create();

    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &impl->maxTextureSize);
    const TextureData white{.width = 1, .height = 1, .pixels = {255, 255, 255, 255}};
    impl->whiteTexture = uploadTexture(white, "Built-in white");
    impl->textureBytes += uploadedTextureBytes(white);

    const auto makeSampler = [](TextureFilterModes modes)
    {
        GLuint sampler = 0;
        glCreateSamplers(1, &sampler);
        glSamplerParameteri(sampler, GL_TEXTURE_MIN_FILTER, modes.minFilter);
        glSamplerParameteri(sampler, GL_TEXTURE_MAG_FILTER, modes.magFilter);
        glSamplerParameteri(sampler, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glSamplerParameteri(sampler, GL_TEXTURE_WRAP_T, GL_REPEAT);
        gl::setObjectLabel(GL_SAMPLER, sampler, std::format("{} texture sampler", modes.label));
        return gl::GLSampler(sampler);
    };
    for (const TextureFilter filter : {TextureFilter::Nearest, TextureFilter::Bilinear, TextureFilter::Trilinear})
    {
        impl->textureSamplers[static_cast<std::size_t>(filter)] = makeSampler(textureFilterModes(filter));
    }
    // Retain crisp texels up close while filtering subpixel masonry and fabric on moving cameras.
    impl->cinematicNearest = makeSampler(
        {.minFilter = GL_LINEAR_MIPMAP_LINEAR, .magFilter = GL_NEAREST, .label = "Cinematic nearest"});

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

const RendererStats& Renderer::stats(uint32_t target) const
{
    static const RendererStats kNoStats;
    const auto it = m_impl->views.find(target);
    return it != m_impl->views.end() ? it->second.stats : kNoStats;
}

uint64_t Renderer::outputTexture(uint32_t target) const
{
    const auto it = m_impl->views.find(target);
    return it != m_impl->views.end() ? it->second.output.color.id() : 0;
}

namespace
{
bool readColorTarget(const ColorTarget& output, std::span<uint32_t> pixels)
{
    if (pixels.empty() || pixels.size_bytes() > std::numeric_limits<GLsizei>::max())
    {
        return false;
    }
    if (!output.color.id() || pixels.size() != static_cast<size_t>(output.width) * output.height)
    {
        return false;
    }
    glGetTextureImage(output.color.id(), 0, GL_BGRA, GL_UNSIGNED_BYTE, static_cast<GLsizei>(pixels.size_bytes()),
                      pixels.data());
    return true;
}
} // namespace

bool Renderer::readOutput(uint32_t target, std::span<uint32_t> pixels) const
{
    const auto it = m_impl->views.find(target);
    return it != m_impl->views.end() && readColorTarget(it->second.output, pixels);
}

#if defined(RM_ENABLE_ASSERTS)
std::vector<std::string> Renderer::captureTargets() const
{
    std::vector<std::string> names;
    m_impl->visitCaptureTargets([&](std::string name, auto) { names.push_back(std::move(name)); });
    std::ranges::sort(names);
    return names;
}

Result<CapturedFrame> Renderer::capture(std::string_view target) const
{
    gl::GLDocumentRenderer::ViewImage found;
    m_impl->visitCaptureTargets(
        [&](const std::string& name, auto source)
        {
            if (name == target)
                found = source;
        });
    if (!found.texture)
        return makeError(ErrorCode::NotFound, "No rendered image for target '{}'", target);

    const size_t count = size_t{found.width} * found.height;
    if (!count || count > 4096u * 4096u)
        return makeError(ErrorCode::Unsupported, "Capture requires between 1 and 16777216 pixels");

    CapturedFrame image{found.width, found.height, std::vector<uint32_t>(count)};
    glGetTextureImage(found.texture, 0, GL_BGRA, GL_UNSIGNED_BYTE, static_cast<GLsizei>(count * sizeof(uint32_t)),
                      image.pixels.data());
    return image;
}
#endif

void Renderer::beginSurfaceOverlay(uint32_t width, uint32_t height)
{
    auto& overlay = m_impl->surfaceOverlay;
    m_impl->resizeColorTarget(overlay, width, height, "Window overlay");
    glBindFramebuffer(GL_FRAMEBUFFER, overlay.framebuffer.id());
    glViewport(0, 0, static_cast<GLsizei>(width), static_cast<GLsizei>(height));
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_FRAMEBUFFER_SRGB);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    constexpr glm::vec4 background{0.08f, 0.08f, 0.08f, 1.0f};
    glClearNamedFramebufferfv(overlay.framebuffer.id(), GL_COLOR, 0, &background.r);
}

bool Renderer::endSurfaceOverlay(std::span<uint32_t> pixels)
{
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return readColorTarget(m_impl->surfaceOverlay, pixels);
}

Result<ShaderHandle> Renderer::loadShader(std::string_view name)
{
    if (const auto it = m_impl->shaderByName.find(name); it != m_impl->shaderByName.end())
    {
        return it->second;
    }

    ShaderSlot slot{.program = {}, .retroDepthProgram = {}, .name = std::string(name), .files = {}};
    Result<Result<ShaderPrograms>> build = m_impl->buildShader(name, slot.files);
    if (!build)
    {
        return std::unexpected(build.error());
    }
    if (*build)
    {
        slot.program = std::move((*build)->program);
        slot.retroDepthProgram = std::move((*build)->retroDepthProgram);
        RM_LOG_DEBUG("Renderer", "Loaded shader '{}'", name);
    }
    else
    {
        RM_LOG_ERROR("Renderer", "{}\nShader '{}' will draw with the error shader (magenta).", build->error().message,
                     name);
    }

    const ShaderHandle handle{static_cast<uint32_t>(m_impl->shaders.size())};
    m_impl->shaders.push_back(std::move(slot));
    m_impl->shaderByName.emplace(std::string(name), handle);
    if (name == "Lit/Window")
    {
        m_impl->windowShader = handle;
    }
    else if (name == "Lit/Particle")
    {
        m_impl->particleShader = handle;
    }
    else if (name == "Lit/Display")
    {
        m_impl->displayShader = handle;
    }
    return handle;
}

uint32_t Renderer::reloadChangedShaders(uint32_t* failed)
{
    if (failed) { *failed = 0; }
    Impl& impl = *m_impl;
    uint32_t rebuilt = 0;
    for (ShaderSlot& slot : impl.shaders)
    {
        if (!anyChanged(slot.files))
        {
            continue;
        }
        std::vector<WatchedFile> files;
        Result<Result<ShaderPrograms>> build = impl.buildShader(slot.name, files);
        slot.files = std::move(files);
        if (!build || !*build)
        {
            if (failed) { ++*failed; }
            RM_LOG_ERROR("Renderer", "{}\nShader '{}' keeps its previous version.",
                         build ? build->error().message : build.error().message, slot.name);
            continue;
        }
        slot.program = std::move((*build)->program);
        slot.retroDepthProgram = std::move((*build)->retroDepthProgram);
        ++rebuilt;
        RM_LOG_INFO("Renderer", "Reloaded shader '{}'", slot.name);
    }
    for (LazyShader* shader : {&impl.gridShader, &impl.skyShader, &impl.shadowShader, &impl.debugShader,
                               &impl.retroColorShader, &impl.uiShader, &impl.documentSurfaceShader})
    {
        if (shader->unavailable && anyChanged(shader->missingFiles))
        {
            shader->unavailable = false;
        }
    }
    return rebuilt;
}

// Keep ownership of the original objects until every upload in this asset succeeds. Indices survive
// reallocations and restoring in reverse order also handles multiple writes to the same slot.
struct Renderer::Impl::UploadJournal
{
    explicit UploadJournal(Impl& owner)
        : impl(owner)
        , meshCount(owner.meshes.size())
        , textureCount(owner.textures.size())
        , materialCount(owner.materials.size())
        , buffers(owner.bufferBytes)
        , pixels(owner.textureBytes)
    {
        impl.uploads = this;
    }

    UploadJournal(const UploadJournal&) = delete;
    UploadJournal& operator=(const UploadJournal&) = delete;

    template <typename Slot>
    static void undo(std::vector<Slot>& slots, std::vector<std::pair<uint32_t, Slot>>& edits, size_t count)
    {
        while (!edits.empty())
        {
            auto& [index, original] = edits.back();
            slots[index] = std::move(original);
            edits.pop_back();
        }
        slots.resize(count);
    }

    ~UploadJournal()
    {
        impl.uploads = nullptr;
        if (!committed)
        {
            undo(impl.meshes, meshes, meshCount);
            undo(impl.materials, materials, materialCount);
            undo(impl.textures, textures, textureCount);
            impl.bufferBytes = buffers;
            impl.textureBytes = pixels;
        }
    }

    Impl& impl;
    size_t meshCount;
    size_t textureCount;
    size_t materialCount;
    uint64_t buffers;
    uint64_t pixels;
    bool committed = false;
    std::vector<std::pair<uint32_t, GLMesh>> meshes;
    std::vector<std::pair<uint32_t, GLTextureSlot>> textures;
    std::vector<std::pair<uint32_t, GLMaterial>> materials;
};

Result<void> Renderer::uploadBatch(const std::function<Result<void>()>& upload)
{
    if (m_impl->uploads || !upload)
    {
        return makeError(ErrorCode::InvalidArgument, "A renderer upload batch must be nonempty and cannot nest");
    }
    Impl::UploadJournal journal(*m_impl);
    auto result = upload();
    if (const GLenum error = glGetError(); error != GL_NO_ERROR)
    {
        return makeError(ErrorCode::Internal, "OpenGL error {} at asset upload. Rolled back the batch.", error);
    }
    journal.committed = result.has_value();
    return result;
}

Result<MeshHandle> Renderer::createMesh(const MeshData& data)
{
    if (Result<void> valid = validateMesh(data); !valid)
    {
        return std::unexpected(valid.error());
    }
    const uint32_t meshIndex = static_cast<uint32_t>(m_impl->meshes.size());
    m_impl->meshes.push_back(uploadMesh(data, meshIndex));
    m_impl->bufferBytes += m_impl->meshes.back().bytes;
    return MeshHandle{meshIndex};
}

Result<void> Renderer::updateMesh(MeshHandle mesh, const MeshData& data)
{
    if (!mesh.isValid() || mesh.index >= m_impl->meshes.size())
    {
        return makeError(ErrorCode::InvalidArgument, "Mesh {} does not exist", mesh.index);
    }
    if (Result<void> valid = validateMesh(data); !valid)
    {
        return valid;
    }
    GLMesh& slot = m_impl->meshes[mesh.index];
    m_impl->bufferBytes -= slot.bytes;
    if (m_impl->uploads)
    {
        m_impl->uploads->meshes.emplace_back(mesh.index, std::move(slot));
    }
    slot = uploadMesh(data, mesh.index);
    m_impl->bufferBytes += slot.bytes;
    return {};
}

namespace
{

void makePreview(GLTextureSlot& slot, uint32_t textureIndex, GLsizei levels)
{
    // Views need a name that was never bound, so glGenTextures rather than glCreateTextures.
    GLuint view = 0;
    glGenTextures(1, &view);
    glTextureView(view, GL_TEXTURE_2D, slot.texture.id(), GL_RGBA8, 0, static_cast<GLuint>(levels), 0, 1);
    slot.preview = gl::GLTexture(view);
    gl::setObjectLabel(GL_TEXTURE, view, std::format("Texture {} preview", textureIndex));
}

// `data` must already be validated.
GLTextureSlot uploadTextureSlot(const TextureData& data, uint32_t textureIndex)
{
    GLTextureSlot slot{.texture = uploadTexture(data, std::format("Texture {}", textureIndex)),
                       .bytes = uploadedTextureBytes(data)};
    if (data.srgb)
        makePreview(slot, textureIndex, mipLevelCount(data));
    return slot;
}

} // namespace

DocumentRenderer& Renderer::documents()
{
    auto& documents = m_impl->documentRenderer;
    if (!documents)
    {
        const auto program = [this]() -> GLuint
        {
            const auto handle = loadShader("Ui/Document");
            if (!handle)
            {
                RM_LOG_ERROR("Renderer", "Document shader unavailable: {}", handle.error().message);
                return 0;
            }
            return m_impl->shaders[handle->index].program.id();
        };
        const auto publish =
            [this](TextureHandle handle, gl::GLTexture color, uint32_t width, uint32_t height, GLsizei levels)
        {
            auto& textures = m_impl->textures;
            if (!handle.isValid())
            {
                handle.index = static_cast<uint32_t>(textures.size());
                textures.emplace_back();
            }
            auto& slot = textures[handle.index];
            m_impl->textureBytes -= slot.bytes;
            slot.texture = std::move(color);
            slot.bytes = textureByteSize(width, height, levels, 4);
            slot.document = true;
            makePreview(slot, handle.index, levels);
            m_impl->textureBytes += slot.bytes;
            return handle;
        };
        const auto views = [this](uint32_t target) -> gl::GLDocumentRenderer::ViewImage
        {
            const auto it = m_impl->views.find(target);
            if (it == m_impl->views.end())
                return {};
            const ColorTarget& output = it->second.output;
            return {output.color.id(), output.width, output.height};
        };
        documents =
            std::make_unique<gl::GLDocumentRenderer>(*this, m_impl->whiteTexture.id(), program, publish, views);
    }
    return *documents;
}

Result<TextureHandle> Renderer::createTexture(const TextureData& data)
{
    if (Result<void> valid = validateTexture(data, static_cast<uint32_t>(m_impl->maxTextureSize)); !valid)
    {
        return std::unexpected(valid.error());
    }
    const TextureHandle handle{static_cast<uint32_t>(m_impl->textures.size())};
    m_impl->textures.push_back(uploadTextureSlot(data, handle.index));
    m_impl->textureBytes += m_impl->textures.back().bytes;
    return handle;
}

Result<void> Renderer::updateTexture(TextureHandle texture, const TextureData& data)
{
    if (!texture.isValid() || texture.index >= m_impl->textures.size())
    {
        return makeError(ErrorCode::InvalidArgument, "Texture {} does not exist", texture.index);
    }
    if (Result<void> valid = validateTexture(data, static_cast<uint32_t>(m_impl->maxTextureSize)); !valid)
    {
        return valid;
    }
    GLTextureSlot& slot = m_impl->textures[texture.index];
    if (slot.document)
        return makeError(ErrorCode::InvalidArgument, "Document targets are renderer-owned");
    m_impl->textureBytes -= slot.bytes;
    if (m_impl->uploads)
    {
        m_impl->uploads->textures.emplace_back(texture.index, std::move(slot));
    }
    slot = uploadTextureSlot(data, texture.index);
    m_impl->textureBytes += slot.bytes;
    return {};
}

uint64_t Renderer::previewTexture(TextureHandle texture) const
{
    if (!texture.isValid() || texture.index >= m_impl->textures.size())
    {
        return 0;
    }
    const GLTextureSlot& slot = m_impl->textures[texture.index];
    return slot.preview ? slot.preview.id() : slot.texture.id();
}

namespace
{

Result<void> validateMaterial(const MaterialDesc& desc, std::size_t shaderCount, std::size_t textureCount)
{
    if (!desc.shader.isValid() || desc.shader.index >= shaderCount)
    {
        return makeError(ErrorCode::InvalidArgument, "Material needs a shader loaded by this renderer");
    }
    if (desc.baseColorTexture.isValid() && desc.baseColorTexture.index >= textureCount)
    {
        return makeError(ErrorCode::InvalidArgument, "Material base colour texture {} does not exist",
                         desc.baseColorTexture.index);
    }
    return {};
}

GLMaterial uploadMaterial(const MaterialDesc& desc, uint32_t materialIndex)
{
    const MaterialUniforms uniforms{desc.baseColor};
    return GLMaterial{
        .desc = desc,
        .uniforms = gl::createStaticBuffer(std::as_bytes(std::span(&uniforms, 1)),
                                           std::format("Material {} uniforms", materialIndex)),
    };
}

} // namespace

Result<MaterialHandle> Renderer::createMaterial(const MaterialDesc& desc)
{
    if (Result<void> valid = validateMaterial(desc, m_impl->shaders.size(), m_impl->textures.size()); !valid)
    {
        return std::unexpected(valid.error());
    }
    const MaterialHandle handle{static_cast<uint32_t>(m_impl->materials.size())};
    m_impl->materials.push_back(uploadMaterial(desc, handle.index));
    m_impl->bufferBytes += sizeof(MaterialUniforms);
    return handle;
}

Result<void> Renderer::updateMaterial(MaterialHandle material, const MaterialDesc& desc)
{
    if (!material.isValid() || material.index >= m_impl->materials.size())
    {
        return makeError(ErrorCode::InvalidArgument, "Material {} does not exist", material.index);
    }
    if (Result<void> valid = validateMaterial(desc, m_impl->shaders.size(), m_impl->textures.size()); !valid)
    {
        return valid;
    }
    if (m_impl->uploads)
    {
        m_impl->uploads->materials.emplace_back(material.index, std::move(m_impl->materials[material.index]));
    }
    m_impl->materials[material.index] = uploadMaterial(desc, material.index);
    return {};
}

void Renderer::render(const FrameView& frame)
{
    Impl& impl = *m_impl;
    if (frame.width == 0 || frame.height == 0)
    {
        return;
    }
    const auto cpuStart = std::chrono::steady_clock::now();
    const auto [found, created] = impl.views.try_emplace(frame.target);
    ViewTargets& view = found->second;
    if (created)
    {
        view.frameTimer = gl::GLFrameTimer::create();
    }
    impl.currentView = &view;
    view.stats.drawCalls = 0;
    view.stats.triangles = 0;
    view.stats.culledDraws = 0;
    view.stats.shadowMapPasses = 0;
    auto& detail = view.stats.cpuDetail;
    detail = {};
    detail.measuredDraws = frame.measureDraws;
    view.frameTimer.beginFrame();
    Impl::resetState();

    const auto ensureShader = [this, &impl](LazyShader& shader, std::string_view name, std::string_view feature)
    {
        if (!shader.handle.isValid() && !shader.unavailable)
        {
            if (const Result<ShaderHandle> loaded = loadShader(name))
            {
                shader.handle = *loaded;
            }
            else
            {
                RM_LOG_ERROR("Renderer", "{}\nThe {} is disabled.", loaded.error().message, feature);
                shader.unavailable = true;
                shader.missingFiles.clear();
                for (const std::string_view stage : {".vert", ".frag"})
                {
                    const std::filesystem::path path = stagePath(impl.shaderDirectory, name, stage);
                    shader.missingFiles.push_back(WatchedFile{.path = path, .content = fingerprint(readTextFile(path))});
                }
            }
        }
        return shader.handle.isValid();
    };

    const SkySettings* sky = nullptr;
    if (frame.sky)
    {
        const bool validSky = isValid(*frame.sky);
        RM_ASSERT(validSky, "Sky settings need a non-zero sun direction, intensity and haze >= 0 and exposure > 0");
        sky = validSky ? &*frame.sky : nullptr;
    }
    const RenderSettings& settings = frame.settings;
    const bool validResolution = isValidResolution(settings);
    RM_ASSERT(validResolution, "Render settings need an internal height <= kMaxInternalHeight and an aspect ratio > 0");
    UpscaleLayout layout =
        computeUpscaleLayout(validResolution ? settings : RenderSettings{}, frame.width, frame.height);
    if (settings.maximumHeight && layout.internalHeight > settings.maximumHeight)
    {
        layout.internalWidth = std::max(1u, static_cast<uint32_t>(
            uint64_t{layout.internalWidth} * settings.maximumHeight / layout.internalHeight));
        layout.internalHeight = settings.maximumHeight;
    }
    const auto maxTextureSize = static_cast<uint32_t>(impl.maxTextureSize);
    layout.internalWidth = std::min(layout.internalWidth, maxTextureSize);
    layout.internalHeight = std::min(layout.internalHeight, maxTextureSize);
    view.stats.internalWidth = layout.internalWidth;
    view.stats.internalHeight = layout.internalHeight;
    const float aspectRatio = static_cast<float>(layout.internalWidth) / static_cast<float>(layout.internalHeight);
    impl.retroVertex = retroVertexUniform(settings);
    impl.retroDepth = impl.retroVertex.w > 0.0f;

    const ShadowSettings* shadows = nullptr;
    if (settings.shadows)
    {
        const bool validShadows = isValid(*settings.shadows);
        RM_ASSERT(validShadows, "Shadow resolution must be a power of two from 256 to 8192 and the distance > 0");
        // A shadow shader that failed to build already logged its error; there is nothing to draw the maps with.
        if (validShadows && ensureShader(impl.shadowShader, kShadowShaderName, "shadow pass") &&
            impl.shaders[impl.shadowShader.handle.index].program)
        {
            shadows = &*settings.shadows;
        }
    }
    // Falls back to normal rendering when the debug shader is missing or failed to build (logged once).
    DebugView debugView = settings.debugView;
    GLuint debugProgram = 0;
    if (debugView != DebugView::None)
    {
        if (ensureShader(impl.debugShader, kDebugShaderName, "debug view") &&
            impl.shaders[impl.debugShader.handle.index].program)
        {
            debugProgram = impl.sceneProgram(impl.shaders[impl.debugShader.handle.index]);
        }
        else
        {
            debugView = DebugView::None;
        }
    }
    const bool dataView = isDataView(debugView);
    const DebugUniforms debugData{.view = static_cast<int32_t>(debugView), .padding = {}};
    glNamedBufferSubData(impl.debugUniforms.id(), 0, sizeof(DebugUniforms), &debugData);
    glBindBufferBase(GL_UNIFORM_BUFFER, shader_bindings::kUniformBlockDebug, impl.debugUniforms.id());

    const SunLight sun = impl.uploadFrameUniforms(frame, layout, sky, shadows != nullptr);
    const glm::mat4 viewProjection = frame.camera.projectionMatrix(aspectRatio) * frame.camera.viewMatrix();
    const auto prepareStart = std::chrono::steady_clock::now();
    impl.prepareDraws(frame, frame.cullingViewProjection ? *frame.cullingViewProjection : viewProjection,
                      shadows != nullptr);
    if (frame.indirectDraws)
        impl.prepareCommands(frame);
    impl.filterVisibleTriangles(frame, viewProjection);
    const auto shadowStart = std::chrono::steady_clock::now();
    if (shadows != nullptr)
    {
        const uint32_t passCount = impl.shadowMaps.prepare(gl::ShadowView{
            .settings = *shadows,
            .camera = frame.camera,
            .aspectRatio = aspectRatio,
            .sunCastsShadows = sun.shines,
            .directionToSun = sun.directionToSun,
            .spots = std::span(impl.shadowedSpots).first(impl.shadowedSpotCount),
        });
        const GLuint shadowProgram = impl.shaders[impl.shadowShader.handle.index].program.id();
        for (uint32_t pass = 0; pass < passCount; ++pass)
        {
            impl.shadowMaps.beginPass(pass);
            impl.drawAllWith(frame, shadowProgram, impl.opaqueCount, true);
        }
        impl.shadowMaps.endPasses();
        view.stats.shadowMapPasses = passCount;
    }
    else
    {
        impl.shadowMaps.disable();
    }
    impl.shadowMaps.bind();
    view.frameTimer.endPass(RenderPass::Shadows);
    const auto sceneStart = std::chrono::steady_clock::now();

    const bool cinematic = settings.cinematicStrength > 0.0f && settings.debugView == DebugView::None;
    impl.resizeSceneTarget(layout.internalWidth, layout.internalHeight, cinematic);
    const GLuint sceneFramebuffer = view.scene.framebuffer.id();
    glBindFramebuffer(GL_FRAMEBUFFER, sceneFramebuffer);
    glViewport(0, 0, static_cast<GLsizei>(layout.internalWidth), static_cast<GLsizei>(layout.internalHeight));
    // Shaders output linear colour; the sRGB target encodes it on write (including the clear colour).
    glEnable(GL_FRAMEBUFFER_SRGB);
    glDepthMask(GL_TRUE);
    const glm::vec4& clearColor = dataView ? kDebugBackground : frame.clearColor;
    glClearNamedFramebufferfv(sceneFramebuffer, GL_COLOR, 0, &clearColor.r);
    constexpr float kFarDepth = 0.0f;
    glClearNamedFramebufferfv(sceneFramebuffer, GL_DEPTH, 0, &kFarDepth);

    if (frame.indirectDraws && !impl.commands.empty())
        glBindBuffer(GL_DRAW_INDIRECT_BUFFER, impl.indirectBuffer.id());
    impl.drawItems(frame, dataView ? debugProgram : 0, 0,
                   dataView ? impl.drawOrder.size() : impl.opaqueCount);
    view.frameTimer.endPass(RenderPass::Opaque);
    const auto skyStart = std::chrono::steady_clock::now();

    // The data views show only the objects.
    if (!dataView && sky != nullptr && ensureShader(impl.skyShader, kSkyShaderName, "sky"))
    {
        impl.drawSky(*sky, frame.camera, aspectRatio);
    }
    view.frameTimer.endPass(RenderPass::Sky);
    const auto transparentStart = std::chrono::steady_clock::now();
    // Composite thin windows over the completed background. The post pass needs the underlying
    // scene depth and material mask (destination alpha), including for views through a pane.
    if (!dataView && impl.opaqueCount < impl.drawOrder.size())
    {
        glEnable(GL_BLEND);
        glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE);
        glDepthMask(GL_FALSE);
        if (impl.opaqueCount < impl.particleStart)
        {
            impl.drawItems(frame, 0, impl.opaqueCount, impl.particleStart);
        }
        if (impl.particleStart < impl.drawOrder.size())
        {
            // Separate attachments avoid a depth feedback loop without copying the scene.
            if (!view.scene.particleTarget)
            {
                GLuint target = 0;
                glCreateFramebuffers(1, &target);
                view.scene.particleTarget = gl::GLFramebuffer(target);
                gl::setObjectLabel(GL_FRAMEBUFFER, target, "Particle colour target");
                glNamedFramebufferTexture(target, GL_COLOR_ATTACHMENT0, view.scene.color.id(), 0);
                RM_ASSERT(glCheckNamedFramebufferStatus(target, GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE,
                          "Particle target is incomplete");
            }
            glBindFramebuffer(GL_FRAMEBUFFER, view.scene.particleTarget.id());
            glBindSampler(shader_bindings::kTextureSceneDepth, 0);
            glBindTextureUnit(shader_bindings::kTextureSceneDepth, view.scene.depth.id());
            glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE, GL_ZERO, GL_ONE);
            impl.drawItems(frame, 0, impl.particleStart, impl.drawOrder.size());
            glBindTextureUnit(shader_bindings::kTextureSceneDepth, 0);
            glBindFramebuffer(GL_FRAMEBUFFER, sceneFramebuffer);
        }
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }
    if (frame.indirectDraws && !impl.commands.empty())
        glBindBuffer(GL_DRAW_INDIRECT_BUFFER, 0);
    if (debugView == DebugView::Wireframe)
    {
        impl.drawWireframe(frame, debugProgram);
    }
    if (!dataView && frame.grid)
    {
        const bool validGrid = isValid(*frame.grid);
        RM_ASSERT(validGrid, "Grid settings need a positive cell size and fade distance and majorLineEvery >= 1");
        if (validGrid && ensureShader(impl.gridShader, kGridShaderName, "floor grid"))
        {
            impl.drawGrid(*frame.grid);
        }
    }
    view.frameTimer.endPass(RenderPass::Grid);
    const auto finishStart = std::chrono::steady_clock::now();

    // Both targets hold display-encoded values from here on; nothing below converts them.
    glDisable(GL_FRAMEBUFFER_SRGB);
    GLuint imageFramebuffer = sceneFramebuffer;
    const bool desaturate = settings.desaturation > 0.0f && debugView == DebugView::None;
    if ((impl.colorLevels > 0 || cinematic || desaturate) &&
        ensureShader(impl.retroColorShader, kRetroColorShaderName, "retro colour pass"))
    {
        impl.resizeColorTarget(view.post, layout.internalWidth, layout.internalHeight, "Retro colour");
        if (cinematic)
        {
            glGenerateTextureMipmap(view.scene.color.id());
        }
        imageFramebuffer = impl.drawRetroColor(sceneFramebuffer);
    }
    view.frameTimer.endPass(RenderPass::Post);
    const auto upscaleStart = std::chrono::steady_clock::now();

    // Scale the image into the window's back buffer or the output texture (bilinear upscaling therefore blends in
    // display space), on black where the image does not cover it.
    GLuint outputFramebuffer = 0;
    switch (frame.output)
    {
    case FrameOutput::Window:
        break;
    case FrameOutput::Texture:
        impl.resizeColorTarget(view.output, frame.width, frame.height, "Frame output");
        outputFramebuffer = view.output.framebuffer.id();
        break;
    }
    constexpr glm::vec4 kBarColor{0.0f, 0.0f, 0.0f, 1.0f};
    glClearNamedFramebufferfv(outputFramebuffer, GL_COLOR, 0, &kBarColor.r);
    const PixelRect& output = layout.output;
    glBlitNamedFramebuffer(imageFramebuffer, outputFramebuffer, 0, 0, static_cast<GLint>(layout.internalWidth),
                           static_cast<GLint>(layout.internalHeight), static_cast<GLint>(output.x),
                           static_cast<GLint>(output.y), static_cast<GLint>(output.x + output.width),
                           static_cast<GLint>(output.y + output.height), GL_COLOR_BUFFER_BIT,
                           blitFilter(settings.upscaleFilter));
    const auto uiStart = std::chrono::steady_clock::now();
    // Redraw visible document meshes on their own grid. Their low-resolution originals still
    // contribute to scene depth and lighting. Preserve debugging, lens defocus and quantized depth.
    if (!impl.documentDraws.empty() && debugView == DebugView::None && !impl.retroDepth && !desaturate &&
        output.height > layout.internalHeight && settings.lensDefocus == 0.f &&
        ensureShader(impl.documentSurfaceShader, "Ui/Surface", "document surface pass"))
    {
        const GLuint program = impl.shaders[impl.documentSurfaceShader.handle.index].program.id();
        if (program)
        {
            glBindFramebuffer(GL_FRAMEBUFFER, outputFramebuffer);
            impl.drawDocumentSurfaces(frame, output, program);
        }
    }
    // The interface goes over the scaled image, in output pixels.
    if (!frame.ui.empty() && ensureShader(impl.uiShader, kUiShaderName, "interface"))
    {
        glBindFramebuffer(GL_FRAMEBUFFER, outputFramebuffer);
        const GLuint program = impl.shaders[impl.uiShader.handle.index].program.id();
        const gl::GLUiPass::Drawn drawn = impl.uiPass.draw(
            program, impl.emptyVertexArray.id(), impl.whiteTexture.id(), frame.ui, frame.width, frame.height,
            [&impl](TextureHandle texture) -> GLuint
            {
                if (texture.index >= impl.textures.size())
                {
                    return 0;
                }
                const GLTextureSlot& slot = impl.textures[texture.index];
                return slot.preview ? slot.preview.id() : slot.texture.id();
            });
        view.stats.drawCalls += drawn.drawCalls;
        view.stats.triangles += drawn.triangles;
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    view.frameTimer.endPass(RenderPass::Present);

    RendererStats& stats = view.stats;
    stats.gpuSampleLag = view.frameTimer.sampleLag();
    stats.gpuMilliseconds = view.frameTimer.frameMilliseconds();
    stats.passGpuMilliseconds = view.frameTimer.passMilliseconds();
    stats.textureBytes = impl.textureBytes + impl.shadowMaps.textureBytes();
    stats.bufferBytes = impl.bufferBytes + impl.shadowMaps.bufferBytes() + impl.uiPass.bufferBytes();
    if (impl.documentRenderer)
        impl.documentRenderer->addStats(stats);
    const auto end = std::chrono::steady_clock::now();
    using Milliseconds = std::chrono::duration<float, std::milli>;
    stats.prepareMilliseconds = Milliseconds(shadowStart - prepareStart).count();
    stats.shadowMilliseconds = Milliseconds(sceneStart - shadowStart).count();
    stats.sceneMilliseconds = Milliseconds(finishStart - sceneStart).count();
    stats.finishMilliseconds = Milliseconds(end - finishStart).count();
    stats.cpuMilliseconds = Milliseconds(end - cpuStart).count();
    detail.opaqueMs = Milliseconds(skyStart - sceneStart).count();
    detail.skyMs = Milliseconds(transparentStart - skyStart).count();
    detail.transparentMs = Milliseconds(finishStart - transparentStart).count();
    detail.postMs = Milliseconds(upscaleStart - finishStart).count();
    detail.upscaleMs = Milliseconds(uiStart - upscaleStart).count();
    detail.uiMs = Milliseconds(end - uiStart).count();
}

const SkyLighting& Renderer::Impl::skyLighting(const SkySettings& sky)
{
    if (cachedSky != sky)
    {
        cachedSkyLighting = evaluateSkyLighting(sky);
        cachedSky = sky;
    }
    return cachedSkyLighting;
}

SunLight Renderer::Impl::uploadFrameUniforms(const FrameView& frame, const UpscaleLayout& layout,
                                             const SkySettings* sky, bool shadows)
{
    const float aspectRatio = static_cast<float>(layout.internalWidth) / static_cast<float>(layout.internalHeight);
    const glm::mat4 view = frame.camera.viewMatrix();
    const glm::mat4 projection = frame.camera.projectionMatrix(aspectRatio);
    const bool validColorBits = frame.settings.colorBitsPerChannel <= kMaxColorBitsPerChannel;
    RM_ASSERT(validColorBits, "colorBitsPerChannel must be at most kMaxColorBitsPerChannel");
    colorLevels =
        rm::retroColorLevels(validColorBits ? frame.settings.colorBitsPerChannel : 0, frame.settings.dithering);
    glm::vec4 fogColor{0.0f};
    glm::vec4 fogRange{0.0f};
    if (const std::optional<FogSettings>& fog = frame.settings.fog)
    {
        const bool validFog = isValidFog(*fog);
        RM_ASSERT(validFog, "Fog needs a colour >= 0, start >= 0, end > start and skyAmount in [0, 1]");
        if (validFog)
        {
            fogColor = glm::vec4(fog->color, fog->skyAmount);
            fogRange = glm::vec4(fog->start, fog->end, 1.0f, 0.0f);
        }
    }
    FrameUniforms frameData{
        .view = view,
        .projection = projection,
        .viewProjection = projection * view,
        .cameraPosition = glm::vec4(frame.camera.position, 1.0f),
        .sunDirection = glm::vec4(glm::normalize(kNeutralSunDirection), 0.0f),
        .sunColor = glm::vec4(glm::vec3(kNeutralSunColor), 0.0f),
        .ambientColor = glm::vec4(glm::vec3(kNeutralAmbientColor), 0.0f),
        .retroVertex = retroVertex,
        .internalSize =
            glm::vec4(static_cast<float>(layout.internalWidth), static_cast<float>(layout.internalHeight),
                      frame.settings.elapsedSeconds,
                      frame.settings.debugView == DebugView::None ? frame.settings.desaturation : 0.0f),
        .retroColor = glm::vec4(static_cast<float>(colorLevels), frame.settings.dithering ? 1.0f : 0.0f,
                                frame.settings.debugView == DebugView::None ? frame.settings.cinematicStrength : 0.0f,
                                frame.settings.lensDefocus),
        .fogColor = fogColor,
        .fogRange = fogRange,
    };
    if (sky != nullptr)
    {
        const SkyLighting& lighting = skyLighting(*sky);
        frameData.sunDirection = glm::vec4(lighting.sunDirection, 0.0f);
        frameData.sunColor = glm::vec4(lighting.sunColor * sky->exposure, 0.0f);
        frameData.ambientColor = glm::vec4(lighting.ambientColor * sky->exposure, 0.0f);
    }

    if (frame.lights.size() > kMaxLights && !warnedAboutLightCount)
    {
        RM_LOG_WARN("Renderer", "A frame has {} lights; only the first {} are used", frame.lights.size(), kMaxLights);
        warnedAboutLightCount = true;
    }
    const float exposure = sky != nullptr ? sky->exposure : 1.0f;
    LightsUniforms lightData{};
    lightData.lightingMode = static_cast<int32_t>(frame.settings.lightingMode);
    shadowedSpotCount = 0;
    for (const Light& light : frame.lights.first(std::min(frame.lights.size(), kMaxLights)))
    {
        const bool valid = isValidLight(light);
        RM_ASSERT(valid, "Light needs intensity >= 0, a positive range, a non-zero direction and valid cone angles");
        if (!valid)
        {
            continue;
        }
        int shadowLayer = -1;
        if (shadows && light.type == LightType::Spot && light.castsShadows)
        {
            if (shadowedSpotCount < kMaxShadowedSpotLights)
            {
                shadowLayer = static_cast<int>(shadowedSpotCount);
                shadowedSpots[shadowedSpotCount++] = light;
            }
            else if (!warnedAboutShadowedSpotCount)
            {
                RM_LOG_WARN("Renderer", "More than {} spot lights cast shadows; the others light without shadows",
                            kMaxShadowedSpotLights);
                warnedAboutShadowedSpotCount = true;
            }
        }
        lightData.lights[static_cast<std::size_t>(lightData.count++)] = toUniforms(light, exposure, shadowLayer);
    }
    glNamedBufferSubData(lightUniforms.id(), 0, sizeof(LightsUniforms), &lightData);
    glBindBufferBase(GL_UNIFORM_BUFFER, shader_bindings::kUniformBlockLights, lightUniforms.id());
    glNamedBufferSubData(frameUniforms.id(), 0, sizeof(FrameUniforms), &frameData);
    glBindBufferBase(GL_UNIFORM_BUFFER, shader_bindings::kUniformBlockFrame, frameUniforms.id());

    const glm::vec3 sunColor(frameData.sunColor);
    return SunLight{.directionToSun = glm::vec3(frameData.sunDirection), .shines = glm::dot(sunColor, sunColor) > 0.0f};
}

namespace
{

glm::vec4 rowOf(const glm::mat4& matrix, int row)
{
    return {matrix[0][row], matrix[1][row], matrix[2][row], matrix[3][row]};
}

// Reverse Z in a zero-to-one clip volume. Keep one metre of slack for animated and snapped vertices.
using Frustum = std::array<glm::vec4, 6>;
Frustum cameraPlanes(const glm::mat4& matrix)
{
    const auto x = rowOf(matrix, 0);
    const auto y = rowOf(matrix, 1);
    const auto z = rowOf(matrix, 2);
    const auto w = rowOf(matrix, 3);
    Frustum planes{w + x, w - x, w + y, w - y, w - z, z};
    for (auto& plane : planes)
    {
        plane /= glm::length(glm::vec3(plane));
    }
    return planes;
}

uint64_t cameraRanges(const Frustum& planes, const glm::mat4& model, const GLMesh& mesh)
{
    constexpr float kMarginMetres = 1.0f;
    const glm::vec4 centre = model * glm::vec4((mesh.boundsMin + mesh.boundsMax) * 0.5f, 1.0f);
    const glm::vec3 extent = (mesh.boundsMax - mesh.boundsMin) * 0.5f;
    const glm::mat3 toLocal = glm::transpose(glm::mat3(model));
    // Only test subranges against planes that actually cross the outer box.
    Frustum crossing;
    std::size_t count = 0;
    for (const auto& plane : planes)
    {
        const glm::vec3 normal = toLocal * glm::vec3(plane);
        const float radius = glm::dot(glm::abs(normal), extent);
        const float distance = glm::dot(centre, plane) + kMarginMetres;
        if (distance < -radius)
        {
            return 0;
        }
        if (distance < radius && !mesh.ranges.empty())
        {
            crossing[count++] = glm::vec4(normal, glm::dot(model[3], plane) + kMarginMetres);
        }
    }
    if (count == 0)
    {
        return kEntireMesh;
    }
    uint64_t visible = kEntireMesh;
    for (std::size_t i = 0; i < mesh.ranges.size(); ++i)
    {
        const auto& range = mesh.ranges[i];
        for (std::size_t j = 0; j < count; ++j)
        {
            const glm::vec3 normal(crossing[j]);
            const float radius = glm::dot(glm::abs(normal), range.extent);
            if (glm::dot(normal, range.centre) + crossing[j].w < -radius)
            {
                visible &= ~(uint64_t{1} << i);
                break;
            }
        }
    }
    // Bits above the last range are unused, including the case of exactly 64 ranges.
    return visible == kEntireMesh ? visible : visible & (kEntireMesh >> (kMaxRanges - mesh.ranges.size()));
}

} // namespace

void Renderer::Impl::prepareDraws(const FrameView& frame, const glm::mat4& viewProjection, bool keepCasters)
{
    const auto planes = cameraPlanes(viewProjection);
    visibleRanges.resize(frame.draws.size());
    drawOrder.clear();
    documentDraws.clear();
    opaqueCount = particleStart = 0;
    for (uint32_t index = 0; index < frame.draws.size(); ++index)
    {
        const bool valid = isValid(frame.draws[index]);
        RM_ASSERT(valid, "Draw item has an invalid mesh or material handle");
        if (valid)
        {
            const DrawItem& item = frame.draws[index];
            const GLMesh& mesh = meshes[item.mesh.index];
            visibleRanges[index] = cameraRanges(planes, item.transform, mesh);
            if (visibleRanges[index] == 0)
            {
                ++currentView->stats.culledDraws;
                if (!keepCasters)
                {
                    continue; // Skip sorting, normal matrix construction and object upload too.
                }
            }
            drawOrder.push_back(index);
        }
    }
    if (drawOrder.empty())
    {
        return;
    }
    // Additive particles commute. Keep them after back-to-front windows and out of the caster range.
    particleStart = drawOrder.size();
    if (particleShader.isValid())
    {
        const auto particles = std::ranges::partition(
            drawOrder, [this, &frame](uint32_t index)
            { return materials[frame.draws[index].material.index].desc.shader != particleShader; });
        particleStart -= particles.size();
    }
    opaqueCount = particleStart;
    if (windowShader.isValid())
    {
        const auto windows = std::ranges::partition(
            std::span(drawOrder).first(particleStart), [this, &frame](uint32_t index)
            { return materials[frame.draws[index].material.index].desc.shader.index != windowShader.index; });
        opaqueCount -= windows.size();
        if (windows.size() > 1)
        {
            const glm::mat4 view = frame.camera.viewMatrix();
            std::ranges::sort(windows, {},
                              [this, &frame, &view](uint32_t index)
                              {
                                  const DrawItem& item = frame.draws[index];
                                  const GLMesh& mesh = meshes[item.mesh.index];
                                  const glm::vec4 centre((mesh.boundsMin + mesh.boundsMax) * 0.5f, 1.0f);
                                  return std::pair((view * (item.transform * centre)).z, index);
                              });
        }
    }
    std::ranges::sort(std::span(drawOrder).first(opaqueCount), {},
                      [this, &frame](uint32_t index)
                      {
                          const DrawItem& item = frame.draws[index];
                          return std::tuple(materials[item.material.index].desc.shader.index, item.material.index,
                                            item.mesh.index);
                      });

    glm::vec4 maskParams{0.0f};
    if (const auto& mask = frame.settings.groundMask)
    {
        constexpr int side = GroundMask::kSize;
        if (!groundMaskTexture.id())
        {
            groundMaskTexture = gl::createTexture2D(side, side, 1, GL_RG8, "Ground visibility");
            glTextureParameteri(groundMaskTexture.id(), GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTextureParameteri(groundMaskTexture.id(), GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTextureParameteri(groundMaskTexture.id(), GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTextureParameteri(groundMaskTexture.id(), GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            textureBytes += side * side * 2;
        }
        glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
        glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
        glPixelStorei(GL_UNPACK_SKIP_ROWS, 0);
        glPixelStorei(GL_UNPACK_SKIP_PIXELS, 0);
        glTextureSubImage2D(groundMaskTexture.id(), 0, 0, 0, side, side, GL_RG, GL_UNSIGNED_BYTE, mask->samples.data());
        glBindSampler(shader_bindings::kTextureGroundMask, 0);
        glBindTextureUnit(shader_bindings::kTextureGroundMask, groundMaskTexture.id());
        maskParams = {static_cast<float>(mask->x), static_cast<float>(mask->z), 1.0f / side,
                      std::clamp((frame.settings.elapsedSeconds - mask->updated) / GroundMask::kBlendSeconds, 0.0f, 1.0f)};
    }
    reserveObjectUniforms(drawOrder.size());
    objectUniformData.resize(drawOrder.size() * objectUniformStride);
    for (std::size_t slot = 0; slot < drawOrder.size(); ++slot)
    {
        const glm::mat4& model = frame.draws[drawOrder[slot]].transform;
        const ObjectUniforms object{model, glm::mat4(glm::inverseTranspose(glm::mat3(model))),
                                    frame.draws[drawOrder[slot]].receivesGroundMask ? maskParams : glm::vec4(0.0f)};
        std::memcpy(objectUniformData.data() + slot * objectUniformStride, &object, sizeof(object));
    }
    glNamedBufferSubData(objectUniforms.id(), 0, static_cast<GLsizeiptr>(objectUniformData.size()),
                         objectUniformData.data());
}

void Renderer::Impl::filterVisibleTriangles(const FrameView& frame, const glm::mat4& viewProjection)
{
    filteredSpans.clear();
    if (!frame.filterTriangles || frame.indirectDraws || frame.cullingViewProjection ||
        frame.settings.debugView != DebugView::None || retroVertex.x > 0 || retroVertex.y > 0)
        return;

    const float width = static_cast<float>(currentView->stats.internalWidth);
    const float height = static_cast<float>(currentView->stats.internalHeight);
    if (height > 480 || width > 1024)
        return;

    std::size_t written = 0;
    filteredSpans.resize(drawOrder.size());
    for (std::size_t slot = 0; slot < drawOrder.size(); ++slot)
    {
        const auto index = drawOrder[slot];
        const auto& item = frame.draws[index];
        const auto& mesh = meshes[item.mesh.index];
        if (!visibleRanges[index] || mesh.positions.empty())
            continue;
        // Moving water, wind, unknown vertex programs and failed shaders use their original indices.
        const auto& material = materials[item.material.index].desc;
        const auto& shader = shaders[material.shader.index];
        if (!shader.program || (shader.name != "Lit/Standard" && shader.name != "Lit/Relief" &&
            shader.name != "Lit/Glazing" && shader.name != "Lit/Window" && shader.name != "Lit/Display"))
            continue;

        const SampleGrid grid(viewProjection * item.transform, width, height);
        const bool backface = material.cullMode == CullMode::Back;
        if (projected.size() < mesh.positions.size())
            projected.resize(mesh.positions.size());
        for (std::size_t i = 0; i < mesh.positions.size(); ++i)
            projected[i] = grid.project(mesh.positions[i]);

        const auto start = written;
        if (filteredIndices.size() < written + mesh.indices.size())
            filteredIndices.resize(std::max(written + mesh.indices.size(), filteredIndices.size() * 2));
        auto& span = filteredSpans[slot];
        span.offset = start * sizeof(uint32_t);
        span.count = 1;
        forVisibleRuns(mesh, visibleRanges[index], [&](GLsizei first, GLsizei count)
        {
            for (GLsizei i = first; i < first + count; i += 3)
            {
                const auto a = mesh.indices[i], b = mesh.indices[i + 1], c = mesh.indices[i + 2];
                filteredIndices[written] = a;
                filteredIndices[written + 1] = b;
                filteredIndices[written + 2] = c;
                const bool keep = grid.coversSample(projected[a], projected[b], projected[c], backface);
                written += keep ? 3 : 0;
            }
        });
        span.indices = static_cast<GLsizei>(written - start);
    }
    if (!written)
        return;
    const auto bytes = written * sizeof(uint32_t);
    if (bytes > filteredCapacity)
    {
        bufferBytes -= filteredCapacity;
        filteredCapacity = std::max(bytes, filteredCapacity * 2);
        filteredBuffer = gl::createDynamicBuffer(filteredCapacity, "Visible triangles");
        bufferBytes += filteredCapacity;
    }
    glNamedBufferSubData(filteredBuffer.id(), 0, static_cast<GLsizeiptr>(bytes), filteredIndices.data());
}

void Renderer::Impl::prepareCommands(const FrameView& frame)
{
    commands.clear();
    commandSpans.resize(drawOrder.size());
    for (std::size_t slot = 0; slot < drawOrder.size(); ++slot)
    {
        const auto index = drawOrder[slot];
        const auto& mesh = meshes[frame.draws[index].mesh.index];
        auto& span = commandSpans[slot];
        span = {.offset = commands.size() * sizeof(IndexedCommand)};
        forVisibleRuns(mesh, visibleRanges[index], [&](GLsizei first, GLsizei count)
        {
            commands.push_back({.count = static_cast<GLuint>(count), .firstIndex = static_cast<GLuint>(first)});
            ++span.count;
            span.indices += count;
        });
    }
    if (commands.empty())
        return;

    const auto bytes = commands.size() * sizeof(IndexedCommand);
    if (bytes > indirectCapacity)
    {
        bufferBytes -= indirectCapacity;
        indirectCapacity = std::max({bytes, indirectCapacity * 2, sizeof(IndexedCommand) * 256});
        indirectBuffer = gl::createDynamicBuffer(indirectCapacity, "Visible index runs");
        bufferBytes += indirectCapacity;
    }
    glNamedBufferSubData(indirectBuffer.id(), 0, static_cast<GLsizeiptr>(bytes), commands.data());
}

void Renderer::Impl::drawRanges(const GLMesh& mesh, uint64_t visible)
{
    if (visible == kEntireMesh)
    {
        glDrawElements(GL_TRIANGLES, mesh.indexCount, GL_UNSIGNED_INT, nullptr);
        countDraw(mesh.indexCount);
        return;
    }

    std::array<GLsizei, kMaxRanges> counts;
    std::array<const void*, kMaxRanges> offsets;
    GLsizei runs = 0;
    GLsizei submitted = 0;
    forVisibleRuns(mesh, visible, [&](GLsizei first, GLsizei count)
    {
        counts[runs] = count;
        offsets[runs] = reinterpret_cast<const void*>(static_cast<uintptr_t>(first) * sizeof(uint32_t));
        ++runs;
        submitted += count;
    });
    if (runs == 1)
    {
        glDrawElements(GL_TRIANGLES, counts[0], GL_UNSIGNED_INT, offsets[0]);
    }
    else
    {
        glMultiDrawElements(GL_TRIANGLES, counts.data(), GL_UNSIGNED_INT, offsets.data(), runs);
    }
    countDraw(submitted);
}

void Renderer::Impl::drawDocumentSurfaces(const FrameView& frame, const PixelRect& output, GLuint program)
{
    glViewport(static_cast<GLint>(output.x), static_cast<GLint>(output.y), static_cast<GLsizei>(output.width),
               static_cast<GLsizei>(output.height));
    glDisable(GL_DEPTH_TEST);
    glUseProgram(program);
    glUniform4f(0, static_cast<float>(output.x), static_cast<float>(output.y), static_cast<float>(output.width),
                static_cast<float>(output.height));
    // The transfer size can vary between hosts. Give every screen in a scene below this grid a
    // consistent intermediate resolution while keeping geometry and depth on the world grid.
    constexpr uint32_t documentHeight = 480;
    const bool limit = frame.settings.internalHeight > 0 && frame.settings.internalHeight < documentHeight &&
                       output.height > documentHeight;
    const float height = static_cast<float>(limit ? documentHeight : output.height);
    glUniform2f(1, std::round(static_cast<float>(output.width) * height / static_cast<float>(output.height)), height);
    glBindSampler(shader_bindings::kTextureSceneDepth, 0);
    glBindTextureUnit(shader_bindings::kTextureSceneDepth, currentView->scene.depth.id());
    glBindSampler(shader_bindings::kTextureBaseColor, 0);
    for (const std::size_t slot : documentDraws)
    {
        const DrawItem& item = frame.draws[drawOrder[slot]];
        const GLMaterial& material = materials[item.material.index];
        const GLMesh& mesh = meshes[item.mesh.index];
        applyCullMode(material.desc.cullMode);
        glBindBufferBase(GL_UNIFORM_BUFFER, shader_bindings::kUniformBlockMaterial, material.uniforms.id());
        glBindTextureUnit(shader_bindings::kTextureBaseColor, baseColorTextureFor(material.desc));
        glBindVertexArray(mesh.vertexArray.id());
        glBindBufferRange(GL_UNIFORM_BUFFER, shader_bindings::kUniformBlockObject, objectUniforms.id(),
                          static_cast<GLintptr>(slot * objectUniformStride), sizeof(ObjectUniforms));
        drawRanges(mesh, visibleRanges[drawOrder[slot]]);
    }
}

void Renderer::Impl::drawAllWith(const FrameView& frame, GLuint program, std::size_t count, bool shadowPass)
{
    glUseProgram(program);
    uint32_t currentMaterial = MaterialHandle::kInvalidIndex;
    for (std::size_t slot = 0; slot < count; ++slot)
    {
        if (!shadowPass && visibleRanges[drawOrder[slot]] == 0)
        {
            continue;
        }
        const DrawItem& item = frame.draws[drawOrder[slot]];
        if (item.material.index != currentMaterial)
        {
            applyCullMode(materials[item.material.index].desc.cullMode);
            currentMaterial = item.material.index;
        }
        const GLMesh& mesh = meshes[item.mesh.index];
        glBindVertexArray(mesh.vertexArray.id());
        glBindBufferRange(GL_UNIFORM_BUFFER, shader_bindings::kUniformBlockObject, objectUniforms.id(),
                          static_cast<GLintptr>(slot * objectUniformStride), sizeof(ObjectUniforms));
        drawRanges(mesh, shadowPass ? kEntireMesh : visibleRanges[drawOrder[slot]]);
    }
}

void Renderer::Impl::drawWireframe(const FrameView& frame, GLuint program)
{
    // Edges lie exactly on the drawn surfaces: test with GL_GEQUAL and pull them towards the camera (larger depth
    // under reverse-Z) so the surfaces do not hide them.
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_GEQUAL);
    glDepthMask(GL_FALSE);
    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    glEnable(GL_POLYGON_OFFSET_LINE);
    glPolygonOffset(1.0f, 1.0f);

    drawAllWith(frame, program, drawOrder.size(), false);

    glDisable(GL_POLYGON_OFFSET_LINE);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glDepthMask(GL_TRUE);
}

void Renderer::Impl::drawItems(const FrameView& frame, GLuint overrideProgram,
                               std::size_t first, std::size_t end)
{
    if (first == end)
    {
        return;
    }
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_GREATER);
    glFrontFace(GL_CCW);

    const bool filterDistance = frame.settings.textureFilter == TextureFilter::Nearest &&
                                frame.settings.cinematicStrength > 0.0f && frame.settings.debugView == DebugView::None &&
                                frame.settings.affineTextureMapping == 0.0f;
    glBindSampler(shader_bindings::kTextureBaseColor,
                  filterDistance ? cinematicNearest.id()
                                 : textureSamplers[static_cast<std::size_t>(frame.settings.textureFilter)].id());
    auto& detail = currentView->stats.cpuDetail;
    using Clock = std::chrono::steady_clock;
    using Milliseconds = std::chrono::duration<float, std::milli>;
    GLuint currentProgram = 0;
    uint32_t currentMaterial = MaterialHandle::kInvalidIndex;
    for (std::size_t slot = first; slot < end; ++slot)
    {
        const DrawItem& item = frame.draws[drawOrder[slot]];
        if (visibleRanges[drawOrder[slot]] == 0)
        {
            continue;
        }
        // These are CPU wall times including any waits in the driver. No GPU synchronisation.
        auto start = frame.measureDraws ? Clock::now() : Clock::time_point{};
        const CommandSpan* filtered = !filteredSpans.empty() && filteredSpans[slot].count ? &filteredSpans[slot] : nullptr;
        if (filtered && !filtered->indices)
            continue;
        const GLMaterial& material = materials[item.material.index];
        if (material.desc.shader == displayShader && material.desc.baseColorTexture.isValid() &&
            textures[material.desc.baseColorTexture.index].document)
            documentDraws.push_back(slot);
        if (item.material.index != currentMaterial)
        {
            const GLuint program = overrideProgram != 0 ? overrideProgram : programFor(material.desc);
            if (program != currentProgram)
            {
                glUseProgram(program);
                currentProgram = program;
                if (frame.measureDraws)
                    ++detail.programBinds;
            }
            glBindBufferBase(GL_UNIFORM_BUFFER, shader_bindings::kUniformBlockMaterial, material.uniforms.id());
            glBindTextureUnit(shader_bindings::kTextureBaseColor, baseColorTextureFor(material.desc));
            applyCullMode(material.desc.cullMode);
            currentMaterial = item.material.index;
            if (frame.measureDraws)
            {
                ++detail.materialBinds;
                const auto now = Clock::now();
                detail.materialMs += Milliseconds(now - start).count();
                start = now;
            }
        }
        const GLMesh& mesh = meshes[item.mesh.index];
        glBindVertexArray(mesh.vertexArray.id());
        glBindBufferRange(GL_UNIFORM_BUFFER, shader_bindings::kUniformBlockObject, objectUniforms.id(),
                          static_cast<GLintptr>(slot * objectUniformStride), sizeof(ObjectUniforms));
        if (frame.measureDraws)
        {
            const auto now = Clock::now();
            detail.objectMs += Milliseconds(now - start).count();
            start = now;
        }
        if (filtered)
        {
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, filteredBuffer.id());
            glDrawElements(GL_TRIANGLES, filtered->indices, GL_UNSIGNED_INT, reinterpret_cast<const void*>(filtered->offset));
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mesh.indexBuffer.id());
            countDraw(filtered->indices);
        }
        else if (frame.indirectDraws)
        {
            const auto& span = commandSpans[slot];
            const auto* offset = reinterpret_cast<const void*>(span.offset);
            if (span.count == 1)
                glDrawElementsIndirect(GL_TRIANGLES, GL_UNSIGNED_INT, offset);
            else
                glMultiDrawElementsIndirect(GL_TRIANGLES, GL_UNSIGNED_INT, offset, span.count, 0);
            countDraw(span.indices);
        }
        else
        {
            drawRanges(mesh, visibleRanges[drawOrder[slot]]);
        }
        if (frame.measureDraws)
        {
            detail.submitMs += Milliseconds(Clock::now() - start).count();
            ++detail.meshDraws;
        }
    }
}

void Renderer::Impl::drawGrid(const GridSettings& grid)
{
    const GLuint program = sceneProgram(shaders[gridShader.handle.index]);
    if (program == 0)
    {
        return; // The build error was logged when the shader loaded.
    }

    const GridUniforms gridData{
        .minorColor = grid.minorLineColor,
        .majorColor = grid.majorLineColor,
        .cellSize = grid.cellSize,
        .majorEvery = static_cast<float>(grid.majorLineEvery),
        .fadeDistance = grid.fadeDistance,
        .padding = 0.0f,
    };
    glNamedBufferSubData(gridUniforms.id(), 0, sizeof(GridUniforms), &gridData);
    glBindBufferBase(GL_UNIFORM_BUFFER, shader_bindings::kUniformBlockGrid, gridUniforms.id());

    // Tested against the scene depth but not written, so objects hide the grid and later passes ignore it. The
    // offset pulls the grid towards the camera (larger depth under reverse-Z) so a floor at Y = 0 does not fight it;
    // with depth precision the shader applies a matching pull to its rounded depth.
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_GREATER);
    glDepthMask(GL_FALSE);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(1.0f, 1.0f);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glUseProgram(program);
    glBindVertexArray(emptyVertexArray.id());
    glDrawArrays(GL_TRIANGLES, 0, 6);
    countDraw(6);

    glDisable(GL_BLEND);
    glDisable(GL_POLYGON_OFFSET_FILL);
    glDepthMask(GL_TRUE);
}

GLuint Renderer::Impl::drawRetroColor(GLuint sceneFramebuffer)
{
    const gl::GLProgram& program = shaders[retroColorShader.handle.index].program;
    if (!program)
    {
        return sceneFramebuffer; // The build error was logged when the shader loaded.
    }

    glBindFramebuffer(GL_FRAMEBUFFER, currentView->post.framebuffer.id());
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_BLEND);
    glBindSampler(shader_bindings::kTextureSceneColor, 0);
    glBindSampler(shader_bindings::kTextureSceneDepth, 0);
    glBindTextureUnit(shader_bindings::kTextureSceneColor, currentView->scene.color.id());
    glBindTextureUnit(shader_bindings::kTextureSceneDepth, currentView->scene.depth.id());
    glUseProgram(program.id());
    glBindVertexArray(emptyVertexArray.id());
    glDrawArrays(GL_TRIANGLES, 0, 3);
    countDraw(3);
    return currentView->post.framebuffer.id();
}

void Renderer::Impl::drawSky(const SkySettings& sky, const Camera& camera, float aspectRatio)
{
    const gl::GLProgram& program = shaders[skyShader.handle.index].program;
    if (!program)
    {
        return; // The build error was logged when the shader loaded.
    }

    const glm::mat4 rotationOnly = glm::mat4(glm::mat3(camera.viewMatrix()));
    const SkyUniforms skyData{
        .inverseViewProjection = glm::inverse(camera.projectionMatrix(aspectRatio) * rotationOnly),
        .sunIntensity = sky.sunIntensity,
        .haze = sky.haze,
        .exposure = sky.exposure,
        .padding = 0.0f,
    };
    glNamedBufferSubData(skyUniforms.id(), 0, sizeof(SkyUniforms), &skyData);
    glBindBufferBase(GL_UNIFORM_BUFFER, shader_bindings::kUniformBlockSky, skyUniforms.id());

    // Drawn after the objects at the far depth (0), so it only covers pixels nothing else was drawn on.
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_GEQUAL);
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);

    glUseProgram(program.id());
    glBindVertexArray(emptyVertexArray.id());
    glDrawArrays(GL_TRIANGLES, 0, 3);
    countDraw(3);

    glDepthMask(GL_TRUE);
}

} // namespace rm
