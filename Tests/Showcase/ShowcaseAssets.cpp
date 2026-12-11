// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Tests/Showcase/ShowcaseAssets.cpp
//  Description: Writes the assets of the Showcase project: pictures drawn by code (patterns and signs set in the
//               built-in pixel font), the materials that use them, the sounds and the models, each with a .meta file
//               that gives it a fixed GUID.
// =====================================================================================================================

#include "Engine/Assets/AssetImporter.h"
#include "Engine/Assets/AudioImporter.h"
#include "Engine/Assets/GltfImporter.h"
#include "Engine/Assets/MaterialImporter.h"
#include "Engine/Assets/ObjImporter.h"
#include "Engine/Assets/TextureImporter.h"
#include "Engine/Core/FileSystem.h"
#include "Engine/Serialization/AssetMetaSerializer.h"
#include "Engine/Serialization/MaterialSerializer.h"
#include "Engine/UI/UiFont.h"
#include "Tests/Showcase/ShowcaseBuilder.h"

#include <catch2/catch_test_macros.hpp>
#include <glm/vec3.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <string>
#include <vector>

#include <stb_image_write.h>

namespace rm::showcase
{

namespace files
{

Guid assetId(uint64_t number)
{
    return Guid{0x5368'6f77'6361'7365ULL, number}; // "Showcase"
}

void write(const std::filesystem::path& path, std::string_view bytes)
{
    std::filesystem::create_directories(path.parent_path());
    std::ofstream stream(path, std::ios::binary | std::ios::trunc);
    stream.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
}

void writeMeta(const std::filesystem::path& source, std::string_view importer, uint32_t version, const Guid& id,
               const std::map<std::string, Guid, std::less<>>& subAssets)
{
    AssetMeta meta{.id = id, .importer = std::string(importer), .importerVersion = version, .subAssets = subAssets};
    if (importer == TextureImporter::kId)
    {
        meta.settings["srgb"] = true;
    }
    else if (importer == ObjImporter::kId || importer == GltfImporter::kId)
    {
        meta.settings["scale"] = 1.0;
    }
    REQUIRE(saveAssetMeta(metaPathFor(source), meta));
}

} // namespace files

namespace
{

struct Image
{
    uint32_t width = 0;
    uint32_t height = 0;
    std::vector<uint8_t> pixels; // top row first

    Image(uint32_t imageWidth, uint32_t imageHeight, const glm::vec3& fill)
        : width(imageWidth)
        , height(imageHeight)
        , pixels(static_cast<std::size_t>(imageWidth) * imageHeight * 4)
    {
        for (uint32_t y = 0; y < height; ++y)
        {
            for (uint32_t x = 0; x < width; ++x)
            {
                set(x, y, fill);
            }
        }
    }

    void set(uint32_t x, uint32_t y, const glm::vec3& colour)
    {
        if (x >= width || y >= height)
        {
            return;
        }
        uint8_t* pixel = &pixels[(static_cast<std::size_t>(y) * width + x) * 4];
        pixel[0] = static_cast<uint8_t>(std::lround(std::clamp(colour.x, 0.0f, 1.0f) * 255.0f));
        pixel[1] = static_cast<uint8_t>(std::lround(std::clamp(colour.y, 0.0f, 1.0f) * 255.0f));
        pixel[2] = static_cast<uint8_t>(std::lround(std::clamp(colour.z, 0.0f, 1.0f) * 255.0f));
        pixel[3] = 255;
    }

