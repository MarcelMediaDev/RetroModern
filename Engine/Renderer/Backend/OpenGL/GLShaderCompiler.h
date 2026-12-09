// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Backend/OpenGL/GLShaderCompiler.h
//  Description: Compiles and links GLSL vertex/fragment programs, injecting the engine's binding #defines and
//               turning driver compile/link logs into rm::Error messages that name the shader.
// =====================================================================================================================

#pragma once

#include "Engine/Core/Result.h"
#include "Engine/Renderer/Backend/OpenGL/GLObjects.h"

#include <string>
#include <string_view>

namespace rm::gl
{

// Inserts the ShaderBindings #defines directly after the `#version` line. Fails if there is no `#version` line.
[[nodiscard]] Result<std::string> injectBindingDefines(std::string_view source, std::string_view shaderName);

[[nodiscard]] Result<GLProgram> compileProgram(std::string_view vertexSource, std::string_view fragmentSource,
                                               std::string_view shaderName);

} // namespace rm::gl
