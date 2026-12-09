// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Backend/OpenGL/GLShaderCompiler.cpp
//  Description: GLSL preprocessing (#include, binding defines, #line mapping), compilation and linking.
// =====================================================================================================================

#include "Engine/Renderer/Backend/OpenGL/GLShaderCompiler.h"

#include "Engine/Renderer/ShaderBindings.h"

#include <algorithm>
#include <cstdint>
#include <format>
#include <string>
#include <unordered_set>

namespace rm::gl
{

namespace
{

std::string_view trimLeft(std::string_view text)
{
    const std::size_t first = text.find_first_not_of(" \t");
    return first == std::string_view::npos ? std::string_view{} : text.substr(first);
}

// True if `line` is the preprocessor directive `directive` (e.g. "#include"), ignoring leading whitespace.
bool isDirective(std::string_view line, std::string_view directive)
{
    const std::string_view trimmed = trimLeft(line);
    if (!trimmed.starts_with(directive))
    {
        return false;
    }
    if (trimmed.size() == directive.size())
    {
        return true;
    }
    const char next = trimmed[directive.size()];
    return next == ' ' || next == '\t' || next == '"';
}

bool isSafeIncludePath(std::string_view path)
{
    if (path.empty() || path.front() == '/' || path.find('\\') != std::string_view::npos ||
        path.find(':') != std::string_view::npos)
    {
        return false;
    }
    std::size_t start = 0;
    while (start <= path.size())
    {
        const std::size_t end = std::min(path.find('/', start), path.size());
        const std::string_view component = path.substr(start, end - start);
        if (component.empty() || component == "." || component == "..")
        {
            return false;
        }
        start = end + 1;
    }
    return true;
}

class Preprocessor
{
public:
    explicit Preprocessor(const ShaderIncludeLoader& loadInclude)
        : m_loadInclude(loadInclude)
    {
    }

    Result<PreprocessedShader> run(std::string_view source, std::string_view fileName)
    {
        m_output.files.emplace_back(fileName);
        m_included.emplace(fileName);
        if (Result<void> appended = appendFile(source, 0); !appended)
        {
            return std::unexpected(appended.error());
        }
        if (!m_versionSeen)
        {
            return makeError(ErrorCode::ParseError, "Shader '{}' has no #version line", fileName);
        }
        return std::move(m_output);
    }

private:
    Result<std::string> parseIncludePath(std::string_view line, uint32_t fileIndex, std::size_t lineNumber) const
    {
        const std::string_view rest = trimLeft(trimLeft(line).substr(std::string_view("#include").size()));
        const std::size_t close = rest.size() > 1 ? rest.find('"', 1) : std::string_view::npos;
        const std::string_view trailing = close == std::string_view::npos ? "" : trimLeft(rest.substr(close + 1));
        if (!rest.starts_with('"') || close == std::string_view::npos ||
            !(trailing.empty() || trailing.starts_with("//")))
        {
            return makeError(ErrorCode::ParseError, "{}({}): expected #include \"Path/File.glsl\"",
                             m_output.files[fileIndex], lineNumber);
        }
        const std::string_view path = rest.substr(1, close - 1);
        if (!isSafeIncludePath(path))
        {
            return makeError(ErrorCode::ParseError,
                             "{}({}): include path '{}' must be relative to the shader directory, use '/' and "
                             "contain no '.' or '..' components",
                             m_output.files[fileIndex], lineNumber, path);
        }
        return std::string(path);
    }

