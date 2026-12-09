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
#include "Engine/Renderer/RenderTypes.h"

#include <filesystem>
#include <memory>
#include <string_view>

namespace rm
{

// Returns the address of a graphics API function by name, or null. Provided by the platform window.
using ProcAddressLoader = void* (*)(const char* name);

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

    // Loads `<shaderDirectory>/<name>.vert` and `.frag`, e.g. name "Debug/NormalShaded". Shader files may use
    // `#include "Common/File.glsl"` (paths relative to the shader directory). Repeated loads of the same name return
    // the same handle.
    // Fails with NotFound/IoError if a stage file cannot be read. If the source fails to preprocess, compile or link,
    // the error is logged and the handle draws with the built-in magenta error shader instead.
    [[nodiscard]] Result<ShaderHandle> loadShader(std::string_view name);

    // Uploads a triangle-list mesh. Fails if the data is empty or an index is out of range.
    [[nodiscard]] Result<MeshHandle> createMesh(const MeshData& data);

    // Renders the frame to the window's back buffer: clears it, then draws every item with depth testing and
    // back-face culling. Items are reordered by shader and mesh to reduce state changes.
    void render(const FrameView& frame);

private:
    std::unique_ptr<Impl> m_impl;
};

} // namespace rm
