// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Backend/OpenGL/GLShaderCompiler.cpp
//  Description: GLSL program compilation and linking.
// =====================================================================================================================

#include "Engine/Renderer/Backend/OpenGL/GLShaderCompiler.h"

#include "Engine/Renderer/ShaderBindings.h"

#include <algorithm>
#include <format>

namespace rm::gl
{

namespace
{

std::string shaderInfoLog(GLuint shader)
{
    GLint length = 0;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
    std::string log(static_cast<std::size_t>(length > 0 ? length : 0), '\0');
    if (length > 0)
    {
        glGetShaderInfoLog(shader, length, nullptr, log.data());
        log.resize(log.find('\0') == std::string::npos ? log.size() : log.find('\0'));
    }
    return log;
}

std::string programInfoLog(GLuint program)
{
    GLint length = 0;
    glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length);
    std::string log(static_cast<std::size_t>(length > 0 ? length : 0), '\0');
    if (length > 0)
    {
        glGetProgramInfoLog(program, length, nullptr, log.data());
        log.resize(log.find('\0') == std::string::npos ? log.size() : log.find('\0'));
    }
    return log;
}

Result<GLShader> compileStage(GLenum stage, std::string_view source, std::string_view shaderName,
                              std::string_view stageName)
{
    Result<std::string> prepared = injectBindingDefines(source, shaderName);
    if (!prepared)
    {
        return std::unexpected(prepared.error());
    }

    GLShader shader(glCreateShader(stage));
    const char* text = prepared->c_str();
    const auto length = static_cast<GLint>(prepared->size());
    glShaderSource(shader.id(), 1, &text, &length);
    glCompileShader(shader.id());

    GLint compiled = GL_FALSE;
    glGetShaderiv(shader.id(), GL_COMPILE_STATUS, &compiled);
    if (compiled != GL_TRUE)
    {
        return makeError(ErrorCode::ParseError, "Shader '{}' ({} stage) failed to compile:\n{}", shaderName, stageName,
                         shaderInfoLog(shader.id()));
    }
    return shader;
}

} // namespace

Result<std::string> injectBindingDefines(std::string_view source, std::string_view shaderName)
{
    const std::size_t versionPos = source.find("#version");
    if (versionPos == std::string_view::npos)
    {
        return makeError(ErrorCode::ParseError, "Shader '{}' has no #version line", shaderName);
    }
    const std::size_t lineEnd = source.find('\n', versionPos);
    const std::size_t insertPos = lineEnd == std::string_view::npos ? source.size() : lineEnd + 1;

    std::string defines;
    for (const shader_bindings::Define& define : shader_bindings::kDefines)
    {
        defines += std::format("#define {} {}\n", define.name, define.value);
    }

    std::string result;
    result.reserve(source.size() + defines.size() + 1);
    result.append(source.substr(0, insertPos));
    if (lineEnd == std::string_view::npos)
    {
        result.push_back('\n');
    }
    result.append(defines);
    // Keeps driver error line numbers matching the source file.
    result.append(std::format("#line {}\n", std::count(source.begin(), source.begin() + insertPos, '\n') + 1));
    result.append(source.substr(insertPos));
    return result;
}

Result<GLProgram> compileProgram(std::string_view vertexSource, std::string_view fragmentSource,
                                 std::string_view shaderName)
{
    Result<GLShader> vertex = compileStage(GL_VERTEX_SHADER, vertexSource, shaderName, "vertex");
    if (!vertex)
    {
        return std::unexpected(vertex.error());
    }
    Result<GLShader> fragment = compileStage(GL_FRAGMENT_SHADER, fragmentSource, shaderName, "fragment");
    if (!fragment)
    {
        return std::unexpected(fragment.error());
    }

    GLProgram program(glCreateProgram());
    glAttachShader(program.id(), vertex->id());
    glAttachShader(program.id(), fragment->id());
    glLinkProgram(program.id());
    glDetachShader(program.id(), vertex->id());
    glDetachShader(program.id(), fragment->id());

    GLint linked = GL_FALSE;
    glGetProgramiv(program.id(), GL_LINK_STATUS, &linked);
    if (linked != GL_TRUE)
    {
        return makeError(ErrorCode::ParseError, "Shader '{}' failed to link:\n{}", shaderName,
                         programInfoLog(program.id()));
    }
    setObjectLabel(GL_PROGRAM, program.id(), shaderName);
    return program;
}

} // namespace rm::gl
