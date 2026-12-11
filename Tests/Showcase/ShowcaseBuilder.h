// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Tests/Showcase/ShowcaseBuilder.h
//  Description: What the generator of the Showcase project is made of: the assets it writes (textures, sounds, models,
//               materials) and the functions that build its scene. Run through the hidden test `rm_tests "[showcase]"`.
// =====================================================================================================================

#pragma once

#include "Engine/Assets/AssetDatabase.h"
#include "Engine/Core/Guid.h"
#include "Engine/Geometry/TerrainLibrary.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/Scene.h"

#include <glm/vec3.hpp>

#include <filesystem>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace rm::showcase
{

// The assets the generator wrote, by what scenes and scripts use them for. Every GUID is fixed, so a regenerated
// project keeps working with the scripts and saves that name them.
struct Assets
{
    // Materials (.rmmat), each drawing one of the generated pictures.
    Guid checker;
    Guid hazard;
    Guid neonGrid;
    Guid screen;
    Guid gold;
    // Signs: the pixel-font text of each sign as a material, by the text.
    std::map<std::string, Guid> signs;

    // Sounds (.wav and one .ogg).
    Guid chime;
    Guid bell;
    Guid click;
    Guid thud;
    Guid door;
    Guid step;
    Guid wind;
    Guid water;
    Guid music;
    Guid fanfare;
    Guid beep;

    // Models (.obj, .gltf) as the objects they are made of.
    ModelDescription star;
    ModelDescription tree;
    ModelDescription key;
    ModelDescription crystal;
};

// The sign texts the world uses; writeAssets() makes a material for each.
[[nodiscard]] const std::vector<std::string>& signTexts();

// Writes every asset of the project with its .meta file under `project` (Assets/...). Replaces what is there.
[[nodiscard]] Assets writeAssets(const std::filesystem::path& project);

// Writes the Lua-free scripts of the project: the visual graphs under `project`/Scripts/Lua.
void writeGraphs(const std::filesystem::path& project, const Assets& assets);

// Fills `scene` with the whole world: environment, terrain, the hub, the six pavilions, the player and the interface.
// The terrain's data goes into `terrains` under the GUID the returned object holds.
struct World
{
    Guid terrain;
    geometry::Heightfield heightfield;
};
[[nodiscard]] World buildWorld(Scene& scene, geometry::TerrainLibrary& terrains, const Assets& assets);

// The pieces of buildWorld, one file each.
struct Builder
{
    Scene& scene;
    const Assets& assets;
};

// Helpers shared by the generator's files.
namespace files
{

// A GUID of the project's assets: the same number always gives the same GUID.
[[nodiscard]] Guid assetId(uint64_t number);
// Writes the bytes (creating folders), replacing the file.
void write(const std::filesystem::path& path, std::string_view bytes);
// Writes the .meta file of `source` for `importer` with its default settings, and `subAssets`.
void writeMeta(const std::filesystem::path& source, std::string_view importer, uint32_t version, const Guid& id,
               const std::map<std::string, Guid, std::less<>>& subAssets = {});

// The sounds as WAV files: [name] -> bytes.
[[nodiscard]] std::map<std::string, std::string> synthesizeSounds();
// The models as files: name with extension -> text, and the companion files (.mtl).
[[nodiscard]] std::map<std::string, std::string> modelFiles();

} // namespace files

void buildShapeGallery(Builder& builder);
void buildLightCourt(Builder& builder);
void buildPhysicsYard(Builder& builder);
void buildAudioGarden(Builder& builder);
void buildScriptLab(Builder& builder);
void buildVisualLab(Builder& builder);
void buildPlayerAndHud(Builder& builder);

} // namespace rm::showcase
