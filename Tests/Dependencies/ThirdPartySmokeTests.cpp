// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Tests/Dependencies/ThirdPartySmokeTests.cpp
//  Description: Smoke tests proving every third-party dependency compiles, links and matches the
//               engine's build configuration.
// =====================================================================================================================

#include <Jolt/Jolt.h>
#include <imgui.h>

#include <ImGuizmo.h>
#include <Jolt/Core/Factory.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/RegisterTypes.h>
#include <RmlUi/Core/Core.h>
#include <SDL3/SDL.h>
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <entt/entt.hpp>
#include <fastgltf/core.hpp>
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <miniaudio.h>
#include <nlohmann/json.hpp>
#include <sol/sol.hpp>
#include <stb_image.h>
#include <tiny_obj_loader.h>

#include <array>
#include <cstddef>
#include <memory>
#include <string>
#include <string_view>

TEST_CASE("SDL3 links and reports major version 3", "[deps]")
{
    CHECK(SDL_VERSIONNUM_MAJOR(SDL_GetVersion()) == 3);
}

TEST_CASE("RmlUi Core links and reports its major version", "[deps]")
{
    CHECK(Rml::GetVersion().starts_with("6."));
}

TEST_CASE("glad links and fails cleanly without a GL context", "[deps]")
{
    CHECK(gladLoadGLLoader([](const char*) -> void* { return nullptr; }) == 0);
}

TEST_CASE("GLM rotates a vector about +Y using the engine's right-handed convention", "[deps]")
{
    const glm::mat4 rotation = glm::rotate(glm::mat4(1.0f), glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    const glm::vec4 forward = rotation * glm::vec4(0.0f, 0.0f, -1.0f, 0.0f);
    CHECK(forward.x == Catch::Approx(-1.0f).margin(1e-5));
    CHECK(forward.z == Catch::Approx(0.0f).margin(1e-5));
}

TEST_CASE("EnTT creates entities and components", "[deps]")
{
    entt::registry registry;
    const entt::entity entity = registry.create();
    registry.emplace<int>(entity, 42);
    CHECK(registry.get<int>(entity) == 42);
}

TEST_CASE("Dear ImGui (docking) and ImGuizmo share a context", "[deps]")
{
    ImGuiContext* context = ImGui::CreateContext();
    ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    ImGuizmo::SetImGuiContext(context);
    CHECK_FALSE(ImGuizmo::IsUsing());
    ImGui::DestroyContext(context);
}

TEST_CASE("Jolt registers types with matching build configuration and creates shapes", "[deps]")
{
    JPH::RegisterDefaultAllocator();
    auto factory = std::make_unique<JPH::Factory>();
    JPH::Factory::sInstance = factory.get();
    JPH::RegisterTypes();

    const JPH::BoxShapeSettings settings(JPH::Vec3(1.0f, 2.0f, 3.0f));
    const JPH::ShapeSettings::ShapeResult result = settings.Create();
    REQUIRE(result.IsValid());
    CHECK(result.Get()->GetVolume() == Catch::Approx(48.0f));

    JPH::UnregisterTypes();
    JPH::Factory::sInstance = nullptr;
}

TEST_CASE("miniaudio links", "[deps]")
{
    CHECK(std::string_view(ma_version_string()).starts_with("0.11"));
}

TEST_CASE("Lua 5.4 runs through sol2", "[deps]")
{
    STATIC_CHECK(LUA_VERSION_NUM == 504);
    sol::state lua;
    lua.open_libraries(sol::lib::base);
    const int value = lua.script("return 40 + 2");
    CHECK(value == 42);
}

TEST_CASE("nlohmann/json parses objects", "[deps]")
{
    const nlohmann::json document = nlohmann::json::parse(R"({"format":"rm.scene","version":1})");
    CHECK(document.at("version").get<int>() == 1);
}

TEST_CASE("stb_image decodes an image from memory", "[deps]")
{
    const std::string ppm = std::string("P6\n1 1\n255\n") + std::string("\xff\x00\x00", 3);
    int width = 0;
    int height = 0;
    int channels = 0;
    stbi_uc* pixels = stbi_load_from_memory(reinterpret_cast<const stbi_uc*>(ppm.data()), static_cast<int>(ppm.size()),
                                            &width, &height, &channels, 3);
    REQUIRE(pixels != nullptr);
    CHECK(width == 1);
    CHECK(height == 1);
    CHECK(pixels[0] == 255);
    CHECK(pixels[1] == 0);
    stbi_image_free(pixels);
}

TEST_CASE("fastgltf parses a minimal glTF document", "[deps]")
{
    constexpr std::string_view json = R"({"asset":{"version":"2.0"}})";
    auto buffer = fastgltf::GltfDataBuffer::FromBytes(reinterpret_cast<const std::byte*>(json.data()), json.size());
    REQUIRE(buffer.error() == fastgltf::Error::None);

    fastgltf::Parser parser;
    auto asset = parser.loadGltfJson(buffer.get(), std::filesystem::path{}, fastgltf::Options::None);
    CHECK(asset.error() == fastgltf::Error::None);
}

TEST_CASE("tinyobjloader parses an OBJ triangle", "[deps]")
{
    tinyobj::ObjReader reader;
    REQUIRE(reader.ParseFromString("v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n", ""));
    CHECK(reader.GetAttrib().vertices.size() == 9);
    REQUIRE(reader.GetShapes().size() == 1);
    CHECK(reader.GetShapes()[0].mesh.indices.size() == 3);
}
