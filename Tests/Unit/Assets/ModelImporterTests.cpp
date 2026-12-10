// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Tests/Unit/Assets/ModelImporterTests.cpp
//  Description: Tests of the OBJ and glTF/GLB importers: parts, keys, hierarchy, materials, textures, settings and
//               broken files, and of the helpers they share.
// =====================================================================================================================

#include "Engine/Assets/AssetDatabase.h"
#include "Engine/Assets/GltfImporter.h"
#include "Engine/Assets/ImporterRegistry.h"
#include "Engine/Assets/ObjImporter.h"
#include "Tests/TestUtilities.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <stb_image_write.h>

#include <array>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace
{

void appendBytes(void* context, void* data, int size)
{
    static_cast<std::string*>(context)->append(static_cast<const char*>(data), static_cast<std::size_t>(size));
}

std::string encodePng()
{
    const std::array<uint8_t, 16> pixels{255, 0, 0, 255, 0, 255, 0, 255, 0, 0, 255, 255, 255, 255, 255, 255};
    std::string bytes;
    REQUIRE(stbi_write_png_to_func(&appendBytes, &bytes, 2, 2, 4, pixels.data(), 8) != 0);
    return bytes;
}

void writeFile(const std::filesystem::path& path, std::string_view bytes)
{
    std::filesystem::create_directories(path.parent_path());
    std::ofstream stream(path, std::ios::binary);
    stream.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
}

rm::AssetMeta metaFor(std::string importer, double scale = 1.0)
{
    rm::AssetMeta meta{.id = rm::Guid::generate(), .importer = std::move(importer), .importerVersion = 1};
    meta.settings["scale"] = scale;
    return meta;
}

const rm::ImportedNode* findNode(const rm::ImportedAsset& asset, std::string_view name)
{
    for (const rm::ImportedNode& node : asset.nodes)
    {
        if (node.name == name)
        {
            return &node;
        }
    }
    return nullptr;
}

constexpr std::string_view kObj = R"(mtllib box.mtl
o Box
v 0 0 0
v 1 0 0
v 1 1 0
v 0 1 0
vt 0 0
vt 1 0
vt 1 1
vt 0 1
vn 0 0 1
usemtl Red
f 1/1/1 2/2/1 3/3/1
usemtl Blue
f 1/1/1 3/3/1 4/4/1
o Plain
v 0 0 1
v 1 0 1
v 0 1 1
f 5 6 7
)";

constexpr std::string_view kMtl = R"(newmtl Red
Kd 1 0 0
map_Kd crate.png
newmtl Blue
Kd 0 0 1
)";

// One triangle in the xy plane: positions (36 bytes), texture coordinates (24 bytes), 16-bit indices (6 bytes and 2
// of padding).
std::string triangleBuffer()
{
    const std::array<float, 9> positions{0, 0, 0, 1, 0, 0, 0, 1, 0};
    const std::array<float, 6> uvs{0, 0, 1, 0, 0, 1};
    const std::array<uint16_t, 4> indices{0, 1, 2, 0};
    std::string bytes(68, '\0');
    std::memcpy(bytes.data(), positions.data(), 36);
    std::memcpy(bytes.data() + 36, uvs.data(), 24);
    std::memcpy(bytes.data() + 60, indices.data(), 8);
    return bytes;
}

constexpr std::string_view kGltfViewsAndAccessors = R"(
  "bufferViews": [
    {"buffer": 0, "byteOffset": 0, "byteLength": 36},
    {"buffer": 0, "byteOffset": 36, "byteLength": 24},
    {"buffer": 0, "byteOffset": 60, "byteLength": 6}
  ],
  "accessors": [
    {"bufferView": 0, "componentType": 5126, "count": 3, "type": "VEC3", "min": [0, 0, 0], "max": [1, 1, 0]},
    {"bufferView": 1, "componentType": 5126, "count": 3, "type": "VEC2"},
    {"bufferView": 2, "componentType": 5123, "count": 3, "type": "SCALAR"}
  ],)";