    void rectangle(uint32_t x0, uint32_t y0, uint32_t w, uint32_t h, const glm::vec3& colour)
    {
        for (uint32_t y = y0; y < y0 + h; ++y)
        {
            for (uint32_t x = x0; x < x0 + w; ++x)
            {
                set(x, y, colour);
            }
        }
    }
};

void appendBytes(void* context, void* data, int size)
{
    static_cast<std::string*>(context)->append(static_cast<const char*>(data), static_cast<std::size_t>(size));
}

std::string encodePng(const Image& image)
{
    std::string bytes;
    REQUIRE(stbi_write_png_to_func(&appendBytes, &bytes, static_cast<int>(image.width), static_cast<int>(image.height),
                                   4, image.pixels.data(), static_cast<int>(image.width) * 4) != 0);
    return bytes;
}

// Draws `text` with the built-in pixel font, each of its pixels `scale` pixels wide, from (x, y) at the top left.
// Returns the width drawn.
uint32_t drawText(Image& image, const std::string& text, uint32_t x, uint32_t y, uint32_t scale,
                  const glm::vec3& colour)
{
    const FontFace& font = pixelFont();
    const TextureData& atlas = font.atlas;
    uint32_t pen = 0;
    for (const char character : text)
    {
        const FontGlyph* glyph = font.find(static_cast<char32_t>(character));
        if (glyph == nullptr)
        {
            continue;
        }
        const uint32_t left = static_cast<uint32_t>(std::lround(glyph->uvTopLeft.x * static_cast<float>(atlas.width)));
        const uint32_t top =
            static_cast<uint32_t>(std::lround((1.0f - glyph->uvTopLeft.y) * static_cast<float>(atlas.height)));
        for (uint32_t gy = 0; gy < static_cast<uint32_t>(glyph->size.y); ++gy)
        {
            for (uint32_t gx = 0; gx < static_cast<uint32_t>(glyph->size.x); ++gx)
            {
                // The atlas stores its rows from the bottom up.
                const std::size_t row = static_cast<std::size_t>(atlas.height) - 1 - (top + gy);
                const std::size_t index = (row * atlas.width + left + gx) * 4 + 3;
                if (atlas.pixels[index] < 128)
                {
                    continue;
                }
                const uint32_t px = x + (pen + static_cast<uint32_t>(glyph->offset.x) + gx) * scale;
                const uint32_t py = y + (static_cast<uint32_t>(glyph->offset.y) + gy) * scale;
                image.rectangle(px, py, scale, scale, colour);
            }
        }
        pen += static_cast<uint32_t>(glyph->advance);
    }
    return pen * scale;
}

uint32_t textWidth(const std::string& text, uint32_t scale)
{
    uint32_t pen = 0;
    for (const char character : text)
    {
        if (const FontGlyph* glyph = pixelFont().find(static_cast<char32_t>(character)))
        {
            pen += static_cast<uint32_t>(glyph->advance);
        }
    }
    return pen * scale;
}

Image checkerImage()
{
    // Two big squares per metre with softened colours: finer or harsher checks shimmer badly at the retro resolution.
    Image image(32, 32, {});
    for (uint32_t y = 0; y < 32; ++y)
    {
        for (uint32_t x = 0; x < 32; ++x)
        {
            const bool light = ((x / 16) + (y / 16)) % 2 == 0;
            image.set(x, y, light ? glm::vec3(0.93f, 0.86f, 0.66f) : glm::vec3(0.32f, 0.35f, 0.6f));
        }
    }
    return image;
}

Image hazardImage()
{
    Image image(64, 64, {});
    for (uint32_t y = 0; y < 64; ++y)
    {
        for (uint32_t x = 0; x < 64; ++x)
        {
            image.set(x, y, ((x + y) / 8) % 2 == 0 ? glm::vec3(0.95f, 0.75f, 0.05f) : glm::vec3(0.06f));
        }
    }
    return image;
}

Image neonGridImage()
{
    Image image(64, 64, glm::vec3(0.03f, 0.04f, 0.12f));
    for (uint32_t index = 0; index < 64; ++index)
    {
        for (const uint32_t line : {0u, 1u, 32u})
        {
            image.set(index, line, glm::vec3(0.1f, 0.85f, 0.95f));
            image.set(line, index, glm::vec3(0.1f, 0.85f, 0.95f));
        }
    }
    return image;
}

Image screenImage()
{
    Image image(64, 64, glm::vec3(0.02f, 0.09f, 0.04f));
    const glm::vec3 green(0.3f, 1.0f, 0.4f);
    drawText(image, "LUA", 6, 6, 2, green);
    drawText(image, "> HELLO", 6, 26, 1, green);
    drawText(image, "> OK_", 6, 36, 1, green);
    for (uint32_t y = 0; y < 64; y += 2)
    {
        for (uint32_t x = 0; x < 64; ++x)
        {
            const uint8_t* pixel = &image.pixels[(static_cast<std::size_t>(y) * 64 + x) * 4];
            image.set(x, y, glm::vec3(pixel[0], pixel[1], pixel[2]) / 255.0f * 0.7f);
        }
    }
    return image;
}

Image signImage(const std::string& text)
{
    constexpr uint32_t kWidth = 128;
    constexpr uint32_t kHeight = 32;
    Image image(kWidth, kHeight, glm::vec3(0.07f, 0.1f, 0.22f));
    image.rectangle(0, 0, kWidth, 2, glm::vec3(0.95f, 0.75f, 0.1f));
    image.rectangle(0, kHeight - 2, kWidth, 2, glm::vec3(0.95f, 0.75f, 0.1f));
    uint32_t scale = 2;
    while (scale > 1 && textWidth(text, scale) > kWidth - 8)
    {
        --scale;
    }
    const uint32_t width = textWidth(text, scale);
    drawText(image, text, (kWidth - width) / 2, (kHeight - 7 * scale) / 2, scale, glm::vec3(1.0f, 0.97f, 0.85f));
    return image;
}

std::string slugOf(const std::string& text)
{
    std::string slug;
    for (const char character : text)
    {
        if (std::isalnum(static_cast<unsigned char>(character)) != 0)
        {
            slug.push_back(character);
        }
    }
    return slug;
}

// Writes a picture and its material; the material has the colour `tint`.
struct PictureWriter
{
    std::filesystem::path root;
    uint64_t next = 100;