    Result<void> appendFile(std::string_view source, uint32_t fileIndex)
    {
        const bool isRoot = fileIndex == 0;
        std::size_t lineNumber = 0;
        std::size_t position = 0;
        while (position < source.size())
        {
            const std::size_t end = source.find('\n', position);
            std::string_view line =
                source.substr(position, end == std::string_view::npos ? std::string_view::npos : end - position);
            position = end == std::string_view::npos ? source.size() : end + 1;
            ++lineNumber;
            if (line.ends_with('\r'))
            {
                line.remove_suffix(1);
            }

            if (isDirective(line, "#version"))
            {
                if (!isRoot || m_versionSeen)
                {
                    return makeError(ErrorCode::ParseError,
                                     "{}({}): unexpected #version (only the main shader file "
                                     "may have one, as its first directive)",
                                     m_output.files[fileIndex], lineNumber);
                }
                m_versionSeen = true;
                m_output.source.append(line);
                m_output.source.push_back('\n');
                for (const shader_bindings::Define& define : shader_bindings::kDefines)
                {
                    m_output.source.append(std::format("#define {} {}\n", define.name, define.value));
                }
                m_output.source.append(std::format("#line {} {}\n", lineNumber + 1, fileIndex));
                continue;
            }

            if (isDirective(line, "#include"))
            {
                if (!m_versionSeen)
                {
                    return makeError(ErrorCode::ParseError, "{}({}): #include must come after #version",
                                     m_output.files[fileIndex], lineNumber);
                }
                Result<std::string> path = parseIncludePath(line, fileIndex, lineNumber);
                if (!path)
                {
                    return std::unexpected(path.error());
                }
                if (!m_included.insert(*path).second)
                {
                    m_output.source.push_back('\n'); // Already included; keep the line count unchanged.
                    continue;
                }
                const Result<std::string> included = m_loadInclude(*path);
                if (!included)
                {
                    return makeError(ErrorCode::ParseError, "{}({}): cannot include '{}': {}",
                                     m_output.files[fileIndex], lineNumber, *path, included.error().message);
                }
                const auto includedIndex = static_cast<uint32_t>(m_output.files.size());
                m_output.files.push_back(std::move(*path));
                m_output.source.append(std::format("#line 1 {}\n", includedIndex));
                if (Result<void> appended = appendFile(*included, includedIndex); !appended)
                {
                    return appended;
                }
                m_output.source.append(std::format("#line {} {}\n", lineNumber + 1, fileIndex));
                continue;
            }

            m_output.source.append(line);
            m_output.source.push_back('\n');
        }
        return {};
    }

    const ShaderIncludeLoader& m_loadInclude;
    PreprocessedShader m_output;
    std::unordered_set<std::string> m_included;
    bool m_versionSeen = false;
};

std::string trimmedInfoLog(std::string log)
{
    log.resize(log.find('\0') == std::string::npos ? log.size() : log.find('\0'));
    const std::size_t last = log.find_last_not_of(" \t\r\n");
    log.resize(last == std::string::npos ? 0 : last + 1);
    return log;
}

std::string shaderInfoLog(GLuint shader)
{
    GLint length = 0;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
    std::string log(static_cast<std::size_t>(length > 0 ? length : 0), '\0');
    if (length > 0)
    {
        glGetShaderInfoLog(shader, length, nullptr, log.data());
    }
    return trimmedInfoLog(std::move(log));
}

std::string programInfoLog(GLuint program)
{
    GLint length = 0;
    glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length);
    std::string log(static_cast<std::size_t>(length > 0 ? length : 0), '\0');
    if (length > 0)
    {
        glGetProgramInfoLog(program, length, nullptr, log.data());
    }
    return trimmedInfoLog(std::move(log));
}

std::string sourceFileLegend(const PreprocessedShader& shader)
{
    std::string legend = "Source files:";
    for (std::size_t index = 0; index < shader.files.size(); ++index)
    {
        legend += std::format(" {} = {}{}", index, shader.files[index], index + 1 < shader.files.size() ? "," : "");
    }
    return legend;
}

Result<GLShader> compileStage(GLenum stage, const PreprocessedShader& shader, std::string_view shaderName,
                              std::string_view stageName)
{
    GLShader stageShader(glCreateShader(stage));
    const char* text = shader.source.c_str();
    const auto length = static_cast<GLint>(shader.source.size());
    glShaderSource(stageShader.id(), 1, &text, &length);
    glCompileShader(stageShader.id());

    GLint compiled = GL_FALSE;
    glGetShaderiv(stageShader.id(), GL_COMPILE_STATUS, &compiled);
    if (compiled != GL_TRUE)
    {
        return makeError(ErrorCode::ParseError, "Shader '{}' ({} stage) failed to compile. {}\n{}", shaderName,
                         stageName, sourceFileLegend(shader), shaderInfoLog(stageShader.id()));
    }
    return stageShader;
}

} // namespace

Result<PreprocessedShader> preprocessShader(std::string_view source, std::string_view fileName,
                                            const ShaderIncludeLoader& loadInclude)
{
    return Preprocessor(loadInclude).run(source, fileName);
}

Result<GLProgram> compileProgram(const PreprocessedShader& vertex, const PreprocessedShader& fragment,
                                 std::string_view shaderName)
{
    Result<GLShader> vertexStage = compileStage(GL_VERTEX_SHADER, vertex, shaderName, "vertex");
    if (!vertexStage)
    {
        return std::unexpected(vertexStage.error());
    }
    Result<GLShader> fragmentStage = compileStage(GL_FRAGMENT_SHADER, fragment, shaderName, "fragment");
    if (!fragmentStage)
    {
        return std::unexpected(fragmentStage.error());
    }

    GLProgram program(glCreateProgram());
    glAttachShader(program.id(), vertexStage->id());
    glAttachShader(program.id(), fragmentStage->id());
    glLinkProgram(program.id());
    glDetachShader(program.id(), vertexStage->id());
    glDetachShader(program.id(), fragmentStage->id());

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
