// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Tests/Showcase/ShowcaseModels.cpp
//  Description: The models of the Showcase project, written as OBJ files (a star, a tree, a key) and one glTF file (a
//               crystal) so that both importers are used. Flat-shaded low-poly shapes built from boxes and prisms.
// =====================================================================================================================

#include "Tests/Showcase/ShowcaseBuilder.h"

#include <nlohmann/json.hpp>

#include <glm/geometric.hpp>
#include <glm/trigonometric.hpp>
#include <glm/vec3.hpp>

#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <format>
#include <numbers>
#include <string>
#include <vector>

namespace rm::showcase::files
{

namespace
{

// Writes triangles into an OBJ file, a group per material. Every triangle gets its own vertices, so the importer's flat
// normals give the faceted look.
class ObjBuilder
{
public:
    void group(const std::string& name, const std::string& material)
    {
        m_text += std::format("g {}\nusemtl {}\n", name, material);
    }

    // The triangle faces away from `centre`.
    void triangle(const glm::vec3& a, const glm::vec3& b, const glm::vec3& c, const glm::vec3& centre)
    {
        const glm::vec3 normal = glm::cross(b - a, c - a);
        const bool outward = glm::dot(normal, (a + b + c) / 3.0f - centre) >= 0.0f;
        const glm::vec3& second = outward ? b : c;
        const glm::vec3& third = outward ? c : b;
        for (const glm::vec3* point : {&a, &second, &third})
        {
            m_text += std::format("v {:.4f} {:.4f} {:.4f}\n", point->x, point->y, point->z);
        }
        m_text += std::format("f {} {} {}\n", m_vertices + 1, m_vertices + 2, m_vertices + 3);
        m_vertices += 3;
    }

    void quad(const glm::vec3& a, const glm::vec3& b, const glm::vec3& c, const glm::vec3& d, const glm::vec3& centre)
    {
        triangle(a, b, c, centre);
        triangle(a, c, d, centre);
    }

    void box(const glm::vec3& centre, const glm::vec3& size)
    {
        const glm::vec3 half = size * 0.5f;
        std::array<glm::vec3, 8> corner{};
        for (int index = 0; index < 8; ++index)
        {
            corner[index] = centre + glm::vec3((index & 1) != 0 ? half.x : -half.x, (index & 2) != 0 ? half.y : -half.y,
                                               (index & 4) != 0 ? half.z : -half.z);
        }
        constexpr int kFaces[6][4] = {{0, 1, 3, 2}, {4, 5, 7, 6}, {0, 1, 5, 4}, {2, 3, 7, 6}, {0, 2, 6, 4}, {1, 3, 7, 5}};
        for (const auto& face : kFaces)
        {
            quad(corner[face[0]], corner[face[1]], corner[face[2]], corner[face[3]], centre);
        }
    }

    // A cone (radiusTop 0) or a drum standing on `base` and `height` tall.
    void prism(const glm::vec3& base, int sides, float radiusBottom, float radiusTop, float height)
    {
        const glm::vec3 centre = base + glm::vec3(0.0f, height * 0.5f, 0.0f);
        const auto ring = [&](int index, float radius, float y)
        {
            const float angle = glm::two_pi<float>() * static_cast<float>(index % sides) / static_cast<float>(sides);
            return base + glm::vec3(std::cos(angle) * radius, y, std::sin(angle) * radius);
        };
        for (int side = 0; side < sides; ++side)
        {
            const glm::vec3 bottomA = ring(side, radiusBottom, 0.0f);
            const glm::vec3 bottomB = ring(side + 1, radiusBottom, 0.0f);
            if (radiusTop <= 0.0f)
            {
                triangle(bottomA, bottomB, base + glm::vec3(0.0f, height, 0.0f), centre);
            }
            else
            {
                quad(bottomA, bottomB, ring(side + 1, radiusTop, height), ring(side, radiusTop, height), centre);
                triangle(base + glm::vec3(0.0f, height, 0.0f), ring(side, radiusTop, height),
                         ring(side + 1, radiusTop, height), centre);
            }
            triangle(base, bottomA, bottomB, centre);
        }
    }