std::string gltfText()
{
    return std::string(R"({
  "asset": {"version": "2.0"},
  "scene": 0,
  "scenes": [{"nodes": [0]}],
  "nodes": [
    {"name": "Root", "translation": [1, 2, 3], "rotation": [0, 0.7071068, 0, 0.7071068], "children": [1]},
    {"name": "Tri", "mesh": 0}
  ],
  "meshes": [{"name": "Triangle", "primitives": [
    {"attributes": {"POSITION": 0, "TEXCOORD_0": 1}, "indices": 2, "material": 0}
  ]}],
  "materials": [{"name": "Red", "doubleSided": true,
                 "pbrMetallicRoughness": {"baseColorFactor": [1, 0, 0, 1], "baseColorTexture": {"index": 0}}}],
  "textures": [{"source": 0}],
  "images": [{"name": "crate", "uri": "crate.png"}],
  "buffers": [{"uri": "triangle.bin", "byteLength": 68}],)") +
           std::string(kGltfViewsAndAccessors) + R"(
  "extensionsUsed": []
})";
}

void appendUint32(std::string& bytes, uint32_t value)
{
    bytes.append(reinterpret_cast<const char*>(&value), 4);
}

// A GLB whose mesh has two triangle primitives (one with a material) and a point primitive.
std::string glbBytes()
{
    std::string json = std::string(R"({
  "asset": {"version": "2.0"},
  "scenes": [{"nodes": [0]}],
  "nodes": [{"mesh": 0}],
  "meshes": [{"name": "Parts", "primitives": [
    {"attributes": {"POSITION": 0}, "indices": 2, "material": 0},
    {"attributes": {"POSITION": 0}, "indices": 2},
    {"attributes": {"POSITION": 0}, "mode": 0}
  ]}],
  "materials": [{"name": "Blue", "alphaMode": "BLEND", "pbrMetallicRoughness": {"baseColorFactor": [0, 0, 1, 0.5]}}],
  "buffers": [{"byteLength": 68}],)") +
                       std::string(kGltfViewsAndAccessors) + R"(
  "extensionsUsed": []
})";
    while (json.size() % 4 != 0)
    {
        json.push_back(' ');
    }
    const std::string bin = triangleBuffer();
    std::string bytes = "glTF";
    appendUint32(bytes, 2);
    appendUint32(bytes, static_cast<uint32_t>(12 + 8 + json.size() + 8 + bin.size()));
    appendUint32(bytes, static_cast<uint32_t>(json.size()));
    bytes += "JSON";
    bytes += json;
    appendUint32(bytes, static_cast<uint32_t>(bin.size()));
    bytes.append("BIN\0", 4);
    bytes += bin;
    return bytes;
}

} // namespace

TEST_CASE("Part keys are named after the part and made unique with its index", "[assets]")
{
    rm::PartKeys keys;
    CHECK(keys.make("mesh", "Body", 0) == "mesh/Body");
    CHECK(keys.make("mesh", "Body", 1) == "mesh/Body#1");
    CHECK(keys.make("mesh", "", 2) == "mesh#2");
    CHECK(keys.make("material", "Body", 0) == "material/Body");
}

TEST_CASE("Flat normals give every triangle its own corners facing its winding", "[assets]")
{
    rm::MeshData mesh;
    mesh.vertices.resize(4);
    mesh.vertices[1].position = {1, 0, 0};
    mesh.vertices[2].position = {0, 1, 0};
    mesh.vertices[3].position = {0, 0, 1};
    mesh.indices = {0, 1, 2, 0, 3, 1};
    const rm::MeshData flat = rm::withFlatNormals(mesh);
    REQUIRE(flat.vertices.size() == 6);
    CHECK(flat.indices == std::vector<uint32_t>{0, 1, 2, 3, 4, 5});
    CHECK(flat.vertices[0].normal == glm::vec3(0, 0, 1));
    CHECK(flat.vertices[3].normal == glm::vec3(0, 1, 0));
    CHECK(flat.vertices[4].position == glm::vec3(0, 0, 1));
}

