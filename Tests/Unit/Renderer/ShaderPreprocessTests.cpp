// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Tests/Unit/Renderer/ShaderPreprocessTests.cpp
//  Description: Unit tests for injecting the engine binding #defines into GLSL source (no GPU required).
// =====================================================================================================================

#include "Engine/Renderer/Backend/OpenGL/GLShaderCompiler.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("Binding defines are inserted after #version with a #line directive", "[renderer][shaders]")
{
    const std::string source = "// header\n#version 450 core\nvoid main() {}\n";
    const rm::Result<std::string> result = rm::gl::injectBindingDefines(source, "Test");
    REQUIRE(result.has_value());
    CHECK(result->starts_with("// header\n#version 450 core\n#define RM_ATTRIB_POSITION 0\n"));
    CHECK(result->find("#define RM_ATTRIB_COLOR 1\n#line 3\nvoid main() {}\n") != std::string::npos);
}

TEST_CASE("Shaders without #version are rejected", "[renderer][shaders]")
{
    const rm::Result<std::string> result = rm::gl::injectBindingDefines("void main() {}", "Broken");
    REQUIRE_FALSE(result.has_value());
    CHECK(result.error().code == rm::ErrorCode::ParseError);
    CHECK(result.error().message.find("Broken") != std::string::npos);
}