    // A flat star in the XY plane, `thickness` deep, standing on its centre.
    void star(float outer, float inner, float thickness)
    {
        std::array<glm::vec2, 10> outline{};
        for (int point = 0; point < 10; ++point)
        {
            const float angle = glm::half_pi<float>() + glm::two_pi<float>() * static_cast<float>(point) / 10.0f;
            const float radius = point % 2 == 0 ? outer : inner;
            outline[point] = {std::cos(angle) * radius, std::sin(angle) * radius};
        }
        const float half = thickness * 0.5f;
        for (int point = 0; point < 10; ++point)
        {
            const glm::vec2 a = outline[point];
            const glm::vec2 b = outline[(point + 1) % 10];
            triangle({0.0f, 0.0f, half}, {a, half}, {b, half}, {});
            triangle({0.0f, 0.0f, -half}, {a, -half}, {b, -half}, {});
            quad({a, -half}, {b, -half}, {b, half}, {a, half}, {});
        }
    }

    [[nodiscard]] const std::string& text() const { return m_text; }

private:
    std::string m_text;
    int m_vertices = 0;
};

std::string starObj()
{
    ObjBuilder obj;
    obj.group("Star", "Gold");
    obj.star(0.5f, 0.21f, 0.14f);
    return obj.text();
}

std::string treeObj()
{
    ObjBuilder obj;
    obj.group("Trunk", "Bark");
    obj.prism({0.0f, 0.0f, 0.0f}, 6, 0.22f, 0.18f, 1.3f);
    obj.group("Leaves", "Leaf");
    obj.prism({0.0f, 0.9f, 0.0f}, 7, 1.1f, 0.0f, 1.7f);
    obj.prism({0.0f, 1.8f, 0.0f}, 7, 0.85f, 0.0f, 1.4f);
    obj.prism({0.0f, 2.5f, 0.0f}, 7, 0.55f, 0.0f, 1.1f);
    return obj.text();
}

// A key lying flat: a ring at one end, a shaft and two teeth.
std::string keyObj()
{
    ObjBuilder obj;
    obj.group("Key", "KeyGold");
    obj.prism({-0.32f, -0.03f, 0.0f}, 8, 0.17f, 0.17f, 0.06f);
    obj.box({0.08f, 0.0f, 0.0f}, {0.62f, 0.06f, 0.07f});
    obj.box({0.3f, 0.0f, 0.07f}, {0.07f, 0.06f, 0.1f});
    obj.box({0.18f, 0.0f, 0.06f}, {0.07f, 0.06f, 0.08f});
    return obj.text();
}

std::string materialLibrary(const std::vector<std::pair<std::string, glm::vec3>>& materials)
{
    std::string text;
    for (const auto& [name, colour] : materials)
    {
        text += std::format("newmtl {}\nKd {:.3f} {:.3f} {:.3f}\n\n", name, colour.x, colour.y, colour.z);
    }
    return text;
}

std::string base64(const std::vector<uint8_t>& bytes)
{
    constexpr std::string_view kAlphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string text;
    for (std::size_t index = 0; index < bytes.size(); index += 3)
    {
        const uint32_t chunk = (static_cast<uint32_t>(bytes[index]) << 16) |
                               (index + 1 < bytes.size() ? static_cast<uint32_t>(bytes[index + 1]) << 8 : 0u) |
                               (index + 2 < bytes.size() ? static_cast<uint32_t>(bytes[index + 2]) : 0u);
        text.push_back(kAlphabet[(chunk >> 18) & 63]);
        text.push_back(kAlphabet[(chunk >> 12) & 63]);
        text.push_back(index + 1 < bytes.size() ? kAlphabet[(chunk >> 6) & 63] : '=');
        text.push_back(index + 2 < bytes.size() ? kAlphabet[chunk & 63] : '=');
    }
    return text;
}

// A tall six-sided crystal: a waist ring, a point above and a point below, with the buffer inside the file.
std::string crystalGltf()
{
    constexpr float kWaist = 0.28f;
    std::vector<glm::vec3> points{{0.0f, 0.75f, 0.0f}, {0.0f, -0.75f, 0.0f}};
    for (int index = 0; index < 6; ++index)
    {
        const float angle = glm::two_pi<float>() * static_cast<float>(index) / 6.0f;
        points.emplace_back(std::cos(angle) * kWaist, 0.1f, std::sin(angle) * kWaist);
    }
    std::vector<uint16_t> indices;
    for (uint16_t index = 0; index < 6; ++index)
    {
        const uint16_t next = static_cast<uint16_t>(2 + (index + 1) % 6);
        const uint16_t current = static_cast<uint16_t>(2 + index);
        indices.insert(indices.end(), {0, next, current}); // the top, counter-clockwise seen from above
        indices.insert(indices.end(), {1, current, next});
    }

    std::vector<uint8_t> buffer(points.size() * sizeof(glm::vec3) + indices.size() * sizeof(uint16_t));
    std::memcpy(buffer.data(), points.data(), points.size() * sizeof(glm::vec3));
    std::memcpy(buffer.data() + points.size() * sizeof(glm::vec3), indices.data(), indices.size() * sizeof(uint16_t));

    using nlohmann::json;
    json primitive = {{"attributes", {{"POSITION", 0}}}, {"indices", 1}, {"material", 0}};
    json meshEntry = {{"name", "Crystal"}, {"primitives", json::array({primitive})}};
    json material = {{"name", "Glass"},
                     {"doubleSided", true},
                     {"pbrMetallicRoughness", {{"baseColorFactor", json::array({0.25, 0.85, 1.0, 1.0})}}}};
    json bufferEntry = {{"byteLength", buffer.size()},
                        {"uri", "data:application/octet-stream;base64," + base64(buffer)}};
    const std::size_t positionBytes = points.size() * sizeof(glm::vec3);
    json positionView = {{"buffer", 0}, {"byteOffset", 0}, {"byteLength", positionBytes}};
    json indexView = {{"buffer", 0}, {"byteOffset", positionBytes}, {"byteLength", indices.size() * sizeof(uint16_t)}};
    json positionAccessor = {{"bufferView", 0},        {"componentType", 5126},
                             {"count", points.size()}, {"type", "VEC3"},
                             {"min", json::array({-kWaist, -0.75, -kWaist})},
                             {"max", json::array({kWaist, 0.75, kWaist})}};
    json indexAccessor = {
        {"bufferView", 1}, {"componentType", 5123}, {"count", indices.size()}, {"type", "SCALAR"}};

    json file;
    file["asset"] = {{"version", "2.0"}};
    file["scene"] = 0;
    file["scenes"] = json::array({json{{"nodes", json::array({0})}}});
    file["nodes"] = json::array({json{{"name", "Crystal"}, {"mesh", 0}}});
    file["meshes"] = json::array({meshEntry});
    file["materials"] = json::array({material});
    file["buffers"] = json::array({bufferEntry});
    file["bufferViews"] = json::array({positionView, indexView});
    file["accessors"] = json::array({positionAccessor, indexAccessor});
    return file.dump(1);
}

} // namespace

std::map<std::string, std::string> modelFiles()
{
    std::map<std::string, std::string> models;
    models["Star.obj"] = "mtllib Star.mtl\n" + starObj();
    models["Star.mtl"] = materialLibrary({{"Gold", {1.0f, 0.78f, 0.12f}}});
    models["Tree.obj"] = "mtllib Tree.mtl\n" + treeObj();
    models["Tree.mtl"] = materialLibrary({{"Bark", {0.42f, 0.27f, 0.14f}}, {"Leaf", {0.12f, 0.5f, 0.2f}}});
    models["Key.obj"] = "mtllib Key.mtl\n" + keyObj();
    models["Key.mtl"] = materialLibrary({{"KeyGold", {0.95f, 0.75f, 0.2f}}});
    models["Crystal.gltf"] = crystalGltf();
    return models;
}

} // namespace rm::showcase::files