TEST_CASE("OBJ files import a mesh per object and material, with MTL colours and textures", "[assets]")
{
    rm::test::LogCapture capture;
    const rm::test::TemporaryDirectory directory;
    writeFile(directory.path() / "box.obj", kObj);
    writeFile(directory.path() / "box.mtl", kMtl);
    writeFile(directory.path() / "crate.png", encodePng());
    const rm::ObjImporter importer;

    const rm::Result<rm::ImportedAsset> asset = importer.import(directory.path() / "box.obj", metaFor("obj"));
    REQUIRE(asset);
    REQUIRE(asset->meshes.size() == 3);
    CHECK(asset->meshes[0].key == "mesh/Box (Red)");
    CHECK(asset->meshes[1].key == "mesh/Box (Blue)");
    CHECK(asset->meshes[2].key == "mesh/Plain");
    CHECK(asset->meshes[0].data.vertices.size() == 3);
    CHECK(asset->meshes[0].data.indices.size() == 3);
    CHECK(asset->meshes[0].data.vertices[1].uv == glm::vec2(1, 0));
    CHECK(asset->meshes[0].data.vertices[1].normal == glm::vec3(0, 0, 1));
    // Plain has no normals in the file, so it gets flat ones.
    CHECK(asset->meshes[2].data.vertices[0].normal == glm::vec3(0, 0, 1));

    REQUIRE(asset->materials.size() == 2);
    CHECK(asset->materials[0].key == "material/Red");
    CHECK(asset->materials[0].baseColor == glm::vec4(1, 0, 0, 1));
    CHECK(asset->materials[0].baseColorTexture == 0u);
    CHECK(asset->materials[1].key == "material/Blue");
    CHECK_FALSE(asset->materials[1].baseColorTexture);
    REQUIRE(asset->textures.size() == 1);
    CHECK(asset->textures[0].key == "texture/crate.png");
    CHECK(asset->textures[0].data.srgb);
    CHECK(asset->textures[0].data.width == 2);

    const rm::ImportedNode* box = findNode(*asset, "Box");
    const rm::ImportedNode* red = findNode(*asset, "Box (Red)");
    const rm::ImportedNode* plain = findNode(*asset, "Plain");
    REQUIRE(box != nullptr);
    REQUIRE(red != nullptr);
    REQUIRE(plain != nullptr);
    CHECK_FALSE(box->mesh);
    CHECK_FALSE(box->parent);
    CHECK(red->parent == 0u);
    CHECK(red->mesh == 0u);
    CHECK(red->material == 0u);
    CHECK(plain->mesh == 2u);
    CHECK(capture.countAtLeast(rm::LogLevel::Warn) == 0);
}

TEST_CASE("OBJ import scales positions, leaves out missing textures and rejects broken files", "[assets]")
{
    rm::test::LogCapture capture;
    const rm::test::TemporaryDirectory directory;
    writeFile(directory.path() / "box.obj", kObj);
    writeFile(directory.path() / "box.mtl", kMtl);
    const rm::ObjImporter importer;

    const rm::Result<rm::ImportedAsset> scaled = importer.import(directory.path() / "box.obj", metaFor("obj", 2.0));
    REQUIRE(scaled);
    CHECK(scaled->meshes[2].data.vertices[0].position == glm::vec3(0, 0, 2));
    CHECK(scaled->textures.empty());
    CHECK_FALSE(scaled->materials[0].baseColorTexture);
    CHECK(scaled->materials[0].missingTexture);
    CHECK_FALSE(scaled->materials[1].missingTexture);
    CHECK(capture.countAtLeast(rm::LogLevel::Warn) == 1);
    // The material library and the missing texture are both dependencies.
    REQUIRE(scaled->dependencies.size() == 2);
    CHECK(scaled->dependencies[0] == directory.path() / "box.mtl");
    CHECK(scaled->dependencies[1] == directory.path() / "crate.png");

    writeFile(directory.path() / "bad.obj", "v 0 0 0\nf 1 2 3\n");
    CHECK_FALSE(importer.import(directory.path() / "bad.obj", metaFor("obj")));
    writeFile(directory.path() / "empty.obj", "v 0 0 0\n");
    const rm::Result<rm::ImportedAsset> empty = importer.import(directory.path() / "empty.obj", metaFor("obj"));
    REQUIRE_FALSE(empty);
    CHECK(empty.error().message.ends_with("the file contains no triangles"));
    CHECK_FALSE(importer.import(directory.path() / "missing.obj", metaFor("obj")));
}

