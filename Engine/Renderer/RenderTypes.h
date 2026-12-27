// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/RenderTypes.h
//  Description: Backend-neutral renderer vocabulary: resource handles, vertex and mesh data, the per-frame view
//               (camera, draw list, optional grid and sky, lights) with its render settings (internal resolution,
//               upscaling, texture filtering, retro vertex, colour and depth effects, fog, lighting mode, shadows,
//               debug view),
//               frame statistics and device
//               information.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Guid.h"
#include "Engine/Renderer/Camera.h"

#include <glm/mat4x4.hpp>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace rm
{

template <typename Tag>
struct RenderHandle
{
    static constexpr uint32_t kInvalidIndex = std::numeric_limits<uint32_t>::max();

    uint32_t index = kInvalidIndex;

    [[nodiscard]] constexpr bool isValid() const { return index != kInvalidIndex; }
    constexpr bool operator==(const RenderHandle&) const = default;
};

using MeshHandle = RenderHandle<struct MeshTag>;
using ShaderHandle = RenderHandle<struct ShaderTag>;
using TextureHandle = RenderHandle<struct TextureTag>;
using MaterialHandle = RenderHandle<struct MaterialTag>;

struct Vertex
{
    glm::vec3 position{0.0f};
    glm::vec3 normal{0.0f, 1.0f, 0.0f};
    // (0, 0) is the bottom-left of a texture.
    glm::vec2 uv{0.0f};
    glm::vec4 color{1.0f};
};

// Triangle list with counter-clockwise front faces.
struct MeshData
{
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
};

// RGBA, 8 bits per channel, rows ordered bottom to top (matching UV (0, 0) at the bottom-left).
struct TextureData
{
    uint32_t width = 0;
    uint32_t height = 0;
    std::vector<uint8_t> pixels; // width * height * 4 bytes
    // Colour images are sRGB-encoded and decoded to linear when sampled. Set false for non-colour data.
    bool srgb = true;
};

enum class CullMode : uint8_t
{
    Back, // Hide triangles facing away from the camera (closed objects).
    None, // Draw both sides (single-sided surfaces such as leaves or paper).
};

// A material is data: which shader draws the surface and with which parameters. All colours are linear.
struct MaterialDesc
{
    ShaderHandle shader;
    glm::vec4 baseColor{1.0f};
    // Multiplied with baseColor. When not set, a built-in white texture is used.
    TextureHandle baseColorTexture;
    CullMode cullMode = CullMode::Back;
};

struct DrawItem
{
    MeshHandle mesh;
    MaterialHandle material;
    glm::mat4 transform{1.0f};
    bool receivesGroundMask = false;
};

// Two interleaved opacity samples per metre in XZ, oldest first. Shared only within a live world.
struct GroundMask
{
    static constexpr int kSize = 64;
    static constexpr float kBlendSeconds = 0.10f;
    std::array<Guid, 2> materials{};
    std::array<uint8_t, kSize * kSize * 2> samples{};
    int x = 0;
    int z = 0;
    float updated = 0.0f;
};

// Reference grid on the ground plane (Y = 0), drawn over the scene's surfaces and hidden behind objects. It follows
// the camera, so it appears endless and fades out towards `fadeDistance`.
struct GridSettings
{
    float cellSize = 1.0f; // metres, > 0
    // Every n-th line is a major line; 1 makes every line major.
    uint32_t majorLineEvery = 10;
    // Linear colours; alpha is the line opacity. Defaults are sRGB greys 0.55 and 0.35.
    glm::vec4 minorLineColor{0.26f, 0.26f, 0.26f, 0.6f};
    glm::vec4 majorLineColor{0.11f, 0.11f, 0.11f, 0.8f};
    float fadeDistance = 50.0f; // metres from the camera, > 0
};

// Procedural sky with a sun (single-scattering atmosphere). Drawn behind everything instead of the clear colour,
// and its sunlight and sky light light the scene.
struct SkySettings
{
    // Points from the ground towards the sun; normalised by the renderer, must not be zero. y < 0 is below the horizon.
    glm::vec3 sunDirection{-0.44f, 0.61f, -0.66f};
    float sunIntensity = 10.0f; // >= 0, relative sunlight strength at the top of the atmosphere
    float haze = 1.0f;          // >= 0, amount of dust and moisture in the air; 0 is perfectly clear
    float exposure = 1.0f;      // > 0, brightness multiplier applied before tone mapping

    bool operator==(const SkySettings&) const = default;
};

enum class LightType : uint8_t
{
    Directional, // Parallel light from far away, like a second sun; uses `direction` only.
    Point,       // Shines in all directions from `position`, fading out at `range`.
    Spot,        // Cone of light from `position` along `direction`, fading out at `range`.
};

// A light in addition to the sky's sun. Lights are diffuse (no highlights).
struct Light
{
    LightType type = LightType::Point;
    glm::vec3 position{0.0f};
    // The way the light shines (directional and spot); normalised by the renderer, must not be zero.
    glm::vec3 direction{0.0f, -1.0f, 0.0f};
    glm::vec3 color{1.0f}; // linear
    // >= 0. Directional: light on a surface facing it. Point and spot: the same at 1 m, falling off with the
    // square of the distance.
    float intensity = 1.0f;
    float range = 10.0f; // metres, > 0 (point and spot)
    // Spot only: half-angles in radians, full brightness inside `innerConeAngle`, none outside `outerConeAngle`.
    // 0 <= inner <= outer < pi / 2.
    float innerConeAngle = 0.35f;
    float outerConeAngle = 0.5f;
    // Spot only (other types ignore it): objects block this light when the frame has shadows enabled.
    bool castsShadows = false;
};

// Lights after the first kMaxLights of a frame are ignored (with a warning).
inline constexpr std::size_t kMaxLights = 16;
// Shadow-casting spot lights after the first kMaxShadowedSpotLights of a frame light without shadows (with a
// warning).
inline constexpr std::size_t kMaxShadowedSpotLights = 4;

// Shadows from the sun (or the neutral light when there is no sky) and from spot lights with `castsShadows`. Every
// draw casts and receives shadows.
struct ShadowSettings
{
    // Sun shadow map size in texels: a power of two from 256 to 8192. Spot lights use half of it.
    uint32_t resolution = 2048;
    // > 0. Sun shadows cover this many metres from the camera and fade out towards the end; spot shadows reach
    // as far as the light's range.
    float distance = 40.0f;
    // true: filtered, soft-edged shadows. false: hard, pixelated edges (retro).
    bool soft = true;
};

enum class LightingMode : uint8_t
{
    PerPixel,  // Lighting computed for every pixel (modern look).
    PerVertex, // Lighting computed at the vertices and blended across each triangle (PS1-era look).
};

// Diagnostic views. The data views (Normals to Shadows) draw every object with the built-in Debug/View shader,
// whatever its material, and hide the sky and grid on a dark background.
enum class DebugView : uint8_t
{
    None,         // Normal rendering.
    Wireframe,    // Normal rendering with every triangle edge drawn over it.
    Normals,      // Surface direction as colour (x = red, y = green, z = blue).
    Uvs,          // Texture coordinates as red/green, with a checker to show stretching.
    Depth,        // Distance from the camera: near is white, far is black.
    LightingOnly, // Every surface white, so only light and shadows are visible.
    Shadows,      // White where the sun and shadow-casting spot lights reach, dark where they are blocked.
};

// Distance fog: surfaces fade linearly to `color` between `start` and `end` metres from the camera (PS1-style).
struct FogSettings
{
    glm::vec3 color{0.6f, 0.65f, 0.7f}; // linear, >= 0
    float start = 10.0f;                // metres, >= 0
    float end = 40.0f;                  // metres, > start
    // How much of the sky the fog colour replaces: 0 leaves the sky untouched, 1 hides it behind plain fog colour so
    // distant objects melt into the background. Range [0, 1].
    float skyAmount = 1.0f;
};

// How the low-resolution image is scaled up to the window.
enum class UpscaleFilter : uint8_t
{
    Nearest,  // Sharp, square pixels.
    Bilinear, // Smoothed pixels.
};

// How textures are sampled.
enum class TextureFilter : uint8_t
{
    Nearest,   // Sharp texels, no mipmaps (PS1-era look; distant textures shimmer).
    Bilinear,  // Smoothed texels, no mipmaps.
    Trilinear, // Smoothed texels blended between mipmaps (modern look).
};

// The renderer's look, independent of the scene content. Every field works on its own.
struct RenderSettings
{
    // 0: the scene is drawn at the window's resolution. Otherwise it is drawn this many pixels tall (at most
    // kMaxInternalHeight) and scaled up to the window; the width follows the aspect ratio.
    uint32_t internalHeight = 0;
    // Width / height of the image (> 0). Empty: the window's shape. Otherwise the image keeps this shape and the
    // rest of the window is black (letterbox or pillarbox).
    std::optional<float> aspectRatio;
    UpscaleFilter upscaleFilter = UpscaleFilter::Nearest;
    // Scale only by whole multiples so every pixel is the same size; the rest of the window is black. Ignored when
    // the image does not fit into the window even once.
    bool integerScaling = false;
    TextureFilter textureFilter = TextureFilter::Trilinear;
    // 0: perspective-correct textures. 1: affine (PS1-style), textures warp and swim on large or nearby triangles.
    // Values in between blend the two. Range [0, 1].
    float affineTextureMapping = 0.0f;
    // 0: off. Otherwise each vertex's screen position snaps to a grid of this many internal pixels (1 = whole
    // pixels, like the PS1), so geometry jitters as it moves. >= 0.
    float vertexSnapPixels = 0.0f;
    // 0: off. Otherwise vertex positions are rounded to this step in metres relative to the camera (PS1-style
    // fixed-point maths), so geometry shimmers as the camera turns. >= 0.
    float vertexPrecision = 0.0f;
    // 0: full colour. Otherwise every colour channel of the image is reduced to this many bits
    // (1..kMaxColorBitsPerChannel; 5 is the PS1's 15-bit colour), so smooth gradients show bands.
    uint32_t colorBitsPerChannel = 0;
    // Ordered 4x4 dithering (the PS1's pattern): a fine pixel pattern that hides the bands of a reduced colour
    // depth. On its own it dithers to the image's 8 bits per channel.
    bool dithering = false;
    // 0: off. Otherwise the depth of every surface pixel is rounded to this step in metres from the camera, like a
    // low-precision depth buffer, so surfaces closer than a step poke through and flicker against each other. >= 0.
    float depthPrecision = 0.0f;
    // No fog when empty.
    std::optional<FogSettings> fog;
    LightingMode lightingMode = LightingMode::PerPixel;
    // No shadows when empty.
    std::optional<ShadowSettings> shadows;
    DebugView debugView = DebugView::None;
    float elapsedSeconds = 0.0f;
    uint32_t maximumHeight = 0; // Zero leaves the selected resolution unchanged.
    float cinematicStrength = 0.0f; // 0 disables cinematic post processing, 1 applies the full effect.
    float lensDefocus = 0.0f; // Cinematic lens blur, from sharp (0) to full (1).
    float desaturation = 0.0f; // Blend the scene towards greyscale before the interface.
    std::shared_ptr<const GroundMask> groundMask;
};

inline constexpr uint32_t kMaxInternalHeight = 4320;
inline constexpr uint32_t kMaxColorBitsPerChannel = 8;

// Where the finished image goes.
enum class FrameOutput : uint8_t
{
    Window,  // The window's back buffer.
    Texture, // An offscreen texture of the frame's size (Renderer::outputTexture()), e.g. an editor viewport. The
             // window is left untouched.
};

// A rectangle of the game's interface (see Engine/UI), drawn over the finished image in pixels of the frame: x to the
// right and y down from the top-left corner.
struct UiQuad
{
    glm::vec2 position{0.0f}; // top-left corner
    glm::vec2 size{0.0f};
    // As seen on screen (display-encoded, not linear); alpha is the opacity. Multiplied with the texture.
    glm::vec4 color{1.0f};
    // Plain colour when invalid. The texture's stored bytes are used as they are (no sRGB conversion).
    TextureHandle texture;
    // Texture coordinates of the top-left and bottom-right corners; the defaults show an upright image.
    glm::vec2 uvTopLeft{0.0f, 1.0f};
    glm::vec2 uvBottomRight{1.0f, 0.0f};
    bool smooth = false; // bilinear instead of nearest texture sampling
};

// Everything the renderer needs for one frame. Built by the application (later by scene systems); the renderer
// keeps no reference to it after render() returns.
struct FrameView
{
    uint32_t width = 0;
    uint32_t height = 0;
    // Linear colour, like every colour the renderer receives.
    glm::vec4 clearColor{0.0f, 0.0f, 0.0f, 1.0f};
    Camera camera;
    std::span<const DrawItem> draws;
    // No grid is drawn when empty.
    std::optional<GridSettings> grid;
    // When empty, the background is clearColor and a neutral white light from a fixed direction is used.
    std::optional<SkySettings> sky;
    // Added to the sun and sky light. Their brightness is scaled by the sky's exposure, like the sun's.
    std::span<const Light> lights;
    RenderSettings settings;
    FrameOutput output = FrameOutput::Window;
    // The view this frame is for, chosen by the application (e.g. the editor's Scene and Game views). Each target
    // keeps its own render targets, output texture and statistics, so several views of different sizes can render
    // every frame without resizing each other's targets.
    uint32_t target = 0;
    // The interface, drawn in order over the image after it has been scaled into the output (so it is crisp at any
    // internal resolution and covers the black bars). Its time counts as part of RenderPass::Present.
    std::span<const UiQuad> ui;
    // Optional observer view. Cull the colour and wireframe passes with another camera's clip matrix,
    // while continuing to project, shade and sort from this frame's camera.
    std::optional<glm::mat4> cullingViewProjection;
    // Enables extra CPU clock reads inside the colour draw loop for live diagnostics.
    bool measureDraws = false;
    // Submit the same visible colour ranges from a GPU command buffer.
    bool indirectDraws = false;
    // Filter static colour triangles against the internal pixel grid before direct submission.
    bool filterTriangles = false;
    // The frame contains a world screen. Preserve its detail even without pointer focus.
    bool hasDocumentSurface = false;
};

// Parts of a frame, in drawing order. Shadows covers every shadow map; Opaque includes the wireframe overlay;
// Post is the retro colour pass (colour depth, dithering); Present is the scaling of the image into the window.
enum class RenderPass : uint8_t
{
    Shadows,
    Opaque,
    Sky,
    Grid,
    Post,
    Present,
};
inline constexpr std::size_t kRenderPassCount = 6;

// Subdivisions of the scene and finish phases. The draw loop counters cover colour meshes
// only and are nested within opaque and transparent submission time.
struct RenderCpuDetail
{
    float opaqueMs = 0;
    float skyMs = 0;
    float transparentMs = 0;
    float postMs = 0;
    float upscaleMs = 0;
    float uiMs = 0;
    bool measuredDraws = false;
    float materialMs = 0;
    float objectMs = 0;
    float submitMs = 0;
    uint32_t materialBinds = 0;
    uint32_t programBinds = 0;
    uint32_t meshDraws = 0;
};

// Measurements of the most recent Renderer::render() call for one FrameView::target.
struct RendererStats
{
    uint32_t internalWidth = 0;
    uint32_t internalHeight = 0;
    uint32_t drawCalls = 0;   // all passes, including shadow maps
    uint64_t triangles = 0;   // all passes
    uint32_t culledDraws = 0; // draws the scene pass skipped because they are outside the camera's view
    uint32_t shadowMapPasses = 0;
    float cpuMilliseconds = 0.0f; // time spent inside render()
    // Subsets of cpuMilliseconds, including driver waits inside the corresponding calls.
    float prepareMilliseconds = 0; // camera culling, sorting and object uploads
    float shadowMilliseconds = 0;
    float sceneMilliseconds = 0;
    float finishMilliseconds = 0; // post, upscale and UI
    // Measured on the GPU a few frames after the work was submitted (so the CPU never waits), so they describe a
    // slightly older frame; 0 until the first measurement arrives.
    float gpuMilliseconds = 0.0f;
    std::array<float, kRenderPassCount> passGpuMilliseconds{}; // indexed by RenderPass
    // GPU memory the renderer has allocated for textures and render targets, and for buffers.
    uint64_t textureBytes = 0;
    uint64_t bufferBytes = 0;
    // Age in submissions on this target when a new GPU sample arrives. Zero means no fresh sample.
    uint32_t gpuSampleLag = 0;
    RenderCpuDetail cpuDetail;
};

struct RendererInfo
{
    std::string vendor;
    std::string device;
    std::string version;
    int majorVersion = 0;
    int minorVersion = 0;
};

} // namespace rm
