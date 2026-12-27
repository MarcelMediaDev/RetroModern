// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Tests/Unit/Assets/AssetDatabaseTests.cpp
//  Description: Tests of the importer registry, PNG and JPEG decoding, and the asset database's scanning: new .meta
//               files, stable GUIDs and the problems it reports.
// =====================================================================================================================

#include "Engine/Assets/AssetDatabase.h"
#include "Engine/Assets/ImporterRegistry.h"
#include "Engine/Assets/TextureImporter.h"
#include "Engine/Core/FileSystem.h"
#include "Engine/Serialization/AssetMetaSerializer.h"
#include "Tests/TestUtilities.h"

#include <catch2/catch_test_macros.hpp>
#include <stb_image_write.h>

#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <variant>

namespace
{

// 2 x 2 image: the top row red and green, the bottom row blue and white.
constexpr std::array<uint8_t, 16> kTopRowFirstPixels{255, 0, 0,   255, 0,   255, 0,   255,
                                                     0,   0, 255, 255, 255, 255, 255, 255};

void appendBytes(void* context, void* data, int size)
{
    static_cast<std::string*>(context)->append(static_cast<const char*>(data), static_cast<std::size_t>(size));
}

std::string encodePng()
{
    std::string bytes;
    REQUIRE(stbi_write_png_to_func(&appendBytes, &bytes, 2, 2, 4, kTopRowFirstPixels.data(), 8) != 0);
    return bytes;
}

std::string encodeJpeg()
{
    std::string bytes;
    REQUIRE(stbi_write_jpg_to_func(&appendBytes, &bytes, 2, 2, 4, kTopRowFirstPixels.data(), 100) != 0);
    return bytes;
}

void writeFile(const std::filesystem::path& path, std::string_view bytes)
{
    std::filesystem::create_directories(path.parent_path());
    std::ofstream stream(path, std::ios::binary);
    stream.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
}

rm::ImporterRegistry builtinImporters()
{
    rm::ImporterRegistry importers;
    rm::registerBuiltinImporters(importers);
    return importers;
}

bool hasProblem(const rm::AssetDatabase& database, rm::AssetProblemKind kind, std::string_view path)
{
    return std::ranges::any_of(database.problems(), [&](const rm::AssetProblem& problem)
                               { return problem.kind == kind && problem.path == path; });
}

class TestImporter final : public rm::IAssetImporter
{
public:
    TestImporter(std::string_view id, std::string_view extension)
        : m_id(id)
        , m_extension(extension)
    {
    }

    [[nodiscard]] std::string_view id() const override { return m_id; }
    [[nodiscard]] uint32_t version() const override { return 1; }
    [[nodiscard]] rm::AssetType type() const override { return rm::AssetType::Texture; }
    [[nodiscard]] std::span<const std::string_view> extensions() const override { return {&m_extension, 1}; }
    [[nodiscard]] std::span<const rm::ImportSettingInfo> settings() const override { return {}; }
    [[nodiscard]] rm::Result<rm::ImportedAsset> import(const std::filesystem::path&,
                                                       const rm::AssetMeta&) const override
    {
        return rm::ImportedAsset{};
    }

private:
    std::string_view m_id;
    std::string_view m_extension;
};

} // namespace

TEST_CASE("Importers are found by extension in any case, and clashes are refused", "[assets]")
{
    const rm::ImporterRegistry importers = builtinImporters();
    REQUIRE(importers.findByExtension(".png") != nullptr);
    CHECK(importers.findByExtension(".PNG") == importers.findByExtension(".png"));
    CHECK(importers.findByExtension(".JpEg") == importers.find("texture"));
    CHECK(importers.findByExtension(".txt") == nullptr);
    CHECK(importers.find("missing") == nullptr);

    rm::ImporterRegistry registry = builtinImporters();
    CHECK_FALSE(registry.add(std::make_unique<TestImporter>("texture", ".abc")));
    CHECK_FALSE(registry.add(std::make_unique<TestImporter>("other", ".png")));
    CHECK_FALSE(registry.add(std::make_unique<TestImporter>("other", ".ABC")));
    CHECK_FALSE(registry.add(std::make_unique<TestImporter>("other", "abc")));
    CHECK_FALSE(registry.add(std::make_unique<TestImporter>("", ".abc")));
    CHECK(registry.add(std::make_unique<TestImporter>("other", ".abc")));
    CHECK(registry.findByExtension(".abc") == registry.find("other"));
}

