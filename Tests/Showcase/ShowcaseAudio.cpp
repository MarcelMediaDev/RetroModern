// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Tests/Showcase/ShowcaseAudio.cpp
//  Description: The Audio Garden of the Showcase project (Phase 5, audio): bells of three pitches from one sound, a
//               jukebox playing music on its own bus, a pond that splashes in 3D, and a puzzle: ring the bells in the
//               right order for the star.
// =====================================================================================================================

#include "Tests/Showcase/ShowcaseKit.h"

namespace rm::showcase
{

namespace
{

using namespace kit;

// One bell: a golden bowl on the stone, with its own Audio Source at its own pitch.
void buildBell(const Frame& frame, Builder& builder, const GameObject& parent, const std::string& name, float x,
               float pitch, int index)
{
    GameObject bell = piece(frame, builder.scene, ShapeKind::Cylinder, name, {x, 0.5f, -3.0f}, {0.9f, 1.0f, 0.9f},
                            builder.assets.gold, parent);
    bell.getComponent<ShapeComponent>().segments = 14;
    interactable(bell, "Ring the bell", 4.0f);
    sound(bell, builder.assets.bell, 1.0f, false, false, 3.0f, 25.0f, AudioBus::Effects, pitch);
    script(bell, "Bell.lua", {{"index", static_cast<double>(index)}});
}

void buildBells(const Frame& frame, Builder& builder, const GameObject& parent)
{
    GameObject stone = piece(frame, builder.scene, ShapeKind::Box, "Bell Stone", {0.0f, 0.0f, -3.0f}, {9.6f, 0.5f, 1.4f},
                             builtin::kConcreteMaterial, parent);
    exhibit(stone, "Three bells, one sound",
            "All three play the same sound at different pitches. Ring them in this order: low, high, middle.", "Read",
            6.0f);
    buildBell(frame, builder, parent, "Bell Low", -3.2f, 0.7f, 1);
    buildBell(frame, builder, parent, "Bell Middle", 0.0f, 1.0f, 2);
    buildBell(frame, builder, parent, "Bell High", 3.2f, 1.5f, 3);

    GameObject puzzle = builder.scene.createGameObject("Bell Puzzle");
    puzzle.getTransform().position = frame.at(0.0f, 0.0f, -3.0f);
    script(puzzle, "BellPuzzle.lua");
    puzzle.setParent(parent, false);
    star(builder, "Audio", frame.at(0.0f, 1.9f, -6.2f), false, parent);
}

void buildJukebox(const Frame& frame, Builder& builder, const GameObject& parent)
{
    Scene& scene = builder.scene;
    GameObject jukebox = piece(frame, scene, ShapeKind::Box, "Jukebox", {5.0f, 0.0f, 2.5f}, {1.3f, 1.8f, 0.9f},
                               builder.assets.neonGrid, parent, -30.0f);
    surfaces(jukebox, builder.assets.gold, builder.assets.neonGrid);
    interactable(jukebox, "Start or stop the music", 3.5f);
    sound(jukebox, builder.assets.music, 0.9f, true, false, 4.0f, 24.0f, AudioBus::Music);
    script(jukebox, "Jukebox.lua");

    GameObject note = model(scene, builder.assets.crystal, "Music Crystal", frame.at(5.0f, 2.8f, 2.5f), 0.7f, parent);
    script(note, "Spinner.lua", {{"speed", 90.0}, {"bob", 0.12}, {"rate", 3.0}});
}

void buildGardenDressing(const Frame& frame, Builder& builder, const GameObject& parent)
{
    Scene& scene = builder.scene;
    for (int row = 0; row < 2; ++row)
    {
        const float x = row == 0 ? -6.0f : 6.0f;
        for (int index = 0; index < 4; ++index)
        {
            piece(frame, scene, ShapeKind::Pillar, "Colonnade", {x, 0.0f, 6.0f - 4.0f * static_cast<float>(index)},
                  {0.7f, 3.4f, 0.7f}, builtin::kConcreteMaterial, parent);
        }
    }
    for (const float x : {-7.5f, 7.5f})
    {
        GameObject bed = piece(frame, scene, ShapeKind::Box, "Planter", {x, 0.0f, -6.5f}, {2.4f, 0.5f, 1.4f},
                               builtin::kBrickMaterial, parent);
        surfaces(bed, builtin::kGrassMaterial, builtin::kBrickMaterial);
    }
    sign(builder, "AUDIO GARDEN", frame.at(-4.5f, 0.0f, 8.0f), frame.yaw(), parent);

    // The pond splashes in 3D: louder as you walk to it, panned to the side it is on.
    GameObject pond = scene.createGameObject("Pond Sound");
    pond.getTransform().position = {-16.0f, 0.2f, 39.0f};
    sound(pond, builder.assets.water, 0.9f, true, true, 4.0f, 26.0f);
    pond.setParent(parent, false);
}

} // namespace

void buildAudioGarden(Builder& builder)
{
    const Frame frame = Frame::facingHub(kAudioGarden);
    GameObject root = folder(builder.scene, "Audio Garden");
    GameObject floor = piece(frame, builder.scene, ShapeKind::Box, "Garden Path", {0.0f, 0.0f, 0.0f}, {12.0f, 0.1f, 18.0f},
                             builtin::kConcreteMaterial, root);
    surfaces(floor, builtin::kSandMaterial, builtin::kConcreteMaterial);
    buildBells(frame, builder, root);
    buildJukebox(frame, builder, root);
    buildGardenDressing(frame, builder, root);
}

} // namespace rm::showcase