TEST_CASE("glTF files import their hierarchy, meshes, materials and textures", "[assets]")
{
    rm::test::LogCapture capture;
    const rm::test::TemporaryDirectory directory;
    writeFile(directory.path() / "model.gltf", gltfText());
    writeFile(directory.path() / "triangle.bin", triangleBuffer());
    writeFile(directory.path() / "crate.png", encodePng());
    const rm::GltfImporter importer;

    const rm::Result<rm::ImportedAsset> asset = importer.import(directory.path() / "model.gltf", metaFor("gltf", 2.0));
    REQUIRE(asset);
    REQUIRE(asset->nodes.size() == 2);
    const rm::ImportedNode& root = asset->nodes[0];
    const rm::ImportedNode& tri = asset->nodes[1];
    CHECK(root.name == "Root");
    CHECK_FALSE(root.parent);
    CHECK_FALSE(root.mesh);
    CHECK(root.position == glm::vec3(2, 4, 6));
    CHECK(root.rotation.w == Catch::Approx(0.7071068f));
    CHECK(root.rotation.y == Catch::Approx(0.7071068f));
    CHECK(tri.name == "Tri");
    CHECK(tri.parent == 0u);
    CHECK(tri.mesh == 0u);
    CHECK(tri.material == 0u);

    REQUIRE(asset->meshes.size() == 1);
    const rm::MeshData& mesh = asset->meshes[0].data;
    CHECK(asset->meshes[0].key == "mesh/Triangle");
    REQUIRE(mesh.vertices.size() == 3);
    CHECK(mesh.vertices[1].position == glm::vec3(2, 0, 0));
    CHECK(mesh.vertices[1].uv == glm::vec2(1, 1));
    CHECK(mesh.vertices[2].uv == glm::vec2(0, 0));
    CHECK(mesh.vertices[0].normal == glm::vec3(0, 0, 1));

    REQUIRE(asset->materials.size() == 1);
    CHECK(asset->materials[0].key == "material/Red");
    CHECK(asset->materials[0].baseColor == glm::vec4(1, 0, 0, 1));
    CHECK(asset->materials[0].cullMode == rm::CullMode::None);
    CHECK(asset->materials[0].baseColorTexture == 0u);
    REQUIRE(asset->textures.size() == 1);
    CHECK(asset->textures[0].key == "texture/crate");
    CHECK(asset->textures[0].data.height == 2);
    CHECK_FALSE(asset->materials[0].missingTexture);
    REQUIRE(asset->dependencies.size() == 2);
    CHECK(asset->dependencies[0] == directory.path() / "triangle.bin");
    CHECK(asset->dependencies[1] == directory.path() / "crate.png");
    CHECK(capture.countAtLeast(rm::LogLevel::Warn) == 0);

    // Without its image the model still imports; the material is marked as missing its texture.
    std::filesystem::remove(directory.path() / "crate.png");
    const rm::Result<rm::ImportedAsset> withoutImage =
        importer.import(directory.path() / "model.gltf", metaFor("gltf"));
    REQUIRE(withoutImage);
    CHECK(withoutImage->textures.empty());
    CHECK_FALSE(withoutImage->materials[0].baseColorTexture);
    CHECK(withoutImage->materials[0].missingTexture);
    CHECK(withoutImage->dependencies.size() == 2);
    CHECK(capture.countAtLeast(rm::LogLevel::Warn) == 1);
}