TEST_CASE("PNG and JPEG images decode to RGBA with the bottom row first", "[assets]")
{
    const rm::Result<rm::TextureData> png = rm::decodeImage(encodePng(), "test.png", true);
    REQUIRE(png);
    CHECK(png->width == 2);
    CHECK(png->height == 2);
    CHECK(png->srgb);
    CHECK_FALSE(rm::decodeImage(encodePng(), "test.png", true, 1));
    CHECK(rm::decodeImage(encodePng(), "test.png", true, 2));
    const std::array<uint8_t, 16> bottomRowFirst{0, 0, 255, 255, 255, 255, 255, 255, 255, 0, 0, 255, 0, 255, 0, 255};
    CHECK(std::ranges::equal(png->pixels, bottomRowFirst));

    const rm::Result<rm::TextureData> jpeg = rm::decodeImage(encodeJpeg(), "test.jpg", false);
    REQUIRE(jpeg);
    CHECK(jpeg->width == 2);
    CHECK(jpeg->height == 2);
    CHECK_FALSE(jpeg->srgb);
    CHECK(jpeg->pixels.size() == 16);
    CHECK(jpeg->pixels[3] == 255);

    const rm::Result<rm::TextureData> broken = rm::decodeImage("not an image", "broken.png", true);
    REQUIRE_FALSE(broken);
    CHECK(broken.error().code == rm::ErrorCode::ParseError);
    CHECK(broken.error().message.starts_with("broken.png: "));
    CHECK_FALSE(rm::decodeImage("", "empty.png", true));
}

TEST_CASE("The texture importer reads its settings from the meta", "[assets]")
{
    const rm::test::TemporaryDirectory directory;
    const std::filesystem::path file = directory.path() / "mask.png";
    writeFile(file, encodePng());
    const rm::TextureImporter importer;

    rm::AssetMeta meta{.id = rm::Guid::generate(), .importer = "texture", .importerVersion = 1};
    rm::Result<rm::ImportedAsset> colour = importer.import(file, meta);
    REQUIRE(colour);
    REQUIRE(colour->textures.size() == 1);
    CHECK(colour->textures.front().data.srgb);

    meta.settings["srgb"] = false;
    rm::Result<rm::ImportedAsset> data = importer.import(file, meta);
    REQUIRE(data);
    CHECK_FALSE(data->textures.front().data.srgb);

    CHECK_FALSE(importer.import(directory.path() / "missing.png", meta));
}

TEST_CASE("New assets get a .meta file whose GUID stays the same", "[assets]")
{
    rm::test::LogCapture capture;
    const rm::test::TemporaryDirectory project;
    writeFile(project.path() / "Assets" / "Textures" / "crate.png", encodePng());
    writeFile(project.path() / "Assets" / "Textures" / "notes.txt", "not an asset");
    const rm::ImporterRegistry importers = builtinImporters();

    rm::AssetDatabase database;
    database.refresh(project.path(), importers);
    REQUIRE(database.assets().size() == 1);
    const rm::AssetRecord& asset = database.assets().front();
    CHECK(asset.path == "Assets/Textures/crate.png");
    CHECK(asset.type == rm::AssetType::Texture);
    CHECK(asset.id.isValid());
    CHECK(asset.meta.importer == "texture");
    CHECK(std::get<bool>(asset.meta.settings.at("srgb")));
    CHECK(database.problems().empty());
    CHECK(database.find(asset.id) == &asset);
    CHECK(database.findByPath("Assets/Textures/crate.png") == &asset);
    CHECK_FALSE(std::filesystem::exists(project.path() / "Assets" / "Textures" / "notes.txt.meta"));

    const rm::Result<rm::AssetMeta> saved =
        rm::loadAssetMeta(project.path() / "Assets" / "Textures" / "crate.png.meta");
    REQUIRE(saved);
    CHECK(saved->id == asset.id);

    const rm::Guid id = asset.id;
    rm::AssetDatabase reopened;
    reopened.refresh(project.path(), importers);
    REQUIRE(reopened.assets().size() == 1);
    CHECK(reopened.assets().front().id == id);
    CHECK(reopened.assets().front().contentHash == asset.contentHash);

    rm::AssetDatabase noAssets;
    noAssets.refresh(project.path() / "Assets" / "Textures", importers);
    CHECK(noAssets.assets().empty());
    CHECK(noAssets.problems().empty());
}

