// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Tests/Unit/Renderer/ShaderPreprocessTests.cpp
//  Description: Unit tests for GLSL preprocessing: binding #defines, #include resolution, #line mapping and error
//               reporting (no GPU required).
// =====================================================================================================================

#include "Engine/Renderer/Backend/OpenGL/GLShaderCompiler.h"

#include <catch2/catch_test_macros.hpp>

#include <map>
#include <string>

namespace
{

// Serves include files from memory and counts how often each is requested.
struct FakeIncludes
{
    std::map<std::string, std::string, std::less<>> files;
    std::map<std::string, int, std::less<>> loads;

    rm::gl::ShaderIncludeLoader loader()
    {
        return [this](std::string_view path) -> rm::Result<std::string>
        {
            ++loads[std::string(path)];
            const auto it = files.find(path);
            if (it == files.end())
            {
                return rm::makeError(rm::ErrorCode::NotFound, "no such file");
            }
            return it->second;
        };
    }
};

} // namespace

TEST_CASE("Binding defines are inserted after #version with a #line directive", "[renderer][shaders]")
{
    FakeIncludes includes;
    const std::string source = "// header\n#version 450 core\nvoid main() {}\n";
    const auto result = rm::gl::preprocessShader(source, "Test.vert", includes.loader());
    REQUIRE(result.has_value());
    CHECK(result->source.starts_with("// header\n#version 450 core\n#define RM_ATTRIB_POSITION 0\n"));
    CHECK(result->source.find("#define RM_UBO_OBJECT 1\n") != std::string::npos);
    CHECK(result->source.ends_with("\n#line 3 0\nvoid main() {}\n"));
    CHECK(result->files == std::vector<std::string>{"Test.vert"});
}

TEST_CASE("Includes are expanded with #line directives naming their source index", "[renderer][shaders]")
{
    FakeIncludes includes;
    includes.files["Common/A.glsl"] = "float a;\n#include \"Common/B.glsl\"\nfloat a2;\n";
    includes.files["Common/B.glsl"] = "float b;";
    const std::string source = "#version 450 core\n#include \"Common/A.glsl\"\nvoid main() {}\n";

    const auto result = rm::gl::preprocessShader(source, "Test.frag", includes.loader());
    REQUIRE(result.has_value());
    CHECK(result->files == std::vector<std::string>{"Test.frag", "Common/A.glsl", "Common/B.glsl"});
    CHECK(result->source.find("#line 2 0\n#line 1 1\nfloat a;\n#line 1 2\nfloat b;\n#line 3 1\nfloat a2;\n"
                              "#line 3 0\nvoid main() {}\n") != std::string::npos);
}

TEST_CASE("Each include file is expanded once, so cycles terminate", "[renderer][shaders]")
{
    FakeIncludes includes;
    includes.files["A.glsl"] = "#include \"B.glsl\"\nfloat a;\n";
    includes.files["B.glsl"] = "#include \"A.glsl\"\nfloat b;\n";
    const std::string source = "#version 450 core\n#include \"A.glsl\"\n#include \"B.glsl\"\n";

    const auto result = rm::gl::preprocessShader(source, "Test.vert", includes.loader());
    REQUIRE(result.has_value());
    CHECK(includes.loads["A.glsl"] == 1);
    CHECK(includes.loads["B.glsl"] == 1);
    CHECK(result->files.size() == 3);
}

TEST_CASE("Shader preprocessing reports clear errors", "[renderer][shaders]")
{
    FakeIncludes includes;
    includes.files["HasVersion.glsl"] = "#version 450 core\n";

    const auto expectError = [&includes](const std::string& source, const std::string& expectedText)
    {
        const auto result = rm::gl::preprocessShader(source, "Main.vert", includes.loader());
        REQUIRE_FALSE(result.has_value());
        CHECK(result.error().code == rm::ErrorCode::ParseError);
        INFO(result.error().message);
        CHECK(result.error().message.find(expectedText) != std::string::npos);
    };

    SECTION("missing #version")
    {
        expectError("void main() {}", "Main.vert");
    }
    SECTION("missing include file names the file and line")
    {
        expectError("#version 450 core\n\n#include \"Missing.glsl\"\n", "Main.vert(3): cannot include 'Missing.glsl'");
    }
    SECTION("include before #version")
    {
        expectError("#include \"A.glsl\"\n#version 450 core\n", "after #version");
    }
    SECTION("#version inside an include")
    {
        expectError("#version 450 core\n#include \"HasVersion.glsl\"\n", "HasVersion.glsl(1)");
    }
    SECTION("unquoted include")
    {
        expectError("#version 450 core\n#include <A.glsl>\n", "expected #include");
    }
    SECTION("parent directory components are rejected")
    {
        expectError("#version 450 core\n#include \"../Secret.glsl\"\n", "must be relative");
    }
    SECTION("absolute paths are rejected")
    {
        expectError("#version 450 core\n#include \"C:/A.glsl\"\n", "must be relative");
    }
}
