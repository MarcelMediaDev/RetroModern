// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Renderer.h
//  Description: Public renderer API. Owns GPU resources (meshes, shaders) behind handles and renders one FrameView
//               per frame. Contains no graphics-API types; the OpenGL implementation lives in Backend/OpenGL.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Result.h"
#include "Engine/Renderer/DocumentRenderer.h"
#include "Engine/Renderer/RenderTypes.h"

#include <filesystem>
#include <functional>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace rm
{

// Returns the address of a graphics API function by name, or null. Provided by the platform window.
using ProcAddressLoader = void* (*)(const char* name);

#if defined(RM_ENABLE_ASSERTS)
// One requested display image in the same bottom-up BGRA8 layout as readOutput.
struct CapturedFrame
{
    uint32_t width = 0;
    uint32_t height = 0;
    std::vector<uint32_t> pixels;
};
#endif

struct RendererDesc
{
    ProcAddressLoader loadProc = nullptr;
    // Folder containing the engine shaders (deployed beside the executable as "Shaders").
    std::filesystem::path shaderDirectory;
    // Routes driver debug messages to the log. Requires a debug context from the window.
    bool enableDebugOutput = false;
};

class Renderer
{
    struct PrivateTag
    {
    };
    struct Impl;

public:
    // Requires the window's graphics context to be current on the calling thread.
    [[nodiscard]] static Result<std::unique_ptr<Renderer>> create(const RendererDesc& desc);

    Renderer(PrivateTag, std::unique_ptr<Impl> impl);
    ~Renderer();

    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;
    Renderer(Renderer&&) = delete;
    Renderer& operator=(Renderer&&) = delete;

    [[nodiscard]] const RendererInfo& info() const;
    [[nodiscard]] DocumentRenderer& documents();

    // Statistics of the most recent render() call for `target` (FrameView::target; GPU times are from a few frames
    // earlier). All zero for a target that was never rendered. The memory figures cover every target. The reference
    // stays valid for the renderer's lifetime for target 0 and for any target once it has rendered a frame.
    [[nodiscard]] const RendererStats& stats(uint32_t target = 0) const;

    // Loads `<shaderDirectory>/<name>.vert` and `.frag`, e.g. name "Lit/Standard". Shader files may use
    // `#include "Common/File.glsl"` (paths relative to the shader directory). Repeated loads of the same name return
    // the same handle.
    // Fails with NotFound/IoError if a stage file cannot be read. If the source fails to preprocess, compile or link,
    // the error is logged and the handle draws with the built-in magenta error shader instead.
    [[nodiscard]] Result<ShaderHandle> loadShader(std::string_view name);

    // Rebuilds every loaded shader whose stage or include files changed on disk since it was last built, behind the
    // same handle, and returns how many were rebuilt. A shader whose new source cannot be read or fails to build logs
    // the error and keeps its previous version (the error shader if it never built). Built-in shaders that were
    // missing are retried on the next frame that needs them once their files change. For development builds; the
    // check reads the contents of every file involved.
    uint32_t reloadChangedShaders(uint32_t* failed = nullptr);

    // Uploads a triangle-list mesh. Fails if the data is empty or an index is out of range.
    [[nodiscard]] Result<MeshHandle> createMesh(const MeshData& data);

    // Uploads an RGBA8 texture with a full mip chain. Fails if the size is zero, larger than the GPU supports, or
    // does not match the pixel count.
    [[nodiscard]] Result<TextureHandle> createTexture(const TextureData& data);

    // Fails if the shader handle, or the texture handle when one is set, does not name a resource of this renderer.
    [[nodiscard]] Result<MaterialHandle> createMaterial(const MaterialDesc& desc);

    // Synchronously group mesh, texture and material uploads on the render thread. Propagate the first error
    // from the callback to restore previous slots and discard newly created handles. Do not render or publish
    // new handles inside the callback. Shader caching is independent of this transaction.
    [[nodiscard]] Result<void> uploadBatch(const std::function<Result<void>()>& upload);

    // Replace the contents behind an existing handle, so everything that holds it draws the new data. Each validates
    // like its create function and leaves the old contents in place on failure.
    [[nodiscard]] Result<void> updateMesh(MeshHandle mesh, const MeshData& data);
    [[nodiscard]] Result<void> updateTexture(TextureHandle texture, const TextureData& data);
    [[nodiscard]] Result<void> updateMaterial(MaterialHandle material, const MaterialDesc& desc);

    // When the frame requests shadows, first draws the shadow maps of the sun and the shadow-casting spot lights
    // ("Shadow/Depth" shader, loaded on first use; if it is missing, the error is logged once and shadows are off).
    // Renders the frame into the scene target (sRGB colour, 32-bit float reverse-Z depth) at the internal resolution
    // of `frame.settings`, then scales it into the window's back buffer, or into the output texture when
    // `frame.output` is Texture (black where the image does not reach). Sets the graphics state it needs at the start,
    // so other code on the same context (the editor's UI) may change it between frames. Draws
    // use depth testing and their material's cull mode, reordered by shader, material and mesh to reduce state changes.
    // Then, when requested by the frame, the sky ("Environment/Sky") fills the background and the grid
    // ("Environment/Grid") is drawn. Both shaders load on first use; if their files are missing, the error is logged
    // once and that pass is skipped. The frame's sky also sets the sun and ambient light shaders receive in
    // Common/Frame.glsl. Debug views use "Debug/View" (loaded on first use; if missing, the error is logged once and
    // the frame renders normally).
    void render(const FrameView& frame);

    // Native handle (the OpenGL texture name) of the image rendered by the latest frame with FrameOutput::Texture for
    // `target`: frame.width x frame.height RGBA8, display-encoded (sample it without sRGB conversion), first row at
    // the bottom. 0 before the first such frame. The handle changes when the frame size changes.
    [[nodiscard]] uint64_t outputTexture(uint32_t target = 0) const;
    [[nodiscard]] bool readOutput(uint32_t target, std::span<uint32_t> pixels) const;

#if defined(RM_ENABLE_ASSERTS)
    // Names refer to retained output or document targets. Only capture performs a readback.
    [[nodiscard]] std::vector<std::string> captureTargets() const;
    [[nodiscard]] Result<CapturedFrame> capture(std::string_view target) const;
#endif

    // A host UI can cover the entire display while sampling independently sized scene and game views.
    // Pair these calls around its draw pass. Pixels are bottom-up BGRA32 for Window::presentSurface.
    void beginSurfaceOverlay(uint32_t width, uint32_t height);
    [[nodiscard]] bool endSurfaceOverlay(std::span<uint32_t> pixels);

    // Native handle of `texture` for showing it in a UI such as an asset preview: its stored bytes without sRGB
    // conversion, so colour textures look as they do in an image viewer; first row at the bottom. 0 for a handle
    // that does not name a texture of this renderer.
    [[nodiscard]] uint64_t previewTexture(TextureHandle texture) const;

private:
    std::unique_ptr<Impl> m_impl;
};

} // namespace rm