TEST_CASE("GLB files import every triangle primitive as a child object", "[assets]")
{
    rm::test::LogCapture capture;
    const rm::test::TemporaryDirectory directory;
    writeFile(directory.path() / "parts.glb", glbBytes());
    const rm::GltfImporter importer;

    const rm::Result<rm::ImportedAsset> asset = importer.import(directory.path() / "parts.glb", metaFor("gltf"));
    REQUIRE(asset);
    REQUIRE(asset->meshes.size() == 2);
    CHECK(asset->meshes[0].key == "mesh/Parts/0");
    CHECK(asset->meshes[1].key == "mesh/Parts/1");
    REQUIRE(asset->nodes.size() == 3);
    CHECK(asset->nodes[0].name == "Parts");
    CHECK_FALSE(asset->nodes[0].mesh);
    CHECK(asset->nodes[1].name == "Parts (1)");
    CHECK(asset->nodes[1].parent == 0u);
    CHECK(asset->nodes[1].material == 0u);
    CHECK(asset->nodes[2].name == "Parts (2)");
    CHECK(asset->nodes[2].mesh == 1u);
    CHECK_FALSE(asset->nodes[2].material);
    REQUIRE(asset->materials.size() == 1);
    CHECK(asset->materials[0].baseColor == glm::vec4(0, 0, 1, 0.5f));
    CHECK(asset->materials[0].cullMode == rm::CullMode::Back);
    CHECK(asset->dependencies.empty());
    // The point primitive and the transparent material are reported.
    CHECK(capture.countAtLeast(rm::LogLevel::Warn) == 2);
}

TEST_CASE("Broken glTF files are rejected", "[assets]")
{
    rm::test::LogCapture capture;
    const rm::test::TemporaryDirectory directory;
    const rm::GltfImporter importer;
    writeFile(directory.path() / "broken.gltf", "{ not json");
    CHECK_FALSE(importer.import(directory.path() / "broken.gltf", metaFor("gltf")));
    writeFile(directory.path() / "empty.gltf", R"({"asset": {"version": "2.0"}})");
    CHECK_FALSE(importer.import(directory.path() / "empty.gltf", metaFor("gltf")));
    // The buffer file is missing.
    writeFile(directory.path() / "model.gltf", gltfText());
    CHECK_FALSE(importer.import(directory.path() / "model.gltf", metaFor("gltf")));
    const rm::Result<rm::ImportedAsset> missing = importer.import(directory.path() / "missing.glb", metaFor("gltf"));
    REQUIRE_FALSE(missing);
    CHECK(missing.error().code == rm::ErrorCode::NotFound);
}

TEST_CASE("Models are found by extension and their .meta files name the model importers", "[assets]")
{
    rm::test::LogCapture capture;
    const rm::test::TemporaryDirectory project;
    writeFile(project.path() / "Assets" / "Models" / "box.obj", kObj);
    writeFile(project.path() / "Assets" / "Models" / "box.mtl", kMtl);
    writeFile(project.path() / "Assets" / "Models" / "parts.GLB", glbBytes());
    rm::ImporterRegistry importers;
    rm::registerBuiltinImporters(importers);

    rm::AssetDatabase database;
    database.refresh(project.path(), importers);
    REQUIRE(database.assets().size() == 2);
    const rm::AssetRecord* box = database.findByPath("Assets/Models/box.obj");
    const rm::AssetRecord* parts = database.findByPath("Assets/Models/parts.GLB");
    REQUIRE(box != nullptr);
    REQUIRE(parts != nullptr);
    CHECK(box->type == rm::AssetType::Model);
    CHECK(box->meta.importer == "obj");
    CHECK(parts->meta.importer == "gltf");
    CHECK(std::get<double>(parts->meta.settings.at("scale")) == 1.0);
    CHECK(database.problems().empty());
}