TEST_CASE("Read-only project scans disclose missing metadata without creating it", "[assets]")
{
    rm::test::LogCapture capture;
    const rm::test::TemporaryDirectory project;
    const auto texture = project.path() / "Assets" / "Textures" / "crate.png";
    writeFile(texture, encodePng());
    const rm::ImporterRegistry importers = builtinImporters();
    rm::AssetDatabase database;
    database.refresh(project.path(), importers, rm::AssetMetadataAccess::ReadOnly);

    CHECK(database.assets().empty());
    REQUIRE(database.problems().size() == 1);
    CHECK(database.problems().front().path == "Assets/Textures/crate.png");
    CHECK_FALSE(std::filesystem::exists(rm::metaPathFor(texture)));
}

TEST_CASE("The asset database reports broken, missing, copied and duplicate assets", "[assets]")
{
    rm::test::LogCapture capture;
    const rm::test::TemporaryDirectory project;
    const std::filesystem::path textures = project.path() / "Assets" / "Textures";
    const std::string png = encodePng();
    const rm::ImporterRegistry importers = builtinImporters();

    writeFile(textures / "a.png", png);
    rm::AssetDatabase first;
    first.refresh(project.path(), importers);
    REQUIRE(first.assets().size() == 1);

    // A copy with its .meta file (same GUID), a copy without (same contents), a broken .meta file, a .meta file for
    // another importer, and a .meta file without its source.
    writeFile(textures / "b.png", png);
    std::filesystem::copy_file(textures / "a.png.meta", textures / "b.png.meta");
    writeFile(textures / "c.png", png);
    writeFile(textures / "d.png", png);
    writeFile(textures / "d.png.meta", "{ not json");
    writeFile(textures / "e.png", "different contents");
    REQUIRE(rm::saveAssetMeta(textures / "e.png.meta",
                              rm::AssetMeta{.id = rm::Guid::generate(), .importer = "model", .importerVersion = 1}));
    writeFile(
        textures / "gone.png.meta",
        rm::serializeAssetMeta(rm::AssetMeta{.id = rm::Guid::generate(), .importer = "texture", .importerVersion = 1}));

    rm::AssetDatabase database;
    database.refresh(project.path(), importers);
    CHECK(hasProblem(database, rm::AssetProblemKind::DuplicateId, "Assets/Textures/b.png"));
    CHECK(hasProblem(database, rm::AssetProblemKind::DuplicateContent, "Assets/Textures/c.png"));
    CHECK(hasProblem(database, rm::AssetProblemKind::InvalidMeta, "Assets/Textures/d.png"));
    CHECK(hasProblem(database, rm::AssetProblemKind::WrongImporter, "Assets/Textures/e.png"));
    CHECK(hasProblem(database, rm::AssetProblemKind::MissingSource, "Assets/Textures/gone.png.meta"));
    CHECK(database.problems().size() == 5);
    CHECK(capture.countAtLeast(rm::LogLevel::Warn) == 5);

    // a.png and c.png are assets; the others are left out, and their .meta files are not changed.
    REQUIRE(database.assets().size() == 2);
    CHECK(database.assets()[0].id == first.assets().front().id);
    CHECK(database.findByPath("Assets/Textures/c.png") != nullptr);
    CHECK(database.findByPath("Assets/Textures/b.png") == nullptr);
    const rm::Result<std::string> broken = rm::readTextFile(textures / "d.png.meta");
    REQUIRE(broken);
    CHECK(*broken == "{ not json");
}