    Guid picture(const std::string& name, const Image& image)
    {
        const std::filesystem::path file = root / "Assets" / "Textures" / (name + ".png");
        files::write(file, encodePng(image));
        const Guid id = files::assetId(next++);
        files::writeMeta(file, TextureImporter::kId, TextureImporter{}.version(), id);
        return id;
    }

    Guid material(const std::string& name, const Guid& texture, const glm::vec3& tint = glm::vec3(1.0f),
                  bool doubleSided = false)
    {
        const std::filesystem::path file = root / "Assets" / "Materials" / (name + ".rmmat");
        REQUIRE(saveMaterial(file, MaterialFile{.baseColor = tint, .texture = texture, .doubleSided = doubleSided}));
        const Guid id = files::assetId(next++);
        files::writeMeta(file, MaterialImporter::kId, MaterialImporter{}.version(), id);
        return id;
    }
};

// Imports a model file once to learn the parts' keys, gives each part a fixed GUID in the .meta file and describes the
// objects the model is made of.
ModelDescription writeModel(const std::filesystem::path& file, const IAssetImporter& importer, const Guid& id,
                            uint64_t firstPartNumber)
{
    AssetMeta meta{.id = id, .importer = std::string(importer.id()), .importerVersion = importer.version()};
    for (const ImportSettingInfo& setting : importer.settings())
    {
        meta.settings.emplace(setting.name, setting.defaultValue);
    }
    Result<ImportedAsset> imported = importer.import(file, meta);
    REQUIRE(imported.has_value());
    uint64_t number = firstPartNumber;
    for (const ImportedTexture& part : imported->textures)
    {
        meta.subAssets[part.key] = files::assetId(number++);
    }
    for (const ImportedMaterial& part : imported->materials)
    {
        meta.subAssets[part.key] = files::assetId(number++);
    }
    for (const ImportedMesh& part : imported->meshes)
    {
        meta.subAssets[part.key] = files::assetId(number++);
    }
    REQUIRE(saveAssetMeta(metaPathFor(file), meta));

    ModelDescription model;
    for (const ImportedNode& node : imported->nodes)
    {
        ModelNode described{.name = node.name,
                            .parent = node.parent,
                            .position = node.position,
                            .rotation = node.rotation,
                            .scale = node.scale};
        if (node.mesh)
        {
            described.mesh = meta.subAssets.at(imported->meshes[*node.mesh].key);
        }
        if (node.material)
        {
            described.material = meta.subAssets.at(imported->materials[*node.material].key);
        }
        model.nodes.push_back(std::move(described));
    }
    return model;
}

} // namespace

const std::vector<std::string>& signTexts()
{
    static const std::vector<std::string> texts{"RETROMODERN EXPO", "SHAPE GALLERY", "LIGHT COURT", "PHYSICS YARD",
                                                "AUDIO GARDEN",     "LUA LAB",       "VISUAL LAB",  "7 STARS TO FIND",
                                                "LOOK AROUND",      "TERMINAL"};
    return texts;
}

Assets writeAssets(const std::filesystem::path& project)
{
    Assets assets;
    PictureWriter pictures{.root = project};

    assets.checker = pictures.material("Checker", pictures.picture("Checker", checkerImage()));
    assets.hazard = pictures.material("Hazard", pictures.picture("Hazard", hazardImage()));
    assets.neonGrid = pictures.material("Neon Grid", pictures.picture("NeonGrid", neonGridImage()));
    assets.screen = pictures.material("Terminal Screen", pictures.picture("TerminalScreen", screenImage()));
    assets.gold = pictures.material("Gold", Guid{}, glm::vec3(1.0f, 0.78f, 0.12f));
    for (const std::string& text : signTexts())
    {
        const std::string slug = slugOf(text);
        assets.signs[text] = pictures.material("Sign " + slug, pictures.picture("Sign" + slug, signImage(text)));
    }

    const std::filesystem::path sounds = project / "Assets" / "Audio";
    for (const auto& [name, bytes] : files::synthesizeSounds())
    {
        files::write(sounds / name, bytes);
    }
    const auto sound = [&](const char* name, uint64_t number)
    {
        const Guid id = files::assetId(number);
        files::writeMeta(sounds / name, AudioImporter::kId, AudioImporter{}.version(), id);
        return id;
    };
    assets.chime = sound("Chime.wav", 300);
    assets.bell = sound("Bell.wav", 301);
    assets.click = sound("Click.wav", 302);
    assets.thud = sound("Thud.wav", 303);
    assets.door = sound("Door.wav", 304);
    assets.step = sound("Step.wav", 305);
    assets.wind = sound("Wind.wav", 306);
    assets.water = sound("Water.wav", 307);
    assets.music = sound("Music.wav", 308);
    assets.fanfare = sound("Fanfare.wav", 309);

    // The one OGG: the engine's own test tone, copied so that the project has a Vorbis file too.
    {
        const std::filesystem::path fixture = std::filesystem::path(RM_TEST_DATA_DIR) / "Audio" / "tone.ogg";
        const Result<std::string> bytes = readTextFile(fixture);
        REQUIRE(bytes.has_value());
        files::write(sounds / "Beep.ogg", *bytes);
        assets.beep = files::assetId(310);
        files::writeMeta(sounds / "Beep.ogg", AudioImporter::kId, AudioImporter{}.version(), assets.beep);
    }

    const std::filesystem::path models = project / "Assets" / "Models";
    for (const auto& [name, text] : files::modelFiles())
    {
        files::write(models / name, text);
    }
    assets.star = writeModel(models / "Star.obj", ObjImporter{}, files::assetId(400), 410);
    assets.tree = writeModel(models / "Tree.obj", ObjImporter{}, files::assetId(401), 420);
    assets.key = writeModel(models / "Key.obj", ObjImporter{}, files::assetId(402), 430);
    assets.crystal = writeModel(models / "Crystal.gltf", GltfImporter{}, files::assetId(403), 440);
    return assets;
}

} // namespace rm::showcase
