// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Backend/OpenGL/GLShaderCompiler.h
//  Description: GLSL preprocessing (#include resolution and the engine's binding #defines) and compilation of
//               vertex/fragment programs, turning driver compile/link logs into rm::Error messages that name the
//               shader and every source file involved.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Result.h"
#include "Engine/Renderer/Backend/OpenGL/GLObjects.h"

#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace rm::gl
{

// Returns the text of an include file given its path relative to the shader directory.
using ShaderIncludeLoader = std::function<Result<std::string>(std::string_view path)>;

struct PreprocessedShader
{
    std::string source;
    // files[i] is the file the driver reports as source string i in error messages ("1(12): error ...").
    std::vector<std::string> files;
};

// Produces compilable GLSL from `source`:
//  - inserts the ShaderBindings #defines directly after the `#version` line;
//  - replaces each `#include "Path/File.glsl"` line (after `#version`) with that file's contents. Paths are relative
//    to the shader directory; each file is included at most once, so include cycles are harmless;
//  - emits `#line <line> <file index>` directives so driver errors point at the right file and line.
// Fails if `#version` is missing, an include path is malformed or cannot be loaded, or an include has `#version`.
[[nodiscard]] Result<PreprocessedShader> preprocessShader(std::string_view source, std::string_view fileName,
                                                          const ShaderIncludeLoader& loadInclude);

[[nodiscard]] Result<GLProgram> compileProgram(const PreprocessedShader& vertex, const PreprocessedShader& fragment,
                                               std::string_view shaderName);

} // namespace rm::gl
